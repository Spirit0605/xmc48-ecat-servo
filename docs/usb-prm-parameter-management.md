# USB 参数管理阶段（2026-10-30）

本阶段只完成设备识别和 Prm 参数管理。USB 使能、JOG、PTP、校准任务及通用参数保存留待后续接入。没有烧录设备，也没有进行电机运行验证。

## 参数定义从哪里来

```text
SSC/DexaServoDrive.xlsx + 配套 ESI
                  ↓ prmgen
User/Parameter/PrmTbl.c、PrmTbl.h 等固件产物
User/Parameter/parameters.json、manifest.json 等上位机产物
                  ↓ 发布配套 JSON
union_drive_tool/ParameterLibraries/00001555-00004800/v2.0.1/
```

上位机不解析 C 文件，也不把旧 FuncCode 表再转一遍。C 表和 JSON 是同一次生成的两类产物。当前发布包为 v2.0.1、139 项，配套固件字符串 1.0.5，参数文件 SHA256 为 `f3d15e1939aa158daac1077465016df5208ca2462930e8ecc119e0f43b2f0e92`。这次没有修改生成表、编号、参数库版本或 Excel。

## 当前调用链

```text
USB 主窗口 → Prm 参数页 → USB 参数会话 → USB OD 协议 → 串口
                                                        ↓
固件 PrmUsbVcom → PrmUsbProtocol → PrmUsb → PrmControl → PrmAccess → PrmTbl
```

窗口、参数页和通信会话分别负责设备选择、参数展示与操作、请求串行化。串口打开、发现、收发和关闭全部在 USB 工作线程执行。一个连接只允许一个未完成参数请求；超时退出连接，不自动重发写入。

## 上位机改动

上位机目录：`E:\zhuomian\xmc48_ws\gitclone\union_drive_tool`。

| 文件 | 职责 |
| --- | --- |
| `usb_parameter_window.py` | 新 USB 主窗口、串口选择、轴选择、设备信息、日志 |
| `prm_parameter_page.py` | 离线目录、参数分组与搜索、勾选读取、全部读取、RAM 写入及结果 |
| `usb_parameter_client.py` | 连接生命周期、单请求限制、后台收发、请求与应答关联 |
| `usb_debug_transport.py` | 增加 USB 专用发现和轮询入口，以及禁止旧协议回退的选项 |
| `main_motor_tool_V2.py` | 默认启动新 USB 窗口；通过 `--legacy-can` 保留原有窗口入口 |

新 USB 窗口不实例化旧 FuncCode 数据库，不使用旧功能码地址，不打开额外参数读写弹窗。原主程序、旧 CAN 窗口及其资源保留，默认 USB 路径不加载旧参数库；旧窗口尚未完成 Prm 迁移。

主页面离线显示发布包中的参数，禁止设备读写。连接后根据 INFO 的厂商、产品、参数版本和固件版本精确匹配发布包；缺库或冲突时仍能查看设备信息，但禁止参数访问。不能用离线选中的库替代设备所需版本。

全部读取逐项串行执行。一项返回不支持，不丢弃其他项结果。取消只停止后续读取，已经发送的请求仍等待结果。失败时保留上次成功值并标记本次失败；断线后标记旧值，重连或重新识别后清除旧读数及输入草稿。当前显示原始值，单位和小数位来自参数库，没有添加旧表的独立换算规则。

## 固件改动及明确边界

- `main.c` 删除对已移除 CAN 文件的包含、初始化和周期任务；DAVE 的 CAN 中断实例停用，生成文件不手改。
- `PrmControl.c` 移除 CAN 心跳、反馈续期和旧试运行依赖。未接入的 CAN 配置、试运行及校准写入返回不支持，并保持原 RAM 不变。
- 当前公共服务已开放的写入仅有 `0x607E` 和 `0x5000`；`0x5000=1` 对应的 CAN 控制源停用，返回不支持。既有范围、只读和停机条件继续检查。其余条目是否有 `rw` 属性与本阶段是否实现写入业务是两回事。
- `ssc_legacy_compat.c` 保留实际校准状态与偏移投影，CAN 接收计数在停用期间为零。
- 旧 CAN 参数转换代码及旧编号对照表已删除，工程不保留对应文件引用或排除规则。后续 CAN 直接使用 Prm 参数编号，调用公共参数服务，不再恢复旧 Group/Grade 功能码。
- 仍未连接通用参数 Flash 保存。固件 INFO 能力值为 `0x0003`，上位机保存按钮禁用。没有更改现有 EEPROM 数据布局。

## 启动与验证

上位机使用现有虚拟环境：

```powershell
cd E:\zhuomian\xmc48_ws\gitclone\union_drive_tool
.\.venv\Scripts\python.exe main_motor_tool_V2.py
```

原窗口保留入口：`main_motor_tool_V2.py --legacy-can`。本次 USB 试用使用默认入口。

固件验证：

```powershell
.\TOOLS\usb-prm-tests\Run-Tests.ps1
```

此测试用真实固件服务输出 `USB_INFO_RESPONSE_HEX`。将其用于上位机集成测试：

```powershell
$env:PRM_FIRMWARE_TEST_LOG='<固件目录>\outputs\usb_prm_tests\results.log'
.\.venv\Scripts\python.exe tests/test_prm_usb_workflow.py -v
```

集成测试使用真实固件 INFO 与模拟串口，验证版本匹配、139 项读取、逐项错误、RAM 写入、只读、单请求、取消、超时不重发、重连清理、扫描替换轴列表，以及全部串口操作位于同一工作线程。它不能代替真实 USB 枚举、设备拔插、物理参数生效或电机验证。

本次验证：IAR Debug 编译通过；USB C-SPY 117 项检查通过；新 USB 主窗口集成测试 7 项通过；已有参数库、USB 协议/读写/保存测试共 32 项通过，另外 3 项依赖其他参考固件日志的互通测试按原条件跳过。原 CAN 协议自测保持通过。当前设备 INFO 的互通已由上述新集成测试使用本工程真实日志验证。
