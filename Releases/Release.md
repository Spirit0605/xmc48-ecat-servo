# 软件发布说明
Release.md：当前发布文件、版本组合、生成步骤、烧录与升级说明。
CHANGELOG.md：按版本记录更新历史，最新版本放最上面。

# 1. Bootloader 

[ETHCAT_FWUPDATE_BOOTLOADER_XMC48.hex](./ETHCAT_FWUPDATE_BOOTLOADER_XMC48.hex)可直接使用JFlash烧写

# 2. 电机固件发布

## 2.1 IAR 编译完成

IAR 编译生成: Debug\Exe\XMC4800ServoMotor.bin

## 2.2 生成 FoE 下载文件

在工程根目录直接执行：

```powershell
PowerShell -ExecutionPolicy Bypass -File .\SSC\Bootloader\FoE\GenerateFoEImage.ps1
```
更名后添加到这里。

详细说明见：[SSC\Bootloader\About_Bootloader.md](../SSC/Bootloader/About_Bootloader.md)

## 2.3 Ethercat xml

FOE更新后E-EEPROM会全部擦除重置，因此需要 Twincat 重新烧录EEPROM 

# 3. 上位机工具发布

# 4. 文档
