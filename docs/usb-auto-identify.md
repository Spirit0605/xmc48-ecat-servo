# USB 串口自动识别（2026-11-02）

上位机默认选项为“自动识别 Dexa USB”。用户点击“连接设备”后，后台线程按 USB VID=058B、PID=0058 获取当前串口号，再通过现有 OD-v2 INFO 握手核对 1018:01=0x1555、1018:02=0x4800。串口号变化不影响发现；不恢复历史 COM 号作为默认目标。

单台匹配设备直接连接。没有设备时提示连接后重试；多台相同 VID/PID 设备时列出候选 COM 号，要求选择目标。下拉框仍可手动选择或输入串口，手动模式保留现有设备信息和参数库匹配流程。自动模式不遍历其他设备串口，不自动连接、重连或重发参数写入。

## 固件

- 修改 Dave/Generated/USBD_VCOM/virtual_com/descriptors.c 的产品字符串为 Dexa Servo USB，长度为 14 个 UTF-16 字符。
- 同步 Dave/Model/APPS/USBD_VCOM/v4_0_12/Templates/virtual_com/descriptors.c，避免当前 DAVE 模板重新生成时恢复旧名称。
- VID/PID 和 CDC 接口保持兼容；自动识别使用已有 VID/PID，不依赖产品显示名称，也不需要先烧录改名后的固件。
- 未增加 USB 单板序列号。当前 USB VID/PID 来自 DAVE 示例，因此以 INFO 厂商和产品字段作为最终产品校验。多设备的自动定向连接需要另行提供每板唯一序列号策略。
- Windows 设备管理器的友好名称由驱动等因素决定，改产品字符串不保证“USB 串行设备”立即变成该名称；这不影响上位机按硬件标识识别。[Microsoft USB 驱动说明](https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/usb-driver-installation-based-on-compatible-ids)

## 已应用的上位机文件

路径：E:\zhuomian\xmc48_ws\gitclone\union_drive_tool。

- usb_port_discovery.py：端口枚举筛选、无设备和多设备提示、INFO 身份检查。
- usb_parameter_client.py：后台线程解析自动目标，握手后验证身份。
- usb_parameter_window.py：默认自动识别入口，保留手动端口输入。
- tests/test_usb_port_discovery.py：9 项发现与连接测试。

TOOLS/usb-auto-identify 保留本次上位机文件和一次性安装脚本。Install-Host.ps1 安装前检查原文件 SHA256 和新增文件是否存在，以保护已有修改；本机已经应用，无需再次运行。

## 验证

- IAR Debug 编译通过：0 错误、23 个现有其他模块警告，USB 描述符无警告。
- 现有 USB C-SPY 模拟测试：117 项检查通过。
- 自动识别测试：9 项通过，包括忽略 J-Link、COM 号变化、多设备不打开任何串口，以及错误 INFO 身份关闭连接。
- 原有 USB 参数工作流测试：7 项通过；使用本次固件测试产生的真实 INFO 日志。
- 本机端口枚举：COM12=058B:0058；COM4、COM5=1366:0105，能正确区分。
- 实机只读 INFO 尝试未完成：打开 COM12 时 Windows 返回拒绝访问（WinError 5），可能被其他程序占用。未关闭用户程序，未烧录设备。关闭占用该端口的工具后可在上位机点击“连接设备”验证。

运行回归时，将 PRM_FIRMWARE_TEST_LOG 设置为本固件 outputs/usb_prm_tests/results.log，然后使用上位机 .venv/Scripts/python.exe 执行 tests/test_usb_port_discovery.py -v 和 tests/test_prm_usb_workflow.py -v。
