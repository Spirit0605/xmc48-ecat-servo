"""按 USB 硬件标识定位本工程 CDC；不打开或探测其他串口。"""
USB_VID = 0x058B
USB_PID = 0x0058
AUTO_PORT_LABEL = "自动识别 Dexa USB"


def resolve_usb_port(ports=None):
    if ports is None:
        from serial.tools.list_ports import comports
        ports = comports()
    candidates = sorted({p.device for p in ports
                         if p.vid == USB_VID and p.pid == USB_PID})
    if not candidates:
        raise OSError("未找到 Dexa USB 设备，请连接设备后重试（VID=058B，PID=0058）。")
    if len(candidates) > 1:
        raise OSError("发现多个匹配 USB 设备：" + "、".join(candidates) + "；请选择目标设备串口。")
    return candidates[0]


def validate_usb_identity(infos):
    # USB VID/PID 沿用 DAVE 示例值。INFO 身份才是本产品的最终校验。
    if not infos or any((info.get(0x1018, 1), info.get(0x1018, 2)) !=
                        (0x00001555, 0x00004800) for info in infos):
        raise ValueError("USB INFO 身份不匹配，目标不是当前 Dexa XMC4800 设备。")
