# IgH PREOP/OP 恢复测试日志

测试时间：2026-06-09 09:11 - 09:17 CST  
主站：Raspberry Pi `192.168.1.112`，IgH `1.6.9 unknown`  
目标设备：扫描顺序第 2 个设备，`-p 1`，`UNIONT_Cia402`  
测试目的：复现“主站退出、模组不断电，再次启动时 PREOP 到 OP timeout”的问题。

## 扫描结果

```text
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver
```

`UNIONT_Cia402(-p 1)` 信息摘要：

```text
Identity:
  Vendor Id:       0x00001555
  Product code:    0x00000000
  Revision number: 0x26052200
  Serial number:   0x00000000

Mailboxes:
  Bootstrap RX: 0x1000/128, TX: 0x1080/128
  Standard  RX: 0x1000/128, TX: 0x1080/128
  Supported protocols: CoE, FoE

Distributed clocks: yes, 64 bit
```

## 测试 1：Pi 现有 `igh_op` warm restart

使用 Pi 上现有程序：

```text
/home/pi/Documents/igh/build/igh_op
```

该程序会同时配置 3 个从站，其中 `UNIONT_Cia402` 使用简化 PDO：

```text
RxPDO 0x1602: 0x6040:00/16, 0x60FF:00/32
TxPDO 0x1A02: 0x6041:00/16, 0x606C:00/32
```

注意：该程序未配置 `ecrt_slave_config_dc()`，因此和客户日志中的 DC `AssignActivate 0x0300` 不完全相同。

复现步骤：

```text
ethercat debug 1
timeout -s INT 8s /home/pi/Documents/igh/build/igh_op
sleep 2
timeout -s INT 8s /home/pi/Documents/igh/build/igh_op
```

执行 3 轮，每轮均保持从站不断电。`UNIONT_Cia402` 均可恢复到 OP。

关键输出：

```text
[1001] ... union al=0x08 online=1 op=1 sw=0x1221 vel=0
...
[after run2 slaves]
0  0:0  OP  +  XMC_ESC
1  0:1  OP  +  UNIONT_Cia402
2  0:2  OP  +  ZeroErr Driver

0x0130: 0x0008 8
0x0134: 0x0000 0
```

结论：使用 Pi 现有 `igh_op` 的简化 PDO/非 DC 路径，未复现 `UNIONT_Cia402` 的 PREOP/OP timeout。

## 测试 2：按客户日志配置 `0x1600/0x1A00 + DC`

为了贴近客户日志，临时在 Pi `/tmp` 下编译测试程序：

```text
/tmp/union_dc_op
```

配置内容：

```text
Startup SDO:
  0x607F:00 = 0x03200000
  0x6083:00 = 0x03200000
  0x6084:00 = 0x03200000
  0x1C32:01 = 0x0002
  0x1C33:01 = 0x0002

RxPDO 0x1600:
  0x6040:00/16
  0x607A:00/32
  0x60FF:00/32
  0x6081:00/32
  0x6071:00/16
  0x60B2:00/16
  0x6060:00/8
  0x6098:00/8

TxPDO 0x1A00:
  0x603F:00/16
  0x6041:00/16
  0x606C:00/32
  0x6064:00/32
  0x6077:00/16
  0x6061:00/8
  0x6061:00/8

DC:
  AssignActivate = 0x0300
  cycle = 4000000 ns
  shift = 600000 ns
```

复现步骤：

```text
ethercat debug 1
timeout -s INT 12s /tmp/union_dc_op
sleep 2
timeout -s INT 12s /tmp/union_dc_op
```

执行 3 轮，每轮保持从站不断电。该路径没有进入客户描述的 `SAFEOP -> OP timeout`，而是在更早的 `PREOP -> SAFEOP` 被从站拒绝。

关键内核日志：

```text
EtherCAT DEBUG 0-1: Downloading SDO 0x607F:00.
EtherCAT DEBUG 0-1: Downloading SDO 0x6083:00.
EtherCAT DEBUG 0-1: Downloading SDO 0x6084:00.
EtherCAT DEBUG 0-1: Downloading SDO 0x1C32:01.
EtherCAT DEBUG 0-1: Downloading SDO 0x1C33:01.
EtherCAT DEBUG 0-1: Setting PDO assignment of SM2:
EtherCAT DEBUG 0-1: Currently assigned PDOs: 0x1600. PDOs to assign: 0x1600
EtherCAT DEBUG 0-1: Successfully configured PDO assignment of SM2.
EtherCAT DEBUG 0-1: Setting PDO assignment of SM3:
EtherCAT DEBUG 0-1: Currently assigned PDOs: 0x1A00. PDOs to assign: 0x1A00
EtherCAT DEBUG 0-1: Successfully configured PDO assignment of SM3.
EtherCAT DEBUG 0-1: SM2: Addr 0x1100, Size  20, Ctrl 0x64, En 1
EtherCAT DEBUG 0-1: SM3: Addr 0x1400, Size  16, Ctrl 0x20, En 1
EtherCAT DEBUG 0-1: Setting DC cycle times to 4000000 / 0.
EtherCAT DEBUG 0-1: Setting DC AssignActivate to 0x0300.
EtherCAT ERROR 0-1: Failed to set SAFEOP state, slave refused state change (PREOP + ERROR).
EtherCAT ERROR 0-1: AL status message 0x001E: "Invalid input configuration".
```

读寄存器：

```text
0x0130: 0x0002 2
0x0134: 0x0000 0
```

说明：IgH 已打印从站返回 `0x001E Invalid input configuration`，随后 master 退出时又把从站拉回 PREOP，因此测试结束后直接读 `0x0134` 为 `0x0000`。

## 结论

本次在 Pi `192.168.1.112` 上未复现客户描述的“主站退出、从站不断电后，`UNIONT_Cia402` 在 `SAFEOP -> OP` timeout”。

当前结果分两类：

| 测试路径 | 结果 | 备注 |
| --- | --- | --- |
| Pi 现有 `igh_op`，简化 PDO，非 DC | `UNIONT_Cia402` 可反复恢复到 OP | 未复现 timeout |
| 临时 `union_dc_op`，客户日志同类 PDO + DC | 从站拒绝 `PREOP -> SAFEOP` | AL status `0x001E Invalid input configuration` |

与客户日志相比，第二组测试的配置更接近，但故障点不同：客户日志已经 `Now in SAFEOP`，随后 `Timeout while setting state OP`；本次测试在 `Setting DC AssignActivate to 0x0300` 后直接被从站拒绝进入 SAFEOP。

## 后续建议

1. 若要复现客户现场的 `SAFEOP -> OP timeout`，需要拿到客户主站应用的完整配置，尤其是 PDO mapping、DC sync、周期任务启动时序和 IgH 版本 1.5.3。
2. 本机 Pi 为 IgH 1.6.9，与客户背景 IgH 1.5.3 不同；如果问题和主站状态机时序有关，建议再用 1.5.3 环境复测。
3. 本次 `0x001E Invalid input configuration` 需要单独确认：同样的 `0x1A00`、SM3 size 16、`1C33:01=2` 在客户日志中可进入 SAFEOP，但在当前 Pi/当前从站状态下被拒绝，说明当前设备固件/对象字典/ESI 或主站配置细节仍有差异。

## 原始日志位置

Pi 上保留的原始日志：

```text
/tmp/preop_repro_20260609_091107.log
/tmp/preop_repro_dc_20260609_091606.log
```

## 2026-06-09 配置差异排查补充

### 从站实物当前对象字典

Pi `192.168.1.112` 当前 `UNIONT_Cia402(-p 1)` 的实际 PDO mapping 通过 SDO 读取如下：

```text
0x1600:00 = 0x05
0x1600:01 = 0x60400010
0x1600:02 = 0x607A0020
0x1600:03 = 0x60FF0020
0x1600:04 = 0x60600008
0x1600:05 = 0x00000008
0x1600:06/07/08 = Subindex does not exist

0x1A00:00 = 0x05
0x1A00:01 = 0x60410010
0x1A00:02 = 0x60640020
0x1A00:03 = 0x606C0020
0x1A00:04 = 0x60610008
0x1A00:05 = 0x00000008
0x1A00:06/07 = Subindex does not exist
```

因此当前实物的 `0x1600/0x1A00` 是短 PDO：Rx 12 byte，Tx 12 byte。客户日志中的配置是 Rx 20 byte、Tx 16 byte：

```text
0x1600: 6040/16, 607A/32, 60FF/32, 6081/32, 6071/16, 60B2/16, 6060/8, 6098/8
0x1A00: 603F/16, 6041/16, 606C/32, 6064/32, 6077/16, 6061/8, 6061/8
```

这解释了为什么临时 `union_dc_op` 写客户日志同类配置时进入不了 SAFEOP：主站按 20/16 byte 配置 SM2/SM3，但当前从站应用实际生成的过程数据尺寸是 12/12 byte，SSC 在 `StartInputHandler/APPL_GenerateMapping` 阶段会判定输入配置不匹配，IgH 收到：

```text
AL status 0x001E: Invalid input configuration
```

### 固件/对象字典版本差异

当前 Pi 实物读到：

```text
0x6502 = 0x00000385
0xF030:01 = 0x00119800
0xF050:01 = 0x00119800
0xF010:01 = 0x00000002
```

其中 `0x6502=0x385` 和之前 FoE 记录里曾验证的 `0x3A5` 固件状态不同，说明这次被测设备当前运行的不是预期的扩展 PDO/更新后应用状态。

本工程当前 `SSC/Src/cia402appl.h` 中 `TCiA402PDO1600`、`TCiA402PDO1A00` 也能看到扩展字段被注释掉：

```text
0x1600 中 0x6081、0x6071、0x60B2、0x6098 被注释
0x1A00 中 0x603F、0x6077 被注释
```

### 差异结论

当前 Pi 实物和客户日志的核心差异不是主站退出恢复时序，而是 PDO/固件配置本身不同：

| 项目 | 客户日志 | Pi 当前实物 |
| --- | --- | --- |
| IgH 版本 | 1.5.3 | 1.6.9 unknown |
| `0x1600` | 8 项，20 byte | 5 项，12 byte |
| `0x1A00` | 7 项，16 byte | 5 项，12 byte |
| `0x6502` | 未在客户日志中确认 | `0x00000385` |
| DC | `AssignActivate 0x0300`，能进 SAFEOP | 同类 DC 配置下被 `0x001E` 拒绝在 PREOP |

所以前面使用长 PDO 的 `/tmp/union_dc_op` 测试不能作为“当前版本无法进 OP”的有效复现；它本质上是测试程序配置错误，主站配置和当前 SSC 定义不一致。

### 隔离验证：短 PDO + DC

为确认问题是否由 DC 本身引起，临时编译 `/tmp/union_short_dc_op`，保留 DC 配置：

```text
AssignActivate = 0x0300
cycle = 4000000 ns
shift = 600000 ns
0x1C32:01 = 2
0x1C33:01 = 2
```

但 PDO 改为当前实物实际支持的短 mapping：

```text
0x1600: 6040/16, 607A/32, 60FF/32, 6060/8, gap/8
0x1A00: 6041/16, 6064/32, 606C/32, 6061/8, gap/8
```

测试结果可以进入 OP：

```text
[251] m_al=0x0a wc=3/2 union_al=0x08 op=1 sw=0x1221 pos=0 vel=0 mode=0
...
EtherCAT DEBUG 0-1: SM2: Addr 0x1100, Size  12, Ctrl 0x64, En 1
EtherCAT DEBUG 0-1: SM3: Addr 0x1400, Size  12, Ctrl 0x20, En 1
EtherCAT DEBUG 0-1: Setting DC cycle times to 4000000 / 0.
EtherCAT DEBUG 0-1: Setting DC AssignActivate to 0x0300.
EtherCAT DEBUG 0-1: Now in SAFEOP.
EtherCAT 0: Domain 0: Working counter changed to 3/3.
EtherCAT DEBUG 0-1: Now in OP. Finished configuration.
```

隔离结论：当前 Pi 实物上 DC 配置本身可用；`0x001E Invalid input configuration` 是长 PDO 配置与当前从站实际对象字典/过程数据结构不匹配导致的。

### 当前版本有效结论

按第一性原则，只看当前 SSC 从站定义和主站读取结果：

| 项目 | SSC 当前定义 | Pi 主站读取 | 是否一致 |
| --- | --- | --- | --- |
| `0x1600` | 5 项，12 byte | 5 项，12 byte | 一致 |
| `0x1A00` | 5 项，12 byte | 5 项，12 byte | 一致 |
| DC `0x0300/4ms` | 支持 | 可进 OP | 一致 |

因此，本次“长 PDO + DC 进不了 OP”的根因已经确认：测试程序错误地使用了非当前版本 PDO 尺寸，导致 SM3 input size mismatch，从站返回 `0x001E Invalid input configuration`。

下一步应使用当前版本正确配置继续排查真正的恢复问题：

```text
0x1600: 6040/16, 607A/32, 60FF/32, 6060/8, gap/8
0x1A00: 6041/16, 6064/32, 606C/32, 6061/8, gap/8
DC: AssignActivate 0x0300, cycle 4ms, shift 600us
```

## 2026-06-09 正确配置 warm restart 压力测试

测试程序：`/tmp/union_short_dc_op`

配置：

```text
0x1600: 6040/16, 607A/32, 60FF/32, 6060/8, gap/8
0x1A00: 6041/16, 6064/32, 606C/32, 6061/8, gap/8
DC: AssignActivate 0x0300, cycle 4ms, shift 600us
0x1C32:01 = 2
0x1C33:01 = 2
```

测试方法：

```text
5 次正常退出：
timeout -s INT 6s /tmp/union_short_dc_op

5 次异常退出：
timeout -s KILL 6s /tmp/union_short_dc_op
```

每次均保持从站不断电，退出后立即检查状态，再继续下一次启动。

结果：10 次启动均能进入 OP，未复现 `Timeout while setting state OP`。

典型启动日志：

```text
EtherCAT DEBUG 0-1: SM2: Addr 0x1100, Size  12, Ctrl 0x64, En 1
EtherCAT DEBUG 0-1: SM3: Addr 0x1400, Size  12, Ctrl 0x20, En 1
EtherCAT DEBUG 0-1: Setting DC cycle times to 4000000 / 0.
EtherCAT DEBUG 0-1: Setting DC AssignActivate to 0x0300.
EtherCAT DEBUG 0-1: Now in SAFEOP.
EtherCAT 0: Domain 0: Working counter changed to 3/3.
EtherCAT DEBUG 0-1: Now in OP. Finished configuration.
```

程序侧状态：

```text
[251] m_al=0x0a wc=3/2 union_al=0x08 op=1 sw=0x1221 pos=0 vel=0 mode=0
```

退出后读寄存器：

```text
0x0130: 0x0002
0x0134: 0x0000
```

观察到的退出过程现象：

```text
EtherCAT DEBUG 0-1: OP -> SAFEOP + ERROR.
EtherCAT ERROR 0-1: AL status message 0x001A: "Synchronization error".
EtherCAT DEBUG 0-1: Changing state from SAFEOP to PREOP (forced).
```

该现象出现在主站应用停止周期同步时，随后 IgH 会强制拉回 PREOP；下一轮启动仍正常进入 OP。因此当前测试未证明这是恢复失败根因，只能说明主站停止时从站会因 DC/SM 同步中断短暂报 `0x001A`。

原始日志：

```text
/tmp/preop_short_dc_restart_20260609_135351.log
```

## 2026-06-09 第三个设备 ZeroErr 对比测试

测试目的：对比总线上第三个设备 `ZeroErr Driver` 在相同“主站退出、从站不断电、再次启动进 OP”的场景下的表现，用于区分退出阶段的同步错误和下一次 OP 进入失败是否为同一问题。

设备信息：

```text
位置：0:2
名称：ZeroErr Driver
Vendor ID：0x5a65726f
Product Code：0x00029252
Revision：0x00000001
DC：支持，64 bit
CoE PDO Assign：支持
CoE PDO Configuration：支持
```

主站读取到的 PDO：

```text
SM2 / 0x1600 / 10 byte:
  0x607A:00 / 32 bit
  0x60FE:00 / 32 bit
  0x6040:00 / 16 bit

SM3 / 0x1A00 / 10 byte:
  0x6064:00 / 32 bit
  0x60FD:00 / 32 bit
  0x6041:00 / 16 bit
```

测试程序：`/tmp/zero_dc_op`

测试配置：

```text
RxPDO 0x1600: 607A/32, 60FE/32, 6040/16
TxPDO 0x1A00: 6064/32, 60FD/32, 6041/16
DC: AssignActivate 0x0300, cycle 4ms, shift 600us
```

测试方法：

```text
3 次正常退出：
timeout -s INT 6s /tmp/zero_dc_op

3 次异常退出：
timeout -s KILL 6s /tmp/zero_dc_op
```

结果：6 次启动均能进入 OP，未复现 `Timeout while setting state OP`。

典型启动日志：

```text
EtherCAT DEBUG 0-2: SM2: Addr 0x1000, Size  10, Ctrl 0x64, En 1
EtherCAT DEBUG 0-2: SM3: Addr 0x1080, Size  10, Ctrl 0x20, En 1
EtherCAT DEBUG 0-2: Setting DC cycle times to 4000000 / 0.
EtherCAT DEBUG 0-2: Setting DC AssignActivate to 0x0300.
EtherCAT DEBUG 0-2: Now in SAFEOP.
EtherCAT 0: Domain 0: Working counter changed to 3/3.
EtherCAT DEBUG 0-2: Now in OP. Finished configuration.
```

程序侧状态：

```text
zero_al=0x08 op=1 sw=0x1250
```

退出阶段同样可能出现：

```text
EtherCAT DEBUG 0-2: OP -> SAFEOP + ERROR.
EtherCAT ERROR 0-2: AL status message 0x001A: "Synchronization error".
EtherCAT DEBUG 0-2: Changing state from SAFEOP to PREOP (forced).
```

对比结论：

1. `0x001A Synchronization error` 在 ZeroErr 上也会出现，说明它更像是主站应用退出后周期同步中断导致的退出阶段现象，不是 UNIONT_Cia402 独有问题。
2. ZeroErr 出现过退出阶段 `0x001A` 后，下一次启动仍可正常进入 OP；因此仅凭退出阶段 `0x001A` 不能证明会导致 `SAFEOP -> OP timeout`。
3. 当前 UNIONT_Cia402 使用与 SSC 定义一致的短 PDO + DC 配置时，和 ZeroErr 一样可以多次 warm restart 进入 OP；目前 Pi 实物测试未复现客户描述的“主站退出、模组不断电、再次 PREOP 到 OP timeout”。
4. 下一步如果要继续定位真正无法进入 OP 的原因，应重点抓 `SAFEOP -> OP` 期间从站内部同步条件是否满足，例如 `bDcRunning`、`bEcatFirstOutputsReceived`、`bSmSyncSequenceValid`、`i16WaitForPllRunningCnt`，以及首帧输出 PDO / WKC 是否到达。

原始日志：

```text
/tmp/preop_zero_dc_restart_20260609_140223.log
```

## 2026-06-09 ZeroErr 与 UNIONT_Cia402 调换连接顺序后的复测

测试背景：将 `ZeroErr Driver` 与 `UNIONT_Cia402` 在总线上的连接顺序调换后重新测试 ZeroErr。

调换后的拓扑：

```text
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  ZeroErr Driver
2  0:2  PREOP  +  UNIONT_Cia402
```

ZeroErr 主站读取到的 PDO 未变化：

```text
SM2 / 0x1600 / 10 byte:
  0x607A:00 / 32 bit
  0x60FE:00 / 32 bit
  0x6040:00 / 16 bit

SM3 / 0x1A00 / 10 byte:
  0x6064:00 / 32 bit
  0x60FD:00 / 32 bit
  0x6041:00 / 16 bit
```

由于 ZeroErr 位置由 `0:2` 变为 `0:1`，测试程序由原 `/tmp/zero_dc_op` 复制并仅修改位置号，生成：

```text
/tmp/zero_dc_op_pos1
```

测试配置：

```text
RxPDO 0x1600: 607A/32, 60FE/32, 6040/16
TxPDO 0x1A00: 6064/32, 60FD/32, 6041/16
DC: AssignActivate 0x0300, cycle 4ms, shift 600us
```

短窗口测试：

```text
3 次正常退出：
timeout -s INT 6s /tmp/zero_dc_op_pos1

3 次异常退出：
timeout -s KILL 6s /tmp/zero_dc_op_pos1
```

观察结果：

1. 部分轮次可在 6 秒内进入 OP，程序侧状态为：

```text
m_al=0x0a wc=3/2 zero_al=0x08 op=1 sw=0x1250
```

2. 部分轮次在 6 秒窗口内仍显示：

```text
m_al=0x02 wc=0/0 zero_al=0x02 op=0
```

该现象表示当时还停在 PREOP，并非已经到 SAFEOP 后 OP 超时。

长窗口确认测试：

```text
timeout -s INT 20s /tmp/zero_dc_op_pos1
```

长窗口结果：ZeroErr 最终进入 OP。

程序侧典型输出：

```text
[1251] m_al=0x02 wc=0/0 zero_al=0x02 op=0
[1501] m_al=0x0a wc=3/2 zero_al=0x08 op=1 sw=0x1250
```

内核典型日志：

```text
EtherCAT WARNING 0-1: Slave did not sync after 5000 ms.
EtherCAT DEBUG 0-1: Setting DC AssignActivate to 0x0300.
EtherCAT DEBUG 0-1: Now in SAFEOP.
EtherCAT 0: Domain 0: Working counter changed to 3/3.
EtherCAT DEBUG 0-1: Now in OP. Finished configuration.
```

对比结论：

1. 调换顺序后，ZeroErr 确实出现了 DC 同步等待时间变长的现象，内核报 `Slave did not sync after 5000 ms`。
2. 该现象仍不同于客户日志中的 `Timeout while setting state OP`：本次 ZeroErr 是长时间停在 PREOP/DC sync 阶段，随后仍能进入 SAFEOP 和 OP。
3. 当前没有在 ZeroErr 上复现 `SAFEOP -> OP timeout`。
4. 这个结果提示总线顺序/DC 参考时钟/传播延迟会影响进入 OP 前的 DC 同步时间；但目前观察到 IgH 超过 5 秒同步等待后仍继续配置并成功进入 OP。

原始日志：

```text
/tmp/preop_zero_pos1_restart_20260609_143113.log
/tmp/preop_zero_pos1_long_20260609_143455.log
```
