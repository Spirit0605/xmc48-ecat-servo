# 脚本工具说明

这个目录用于存放 EtherCAT 工程相关的脚本小工具（有一个在"SSC\Bootloader\FoE\GenerateFoEImage.ps1"不过其C语言版本已经放在该目录里了）。

## Sync-EepromWithEcatDef

相关文件：

- `Sync-EepromWithEcatDef.ps1`
- `Sync-EepromWithEcatDef.c`
- `Sync-EepromWithEcatDef.exe`

功能：

将 ESI XML 文件和 `SSC/Src/eeprom.h` 中的配置与 `SSC/Src/ecat_def.h` 对齐。

### 已同步对齐的配置

| 同步方向 | 源配置 | 目标配置 | 说明 |
| --- | --- | --- | --- |
| `ecat_def.h` -> `eeprom.h` | `VENDOR_ID` | EEPROM offset `0x10` | Vendor ID，32 位小端 |
| `ecat_def.h` -> `eeprom.h` | `PRODUCT_CODE` | EEPROM offset `0x14` | Product Code，32 位小端 |
| `ecat_def.h` -> `eeprom.h` | `REVISION_NUMBER` | EEPROM offset `0x18` | Revision Number，32 位小端 |
| `ecat_def.h` -> `eeprom.h` | `SERIAL_NUMBER` | EEPROM offset `0x1C` | Serial Number，32 位小端 |
| `ecat_def.h` -> `eeprom.h` | `MAILBOX_SUPPORTED`、`COE_SUPPORTED`、`FOE_SUPPORTED`、`EOE_SUPPORTED`、`SOE_SUPPORTED` | EEPROM mailbox protocol word `0x38` | 对齐 Mailbox 协议位 |
| `ecat_def.h` -> `eeprom.h` | `COE_SUPPORTED` | General category `0x001E` 的 CoE details bit0 | SDO/CoE 支持位 |
| `ecat_def.h` -> `eeprom.h` | `COMPLETE_ACCESS_SUPPORTED` | General category `0x001E` 的 CoE details bit5 | Complete Access 支持位 |
| `ecat_def.h` -> `eeprom.h` | `FOE_SUPPORTED`、`EOE_SUPPORTED`、`SOE_SUPPORTED` | General category `0x001E` 的 FoE/EoE/SoE details byte | 启用时写 `0x01`，禁用时写 `0x00` |
| `ecat_def.h` + ESI -> `eeprom.h` | `BOOTSTRAPMODE_SUPPORTED`、`FOE_SUPPORTED`、ESI `BootStrap` | EEPROM bootstrap mailbox bytes `0x28..0x2F` | Bootstrap + FoE 启用时使用 ESI `BootStrap`，否则清零 |
| `ecat_def.h` -> ESI | `VENDOR_ID` | ESI `<Vendor><Id>` 和 `0x1018` Vendor ID 默认值 | 同步 ESI 身份信息 |
| `ecat_def.h` -> ESI | `PRODUCT_CODE` | ESI `<Type ProductCode="...">` 和 `0x1018` Product Code 默认值 | 同步 ESI 身份信息 |
| `ecat_def.h` -> ESI | `REVISION_NUMBER` | ESI `<Type RevisionNo="...">` 和 `0x1018` Revision Number 默认值 | 同步 ESI 身份信息 |
| `ecat_def.h` -> ESI | `SERIAL_NUMBER` | ESI `0x1018` Serial number 默认值 | 同步 ESI 身份信息 |
| `ecat_def.h` -> ESI | `MAILBOX_SUPPORTED`、`COE_SUPPORTED`、`FOE_SUPPORTED`、`EOE_SUPPORTED`、`SOE_SUPPORTED` | ESI `<Mailbox DataLinkLayer="true">` 内的 `<CoE>`、`<FoE>`、`<EoE>`、`<SoE>` | 根据协议开关重写 Mailbox 协议块 |
| `ecat_def.h` -> ESI | `COMPLETE_ACCESS_SUPPORTED` | ESI `<CoE CompleteAccess="...">` | CoE 启用时同步 Complete Access 属性 |
| `ecat_def.h` -> ESI | `ESC_EEPROM_SIZE` | ESI `ByteSize` | 同步 EEPROM 字节大小 |
| `ecat_def.h` -> ESI | `PREOPTIMEOUT` | ESI `PreopTimeout` | 同步 Init 到 PreOP/Boot 的声明超时时间，单位 ms |
| `ecat_def.h` -> ESI | `SAFEOP2OPTIMEOUT` | ESI `SafeopOpTimeout` | 同步 SafeOP 到 OP 的声明超时时间，单位 ms |
| `eeprom.h` -> ESI | EEPROM 前 10 字节 | ESI `ConfigData` | 同步 EEPROM ConfigData |
| `eeprom.h` -> ESI | EEPROM bootstrap mailbox bytes `0x28..0x2F` | ESI `BootStrap` | 同步 Bootstrap mailbox 字节 |
| ESI -> `eeprom.h` | ESI `<CoE SdoInfo="...">` | General category `0x001E` 的 CoE details bit1 | SDO Info 支持位 |
| ESI -> `eeprom.h` | ESI `<CoE PdoAssign="...">` | General category `0x001E` 的 CoE details bit2 | PDO Assign 支持位 |
| ESI -> `eeprom.h` | ESI `<CoE PdoConfig="...">` | General category `0x001E` 的 CoE details bit3 | PDO Configuration 支持位；IgH 动态 PDO mapping 会检查该能力 |

### 未同步或不覆盖的配置

| 配置项 | 所在位置 | 当前工具行为 | 影响 |
| --- | --- | --- | --- |
| PDO mapping 对象内容 | OD/ESI/EEPROM PDO category，例如 `0x1600`、`0x1A00` | 不生成、不重写 | 不会自动同步 PDO entry 列表、数量和 bit 长度 |
| PDO assign 对象内容 | `0x1C12`、`0x1C13` | 不生成、不重写 | 不会自动同步 RxPDO/TxPDO assign 列表 |
| SyncManager 配置 | ESI/EEPROM SM category | 不生成、不重写 | SM 起始地址、大小、控制字等仍需由 SSC Tool 或手工配置保持一致 |
| FMMU 配置 | ESI/EEPROM FMMU category | 不生成、不重写 | FMMU category 不会被该工具修正 |
| DC 配置 | `DC_SUPPORTED`、ESI DC 节点、EEPROM DC category | 不同步 | DC 能力和具体 DC 参数需要额外维护 |
| Process Data 最大长度 | `MAX_PD_INPUT_SIZE`、`MAX_PD_OUTPUT_SIZE` | 不同步到 ESI/EEPROM | 只影响代码宏，不会自动改变 ESI/EEPROM 的 PDO/SM 描述 |
| Mailbox 最大/最小长度 | `MIN_MBX_SIZE`、`MAX_MBX_SIZE` | 不同步到 ESI/EEPROM | Mailbox size 相关字段需要额外确认 |
| 设备描述信息 | `DEVICE_NAME`、`DEVICE_PROFILE_TYPE`、`DEVICE_HW_VERSION`、`DEVICE_SW_VERSION` | 不同步到 ESI | ESI 显示名称、Profile、版本信息不会自动更新 |
| Object Dictionary 全量对象列表 | ESI `<Objects>`、源码对象字典 | 不做全量一致性检查 | 对象存在性、类型、访问权限、默认值等需要另行校验 |
| EEPROM category 全量重建 | `eeprom.h` 中除上述字段外的 category | 不重建 | 该工具是补丁式对齐工具，不等同于 SSC Tool 的完整 EEPROM/ESI 生成器 |

### 当前典型差异

使用支持动态 PDO mapping 的 ESI 运行 `-WhatIf` 时，常见关键差异如下：

| 文件 | 差异 | 含义 |
| --- | --- | --- |
| `eeprom.h` | `General.CoE details: 0x27 -> 0x2F` | 设置 CoE details bit3 `PdoConfig`，使 EEPROM/SII 声明支持 PDO Configuration |

默认输入输出文件：

- `SSC/Src/ecat_def.h`
- `SSC/Src/eeprom.h`
- `SSC/UNIONT_ECT_Cia402.xml`

常用命令：

```powershell
.\SSC\Tools\Sync-EepromWithEcatDef.exe -WhatIf
.\SSC\Tools\Sync-EepromWithEcatDef.exe
```

`-WhatIf` 只预览将要修改的内容，不会写入文件。

也可以手动指定路径：

```powershell
.\SSC\Tools\Sync-EepromWithEcatDef.exe -EcatDefPath .\SSC\Src\ecat_def.h -EepromPath .\SSC\Src\eeprom.h -EsiPath .\Releases\UNIONAI_Dexa_V2.xml -WhatIf
```

## GenerateFoEImage

相关文件：

- `GenerateFoEImage.ps1`，位于 `SSC/Bootloader/FoE`
- `GenerateFoEImage.c`
- `GenerateFoEImage.exe`

功能：

根据工程生成的二进制文件生成 FoE 固件升级镜像。

工具流程：

- 如果 raw binary 已存在，直接使用该文件
- 如果 raw binary 不存在，则调用 IAR 的 `ielftool.exe` 从 ELF 文件转换得到 raw binary
- 将 payload 补齐到 4 字节对齐
- 使用与原 PowerShell 脚本一致的 4 字节翻转和 CRC32 算法
- 将 CRC32 追加到输出镜像末尾

默认路径会根据 `GenerateFoEImage.exe` 所在位置自动反推工程根目录：

- ELF 输入：`Debug/Exe/XMC4800ServoMotor.elf`
- raw binary 输入：`Debug/Exe/XMC4800ServoMotor.bin`
- FoE 镜像输出：`SSC/Bootloader/FoE/XMC4800ServoMotor_foe.bin`

常用命令：

```powershell
.\SSC\Tools\GenerateFoEImage.exe
```

也可以手动指定路径：

```powershell
.\SSC\Tools\GenerateFoEImage.exe -RawBinPath .\Debug\Exe\XMC4800ServoMotor.bin -OutputPath .\SSC\Bootloader\FoE\XMC4800ServoMotor_foe.bin
.\SSC\Tools\GenerateFoEImage.exe -ElfPath .\Debug\Exe\XMC4800ServoMotor.elf -IelfToolPath "C:\Program Files (x86)\IAR Systems\Embedded Workbench 8.3\arm\bin\ielftool.exe"
```

