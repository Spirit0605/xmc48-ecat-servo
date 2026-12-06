
# EtherCAT FoE 固件升级应用侧模块

本目录保存从 `ETHCAT_FWUPDATE_SSC_APPLICATION_XMC48` 移植过来的应用侧固件升级模块。

## 文件说明

- `firmwareupdate_SSC.c/.h`：接收 FoE 固件数据，写入 backup 分区，执行 CRC32 校验，并写入固件长度 metadata 页。
- `flashprog.c/.h`：XMC Flash 编程辅助模块，供固件升级流程写入和校验 flash 使用。
- `FoE/GenerateFoEImage.ps1`：读取 IAR 生成的 raw binary，按官方例程的 srecord 流程补齐、计算并追加 CRC32，生成 FoE 下载文件。
- `linker_script_IAP_reference.ld`：IAP Application 链接脚本参考，用于将应用放到 bootloader 区之后。

SSC 生成侧的 BOOT/FoE 相关模块已经放在 `SSC/Src` 下，包括 `ecatfoe.*`、`foeappl.*`、`bootmode.*`，以及已加入 BOOT 状态支持的 `ecatslv.*`。

## 接入说明

- `FOE_SUPPORTED` 和 `BOOTSTRAPMODE_SUPPORTED` 已在 `SSC/Src/ecat_def.h` 中打开。
- `User/s03_user/main.c` 已接入 `FWUPDATE_GetDownloadFinished()`，FoE 下载完成后会复位回 bootloader。
- 当前工程已新增 `XMC4800xxxxx2048_IAP.icf`，并将 `XMC4800ServoMotor.ewp` 的 Debug/Release 配置切换到该 IAP 链接脚本。
- 后续生成远程升级固件时，应用镜像末尾需要追加 CRC32 校验值。

## 生成 FoE 下载文件

IAR 已配置为在 `Debug/Exe` 下生成 raw binary。这个 raw binary 是 FoE 固件的 payload，但还不能直接作为最终 FoE 下载文件，因为 bootloader 校验逻辑要求文件末尾追加 CRC32。

在工程根目录直接执行：

```powershell
PowerShell -ExecutionPolicy Bypass -File .\SSC\Bootloader\FoE\GenerateFoEImage.ps1
```

默认输出：

```text
Debug\Exe\XMC4800ServoMotor.bin          IAR 生成的原始 Application binary
SSC\Bootloader\FoE\XMC4800ServoMotor_foe.bin
                                          FoE 下载文件，末尾已追加 CRC32
```

脚本处理流程：

1. 默认读取 `Debug\Exe\XMC4800ServoMotor.bin`。
2. 如果 raw binary 不存在，则尝试用 `ielftool` 从 ELF 生成临时 binary。
3. 将 payload 长度补齐到 4 字节边界，补充值为 `0x00`。
4. 对补齐后的 payload 执行 4 字节 byte-swap，按官方例程 `crc.srec` 的 `crc32-b-e` 流程计算 CRC32。
5. 将 CRC32 以 little-endian 形式追加到未 byte-swap 的 payload 文件末尾。

FoE Master 下载时应选择 `XMC4800ServoMotor_foe.bin`。

## IAR Debug 下载注意事项

当前工程的 Debug 配置中 `MassEraseBeforeFlashing = 0`，并且 IAP 链接后的 ELF 只包含 `0x08020000` 之后的 Application 段。因此正常使用 IAR `Download and Debug` 时，flash loader 应只擦写 Application 相关扇区，不应擦掉 `0x08000000 ~ 0x0801FFFF` 的 bootloader 和 EEPROM emu 区。

需要避免以下操作：

- 手动选择 mass erase / erase entire chip。
- 使用普通非 IAP 链接脚本重新编译后下载。
- 用外部烧录工具下载 Application 时选择全片擦除。

Debug 后建议重新查看 map 文件，确认 `.intvec` 仍在 `0x08020000`，并确认烧录工具没有执行全片擦除。

## Linker 接入说明

当前工程已经切换到 IAR IAP Application 链接布局。后续仍需要实际编译并检查 map 文件，确认所有应用段都落在 Application 分区内。

目标 flash 分区按例程保持如下：

```text
bootloader 区 : 0x0C000000 ~ 0x0C00FFFF，大小 64 KB
EEPROM emu 区: 0x0C010000 ~ 0x0C01FFFF，大小 64 KB
Application  : 0x0C020000 ~ 0x0C0FFFFF，大小 896 KB
backup 区    : 0x0C100000 ~ 0x0C1FFFFF，大小 1 MB
metadata 页  : 0x0C1FFF00 ~ 0x0C1FFFFF，保存固件长度
```

对于 GCC 链接脚本，可参考 `linker_script_IAP_reference.ld`：

- `.reset` 和 `.text` 都应放入 `FLASH_1_cached`，起始地址 `0x08020000`。
- 对应 uncached 运行/加载地址为 `0x0C020000`。
- Application 长度限制为 `0x000E0000`，不能越过 `0x0C100000` backup 区。
- 原普通工程中放在 `0x08000000` / `0x0C000000` 的 reset/vector/code 不能再用于 Application。

当前 IAR 工程的 `.icf` 和 `.ewp` 已按如下方式处理：

- 新增 `XMC4800xxxxx2048_IAP.icf`，将 `__ICFEDIT_intvec_start__` 设置为 `0x08020000`。
- `IROM_region` 限制为 `0x08020000 ~ 0x080FFFFF`，避免应用段进入 bootloader、EEPROM emu 或 backup 区。
- `XMC4800ServoMotor.ewp` 的 Debug 和 Release 配置都已将 `IlinkIcfFile` 指向 `$PROJ_DIR$\XMC4800xxxxx2048_IAP.icf`。

切换 linker 后需要检查 map 文件：

- 向量表/`.intvec`/reset 入口应在 `0x08020000` 附近。
- 应用代码不应出现在 `0x08000000 ~ 0x0801FFFF`。
- 镜像总大小应小于 896 KB，并预留末尾 CRC32 追加空间。
- 首次本地烧录 Application 时，只擦写 Application 分区，不能擦掉 bootloader 区。
