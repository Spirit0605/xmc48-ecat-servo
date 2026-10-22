"""Cross-language wire tests and serial adapter regression without hardware.

Optional: pass --dll Debug/usb_protocol.dll to exercise the actual C parser.
"""
import ctypes
import random
from pathlib import Path
import struct
import sys
import unittest

test_directory = Path(__file__).resolve().parent
sys.path.insert(0, str(test_directory / "host" if (test_directory / "host").is_dir()
                       else test_directory.parent))
import usb_debug_transport as usb

DLL = None
if "--dll" in sys.argv:
    position = sys.argv.index("--dll")
    DLL = ctypes.CDLL(str(Path(sys.argv[position + 1]).resolve()))
    del sys.argv[position:position + 2]


class CFrame(ctypes.Structure):
    _fields_ = [("command", ctypes.c_uint8), ("sequence", ctypes.c_uint16),
                ("length", ctypes.c_uint16), ("payload", ctypes.c_uint8 * 48)]


class CParser(ctypes.Structure):
    _fields_ = [("data", ctypes.c_uint8 * 58), ("used", ctypes.c_uint16),
                ("last_byte_ms", ctypes.c_uint32)]


if DLL is not None:
    DLL.USB_Debug_Feed.restype = ctypes.c_uint8
    DLL.USB_Debug_Feed.argtypes = [ctypes.POINTER(CParser), ctypes.c_uint8,
                                  ctypes.c_uint32, ctypes.POINTER(CFrame)]
    DLL.USB_Debug_Encode.restype = ctypes.c_uint16
    DLL.USB_Debug_Encode.argtypes = [ctypes.POINTER(CFrame), ctypes.POINTER(ctypes.c_uint8)]


class FakeSerial:
    """Device emulator checks request fields independently of the adapter."""
    def __init__(self, **_kwargs):
        self.rx = bytearray()
        self.writes = []
        self.closed = False
        self.respond = True
        self.value = 0xFFFFFF9C

    @property
    def in_waiting(self):
        return len(self.rx)

    def reset_input_buffer(self):
        self.rx.clear()

    def close(self):
        self.closed = True

    def read(self, length):
        data = bytes(self.rx[:length])
        del self.rx[:length]
        return data

    def write(self, wire):
        command, sequence, payload = usb.Parser().feed(wire)[0]
        self.writes.append((command, sequence, payload))
        if command == 1:
            reply = struct.pack("<BBHII", 0, 5, 1113, 0x300, 0x10F00)
        elif command == 0x20:
            reply = b"\0" + bytes.fromhex("1800000000000000") + struct.pack("<ii", -100, 200)
        else:
            group, grade = struct.unpack_from("<HH", payload)
            assert len(payload) == (9 if command in (0x11, 0x13) else 4)
            if command in (0x11, 0x13):
                self.value = struct.unpack_from("<I", payload, 5)[0]
            reply = struct.pack("<BHHBIB", 0, group, grade, 4, self.value, 5)
        if self.respond:
            self.rx.extend(usb.encode(command | 0x80, sequence, reply))
        return len(wire)


class WireTests(unittest.TestCase):
    def test_known_crc(self):
        self.assertEqual(usb.crc16(b"123456789"), 0x4B37)

    def test_every_split_and_multiple_frames(self):
        packet = usb.encode(0x11, 65535, bytes(range(48)))
        for split in range(1, len(packet)):
            parser = usb.Parser()
            self.assertEqual(parser.feed(packet[:split], 1), [])
            self.assertEqual(parser.feed(packet[split:] + packet, 1.001),
                             [(0x11, 65535, bytes(range(48)))] * 2)

    def test_noise_crc_version_length_and_timeout(self):
        good = usb.encode(0x10, 3, b"\x01\0\0\0")
        bad = bytearray(good)
        bad[-1] ^= 1
        parser = usb.Parser()
        data = b"noise\xaa" + bytes(bad) + b"\xaa\x55\x02\0\0\0\xff\xff" + good
        self.assertEqual(parser.feed(data, 1), [(0x10, 3, b"\x01\0\0\0")])
        parser.feed(good[:7], 2)
        self.assertEqual(parser.feed(good, 2.2), [(0x10, 3, b"\x01\0\0\0")])

    @unittest.skipIf(DLL is None, "C DLL not supplied")
    def test_c_python_encoding_and_parser(self):
        rng = random.Random(42)
        parser = CParser()
        frame = CFrame()
        DLL.USB_Debug_ParserReset(ctypes.byref(parser))
        for sequence in range(1000):
            payload = rng.randbytes(rng.randrange(49))
            wire = usb.encode(0x11, sequence, payload)
            received = []
            for byte in wire:
                if DLL.USB_Debug_Feed(ctypes.byref(parser), byte, sequence, ctypes.byref(frame)):
                    received.append((frame.command, frame.sequence, bytes(frame.payload[:frame.length])))
            self.assertEqual(received, [(0x11, sequence, payload)])
            output = (ctypes.c_uint8 * 58)()
            length = DLL.USB_Debug_Encode(ctypes.byref(frame), output)
            self.assertEqual(bytes(output[:length]), wire)

    @unittest.skipIf(DLL is None, "C DLL not supplied")
    def test_c_recovers_after_corruption_and_timeout(self):
        parser, frame = CParser(), CFrame()
        good = usb.encode(0x10, 9, b"\x01\0\0\0")
        bad = bytearray(good)
        bad[-1] ^= 1
        received = []
        for byte in b"\xaa" + bytes(bad) + b"\xaa\x55\x01\0\0\0\x31\0" + good:
            if DLL.USB_Debug_Feed(ctypes.byref(parser), byte, 1, ctypes.byref(frame)):
                received.append(frame.sequence)
        self.assertEqual(received, [9])
        for byte in good[:7]:
            DLL.USB_Debug_Feed(ctypes.byref(parser), byte, 2, ctypes.byref(frame))
        for byte in good:
            result = DLL.USB_Debug_Feed(ctypes.byref(parser), byte, 202, ctypes.byref(frame))
        self.assertEqual(result, 1)


class AdapterTests(unittest.TestCase):
    def setUp(self):
        self.port = FakeSerial()
        self.adapter = usb.USBSerialAdapter(lambda **kw: self.port)
        self.assertEqual(self.adapter.Initialize("COM5"), 0)
        self.adapter._next_status = float("inf")

    def tearDown(self):
        self.adapter.Uninitialize()

    def request(self, control=0, index=0x3C11, raw=0):
        message = usb.TPCANMsg(ID=0x18200500, LEN=8)
        message.DATA[:] = bytes((index >> 8, index & 255, 0, control)) + struct.pack("<I", raw)
        self.assertEqual(self.adapter.Write("COM5", message), 0)
        self.adapter.Read("COM5")  # Send request.
        result, reply, _timestamp = self.adapter.Read("COM5")
        self.assertEqual(result, 0)
        return reply

    def test_read_write_save_reset_and_scan(self):
        reply = self.request()
        self.assertEqual(reply.ID, 0x18210005)
        self.assertEqual(struct.unpack("<i", reply.DATA[4:])[0], -100)
        self.request(0x14, raw=0x12345678)
        self.assertEqual(self.port.writes[-1][0], 0x11)
        self.request(0x54, raw=0xFEFFFFFF)
        self.assertEqual(self.port.writes[-1][0], 0x13)
        self.request(0x20)
        self.assertEqual(self.port.writes[-1][0], 0x12)
        scan = usb.TPCANMsg(ID=usb.SCAN_ID, LEN=8)
        self.adapter.Write("COM5", scan)
        self.adapter.Read("COM5")
        result, reply, _timestamp = self.adapter.Read("COM5")
        self.assertEqual((result, reply.ID, reply.DATA[:4]), (0, 0x18210005, bytes((2, 1, 0, 1))))

    def test_status_conversion(self):
        self.adapter._next_status = 0
        self.adapter.Read("COM5")
        result, status, _ = self.adapter.Read("COM5")
        result2, motion, _ = self.adapter.Read("COM5")
        self.assertEqual((result, status.ID, result2, motion.ID), (0, usb.STATUS_ID, 0, usb.MOTION_ID))
        self.assertEqual(struct.unpack("<ii", motion.DATA), (-100, 200))

    def test_late_reply_does_not_complete_pending(self):
        self.port.respond = False
        message = usb.TPCANMsg(ID=0x18200500, LEN=8)
        message.DATA[:] = bytes((1, 2, 0, 0, 0, 0, 0, 0))
        self.adapter.Write("COM5", message)
        self.adapter.Read("COM5")
        pending = self.adapter._pending
        self.port.rx.extend(usb.encode(0x90, pending[1] - 1, b"\0"))
        self.adapter.Read("COM5")
        self.assertEqual(self.adapter._pending, pending)
        self.adapter._pending = (*pending[:3], 0)
        with self.assertRaises(TimeoutError):
            self.adapter.Read("COM5")

    def test_queue_bound_and_reject_raw_bus_requests(self):
        with self.assertRaises(ValueError):
            self.adapter.Write("COM5", usb.TPCANMsg(ID=123, LEN=8))
        message = usb.TPCANMsg(ID=0x18200500, LEN=8)
        for _ in range(32):
            self.assertEqual(self.adapter.Write("COM5", message), 0)
        self.assertEqual(self.adapter.Write("COM5", message), usb.PCAN_ERROR_QXMTFULL)


if __name__ == "__main__":
    unittest.main()
