# 旧参数库移除记录（2026-10-30）

后续用户已移除 CAN，当前 USB 主参数页和停用 CAN 后的固件边界见 [USB 参数管理阶段](usb-prm-parameter-management.md)。本文保留此前迁移过程。

旧 CAN 参数转换模块和旧编号对照表现已删除，本文下面的兼容层描述只记录当时实现。后续 CAN 直接使用 Prm 参数编号，不再恢复这套旧编号转换。

本次按整套旧库删除的要求实施。不是删除几个变量，也没有把旧属性表改名放入新模块。

## 删除与替换

| 原内容 | 处理结果 |
|---|---|
| TOOLS/FuncCodeGenerator 的 JSON、schema、Python 生成器、测试、说明及 pyc | 已删除；正式生成入口仅保留 TOOLS/prmgen |
| User/s02_app/f_funcCode_generated.c、User/h02_app/f_funcCode_generated.h | 已删除，不再定义 g_fcTable、FC_ID 或 fc_* 参数 RAM |
| User/s02_app/f_funcCode.c、User/h02_app/f_funcCode.h | 已删除，所有活动调用退出 Fc_* 接口 |
| User/s03_user/usb_debug.c、usb_debug_protocol.c 及对应 h03_user 头文件 | 已删除；USB 使用 PrmUsb* |
| IAR 中上述源文件和头文件引用 | 已移除；加入 User/Parameter/PrmCan.c |
| main.c 的 Fc_LoadValuesFromEeprom | 已移除；采用当前 OD 初始化值，参数存储状态为 PRM_STORE_STATUS_UNAVAILABLE=3 |

机械零点和电角度偏移的独立校准加载、保存实现继续保留，没有擦除设备 Flash。旧普通参数镜像没有被加载，也没有假装恢复成功。未来接入新存储时需单独迁移旧数据。

## 当前访问链

```text
USB → PrmUsb → PrmControl → PrmAccess → PrmTbl → 实际 OD RAM
CAN → PrmCan → PrmControl → PrmAccess → PrmTbl → 实际 OD RAM
CoE → PrmSsc / 既有 SSC 专用回调 → 当前参数或业务函数
```

PrmCanMap.h 仅保存旧 CAN Group/Grade、OD Index/SubIndex 和线上类型。它不含变量地址、默认值、范围、权限、计算回调或 EEPROM 布局。参数属性只有 PrmTbl 一份；新 OD 参数通过 USB ParamNo 访问，旧 CAN 编号需要明确的兼容地址。

CAN 中断只收帧并提交请求；所有参数处理改在现有 RC_CAN_XMC_1msTask 中串行执行，避免与主循环 USB/CoE 同时进入 Prm。一个请求处理并提交应答前保持队列占用；忙时按原协议返回状态9。

## 实际变量

- 控制权、超时、反馈请求/周期、保存状态/命令直接使用 0x5000/5002/5004/5005/5009/500A/500B 对象变量。
- CAN 节点地址直接使用 CANNodeAddress0x5001，不再保留 g_rc_can_node_address。
- 31 个已映射 T0 试运行变量直接使用 0x5100 段 OD 变量，不再保留 rcCanT0Mode 等第二份配置 RAM。未映射的序列号、执行结果等五项仍是控制状态机内部上下文。
- ssc_legacy_compat.c 只投影三个只读运行状态：接收计数、电角度校准状态、电角度偏移；不再覆盖配置或试运行参数，也不读取旧表。
- 上电默认值来自 OD。例如超时为 0x0500=1280 ms，反馈周期为 0x0200=512 ms，T0 同样采用当前字典默认值。500 ms 的反馈租期仍需要上位机按协议续租。

## 写入和兼容边界

| 内容 | 当前行为 |
|---|---|
| 5000/5001/5002/5004/5005 | 共用原生写入；检查控制权取值、节点地址停机条件、超时/周期范围 |
| 5100 段整数配置/命令 | 共用 Prm 写入；要求 CAN 控制权，检查模式、命令、方向及校准开关等业务条件；只读项仍拒绝写入 |
| 5103 心跳、5004 反馈续租 | 成功写入即触发事件；重复写入相同值也生效，USB/CAN 共用 |
| 2018 电角度校准 | 共用 Motor_RequestElecAngleCalibration，保留 CAN 控制权、编码器就绪、停机、抱闸等原有启动互锁；不是直接写1就报告动作成功 |
| 607E | 保留原生写入 |
| 单项 RESET | 从当前 PrmTbl 取得默认值，执行与写入相同的业务检查；不保存 Flash |
| 普通参数保存、500A/500B 保存/恢复命令 | 新存储未接入，返回不支持8；修改 RAM 前拒绝保存请求 |
| 511C REAL32 | 当前 Prm 不支持；CAN 返回8，不能借旧表访问 |
| 511E VF 启动 | 依赖的 REAL32 参数未迁移时拒绝启动；允许写0停止，不使用错误或未验证的频率默认值启动 |
| 尚无公共业务处理的厂商/CiA402 写入 | 返回8；没有把 SSC 专用处理简化为任意 RAM 写入 |

原 SSC 状态机、PDO 处理及专用回调函数保留；是否走专用回调仍由生成字典绑定决定。本次没有改变生产 PDO 默认分配。

旧 CAN 报文的组号、数据类型编码和状态码宽度保留，但身份值以 OD 为准：A1-00 返回 ProductCode 0x4800，不再返回旧独立型号常量1113；A1-02 从100A转换为0x01000500；A1-05从2000:01转换为0x00020001。没有对应 OD 的旧日期/时间、预留条目返回8。旧 CAN 上位机如硬编码1113或旧参数库版本，需要调整识别逻辑。

## 生成与验证

Prm 库仍为 v2.0.1、139项，固件1.0.5、Revision4，参数定义和编号未改。移除了类型模板中的 FC_EEPROM_INDEX_NONE 命名，改为独立的 PRM_EEPROM_INDEX_NONE；含义仍是保存条目不存在，不代表 EEPROM 字节地址。

重新生成时发现 Git 换行转换把 parameters.json 从 LF 改为 CRLF，破坏清单摘要。仅在归一化后的字节与既有清单 SHA256 完全一致后恢复 LF，并加入 .gitattributes 固定生成 JSON 换行；没有修改定义、绕过版本冻结或升级参数库版本。

```powershell
.\TOOLS\prmgen\Run-PrmGen.ps1 -Mode Generate -EsiPath .\SSC\DexaServoDrive_V0x4.xml
.\TOOLS\ssc-migration-tests\Run-Tests.ps1
.\TOOLS\usb-prm-tests\Run-Tests.ps1
```

CAN/CoE/PDO 仿真496项通过，USB仿真110项通过，生成器单元测试62项通过。覆盖窄整数高位拒绝及合法符号扩展，避免把257截断为校准命令1。PDO 测试显式选择1601/1A01的8字节配置，不把生产默认1600/1A00错误地当成旧测试配置。IAR Debug编译通过；未烧录或执行板上USB/CAN时序、Flash和电机动作验证。

旧源文件的删除与“全部业务已经完成迁移”是两件事。新参数 Flash、REAL32、未开放业务写入和板上验证仍需后续实现；运行时不再保留旧库作为隐藏兜底。
