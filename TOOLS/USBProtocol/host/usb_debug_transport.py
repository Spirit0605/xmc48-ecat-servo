"""USB CDC transport for Dexa Drive Tool's existing parameter service.

The PCAN-shaped boundary is internal: USB sends framed parameter commands, never
CAN bus traffic. All serial I/O after Initialize belongs to CANIoThread.
"""
from __future__ import annotations

from collections import deque
from dataclasses import dataclass, field
import struct
import time

PCAN_ERROR_OK = 0
PCAN_ERROR_QRCVEMPTY = 0x20
PCAN_ERROR_INITIALIZE = 0x40000
PCAN_ERROR_QXMTFULL = 0x80
PCAN_MESSAGE_EXTENDED = 2
PCAN_BAUD_1M = 0
PCAN_NONEBUS = 0
MAX_PAYLOAD = 48
SCAN_ID = 0x1820FF00
STATUS_ID = 0x1C20FEFE
MOTION_ID = 0x1C21FEFE


@dataclass
class TPCANMsg:
    ID: int = 0
    LEN: int = 0
    MSGTYPE: int = PCAN_MESSAGE_EXTENDED
    DATA: bytearray = field(default_factory=lambda: bytearray(8))


@dataclass
class Timestamp:
    millis: int = 0
    millis_overflow: int = 0
    micros: int = 0


def crc16(data: bytes) -> int:
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ (0xA001 if crc & 1 else 0)
    return crc


def encode(command: int, sequence: int, payload: bytes = b"") -> bytes:
    if len(payload) > MAX_PAYLOAD:
        raise ValueError("USB payload exceeds 48 bytes")
    body = struct.pack("<BBHH", 1, command, sequence, len(payload)) + payload
    return b"\xaa\x55" + body + struct.pack("<H", crc16(body))


class Parser:
    def __init__(self):
        self.buffer = bytearray()
        self.last_byte = 0.0

    def feed(self, data: bytes, now: float | None = None):
        now = time.monotonic() if now is None else now
        if data:
            if now - self.last_byte >= 0.1:
                self.buffer.clear()
            self.last_byte = now
        self.buffer.extend(data)
        frames = []
        while len(self.buffer) >= 2:
            if self.buffer[:2] != b"\xaa\x55":
                del self.buffer[0]
                continue
            if len(self.buffer) < 8:
                break
            version, command, sequence, length = struct.unpack_from("<BBHH", self.buffer, 2)
            if version != 1 or length > MAX_PAYLOAD:
                del self.buffer[0]
                continue
            total = length + 10
            if len(self.buffer) < total:
                break
            if crc16(self.buffer[2:total - 2]) != struct.unpack_from("<H", self.buffer, total - 2)[0]:
                del self.buffer[0]
                continue
            frames.append((command, sequence, bytes(self.buffer[8:total - 2])))
            del self.buffer[:total]
        return frames


class USBSerialAdapter:
    """Bounded serial command queue with sequence checks and no command retries."""

    def __init__(self, serial_factory=None):
        self._factory = serial_factory
        self._serial = None
        self._parser = Parser()
        self._requests = deque()
        self._replies = deque()
        self._pending = None
        self._sequence = 0
        self._address = None
        self._next_status = 0.0
        self.last_error = ""

    def _send(self, command, payload):
        self._sequence = (self._sequence + 1) & 0xFFFF
        packet = encode(command, self._sequence, payload)
        if self._serial.write(packet) != len(packet):
            raise OSError("USB 数据未完整发送，请重新连接")
        return self._sequence

    def _read_frames(self):
        return self._parser.feed(self._serial.read(min(self._serial.in_waiting, 4096)))

    def Initialize(self, channel, _baud=0):
        if self._factory is None:
            from serial import Serial
            self._factory = Serial
        self._serial = self._factory(port=channel, baudrate=115200,
                                     timeout=0, write_timeout=0.05)
        self._serial.reset_input_buffer()
        sequence = self._send(0x01, b"")
        deadline = time.monotonic() + 1.0
        while time.monotonic() < deadline:
            for command, seq, payload in self._read_frames():
                if (command, seq) != (0x81, sequence):
                    continue
                if len(payload) != 12 or payload[0] != 0 or not 1 <= payload[1] <= 0xFD:
                    raise OSError("设备 USB 协议握手无效")
                self._address = payload[1]
                return PCAN_ERROR_OK
            time.sleep(0.002)
        raise TimeoutError("USB 协议握手超时，请确认已烧录支持 USB 调试协议的固件")

    def Uninitialize(self, _channel=0):
        if self._serial is not None:
            self._serial.close()
            self._serial = None
        self._requests.clear()
        self._replies.clear()
        self._pending = None
        self._parser = Parser()
        self._address = None
        return PCAN_ERROR_OK

    def GetErrorText(self, code, _language=0):
        return PCAN_ERROR_OK, (self.last_error or f"USB transport error 0x{int(code):X}").encode("utf-8")

    def Write(self, _channel, message):
        if self._serial is None:
            return PCAN_ERROR_INITIALIZE
        if len(self._requests) >= 32:
            return PCAN_ERROR_QXMTFULL
        data = bytes(message.DATA[:message.LEN])
        if message.LEN != 8:
            raise ValueError("USB 仅支持当前参数协议请求和设备扫描")
        if message.ID == SCAN_ID:
            command, payload, index = 0x01, b"", 0x0201
        else:
            if message.ID != 0x18200000 | (self._address << 8):
                raise ValueError("USB 直连只允许访问当前设备的参数请求")
            group, grade, reserved, control = data[:4]
            operation = (control >> 4) & 3
            if reserved or control & 0x80 or operation == 3 or (control & 0x40 and operation != 1):
                raise ValueError("无效参数操作")
            command = {0: 0x10, 1: 0x13 if control & 0x40 else 0x11, 2: 0x12}[operation]
            payload = struct.pack("<HH", group, grade)
            if operation == 1:
                payload += bytes((control & 15,)) + data[4:8]
            index = (group << 8) | grade
        self._requests.append((command, payload, index, time.monotonic()))
        return PCAN_ERROR_OK

    def _reply(self, can_id, data):
        message = TPCANMsg(ID=can_id, LEN=8)
        message.DATA[:] = data
        micros = time.monotonic_ns() // 1000
        self._replies.append((PCAN_ERROR_OK, message, Timestamp(
            (micros // 1000) & 0xFFFFFFFF, micros // (1000 << 32), micros % 1000)))

    def _accept(self, command, sequence, payload):
        if self._pending is None:
            return
        expected, seq, index, _deadline = self._pending
        if (command, sequence) != (expected | 0x80, seq):
            return  # A late response must never satisfy another transaction.
        if not payload:
            raise OSError("USB 应答缺少状态码")
        if expected == 0x01:
            if len(payload) != 12 or payload[0]:
                raise OSError("USB 设备信息应答无效")
            self._address = payload[1]
            self._reply(0x18210000 | self._address,
                        bytes((2, 1, 0, 1)) + struct.pack("<I", self._address))
        elif expected == 0x20:
            if len(payload) != 17 or payload[0]:
                raise OSError("USB 状态应答无效")
            self._reply(STATUS_ID, payload[1:9])
            self._reply(MOTION_ID, payload[9:17])
        elif len(payload) == 11:
            status, group, grade, datatype, raw, address = struct.unpack("<BHHBIB", payload)
            if ((group << 8) | grade) != index or status > 15 or datatype > 7 or not 1 <= address <= 0xFD:
                raise OSError("USB 参数应答索引或类型无效")
            self._address = address
            self._reply(0x18210000 | address,
                        bytes((group, grade, 0, status << 4 | datatype)) + struct.pack("<I", raw))
        elif len(payload) == 1 and 0 < payload[0] <= 15:
            self._reply(0x18210000 | self._address,
                        bytes((index >> 8, index & 255, 0, payload[0] << 4)) + bytes(4))
        else:
            raise OSError("USB 参数应答长度无效")
        self._pending = None

    def Read(self, _channel):
        try:
            for command, sequence, payload in self._read_frames():
                self._accept(command, sequence, payload)
            now = time.monotonic()
            if self._pending is not None and now >= self._pending[3]:
                raise TimeoutError("USB 应答超时，连接已停止；请重新连接")
            if self._pending is None:
                if self._requests:
                    command, payload, index, queued = self._requests.popleft()
                    if now - queued > 0.5:
                        raise TimeoutError("USB 请求积压超时，请降低监控频率")
                elif self._address is not None and now >= self._next_status:
                    command, payload, index = 0x20, b"", 0
                    self._next_status = now + 0.1
                else:
                    command = None
                if command is not None:
                    sequence = self._send(command, payload)
                    self._pending = (command, sequence, index, now + 0.5)
            if self._replies:
                return self._replies.popleft()
            return PCAN_ERROR_QRCVEMPTY, TPCANMsg(), Timestamp()
        except Exception as exc:
            self.last_error = str(exc)
            raise
