# USB Prm 接入记录

当前状态见 [USB 参数管理阶段](usb-prm-parameter-management.md)：CAN 应用已停用，默认上位机入口使用独立 USB 主参数页。本文为早期接入记录。

本文记录首阶段 USB 接入。2026-10-30 已进一步删除整套 FuncCode、接入 Prm CAN 并扩大共用业务范围；最新文件职责、兼容边界和验证结果见 [旧库移除记录](prm-funcode-removal.md)。下文“CAN仍走旧库”“只开放607E”等内容为首阶段状态。

当前 USB CDC 参数入口使用源工程的 Prm 协议，通过当前工程的 PrmTbl 读取参数、执行已开放的 RAM 写入。CAN 参数入口继续使用现有实现。

## 源码来源与修改

来源：`E:\zhuomian\XMC4800_Relax_EtherCat_APP_Slave_CiA402\User\Parameter`。

| 文件 | 放置位置 | 本次处理 |
|---|---|---|
| PrmUsbProtocol.c/.h | User/Parameter | 复用 AA AA 请求、AB AB 响应、CRC16/MODBUS、分包/粘包处理；能力说明改为 RAM 访问 |
| PrmUsb.c/.h | User/Parameter | 复用 INFO、连续读、单项写；适配 cia402appl.h 路径和当前 PrmControlWriteByNo；移除存储模块依赖 |
| PrmUsbVcom.c/.h | User/Parameter | 复用每次最多接收 32 字节、发送一个 64 字节包的轮询；增加独立 1 ms 计数，不使用可能被复位的 EtherCAT 计时 |
| PrmDeviceInfo.c/.h | User/Parameter | 复用从当前对象字典读取设备信息的实现 |

没有复制源工程的 main.c、DAVE 初始化、引脚配置或 PrmStore/PrmNvm。当前 USBD/USBD_VCOM 驱动、USB 连接初始化和电机任务保持使用本工程实现。

`User/s03_user/main.c` 仅替换三处 USB 入口：

```text
头文件：usb_debug.h       → PrmUsbVcom.h
SysTick：USB_Debug_Tick1ms → PrmUsbVcomTick1ms
主循环：USB_Debug_Task    → PrmUsbVcomTask
```

旧 usb_debug 源文件保留，但主循环不再调用。不得同时运行两个 CDC 接收任务。

IAR 工程加入上述四份 C 文件；DAVE 由现有 User 源目录扫描纳入。没有运行 DAVE 构建。

## 参数访问范围

```text
USB CDC → PrmUsbVcom → PrmUsbProtocol → PrmUsb
                                          ↓
                                      PrmControl
                                          ↓
                                      PrmAccess
                                          ↓
                                    当前 PrmTbl/RAM
```

| 命令 | 当前行为 |
|---|---|
| 0x01 INFO | 从 1008、1009、100A、1018、2000 返回设备信息；Capabilities=0x0003 |
| 0x10 READ | 按当前库 ParamNo 连续读取；检查对象权限、类型、长度、专用读取回调及 RAM 地址 |
| 0x11 WRITE，Operation=0 | 调用当前 PrmControlWriteByNo；公共写入仍只放行 0x607E:00 |
| 0x11 WRITE，Operation=1 | 返回 UNSUPPORTED=8，在修改 RAM 前拒绝，不调用 EEPROM |

USB 不以 EtherCAT AL 状态作为连接门槛；公共业务限制及对象读写权限继续生效。6060/6061 的 ModeRead 仅在回调、S8 类型、长度和地址均吻合时允许原生读取。其他专用读取路径按源代码规则拒绝。

0x2010、0x2018 等动作命令尚未接入 USB。没有放开校准、试运行或参数保存，也没有改变当前电机控制权规则。

源存储方案会使用 0x0800～0x0FFF；本工程 0x0800 是电角度偏移，0x0804 起是机械零点，0x0900/0x0904 是旧参数标识/CRC，0x0910 起是旧参数数据。后续接入存储前需要先统一地址和旧数据迁移。

## 参数库同步

旧 PrmTbl 的 1008 为 STRING(13)，当前 SSC 的 DEVICE_NAME_LEN 为 14；INFO 因此被类型/长度一致性检查拒绝。当前字典还已包含旧生成表没有的 10F0:01。

本次同步了以下版本字段，然后运行现有 prmgen；未运行 SSC Tool 完整导出：

| 文件 | 精确修改 |
|---|---|
| SSC/DexaServoDrive.xlsx | Profile!G119：0x302E302E3276 → 0x312E302E3276，即 v2.0.0 → v2.0.1 |
| SSC/Generated/DexaServoDriveObjects.h | FirmwareInformation0x2000 第一项："v2.0.0" → "v2.0.1" |
| SSC/DexaServoDrive_V0x4.xml | 对象 2000:01 DefaultData：76322E302E30 → 76322E302E31 |

Excel 修改基于用户保存并关闭后的工作簿。仅替换 G119 独占的共享字符串，逐个核对 XLSX 包条目，其他 XML、样式和内容均未改动。表格运行库因缺少模块入口无法使用，采用原包精确替换；没有声称完成图形预览。

生成命令（工程根目录）：

```powershell
.\TOOLS\prmgen\Run-PrmGen.ps1 -Mode Generate -EsiPath .\SSC\DexaServoDrive_V0x4.xml
```

生成结果：

- User/Parameter/PrmTbl.c/.h、PrmTypes.h、PrmNumbers.gen.h、PrmCallbacks.gen.h；139 项。
- User/Parameter/parameters.json、manifest.json、report.json。
- TOOLS/prmgen/output/releases/00001555-00004800/v2.0.1/parameters.json、manifest.json。
- 参数库版本 v2.0.1，固件版本 1.0.5，Vendor 0x1555，Product 0x4800，Revision 4。
- 旧 v2.0.0 发布包保留。参数编号随新表变化，上位机必须使用 v2.0.1 配套 JSON。

官方 ET9300Utilities 对更新后的 XML 转换结果仍为 2048 字节，与原 SII 全部相同，所以没有改动 SSC/Generated/eeprom.h。未修改原始 outputs/ssc_tool_export 导出快照或历史 V0x3 XML。下次使用 SSC Tool 导出前，应先导入更新后的 Excel，保留新版本字段。

## 验证结果

IAR Debug 编译 0 错误、24 警告。prmgen 输入检查 0 错误、145 条警告，详情在 User/Parameter/report.json。

```powershell
.\TOOLS\usb-prm-tests\Run-Tests.ps1
```

测试链接当前固件中的真实字典、Prm 和协议目标文件，在 IAR Cortex-M4 软件仿真中运行；没有调用 USB 硬件端点或 EEPROM 保存。结果：USB_PRM_TESTS checks=110 failures=0。

覆盖 INFO 全部 18 个条目、长响应编码、USB/SDO 共用 RAM、S8/STRING 读取、只读项、类型/长度/补齐错误、未开放校准命令、保存前拒绝、CRC 错帧恢复、分包/粘包、100 ms 超时、毫秒计数回绕和错误轴地址。

## 板上验证

软件尚未烧录或在板上验证 USB 枚举和端点时序。后续步骤：

1. 烧录当前 Debug 固件，连接当前 USB CDC 接口。
2. 使用源工程配套的新 USB OD 协议上位机；旧 USB 功能码协议不能继续用于这个入口。
3. 读取 INFO，确认轴地址 1、库版本 v2.0.1、固件 1.0.5、能力 0x0003；加载本次配套 parameters.json。
4. 先读取名称和只读状态；需要写入验证时，在电机停机状态选择 607E:00，确认预期方向配置后写 RAM，再经 USB 和 SDO 核对；结束后恢复原值。
5. 保存操作应收到状态 8；断开 USB 后 EtherCAT 和电机主循环应继续运行。

当前 v2.0.1 的 607E:00 ParamNo=122；业务代码应使用 PRM_NO_Pol 或查表，不跨版本硬编码。

## 上位机参数库同步

已分发到 `E:\zhuomian\xmc48_ws\gitclone\union_drive_tool\ParameterLibraries\00001555-00004800\v2.0.1`，包含与固件工程完全相同的 parameters.json、manifest.json。另通过上位机 LibraryRegistry.install 安装到 `%LOCALAPPDATA%\UnionDriveTool\ParameterLibraries`，供打包版上位机扫描；导入目录按上位机规则使用版本字符串的 ASCII 十六进制 `76322e302e31`。

使用上位机自己的 ParameterLibrary.load 校验 SHA256、139 项定义、类型和连续编号；按预期 Vendor=0x1555、Product=0x4800、库版本 v2.0.1、固件 1.0.5 验证 LibraryRegistry.match；9 项现有参数库回归测试通过。此匹配验证使用预期身份数据，未连接硬件或验证运行中的界面。

后续从本固件工程根目录同步源码版上位机：

```powershell
.\TOOLS\prmgen\Publish-ParameterLibrary.ps1 -EsiPath .\SSC\DexaServoDrive_V0x4.xml
```

发布脚本已补齐工程根目录变量，并支持向生成器传递 EsiPath。打包版可在参数库窗口导入当前 manifest.json；先使用对应固件重新读取 INFO，再按设备报告的参数库版本匹配。
