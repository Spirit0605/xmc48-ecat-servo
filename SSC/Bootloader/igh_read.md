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

## 2026-06-08 复测记录

重新连接 Pi `192.168.1.56` 后，三设备均重新出现：

```text
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver
```

读取 `UNIONT_Cia402(-p 1)` 的 `0x6502`：

```text
ethercat upload -p 1 -t uint32 0x6502 0
0x000003a5 933
```

结论：上一次写入 `XMC4800ServoMotor_foe_0x6502equals0x3A5.bin` 后，设备重新上电/重新枚举后 `0x6502` 已从 `0x00000385` 变为 `0x000003A5`，说明那次 BOOT/FoE/bootloader 固件迁移已经生效。

同时发现设备重新枚举后的 SII 又回到旧配置：

```text
Mailboxes:
  Bootstrap RX: 0x0000/0, TX: 0x0000/0
  Standard  RX: 0x1000/128, TX: 0x1080/128
  Supported protocols: CoE
```

SII 原始字段：

```text
000020 00 10 80 00 80 10 80 00 00 00 00 00 00 00 00 00
000030 00 10 80 00 80 10 80 00 04 00 00 00 00 00 00 00
```

这说明烧进去的 `0x3A5` 固件仍携带旧 EEPROM 内容，应用启动后又把实物 SII 恢复成 `Bootstrap 0/0`、`CoE only`。

为了再次测试 FoE，临时修复实物 SII：

```text
0x28..0x2F = 00 10 80 00 80 10 80 00
0x38..0x39 = 0c 00
```

修复后 IgH 显示：

```text
Mailboxes:
  Bootstrap RX: 0x1000/128, TX: 0x1080/128
  Standard  RX: 0x1000/128, TX: 0x1080/128
  Supported protocols: CoE, FoE
```

随后尝试反向写入 `XMC4800ServoMotor_foe_0x6502equals0x385.bin`：

```text
ethercat states -p 1 BOOT

1  0:1  BOOT   +  UNIONT_Cia402

ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x385.bin
Failed to write via FoE: FOE_ACK_ERROR
```

反向写入后读取：

```text
ethercat upload -p 1 -t uint32 0x6502 0
0x000003a5 933
```

结论：反向写入 `0x385` 镜像没有成功，`0x6502` 未变化。

| 现象 | 判断 | 可能原因 | 下一步 |
| --- | --- | --- | --- |
| 2026-06-08 读取 `0x6502 = 0x000003A5` | 上一次 `0x3A5` FoE 烧录已生效 | bootloader 已完成固件迁移 | 说明 BOOT/FoE 主流程至少成功过一次 |
| 重新枚举后 SII 又变成 `Bootstrap 0/0`、`CoE only` | 新应用携带的 EEPROM 内容仍是旧配置 | 当时烧入的 `0x3A5` 镜像不是当前修正后的 EEPROM 版本 | 重新生成带正确 `eeprom.h` 的应用/FoE 镜像，再烧入验证 |
| 临时修 SII 后可以进入 BOOT | BOOT 拒绝问题仍由 SII BootStrap 字段决定 | 修复 `0x28..0x2F` 后 BOOT 正常 | 工程生成逻辑应保持写 `0x28..0x2F`，不要回到 `0x20..0x27` |
| 反向烧 `0x385` 返回 `FOE_ACK_ERROR` | 本次 FoE 下载未完成 | 镜像可能被 bootloader 拒绝、CRC/内容不匹配、或该旧镜像与当前 bootloader 约束不一致 | 重新用当前工程生成新的 `0x385/0x3A5` FoE 镜像，再复测 |

## 2026-06-08 重新生成镜像并复测

基于当前已修正 `eeprom.h` / SII 生成逻辑，重新构建了两套固件：

| 文件 | 说明 | 大小 |
| --- | --- | --- |
| `Debug/Exe/XMC4800ServoMotor.bin` | 当前默认工程 raw bin，默认 `0x6502 = 0x385` | 72898 |
| `Debug/Exe/XMC4800ServoMotor.hex` | 当前默认工程 hex，默认 `0x6502 = 0x385` | 205105 |
| `SSC/Bootloader/FoE/XMC4800ServoMotor_foe_0x6502equals0x385.bin` | 当前工程重新生成的 FoE 镜像，目标 `0x6502 = 0x385` | 72904 |
| `SSC/Bootloader/FoE/XMC4800ServoMotor_foe_0x6502equals0x3A5.bin` | 临时打开 Homing bit 后重新生成的 FoE 镜像，目标 `0x6502 = 0x3A5` | 72904 |
| `SSC/Bootloader/FoE/XMC4800ServoMotor_0x6502equals0x385.hex` | `0x385` 对应应用 hex | 205105 |
| `SSC/Bootloader/FoE/XMC4800ServoMotor_0x6502equals0x3A5.hex` | `0x3A5` 对应应用 hex | 205107 |

生成 `0x385` FoE 镜像时 CRC：

```text
CRC32      : 0x3BB85157
Total size : 72904 bytes
```

生成 `0x3A5` FoE 镜像时 CRC：

```text
CRC32      : 0x97D8A0B8
Total size : 72904 bytes
```

使用当前设备状态复测：

```text
0x6502 before = 0x000003a5
Bootstrap RX: 0x1000/128, TX: 0x1080/128
Supported protocols: CoE, FoE
```

写入重新生成的 `0x385`：

```text
ethercat states -p 1 BOOT
1  0:1  BOOT   +  UNIONT_Cia402

ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x385_new.bin
Failed to write via FoE: FOE_ACK_ERROR

0x6502 after = 0x000003a5
```

写入重新生成的 `0x3A5`：

```text
ethercat states -p 1 BOOT
1  0:1  BOOT   +  UNIONT_Cia402

ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x3A5_new.bin
Failed to write via FoE: FOE_ACK_ERROR

0x6502 after = 0x000003a5
```

结论：当前重新生成的两份 FoE 镜像都能进入 BOOT，但都在 FoE ACK 阶段失败，返回 `FOE_ACK_ERROR`。因此目前失败点已经不是 SII/BOOT mailbox，也不是旧文件未重新生成，而是 bootloader/FoE 应用层 ACK 或固件接收校验流程。

## 2026-06-08 J-Link 重烧后复测

用户通过 J-Link 重新烧录当前工程后，重新连接 Pi 测试：

```text
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  UNIONT_Cia402
2  0:2  ???    +  0x00000000:0x00000000

0x6502 = 0x00000385
```

这说明 J-Link 烧录的当前默认应用已经生效，`0x6502` 从之前的 `0x3A5` 回到了 `0x385`。

但重新上电/重烧后，SII 仍是旧配置：

```text
Bootstrap RX: 0x0000/0, TX: 0x0000/0
Supported protocols: CoE
```

再次临时修复实物 SII：

```text
0x28..0x2F = 00 10 80 00 80 10 80 00
0x38..0x39 = 0c 00
```

修复后：

```text
Bootstrap RX: 0x1000/128, TX: 0x1080/128
Supported protocols: CoE, FoE
```

随后尝试写入重新生成的 `0x3A5` FoE 镜像：

```text
ethercat states -p 1 BOOT
1  0:1  BOOT   +  UNIONT_Cia402

ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x3A5_new.bin
Failed to write via FoE: FOE_PROT_ERROR
```

等待设备重新枚举后读取：

```text
0x6502 = 0x00000385
```

同时 SII 又恢复为旧配置：

```text
Bootstrap RX: 0x0000/0, TX: 0x0000/0
Supported protocols: CoE
```

| 现象 | 判断 | 可能原因 | 下一步 |
| --- | --- | --- | --- |
| J-Link 后 `0x6502 = 0x385` | 当前默认应用烧录生效 | 应用区已更新 | 继续用该版本验证 FoE |
| 上电后 SII 仍回旧配置 | EEPROM/SII 没有随应用刷新 | emulated EEPROM 中旧内容仍被读回，或当前启动流程覆盖了 SII | 需要解决 EEPROM 持久内容更新问题，不能只临时用主站写 SII |
| 临时修 SII 后可进 BOOT | BOOT mailbox 修复仍有效 | `0x28..0x2F` 正确后 BOOT 正常 | 保持工程生成和实物 EEPROM 一致 |
| FoE 写 `0x3A5` 返回 `FOE_PROT_ERROR` | FoE 请求仍未完成 | 可能是设备端 FoE 协议处理/密码/最后 ACK/复位时序问题 | 下一步应在固件侧加 FoE 错误码/阶段记录，或用支持 password 的 FoE 主站交叉验证 |

## 2026-06-08 全擦 Flash 后复测通过

用户使用 J-Flash Lite 将芯片内部 Flash 全擦，重新烧入：

1. `SSC/Bootloader/FoE/ETHCAT_FWUPDATE_BOOTLOADER_XMC48.hex`
2. 当前 IAR application

重新连接 Pi 后，初始状态：

```text
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver

0x6502 = 0x00000385
```

SII/EEPROM 已持久保持修复后的 BOOT/FoE 配置：

```text
Mailboxes:
  Bootstrap RX: 0x1000/128, TX: 0x1080/128
  Standard  RX: 0x1000/128, TX: 0x1080/128
  Supported protocols: CoE, FoE
```

随后使用当前重新生成的 `0x3A5` FoE 镜像测试：

```text
ethercat states -p 1 BOOT

1  0:1  BOOT   +  UNIONT_Cia402

ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x3A5_current.bin
```

本次 FoE 写入命令无错误返回。写入后切 INIT，并等待重新枚举：

```text
wait 14s
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver
```

复读 `0x6502`：

```text
0x6502 = 0x000003a5
```

SII/EEPROM 仍保持修复后的 BOOT/FoE 配置：

```text
Mailboxes:
  Bootstrap RX: 0x1000/128, TX: 0x1080/128
  Standard  RX: 0x1000/128, TX: 0x1080/128
  Supported protocols: CoE, FoE
```

| 问题 | 结果 | 说明 |
| --- | --- | --- |
| EEPROM/SII 持久化 | 已解决 | 全擦内部 Flash 后，emulated EEPROM 由当前 `aEepromData` 重新初始化，BOOT mailbox 和 FoE protocol 不再回旧值 |
| BOOT 切换 | 已解决 | `UNIONT_Cia402` 可正常进入 BOOT |
| IgH FoE 写入 | 已解决 | 当前 application 中允许 password `0` 的 FoE 逻辑已生效，`ethercat foe_write` 可完成写入 |
| 固件更新验证 | 已通过 | `0x6502` 从 `0x00000385` 变为 `0x000003A5` |

结论：当前正确流程为先清除旧 emulated EEPROM，再烧入 bootloader 和当前 application。之后 FoE 升级链路可用，且 SII/EEPROM 配置能够持久保持。

## 2026-06-08 连续 FoE 回归测试

在已经通过 FoE 更新到 `0x3A5` 后，继续做连续升级/回退测试。

初始状态：

```text
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver

0x6502 = 0x000003a5

Mailboxes:
  Bootstrap RX: 0x1000/128, TX: 0x1080/128
  Standard  RX: 0x1000/128, TX: 0x1080/128
  Supported protocols: CoE, FoE
```

测试 1：写入 `0x385` 镜像：

```text
ethercat states -p 1 BOOT
1  0:1  BOOT   +  UNIONT_Cia402

ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x385_current.bin
Failed to write via FoE: FOE_PROT_ERROR

wait 6s 后设备重新出现
0x6502 = 0x000003a5
```

测试 2：再次写入 `0x3A5` 镜像：

```text
ethercat states -p 1 BOOT
1  0:1  BOOT   +  UNIONT_Cia402

ethercat foe_write -p 1 -o XMC4800ServoMotor_foe.bin /tmp/XMC4800ServoMotor_foe_0x6502equals0x3A5_current.bin
Failed to write via FoE: FOE_PROT_ERROR

wait 6s 后设备重新出现
0x6502 = 0x000003a5
```

SII 在两次测试后仍保持正确：

```text
Bootstrap RX: 0x1000/128, TX: 0x1080/128
Supported protocols: CoE, FoE
```

| 测试项 | 结果 | 说明 |
| --- | --- | --- |
| SII 持久化 | 通过 | 连续测试后仍保持 BOOT mailbox 和 FoE protocol |
| 进入 BOOT | 通过 | 两次都能进入 BOOT |
| FoE 写入 `0x385` | 失败 | 返回 `FOE_PROT_ERROR`，`0x6502` 未回退 |
| FoE 写入 `0x3A5` | 失败 | 返回 `FOE_PROT_ERROR`，`0x6502` 未变化 |
| 设备恢复 | 通过 | 每次失败后约 6 秒重新枚举 |

结论：全擦后第一次从 J-Link application 通过 FoE 升级到 `0x3A5` 已验证成功；但运行 FoE 升级后的 `0x3A5` application 后，继续执行后续 FoE 升级/回退会失败。当前剩余问题集中在“升级后的 application/bootloader 再次进入 BOOT 后的 FoE 协议处理”，不是 SII 持久化问题。
