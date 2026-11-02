# SSC 对象字典迁移：第一阶段

本次已把源工程的 Excel → SSC Tool → 后处理 → PrmGen 流程接入当前固件。应用对象由生成头文件统一定义，运行状态保留在手写 CiA402 应用中。当前完成的是“字典、RAM 元数据及编译/软件仿真接入”，尚未完成参数持久化和全部业务写入入口的迁移。

2026-10-29 调整：后处理改为以本次 outputs/ssc_tool_export 的导出内容为准，不再从当前固件配置覆写设备信息或强制更换回调。本文下方的编译、参数数目和固件版本数字为首次迁移时的验证记录，不代表后来重新导出的文件已完成固件验证。

后续 USB 接入已完成 INFO、连续读取和已开放参数的 RAM 写入；当前参数库为 v2.0.1、139 项。主循环改用 PrmUsbVcomTask，详细文件来源、版本字段变更、验证结果和存储边界见 [USB 接入记录](usb-prm-migration.md)。下文未接入 USB 的描述为首次迁移时的状态。

## 文件职责

| 文件/目录 | 职责 |
|---|---|
| SSC/DexaServoDrive.xlsx | 从源工程复制的对象定义及 PrmGen 扩展属性；今后在当前工程这一份中维护 |
| SSC/DexaServoDrive.esp | 当前工程 SSC Tool 入口；由源 402Example.esp 派生，身份和 FoE 改为当前工程，输出到独立暂存目录 |
| SSC/Generated/DexaServoDriveObjects.h | SSC 生成的类型、对象描述、对象变量声明与初始值 |
| SSC/Generated/DexaServoDrive.h | SSC 生成的应用声明包装头 |
| SSC/Src/ssc_dictionary.c | 唯一定义 _DEXA_SERVO_DRIVE_，实例化对象变量 |
| SSC/Src/coeappl.c | 通过 _OBJD_ 实例化生成的 ApplicationObjDic；保留当前工程 SSC 核心 |
| SSC/Src/cia402appl.c/.h | 现有状态机、快停、抱闸、控制权及 PDO 映射适配；轴结构只保存运行状态 |
| SSC/Src/union402appl.h | 旧厂商变量名到生成变量的兼容别名，不再维护第二套对象描述 |
| SSC/Src/ssc_legacy_compat.c | CAN 配置、维护和试运行变量到新增对象的读取快照 |
| User/Parameter | 手写 PrmAccess、PrmSsc、PrmControl，以及正式生成的 PrmTbl、类型/编号/回调头和参数 JSON；IAR 显式编译 PrmTbl.c，DAVE 由工程源码扫描纳入 |
| SSC/DexaServoDrive_V0x3.xml | 导入后的 ESI；文件名后缀取自 RevisionNo，身份、版本、协议和对象集合以本次导出为准 |
| SSC/Generated/eeprom.h | 从最终 ESI 经官方 SSC Tool 库生成的 SII 默认镜像；Src/eeprom.h 仅兼容转发 |

没有移入源工程的 DAVE 引脚、F144 启动文件、链接布局、电机控制实现、PrmStore 或 PrmNvm。当前 E196 硬件和 FoE/IAP 路径继续使用原工程实现。

## 后续修改对象时的操作

1. 编辑并保存当前工程的 SSC/DexaServoDrive.xlsx。
2. 打开 SSC/DexaServoDrive.esp，在 SSC Tool 中重新导入这份 Excel。ESP 内嵌字典不是 Excel 的自动镜像，每次修改 Excel 后都需重新导入。
3. 把源文件导出到 outputs/ssc_tool_export/Src，把 ESI 导出到 outputs/ssc_tool_export/DexaServoDrive.xml。检查 SSC Tool 实际显示的输出路径；不要把生成的空应用模板覆盖到手写应用目录。
4. 在工程根目录执行：

~~~powershell
python tools/ssc-postprocess/prepare.py --generated-dir outputs/ssc_tool_export --diff
python tools/ssc-postprocess/prepare.py --generated-dir outputs/ssc_tool_export --write
.\TOOLS\prmgen\Run-PrmGen.ps1 -Mode Check -Strict -ShowWarnings
.\TOOLS\prmgen\Run-PrmGen.ps1 -Mode Generate -Strict
~~~

已经导入到工程内的生成文件，可省略 --generated-dir。此时 --diff/--write 整理 SSC/Generated 中的文件。不要再以旧 SSC/Src/eeprom.h 为输出目标运行旧同步工具。

原始导出路径 outputs/ssc_tool_export/DexaServoDrive.xml 保持不变。整理后的 ESI 按 RevisionNo 自动命名，例如 #x00000003 对应 SSC/DexaServoDrive_V0x3.xml；eeprom.h 的来源注释使用同一文件名。PrmGen 自动读取唯一的修订版。若保留多份修订版，应使用 -EsiPath 指定所需文件，例如 .\TOOLS\prmgen\Run-PrmGen.ps1 -Mode Check -EsiPath .\SSC\DexaServoDrive_V0x3.xml。

后处理仅压紧默认 PDO 条目、修正 SI0、检查导出回调的定义，并从整理后的 ESI 重建 SII。它不读取 ecat_def.h，不依赖旧 CAN 版本宏，不改设备身份、版本、FoE/Bootstrap，不删除 10F0，也不为 2010/2013/2018 补回调。配置和回调均以本次导出为准；需要校准、抱闸等业务回调时，应在 Excel 中配置后重新导出。写入有备份及失败回滚。生成的应用 .c 和核心 .c 不导入。

PrmGen 从 Excel 读取扩展属性，从最终 ESI 读取数值，并核对生成头文件与当前 coeappl.c/ecat_def.h。它支持当前固件版本数字宏派生的字符串，默认根目录自动定位到当前工程，不再指向源工程。

## 当前可用范围

- 现有电机反馈、CiA402 状态机、CAN 控制权和旧 CAN 功能码继续接入生成的变量。模式允许 0、PP(1)、PV(3)、CSP(8)、CSV(9)、CST(10)。
- 首次迁移已为 2010 机械零点、2013 抱闸、2018 电角度校准接入原业务处理。后续导入保留新字典中的回调；要继续使用这些处理，需在 Excel/SSC Tool 中登记相应写回调，脚本不再代填。
- 第一阶段 PrmControl 支持元数据参数读取，原生写入仅开放 607E。新 5000/5100 段、2030/2031 等接 PrmSscWrite 的新写入口会明确返回“不支持”，等待业务适配后再逐项开放。
- 原来由 SSC 直接写入的普通 CiA402/厂商 RAM 对象仍按字典权限访问。PrmControl 的写白名单不等于整个 SDO 字典只能写 607E。
- 5000/5100 段通过快照读取旧 CAN 变量。旧 CAN 协议、功能码编号、心跳通知、EEPROM 保存入口继续使用原实现；没有接入新的 USB OD 协议。
- 2002/2003/2004 未包含在源字典，本次保留为旧 CAN 诊断 RAM，不在新 SDO 字典中注册。
- 新模式对象是 8 位，旧 CAN 仍是 16 位。6060/6061/6065/6066/6067/6077 使用显式转换；超出新存储类型或旧 CAN 返回宽度时返回范围错误，避免错误宽度解引用。

## 默认值和 Flash：尚未统一的部分

CiA402_ApplyLegacyBootDefaults 显式保留当前电机的快停、跟随误差、软限位、速度/加速度、电压阈值及支持模式默认值。随后原 Fc_LoadValuesFromEeprom 按原格式恢复已有保存值。PrmGen 只生成属性表，不会把其中默认值自动写入 RAM。

因此本阶段 Excel/ESI 的参数默认值尚未成为电机启动默认值的唯一来源，不能把新参数库直接当作全量恢复出厂配置。下一阶段应先把确认过的电机默认值、类型和范围写回当前 Excel，重新经 SSC Tool 生成，再删除对应兼容默认值和重复功能码描述。2000:01 表示参数库 v2.0.0；2000 其他 Firmware Info 字段仍为源表占位字符串，真正固件版本以 100A 的 0.0.5 为准。

当前逻辑 EEPROM 为 4096 字节：0800 电角度、0804 机械零点、0810 力矩传感器零点，0900 起为旧功能码保存记录。源 PrmNvm 使用 0800..0FFF，会覆盖这些校准值，本次没有引入或启用它。下一阶段需确定新分区、迁移记录、CRC/版本和掉电恢复策略，并核对原 37 项与新 19 项持久参数差异。

511C 是 REAL32，目前不进入 PrmGen 的整数/字符串参数元数据，SDO 写入也保持不支持。类型表中的 6065、6066、6067、6077 与旧接口宽度/符号存在差异，应在下一阶段统一；当前转换只负责兼容和防止越界。

默认 PDO 分配为 1601 / 1A01，各 8 字节（16 位控制/状态字、32 位位置、16 位填充）。1600/1A00 各 14 字节，1602/1A02 各 8 字节。PDO 配置和分配仅允许 PREOP 写入。

## 已完成的验证

- IAR 8.3 Debug 全量构建：0 错误、34 警告；迁移前 Debug 基线为 0 错误、29 警告。
- IAR Release 构建：0 错误、206 警告。修正了原 Release 引用其他旧工程的绝对头文件路径，并补入当前电机库链接；没有把这些警告称为已清零。
- IAR Cortex-M4 软件仿真：447 项检查，0 失败。使用生产 SSC 对象查找、OBJ_Read/OBJ_Write、生成表、PDO 映射和 CAN 兼容适配；不初始化 DAVE 或调用有效校准/保存命令。
- PrmGen：62/62 回归测试；发布包 19 项检查。
- 首次后处理：17 项测试，包括官方 ESI→SII 转换、当时的身份/FoE 同步、回调恢复、事务回滚及重复运行。2026-10-29 已将旧配置改写相关测试替换为“保留导出配置和回调、不依赖旧版本宏”的回归检查。
- 严格参数检查：138 项有效元数据，0 错误。144 条警告为 138 条缺省属性提示、6 条单位分辨率提示。
- 链接图确认只有一份 ApplicationObjDic；FoE/Bootstrap 符号保留，未链接 PrmStore/PrmNvm。
- .cproject 已补生成头文件路径、独立生成表编译入口，并排除工具/输出和 IAR 汇编；DAVE/GCC 尚未实际构建验证。

验证日志在 outputs/ssc_migration_stage1。参数库位于 TOOLS/prmgen/output/releases/00001555-00004800/v2.0.0；参数数目 138，固件版本 0.0.5。源工程的 4802 产品参数库不适用于本工程的 4800 身份。

没有下载固件或验证真实 EtherCAT/电机动作。下一步上板时先核对新 ESI 与实机 SII、读取身份和新增诊断对象，再验证 PREOP→SAFEOP→OP、PDO 字节数和状态机。已存在的仿真 EEPROM 不会因为替换默认 eeprom.h 自动清空或更新；若主站仍读到旧 SII，应按现有升级流程单独处理，保留校准区。
