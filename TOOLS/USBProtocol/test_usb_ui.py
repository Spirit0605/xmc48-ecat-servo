"""Exercise the real Qt controller and I/O worker through a fake USB device.

Run: python test_usb_ui.py --host path/to/union_drive_tool
"""
import argparse
import os
from pathlib import Path
import struct
import sys
import time

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
args = argparse.ArgumentParser()
args.add_argument("--host", type=Path, required=True)
host = args.parse_args().host.resolve()
sys.path.insert(0, str(host))
import main_motor_tool_V2 as m
import usb_debug_transport as usb


class Device:
    def __init__(self, parameters):
        self.rx = bytearray()
        self.values = {p.index: p.default for p in parameters.values()}
        self.parameters = parameters
        self.failed = False
        self.commands = []

    @property
    def in_waiting(self):
        if self.failed:
            raise OSError("模拟 USB 拔出")
        return len(self.rx)

    def reset_input_buffer(self):
        self.rx.clear()

    def close(self):
        pass

    def read(self, length):
        data = bytes(self.rx[:length])
        del self.rx[:length]
        return data

    def write(self, packet):
        command, sequence, payload = usb.Parser().feed(packet)[0]
        self.commands.append(command)
        if command == 1:
            response = struct.pack("<BBHII", 0, 5, 1113, 0x300, 0x10F00)
        elif command == 0x20:
            response = b"\0" + bytes(8) + struct.pack("<ii", -100, 200)
        else:
            group, grade = struct.unpack_from("<HH", payload)
            index = (group << 8) | grade
            parameter = self.parameters[index]
            type_id = m.J1939ParameterProtocol.TYPE_CODES[parameter.data_type]
            if command in (0x11, 0x13):
                assert payload[4] == type_id
                raw = payload[5:9]
                # This test writes only U16; other reads keep database defaults.
                self.values[index] = int.from_bytes(raw[:2], "little")
            raw = m.J1939ParameterProtocol._pack_raw(parameter.data_type, self.values[index])
            response = struct.pack("<BHHB", 0, group, grade, type_id) + raw + b"\x05"
        self.rx.extend(usb.encode(command | 0x80, sequence, response))
        return len(packet)


def main():
    app = m.QApplication.instance() or m.QApplication([])
    settings_file = host / "tests/.usb-ui.ini"
    settings = m.QSettings(str(settings_file), m.QSettings.Format.IniFormat)
    settings.clear()
    c = m.MainMotorToolV2(host / "main_window.ui", settings=settings)
    device = Device(c.parameters)
    original = usb.USBSerialAdapter
    usb.USBSerialAdapter = lambda: original(lambda **_kwargs: device)

    def wait_until(condition):
        deadline = time.monotonic() + 3
        while not condition() and time.monotonic() < deadline:
            app.processEvents()
            time.sleep(0.002)
        assert condition(), "Timed out waiting for USB UI operation"

    try:
        c.comboTransport.setCurrentIndex(c.comboTransport.findData("usb"))
        c.comboCanChannel.setEditText("COM5")
        assert c.comboCanChannel.isEditable() and not c.comboCanBaudrate.isEnabled()
        c.connect_can()
        assert c.connected and "USB" in c.labelConnectionStatus.text()
        assert not c.comboTransport.isEnabled()
        assert not c.btnSendRawCan.isEnabled()
        c.scan_motors()
        wait_until(lambda: 5 in c.scan_addresses)
        c._finish_scan()
        wait_until(lambda: c.pending is None and not c.queue)
        c.verify_database()
        wait_until(lambda: c.verified_address == 5)
        index = 0x0202
        row = next(row for row, parameter in enumerate(c.visible) if parameter.index == index)
        c.row_read_buttons[row].click()
        wait_until(lambda: index in c.parameter_raw_values)
        c.row_editors[row].setText("500")
        c.row_write_buttons[row].click()
        wait_until(lambda: device.values[index] == 500 and c.pending is None)
        c.toggle_watch_parameter(row)
        c.start_live_watch()
        wait_until(lambda: c.live_counts.get(index, 0) > 0)
        c.stop_live_watch()
        wait_until(lambda: 0x20 in device.commands)
        device.failed = True
        wait_until(lambda: not c.connected)
        assert c.target_address() is None
        assert c.comboTransport.isEnabled()
        assert c.verified_address is None
        print("USB Qt scan / identity / read / write / watch / unplug: PASS")
    finally:
        c.disconnect_can()
        c.window.close()
        usb.USBSerialAdapter = original
        app.processEvents()
        settings.sync()
        settings_file.unlink(missing_ok=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
