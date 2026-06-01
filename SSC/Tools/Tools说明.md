# 脚本工具说明

这个目录用于存放 EtherCAT 工程相关的小工具。

## Sync-EepromWithEcatDef

相关文件：

- `Sync-EepromWithEcatDef.ps1`
- `Sync-EepromWithEcatDef.c`
- `Sync-EepromWithEcatDef.exe`

功能：

将 ESI XML 文件和 `SSC/Src/eeprom.h` 中的配置与 `SSC/Src/ecat_def.h` 对齐。

当前会同步以下由 `ecat_def.h` 决定的字段：

- 设备身份信息：`VENDOR_ID`、`PRODUCT_CODE`、`REVISION_NUMBER`、`SERIAL_NUMBER`
- CoE/FoE/EoE/SoE 协议支持开关
- Complete Access 支持状态
- Bootstrap mailbox 字节
- ESI 中的 EEPROM 信息，例如 `ByteSize`、`ConfigData`、`BootStrap`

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
.\SSC\Tools\Sync-EepromWithEcatDef.exe -EcatDefPath .\SSC\Src\ecat_def.h -EepromPath .\SSC\Src\eeprom.h -EsiPath .\SSC\UNIONT_ECT_Cia402.xml -WhatIf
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

