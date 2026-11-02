"""USB 自动识别：端口筛选、身份核对及真实工作线程的连接路径。"""
import sys
import struct
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from usb_port_discovery import AUTO_PORT_LABEL, resolve_usb_port, validate_usb_identity


def port(device, vid=0x058B, pid=0x0058):
    return SimpleNamespace(device=device, vid=vid, pid=pid)


class PortDiscoveryTests(unittest.TestCase):
    def test_ignores_jlink_and_ordinary_ports(self):
        self.assertEqual(resolve_usb_port([port("COM4", 0x1366, 0x1015),
                                          port("COM1", None, None), port("COM12")]), "COM12")

    def test_follows_changed_com_number(self):
        self.assertEqual(resolve_usb_port([port("COM27")]), "COM27")

    def test_no_device(self):
        with self.assertRaisesRegex(OSError, "未找到"):
            resolve_usb_port([port("COM4", 0x1366, 1)])

    def test_multiple_devices_require_choice(self):
        with self.assertRaisesRegex(OSError, "多个.*COM12.*COM13"):
            resolve_usb_port([port("COM13"), port("COM12")])

    def test_duplicate_enumeration_is_one_port(self):
        self.assertEqual(resolve_usb_port([port("COM12"), port("COM12")]), "COM12")

    def test_shared_vid_pid_needs_product_identity(self):
        good = SimpleNamespace(get=lambda index, sub: {1: 0x1555, 2: 0x4800}[sub])
        bad = SimpleNamespace(get=lambda index, sub: 0)
        validate_usb_identity([good])
        for infos in ([], [bad], [good, bad]):
            with self.assertRaisesRegex(ValueError, "身份不匹配"):
                validate_usb_identity(infos)


# Reuse the independent serial device simulator and its Qt lifecycle.
from test_prm_usb_workflow import UsbPrmWorkflow, packet


class AutoConnectionTests(UsbPrmWorkflow):
    # Keep inherited regression cases in the original workflow suite only.
    test_offline_catalog_and_default_entry_do_not_load_funcode = None
    test_current_firmware_info_read_write_rejection_and_thread_ownership = None
    test_read_all_continues_after_one_unsupported_parameter = None
    test_timeout_no_retry_reconnect_clears_values_and_rescan_replaces_axes = None
    test_missing_library_keeps_device_info_and_disables_access = None
    test_cancel_stops_future_reads_and_session_rejects_overlap = None
    test_missing_info_does_not_try_legacy_handshake = None

    def setUp(self):
        super().setUp()
        # The older simulator uses catalog defaults (identity defaults are null).
        # Supply explicit product identity independently of the discovery helper.
        self.set_identity(0x1555, 0x4800)

    def set_identity(self, vendor, product):
        body = bytearray(self.device.info[7:-2])
        offset = 4
        for _ in range(body[3]):
            index, sub, typ, length = struct.unpack_from("<HBBH", body, offset)
            offset += 6
            if index == 0x1018 and sub in (1, 2):
                body[offset:offset + length] = (vendor if sub == 1 else product).to_bytes(length, "little")
            offset += length
        self.device.info = packet(1, body)

    def test_default_auto_connection_opens_only_matched_port(self):
        opened = []
        from usb_debug_transport import USBSerialAdapter
        self.client.adapter_factory = lambda: USBSerialAdapter(
            lambda **kw: opened.append(kw["port"]) or self.device, allow_legacy=False)
        self.assertEqual(self.window.comboCanChannel.currentText(), AUTO_PORT_LABEL)
        with patch("serial.tools.list_ports.comports", return_value=[port("COM4", 0x1366, 1), port("COM27")]):
            self.window.connect_device()
            self.wait(lambda: self.client.connected)
        self.assertEqual(opened, ["COM27"])

    def test_ambiguous_ports_do_not_open_any_device(self):
        with patch("serial.tools.list_ports.comports", return_value=[port("COM12"), port("COM13")]):
            self.window.connect_device()
            self.wait(lambda: self.client.worker is None)
        self.assertFalse(self.client.connected)
        self.assertIn("多个", self.client.last_error)
        self.assertEqual(self.device.calls, [])

    def test_wrong_info_identity_closes_connection(self):
        self.set_identity(0x1555, 0x1234)
        with patch("serial.tools.list_ports.comports", return_value=[port("COM12")]):
            self.window.connect_device()
            self.wait(lambda: self.client.worker is None)
        self.assertFalse(self.client.connected)
        self.assertIn("身份不匹配", self.client.last_error)
        self.assertEqual(self.device.calls[-1][0], "close")


# Avoid collecting the imported base class a second time.
del UsbPrmWorkflow
if __name__ == "__main__":
    unittest.main()
