# 软件发布说明
Release.md：当前发布文件、版本组合、生成步骤、烧录与升级说明。
CHANGELOG.md：按版本记录更新历史，最新版本放最上面。

# 1. Bootloader 

[ETHCAT_FWUPDATE_BOOTLOADER_XMC48.hex](./ETHCAT_FWUPDATE_BOOTLOADER_XMC48.hex)可直接使用JFlash烧写

# 2. 电机固件发布

## 2.1 Ethercat xml

需要同步 eeprom.h 和 ecat_def.h 和 UNIONAI_Dexa_V2.xml版本号

.\SSC\Tools\Sync-EepromWithEcatDef.exe -EcatDefPath .\SSC\Src\ecat_def.h -EepromPath .\SSC\Src\eeprom.h -EsiPath .\Releases\UNIONAI_Dexa_V3.xml -WhatIf

否则 FOE更新后E-EEPROM会全部擦除重置，不一致时需要 Twincat 重新烧录对应的EEPROM xml

详细说明见：SSC\Tools\Tools说明.md

## 2.2 IAR 编译完成

IAR 编译生成: Debug\Exe\XMC4800ServoMotor.bin

## 2.3 生成 FoE 下载文件

在工程根目录直接执行：

```powershell
PowerShell -ExecutionPolicy Bypass -File .\SSC\Bootloader\FoE\GenerateFoEImage.ps1
```
更名后添加到这里。

详细说明见：[SSC\Bootloader\About_Bootloader.md](../SSC/Bootloader/About_Bootloader.md)

# 3. 上位机工具发布

# 4. 文档
