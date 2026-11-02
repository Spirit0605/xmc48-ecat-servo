"""USB 参数工具主窗口：选择串口和设备轴，显示参数页、设备信息及通信日志。"""
from datetime import datetime
import os
from pathlib import Path
import sys

from PySide6.QtCore import QEvent, QFile, QObject, QSettings, Qt
from PySide6.QtGui import QIcon
from PySide6.QtUiTools import QUiLoader
from PySide6.QtWidgets import (
    QApplication, QFileDialog, QMessageBox, QTableWidgetItem, QTreeWidgetItem,
    QToolButton, QVBoxLayout, QWidget,
)
from parameter_library import LibraryError, LibraryRegistry
from prm_parameter_page import PrmParameterPage
from usb_parameter_client import UsbParameterClient
from usb_port_discovery import AUTO_PORT_LABEL
from usb_device_info_view import create_device_info_dialog


APP_DIR = Path(__file__).resolve().parent


class UsbParameterWindow(QObject):
    def __init__(self, ui_path=None, *, settings=None, client=None, version=""):
        super().__init__()
        self.settings = settings or QSettings("UnionDrive", "UnionDriveTool")
        ui_file = QFile(str(ui_path or APP_DIR / "main_window.ui"))
        if not ui_file.open(QFile.OpenModeFlag.ReadOnly):
            raise RuntimeError(f"无法打开主界面：{ui_file.fileName()}")
        try:
            self.window = QUiLoader().load(ui_file)
        finally:
            ui_file.close()
        if self.window is None:
            raise RuntimeError("主界面加载失败")
        self.window.setWindowTitle("Dexa Drive Tool · USB 参数管理" + (f" V{version}" if version else ""))
        self.window.setStyleSheet(self.window.styleSheet().replace("__ASSET_DIR__", (APP_DIR / "assets").as_posix()))
        if (APP_DIR / "icon.ico").is_file():
            self.window.setWindowIcon(QIcon(str(APP_DIR / "icon.ico")))
        self.window.installEventFilter(self)
        self.client = client or UsbParameterClient(self)
        user_root = Path(os.environ.get("LOCALAPPDATA", str(Path.home()))) / "UnionDriveTool/ParameterLibraries"
        self.library_registry = LibraryRegistry((APP_DIR / "ParameterLibraries", user_root), user_root)
        self._bound_info = None
        self._reply_count = self._error_count = 0

        for name in ("comboCanChannel", "comboCanBaudrate", "comboSelectedMotorId", "btnConnect",
                     "btnScanMotorIds", "btnAbout", "workTabWidget", "navigationTree",
                     "tableScannedDevices", "plainCommLog", "labelScanStatus", "labelConnectionStatus",
                     "labelDeviceName", "labelStatusMessage", "labelTxCount", "labelRxCount", "labelErrorCount"):
            widget = self.window.findChild(QWidget, name)
            if widget is None:
                raise RuntimeError(f"主界面缺少控件：{name}")
            setattr(self, name, widget)
        self.plainCommLog.document().setMaximumBlockCount(2000)
        self.comboCanChannel.clear()
        self.comboCanChannel.setEditable(True)
        self.comboCanBaudrate.clear()
        self.comboCanBaudrate.addItem("USB CDC")
        self.comboCanBaudrate.setEnabled(False)
        self.btnScanMotorIds.setText("刷新设备信息")
        top = self.comboCanChannel.parentWidget().layout()
        self.btnRefreshPorts = QToolButton(self.window)
        self.btnRefreshPorts.setText("刷新串口")
        top.insertWidget(top.indexOf(self.comboCanBaudrate), self.btnRefreshPorts)
        self.btnUsbDeviceInfo = QToolButton(self.window)
        self.btnUsbDeviceInfo.setText("设备信息")
        top.insertWidget(top.indexOf(self.comboCanBaudrate), self.btnUsbDeviceInfo)

        page = self.window.findChild(QWidget, "pageParameters")
        # 把 UI 文件里的旧参数控件移到隐藏容器，再放入新的 Prm 参数页。
        # 这样无需修改 main_window.ui，保留的旧 CAN 窗口仍可加载原界面。
        self._unused_parameter_widgets = QWidget(self.window)
        self._unused_parameter_widgets.setLayout(page.layout())
        self._unused_parameter_widgets.hide()
        layout = QVBoxLayout(page)
        self.parameter_page = PrmParameterPage(self.library_registry, self.client, page)
        layout.addWidget(self.parameter_page)
        enabled_pages = {"pageDevices": "设备管理", "pageParameters": "参数管理", "pageLogs": "通信诊断"}
        for index in reversed(range(self.workTabWidget.count())):
            if self.workTabWidget.widget(index).objectName() not in enabled_pages:
                self.workTabWidget.removeTab(index)
        self.workTabWidget.tabBar().hide()
        self.navigationTree.clear()
        for index in range(self.workTabWidget.count()):
            QTreeWidgetItem(self.navigationTree, [enabled_pages[self.workTabWidget.widget(index).objectName()]])
        self.navigationTree.currentItemChanged.connect(self._navigate)
        self.navigationTree.setCurrentItem(self.navigationTree.topLevelItem(1))
        self.workTabWidget.setCurrentIndex(1)
        for name in ("groupRaw", "checkShowTx", "checkShowRx", "checkAutoScrollLog", "spinLogMotorIdFilter"):
            self.window.findChild(QWidget, name).hide()
        footer = self.window.findChild(QObject, "feedbackFooterLayout")
        if footer is not None:
            footer.parentWidget().hide()
        self.tableScannedDevices.setColumnCount(7)
        self.tableScannedDevices.setHorizontalHeaderLabels(("轴", "设备名称", "固件", "产品代码", "参数库版本", "参数项数", "匹配结果"))

        self.btnConnect.clicked.connect(self.toggle_connection)
        self.btnRefreshPorts.clicked.connect(self.refresh_ports)
        self.btnScanMotorIds.clicked.connect(self.discover_devices)
        self.btnUsbDeviceInfo.clicked.connect(self.show_device_info)
        self.comboSelectedMotorId.currentIndexChanged.connect(self._bind_current_device)
        self.tableScannedDevices.cellClicked.connect(self._select_device_row)
        self.btnAbout.clicked.connect(lambda: QMessageBox.information(self.window, "关于", self.window.windowTitle()))
        for name in ("btnClearLog", "btnClearCommLog"):
            self.window.findChild(QWidget, name).clicked.connect(self.plainCommLog.clear)
        self.window.findChild(QWidget, "btnExportLog").clicked.connect(self.export_log)
        self.parameter_page.imported.connect(self._library_imported)
        self.parameter_page.busy_changed.connect(self._update_ui)
        self.client.infos_received.connect(self._infos_received)
        self.client.replies_received.connect(self._parameter_replies)
        self.client.request_rejected.connect(self._request_rejected)
        self.client.disconnected.connect(self._disconnected)
        self.client.changed.connect(self._update_ui)
        self.client.error.connect(self._error)
        self.refresh_ports()
        self._update_ui()

    def show(self):
        self.window.show()

    def target_address(self):
        return self.comboSelectedMotorId.currentData()

    def refresh_ports(self):
        if self.client.worker is not None:
            return
        from serial.tools.list_ports import comports
        previous = self.comboCanChannel.currentText()
        self.comboCanChannel.clear()
        self.comboCanChannel.addItem(AUTO_PORT_LABEL)
        self.comboCanChannel.addItems(sorted({port.device for port in comports()}))
        # 默认自动识别；不恢复可能已被其他设备占用的历史 COM 号。
        if previous and previous != AUTO_PORT_LABEL:
            self.comboCanChannel.setEditText(previous)

    def toggle_connection(self):
        if self.client.worker is not None:
            self.client.disconnect_device()
        else:
            self.connect_device()

    def connect_device(self):
        port = self.comboCanChannel.currentText().strip()
        if not port or port == AUTO_PORT_LABEL:
            port = None
        if port is not None:
            self.settings.setValue("usb/port", port)
        self.parameter_page.invalidate("正在连接并核对设备信息…")
        self._bound_info = None
        self.client.connect_device(port)
        self.log_event(f"连接 USB：{port or AUTO_PORT_LABEL}")

    def discover_devices(self):
        if not self.parameter_page.busy and self.client.discover():
            self.log_event("刷新 USB 设备信息")

    def _infos_received(self, infos):
        selected = self.target_address()
        self.comboSelectedMotorId.blockSignals(True)
        self.comboSelectedMotorId.clear()
        for axis in sorted(self.client.infos):
            self.comboSelectedMotorId.addItem(f"Axis {axis}", axis)
        index = self.comboSelectedMotorId.findData(selected)
        self.comboSelectedMotorId.setCurrentIndex(max(0, index))
        self.comboSelectedMotorId.blockSignals(False)
        self._bound_info = None
        self._bind_current_device()
        self._refresh_device_table()
        self.labelScanStatus.setText(f"USB 已识别 {len(self.client.infos)} 个轴")
        self.log_event(f"收到 USB 设备信息：{len(infos)} 个轴")
        self._update_ui()

    def _refresh_device_table(self):
        self.tableScannedDevices.setRowCount(len(self.client.infos))
        for row, (axis, info) in enumerate(sorted(self.client.infos.items())):
            try:
                library = self.library_registry.match(info)
                size, match = str(len(library.parameters)), "已匹配"
            except LibraryError as exc:
                size, match = "—", str(exc)
            values = (str(axis), str(info.get(0x1008)), str(info.get(0x100A)),
                      f"0x{int(info.get(0x1018, 2)):08X}", info.parameter_version, size, match)
            for column, value in enumerate(values):
                item = QTableWidgetItem(value)
                item.setFlags(item.flags() & ~Qt.ItemFlag.ItemIsEditable)
                self.tableScannedDevices.setItem(row, column, item)

    def _bind_current_device(self, *_args):
        info = self.client.infos.get(self.target_address())
        if info is None or info is self._bound_info:
            return
        if self.parameter_page.busy:
            self.client.disconnect_device()
            self.parameter_page.invalidate("未完成请求期间目标轴发生变化，请重新连接核对。")
            return
        self._bound_info = info
        try:
            self.parameter_page.set_device(info, self.library_registry.match(info))
        except LibraryError as exc:
            self.parameter_page.set_device(info, None, str(exc))
        self.labelDeviceName.setText(str(info.get(0x1008)))
        self._update_ui()

    def _library_imported(self):
        self._bound_info = None
        self._bind_current_device()
        self._refresh_device_table()

    def _select_device_row(self, row, _column):
        if self.comboSelectedMotorId.isEnabled():
            self.comboSelectedMotorId.setCurrentIndex(row)

    def show_device_info(self):
        info = self.client.infos.get(self.target_address())
        if info is not None:
            create_device_info_dialog(info, self.window).exec()

    def _parameter_replies(self, replies):
        self._reply_count += len(replies)
        for reply in replies:
            self.log_event(f"Axis {reply.request.axis} / 参数序号 {reply.request.param_no}：{reply.message}")
        self._update_ui()

    def _request_rejected(self, request, message):
        self._error(message)

    def _disconnected(self):
        self._bound_info = None
        self.comboSelectedMotorId.clear()
        self.tableScannedDevices.setRowCount(0)
        self.labelScanStatus.setText("USB 已断开")
        self.labelDeviceName.setText("未连接设备")
        self.log_event("USB 已断开；重新连接后必须重新识别和匹配参数库")

    def _update_ui(self, *_args):
        active = self.client.worker is not None
        busy = self.parameter_page.busy or self.client.pending is not None or self.client.discovering
        self.btnConnect.setText("断开设备" if active else "连接设备")
        self.comboCanChannel.setEnabled(not active)
        self.btnRefreshPorts.setEnabled(not active)
        self.comboSelectedMotorId.setEnabled(self.client.connected and not busy)
        self.btnScanMotorIds.setEnabled(self.client.connected and not busy)
        self.btnUsbDeviceInfo.setEnabled(self.client.connected and self.target_address() in self.client.infos)
        self.labelConnectionStatus.setText("USB 已连接" if self.client.connected else ("正在连接…" if active else "未连接"))
        self.labelTxCount.setText(f"参数应答：{self._reply_count}")
        self.labelRxCount.setText("")
        self.labelErrorCount.setText(f"错误：{self._error_count}")

    def _navigate(self, item, _previous):
        if item is not None:
            self.workTabWidget.setCurrentIndex(self.navigationTree.indexOfTopLevelItem(item))

    def _error(self, message):
        self._error_count += 1
        self.labelStatusMessage.setText(message)
        self.log_event(message, "错误")
        self._update_ui()

    def log_event(self, message, level="信息"):
        self.plainCommLog.appendPlainText(f"{datetime.now():%H:%M:%S} [{level}] {message}")

    def export_log(self):
        path, _ = QFileDialog.getSaveFileName(self.window, "导出通信日志", "usb-parameters.log", "日志 (*.log)")
        if path:
            try:
                Path(path).write_text(self.plainCommLog.toPlainText(), encoding="utf-8")
            except OSError as exc:
                self._error(str(exc))

    def eventFilter(self, obj, event):
        if obj is self.window and event.type() == QEvent.Type.Close:
            if not self.client.close():
                event.ignore()
                self.labelStatusMessage.setText("USB 请求正在退出，请稍后关闭窗口。")
                return True
            self.window.removeEventFilter(self)
            return False
        return super().eventFilter(obj, event)


def run_usb_parameters(ui_path=None, qt_args=(), *, app_name="Dexa Drive Tool", version=""):
    app = QApplication([sys.argv[0], *qt_args])
    app.setApplicationName(app_name)
    app.setApplicationVersion(version)
    app.setOrganizationName("深圳市优联智能控股有限公司")
    icon = APP_DIR / "icon.ico"
    if icon.is_file():
        app.setWindowIcon(QIcon(str(icon)))
    controller = UsbParameterWindow(ui_path, version=version)
    controller.show()
    return app.exec()
