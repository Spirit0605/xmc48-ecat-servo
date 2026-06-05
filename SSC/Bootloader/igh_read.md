# IgH 读取与 FoE 测试日志

测试时间：2026-06-05 16:38 - 16:44  
主站：Raspberry Pi `192.168.1.56`，IgH `ethercat`  
目标设备：扫描顺序第 2 个设备，`-p 1`，`UNIONT_Cia402`

## 扫描结果

```text
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver
```

## UNIONT_Cia402 EEPROM/描述信息

```text
Identity:
  Vendor Id:       0x00001555
  Product code:    0x00000000
  Revision number: 0x26052200
  Serial number:   0x00000000

Mailboxes:
  Bootstrap RX: 0x0000/0, TX: 0x0000/0
  Standard  RX: 0x1000/128, TX: 0x1080/128
  Supported protocols: CoE, FoE

CoE details:
  Enable SDO: yes
  Enable SDO Info: yes
  Enable PDO Assign: yes
  Enable PDO Configuration: no
  Enable Upload at startup: no
  Enable SDO complete access: yes
```

SII 原始前 128 字节中，mailbox protocol word 已经是 `0x000C`：

```text
000030 00 10 80 00 80 10 80 00 0c 00 00 00 00 00 00 00
```

这说明当前 SII 已声明 `CoE + FoE`，但 IgH verbose 仍显示 Bootstrap mailbox 为 `0x0000/0`。

## 0x6502 读取

烧录前在 PREOP 下读取：

```text
ethercat upload -p 1 -t uint32 0x6502 0
0x00000385 901
```

## BOOT/FoE 写入尝试

使用文件：

```text
/tmp/XMC4800ServoMotor_foe_0x6502equals0x3A5.bin
72900 bytes
```

切换 BOOT：

```text
ethercat states -p 1 BOOT

0  0:0  PREOP  +  XMC_ESC
1  0:1  INIT   E  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver
```

FoE 写入：

```text
ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x3A5.bin
Failed to write via FoE: FOE_PROT_ERROR
```

内核日志：

```text
EtherCAT ERROR 0-1: Failed to set BOOT state, slave refused state change (INIT + ERROR).
EtherCAT ERROR 0-1: AL status message 0x0015: "Invalid mailbox configuration".
EtherCAT ERROR 0-1: Data size (37) does not fit in mailbox (0)!
EtherCAT ERROR 0-1: Failed to handle FoE request.
```

## 等待后复读 0x6502

回 INIT 后等待 10 秒，再临时切 PREOP 读取：

```text
ethercat upload -p 1 -t uint32 0x6502 0
0x00000385 901
```

最后恢复 INIT：

```text
0  0:0  INIT  +  XMC_ESC
1  0:1  INIT  +  UNIONT_Cia402
2  0:2  INIT  +  ZeroErr Driver
```

## 结论

本次 `0x3A5` 固件没有写入成功，`0x6502` 没有变化，仍为 `0x00000385`。

失败点不是 FoE protocol bit 缺失；当前扫描已经显示 `Supported protocols: CoE, FoE`，且 SII protocol word 为 `0x000C`。失败点在 BOOT mailbox 配置：设备拒绝进入 BOOT，AL 状态码为 `0x0015 Invalid mailbox configuration`，FoE 请求随后看到 mailbox size 为 0。

下一步应重点检查为什么 IgH 将 Bootstrap mailbox 解析为 `0x0000/0`。需要让 BOOT mailbox 在主站扫描中显示为有效的 `0x1000/128`、`0x1080/128`，否则无法通过 BOOT/FoE 下载。

## 问题总结与解决方案

| 现象 | 判断 | 可能原因 | 解决方案 |
| --- | --- | --- | --- |
| `Supported protocols` 已显示 `CoE, FoE` | FoE 协议位已经打开 | SII mailbox protocol word 已是 `0x000C` | 这部分暂不作为主要问题，继续保持 `eeprom.h` 和 ESI 同步为 `CoE + FoE` |
| `Bootstrap RX: 0x0000/0, TX: 0x0000/0` | BOOT mailbox 无效 | SII/EEPROM 中 BootStrap 字段未被 IgH 正确解析，或实物 EEPROM 仍不是期望内容 | 修正 EEPROM/ESI 的 BootStrap 配置，并确认烧到实物后 IgH verbose 显示 `Bootstrap RX: 0x1000/128, TX: 0x1080/128` |
| `ethercat states -p 1 BOOT` 后设备变为 `INIT E` | 从站拒绝进入 BOOT | BOOT mailbox 配置不合法 | 先解决 Bootstrap mailbox 为 `0/0` 的问题，再重试 BOOT |
| 内核日志 `AL status 0x0015: Invalid mailbox configuration` | 明确的 mailbox 配置错误 | 主站按 BOOT mailbox 配置 SM0/SM1 时发现长度为 0 或地址无效 | 重点检查 SII 固定区 BootStrap 8 字节、EEPROM checksum/加载状态、以及实物 EEPROM 是否刷新 |
| `foe_write` 报 `Data size (37) does not fit in mailbox (0)` | FoE 请求没有可用 mailbox | 设备没有进入有效 BOOT mailbox 状态 | 在 BOOT 能成功进入前，不继续判断 FoE 应用层逻辑 |
| 烧录后 `0x6502` 仍为 `0x00000385` | 固件未写入或未生效 | FoE 下载失败，没有触发固件更新流程 | 等 BOOT/FoE 链路成功后，再使用 `0x3A5` 固件验证 `0x6502` 是否变为 `0x000003A5` |
| `eeprom.h` 已有 BootStrap 和 `0x000C`，实物仍显示异常 | 工程文件和实物 EEPROM 可能不同步 | 当前工程未修改“旧 emulated EEPROM 自动覆盖”逻辑，重新烧应用不一定刷新 EEPROM | 可通过主站写 EEPROM、擦除 emulated EEPROM 区、或临时加入 EEPROM 版本/关键字段不一致时刷新逻辑来更新实物；本次未改自动覆盖逻辑 |

## BOOT 拒绝问题修复记录

2026-06-05 17:54 继续排查后确认：IgH 解析 BOOT mailbox 使用 SII 固定区 `0x28..0x2F`，而之前实物该区域为 0。

修复前：

```text
000020 00 10 80 00 80 10 80 00 00 00 00 00 00 00 00 00
000030 00 10 80 00 80 10 80 00 0c 00 00 00 00 00 00 00
```

修复操作：

```text
ethercat states INIT
ethercat sii_read -p 1 > /tmp/uniont_sii_before_20260605_175401.bin

# 将 0x28..0x2F 写为 BootStrap mailbox:
# RX 0x1000/128, TX 0x1080/128
00 10 80 00 80 10 80 00

ethercat sii_write -p 1 /tmp/uniont_sii_bootmbx_20260605_175401.bin
ethercat rescan
```

修复后：

```text
Mailboxes:
  Bootstrap RX: 0x1000/128, TX: 0x1080/128
  Standard  RX: 0x1000/128, TX: 0x1080/128
  Supported protocols: CoE, FoE
```

再次请求 BOOT：

```text
ethercat states -p 1 BOOT

0  0:0  PREOP  +  XMC_ESC
1  0:1  BOOT   +  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver
```

结论：拒绝进入 BOOT 的问题已解决。根因是实物 SII 的 BOOT mailbox 区域 `0x28..0x2F` 为 0，导致 IgH 配置 BOOT mailbox 时得到 mailbox size 0。

## FoE 后的新现象

修复 BOOT mailbox 后，使用以下命令写入 `0x3A5` 固件：

```text
ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x3A5.bin
```

该命令未返回错误。随后请求 INIT 后，总线只剩第一个设备：

```text
0  0:0  PREOP  +  XMC_ESC
```

等待并多次 `ethercat rescan` 40 秒后仍只发现第一个设备，无法读取 `-p 1` 的 `0x6502`。

| 现象 | 判断 | 可能原因 | 下一步 |
| --- | --- | --- | --- |
| FoE 写入命令未报错 | BOOT/FoE 链路已经可以工作到下载阶段 | 数据可能已被从站接收 | 断电重上电后重新扫描，确认设备是否恢复 |
| FoE 后第 2/3 个设备消失 | 第 2 个设备作为链路中间节点没有重新拉起 EtherCAT，导致后级也不可见 | 固件迁移后应用未启动、设备停在 bootloader/复位状态、或需要物理断电重启 | 给从站断电重上电，再执行 `ethercat rescan` 和读取 `0x6502` |
| 无法读取 `0x6502` | 当前总线上没有 `-p 1` | 设备未重新枚举 | 设备重新出现后再读 `ethercat upload -p 1 -t uint32 0x6502 0` |
