"""接收界面的 USB 操作请求，由后台线程负责打开串口、收发报文和关闭串口。"""
from queue import Empty, Full, Queue
import threading

from PySide6.QtCore import QObject, QThread, Signal
from usb_debug_transport import USBSerialAdapter
from usb_port_discovery import resolve_usb_port, validate_usb_identity


class UsbParameterWorker(QThread):
    """串口收发线程；通过 Qt 信号把设备信息和参数回复交给界面。"""
    infos_received = Signal(object)
    replies_received = Signal(object)
    request_rejected = Signal(object, str)
    failed = Signal(str)

    def __init__(self, port, adapter_factory, parent=None):
        super().__init__(parent)
        self.port = port
        self.adapter_factory = adapter_factory
        self.commands = Queue(maxsize=1)
        self.stopping = threading.Event()

    def enqueue(self, command):
        if self.stopping.is_set() or not self.isRunning():
            return False
        try:
            self.commands.put_nowait(command)
        except Full:
            return False
        return True

    def run(self):
        adapter = None
        try:
            adapter = self.adapter_factory()
            auto = self.port is None
            port = resolve_usb_port() if auto else self.port
            adapter.Initialize(port)
            if adapter.protocol_family != "od-v2":
                raise ValueError("此窗口仅支持 USB OD 参数协议")
            infos = adapter.take_device_infos()
            if not infos:
                raise ValueError("USB 设备没有提供有效身份信息")
            if auto:
                validate_usb_identity(infos)
            self.infos_received.emit(infos)
            discovered = []
            while not self.stopping.is_set():
                try:
                    kind, request = self.commands.get_nowait()
                except Empty:
                    kind, request = None, None
                if kind == "parameter":
                    try:
                        adapter.submit_parameter(request)
                    except ValueError as exc:
                        self.request_rejected.emit(request, str(exc))
                elif kind == "discover":
                    adapter.query_device_info()
                adapter.poll()
                infos = adapter.take_device_infos()
                if infos:
                    discovered.extend(infos)
                if discovered and not adapter.discovery_pending:
                    self.infos_received.emit(tuple(discovered))
                    discovered.clear()
                replies = adapter.take_parameter_replies()
                if replies:
                    self.replies_received.emit(replies)
                self.stopping.wait(0.002)
        except Exception as exc:
            if not self.stopping.is_set():
                self.failed.emit(str(exc))
        finally:
            if adapter is not None:
                adapter.Uninitialize()


class UsbParameterClient(QObject):
    """界面使用的 USB 接口：上一条参数请求收到回复后，才允许发送下一条。

    请求超时后断开连接。写入不会自动重发，因为设备可能已经写入，只是回复丢失。
    """
    infos_received = Signal(object)
    replies_received = Signal(object)
    request_rejected = Signal(object, str)
    disconnected = Signal()
    changed = Signal()
    error = Signal(str)

    def __init__(self, parent=None, *, adapter_factory=None):
        super().__init__(parent)
        self.adapter_factory = adapter_factory or (lambda: USBSerialAdapter(allow_legacy=False))
        self.worker = None
        self.infos = {}
        self.pending = None
        self.connected = False
        self.discovering = False
        self.last_error = ""

    def connect_device(self, port):
        if self.worker is not None:
            return False
        self.last_error = ""
        self.discovering = True
        self.worker = UsbParameterWorker(port, self.adapter_factory, self)
        self.worker.infos_received.connect(self._accept_infos)
        self.worker.replies_received.connect(self._accept_replies)
        self.worker.request_rejected.connect(self._reject_request)
        self.worker.failed.connect(self._fail)
        self.worker.finished.connect(self._finished)
        self.worker.start()
        self.changed.emit()
        return True

    def _accept_infos(self, infos):
        self.connected = True
        self.discovering = False
        self.infos = {info.axis: info for info in infos}
        self.infos_received.emit(infos)
        self.changed.emit()

    def submit(self, request):
        if not self.connected or self.discovering or self.pending is not None:
            return False
        if not self.worker.enqueue(("parameter", request)):
            return False
        self.pending = request
        self.changed.emit()
        return True

    def discover(self):
        if not self.connected or self.pending is not None or self.discovering:
            return False
        if not self.worker.enqueue(("discover", None)):
            return False
        self.discovering = True
        self.changed.emit()
        return True

    def _accept_replies(self, replies):
        if self.pending is None:
            return
        matched = tuple(reply for reply in replies if reply.request.token == self.pending.token)
        if matched:
            self.pending = None
            self.replies_received.emit(matched)
            self.changed.emit()

    def _reject_request(self, request, message):
        if self.pending is not None and request.token == self.pending.token:
            self.pending = None
            self.request_rejected.emit(request, message)
            self.changed.emit()

    def _fail(self, message):
        self.last_error = message
        self.error.emit(message)

    def _finished(self):
        worker = self.worker
        self.worker = None
        self.connected = False
        self.discovering = False
        self.pending = None
        self.infos.clear()
        self.disconnected.emit()
        self.changed.emit()
        worker.deleteLater()

    def disconnect_device(self):
        if self.worker is not None:
            self.worker.stopping.set()

    def close(self):
        """请求后台线程退出，最多等待 5 秒；返回 False 时，窗口应暂缓关闭。"""
        if self.worker is None:
            return True
        self.worker.stopping.set()
        return self.worker.wait(5000)
