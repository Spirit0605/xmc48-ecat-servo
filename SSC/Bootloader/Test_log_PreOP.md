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

## 2026-06-17 特定上游从站接入后 DC 模式 warm restart 卡 SAFEOP_ERROR

### 现场现象

现场反馈：动态 PDO mapping 能力位问题已解决后，仍存在另一个 warm restart 问题。该问题具有以下触发特征：

| 条件 | 现象 |
| --- | --- |
| SM 模式 | 不会出现该问题 |
| DC 模式 | 具备触发条件 |
| 总线中未插入珞石关节电机从站 | 不报该错误 |
| 在本设备前级串入珞石关节电机 EtherCAT 从站 | 主站重新启动后，本设备可能卡入 `SAFEOP + ERROR` |
| 其他厂家设备遇到类似现象 | 重启几次后可能恢复 |
| 本设备 | 重启多次仍不易恢复 |

IgH 现场日志片段：

```text
Jun 17 11:34:38 SRC5000x86 kernel: EtherCAT 0: Slave states on main device: INIT, PREOP, SAFEOP + ERROR.
Jun 17 11:34:38 SRC5000x86 kernel: EtherCAT ERROR 0-2: AL status message 0x0011: "Invalid requested state change".
Jun 17 11:34:38 SRC5000x86 kernel: EtherCAT 0-2: Acknowledged state INIT.
Jun 17 11:34:42 SRC5000x86 kernel: EtherCAT 0: Domain 0: Working counter changed to 3/6.
Jun 17 11:34:47 SRC5000x86 kernel: EtherCAT ERROR 0-2: Timeout while setting state OP.
Jun 17 11:34:47 SRC5000x86 kernel: EtherCAT ERROR 0-4: AL status message 0x001B: "Sync manager watchdog".
Jun 17 11:34:47 SRC5000x86 kernel: EtherCAT 0: Domain 0: Working counter changed to 5/6.
Jun 17 11:34:47 SRC5000x86 kernel: EtherCAT 0-4: Acknowledged state SAFEOP.
Jun 17 11:34:48 SRC5000x86 kernel: EtherCAT 0: Domain 0: 2 working counter changes - now 5/6.
```

### 日志判断

本次关键 AL status 是：

| 从站 | AL status | 含义 | 判断 |
| --- | --- | --- | --- |
| `0-2` | `0x0011 Invalid requested state change` | 主站请求了当前状态下不合法的状态切换 | 更像是重启/恢复流程中的状态请求顺序问题，不是最终卡住的核心原因 |
| `0-4` | `0x001B Sync manager watchdog` | SyncManager 过程数据 watchdog | 是本次 `SAFEOP + ERROR` 的核心错误 |

同时，Domain working counter 从 `3/6` 变化到 `5/6`，没有达到期望 `6/6`。这说明主站 cyclic PDO datagram 没有被所有参与 domain 的从站完整确认。只要 WKC 不满，DC 模式下从站就可能因为 output PDO 没有稳定到达而触发 SM watchdog。

### 与 SSC 代码路径的对应关系

本工程当前相关配置：

| 配置 | 当前值 | 影响 |
| --- | --- | --- |
| `DC_SUPPORTED` | `1` | 支持 DC 模式 |
| `OP_PD_REQUIRED` | `1` | `SAFEOP -> OP` 需要有效 output process data |
| `ESC_SM_WD_SUPPORTED` | `1` | 使用 ESC SyncManager watchdog |
| `MIN_PD_CYCLE_TIME` | `0x1E848` | 约 125 us |
| `PD_OUTPUT_CALC_AND_COPY_TIME` | `0` | 未声明额外 output 处理时间 |
| `PD_INPUT_CALC_AND_COPY_TIME` | `0` | 未声明额外 input 处理时间 |

SSC 状态机中，DC 模式下 `SAFEOP -> OP` 超时会检查：

| 条件 | 返回 AL status |
| --- | --- |
| `bDcRunning == FALSE` | `0x002D No sync error` |
| `bEcatFirstOutputsReceived == FALSE && nPdOutputSize > 0` | `0x001B Sync manager watchdog` |
| `bSmSyncSequenceValid == FALSE` | `0x001A Synchronization error` |

现场报 `0x001B`，因此更接近：

```text
Sync0/DC 已经开始或至少不是第一失败点
但是从站没有在要求窗口内收到有效 output PDO
=> bEcatFirstOutputsReceived 未置位
=> SAFEOP -> OP 超时后报 Sync manager watchdog
```

### 问题起因推测

当前最可能的链路：

```text
珞石关节电机从站插入到本设备前级
-> IgH DC reference clock、传播延迟补偿、Sync0 相位或 cyclic datagram 时序发生变化
-> 主站 warm restart 后，请求 OP 时 cyclic output PDO 尚未对所有从站稳定
-> Domain WKC 只有 3/6 或 5/6，而不是 6/6
-> 本设备在 DC + OP_PD_REQUIRED + ESC SM watchdog 条件下判定未收到有效 outputs
-> 从站返回 0x001B Sync manager watchdog
-> 卡在 SAFEOP + ERROR
```

该问题不是动态 PDO mapping 能力位问题。动态 PDO 问题通常表现为 IgH 打印 `Slave does not support changing the PDO mapping` 或 `0x001E Invalid input configuration`；本次核心错误是 `0x001B`。

### 为什么其他厂家设备可能重启几次能恢复

推测其他厂家设备在相同扰动下具备更宽松的状态机或 watchdog 策略：

| 差异点 | 本设备当前倾向 | 其他厂家可能行为 | 结果差异 |
| --- | --- | --- | --- |
| `SAFEOP -> OP` 对 output PDO 的要求 | `OP_PD_REQUIRED=1`，必须先收到有效 output PDO | 允许未收到 first output 时先进入 OP，或进入 OP 后再等待 PDO | 其他设备更容易恢复 |
| SM watchdog 启动时机 | 使用 ESC SM watchdog，较严格 | watchdog 启动更晚、时间更长、或仅 OP 稳定后启用 | 其他设备对主站重启窗口更宽容 |
| DC/Sync sequence 容错 | SSC 默认检查 `bDcRunning`、`bSmSyncSequenceValid`、`bEcatFirstOutputsReceived` | DC PLL/Sync sequence 容错窗口更长 | 上游 DC 抖动时其他设备不一定马上报错 |
| AL error 恢复 | 依赖主站 ACK error + 正确状态流转 + 重新收到有效 PDO | 可能在 INIT/SAFEOP ACK 后内部清理更彻底 | 其他设备多试几次可能恢复 |
| output PDO 尺寸 | 有 RxPDO，`nPdOutputSize > 0`，watchdog 条件生效 | 某些设备 RxPDO 为空或 watchdog 逻辑不同 | 本设备更容易触发 `0x001B` |

### 建议解决方案

#### 主站侧优先方案

优先在 IgH 主站侧修正 warm restart 流程。目标是在请求 OP 前，确保全链路 DC 和 cyclic PDO 已稳定。

| 措施 | 目的 |
| --- | --- |
| 显式选择稳定的 DC reference clock | 避免插入珞石关节电机从站后 IgH 自动选择新的、不稳定的 reference clock |
| 主站重启时先 ACK error，再统一拉 INIT/PREOP/SAFEOP | 避免部分从站仍在 `SAFEOP + ERROR` 时直接请求 OP |
| 请求 OP 前先启动 cyclic task 并持续发送 output PDO | 确保 `bEcatFirstOutputsReceived` 可以置位 |
| 等待 Domain WKC 达到期望值，例如 `6/6` 后再请求 OP | 避免 WKC `3/6`、`5/6` 时强行进 OP |
| 检查 DC sync 等待时间和 OP timeout | 避免主站 5 秒左右先超时，而从站/ESI 配置允许更长等待 |
| 对比插入前后的 `ethercat slaves -v` | 确认 reference clock、AssignActivate、Sync0 cycle/shift、拓扑位置是否变化 |

推荐状态恢复流程：

```text
1. master release / app stop 时，不直接依赖进程退出后的隐式处理
2. 对所有从站 ACK error
3. states INIT
4. 重新配置 PDO/DC/domain
5. states PREOP
6. states SAFEOP
7. cyclic task 开始稳定发送 output PDO
8. 确认 WKC == expected
9. states OP
```

现场建议采集：

```bash
sudo ethercat slaves -v
sudo ethercat reg_read -p 4 -t uint16 0x0130
sudo ethercat reg_read -p 4 -t uint16 0x0134
sudo ethercat reg_read -p 4 -t uint16 0x0440
```

其中 `0x0134=0x001B` 可确认 SM watchdog；`0x0440` 可辅助判断 ESC process data watchdog 状态。

#### 从站侧可选缓解方案

如果主站侧无法完全保证 OP 前 outputs 已稳定，可以考虑从站侧增加容错，但需要评估安全影响。

| 方案 | 改动 | 优点 | 风险 |
| --- | --- | --- | --- |
| 放宽 OP 进入条件 | 将 `OP_PD_REQUIRED` 从 `1` 改为 `0` 做 A/B 验证 | 可验证是否由 first output 要求过严导致；可能提升 warm restart 成功率 | 可能在未收到有效 outputs 时进入 OP，需要应用层确保输出安全 |
| 延迟启用 output watchdog | 在应用确认首帧 outputs 或 OP 稳定后再严格 watchdog | 提高主站重启窗口容错 | 偏离 SSC 默认严格行为，需要仔细测试 |
| 拉长/调整 watchdog 或 OP 超时 | 主站和 ESI/SSC 超时保持一致 | 给 DC/PLL/first output 更多时间 | 不能解决 WKC 长期不满，只能缓解短暂抖动 |
| 增加调试计数输出 | 记录 `bDcRunning`、`bEcatFirstOutputsReceived`、`bSmSyncSequenceValid`、`i16WaitForPllRunningCnt` | 能直接定位卡在 DC、first output 还是 sync sequence | 需要临时固件或调试接口 |
| INIT/ACK 时更彻底清状态 | 确认 watchdog、first output、DC sequence 标志在状态回退时清理 | 改善多次重启后的恢复能力 | 需要确认不会掩盖真实同步故障 |

建议第一步只做 A/B 实验：

```c
#define OP_PD_REQUIRED 0
```

如果该实验能显著改善 warm restart 恢复，则可确认差异点主要在“进 OP 前必须收到 first output”的严格策略。最终量产是否采用该策略，需要结合伺服输出安全要求决定。

### 2026-06-17 参数 A/B 测试：修改 OP_PD_REQUIRED 与 SAFEOP2OPTIMEOUT

#### 测试目的

在确认动态 PDO mapping 能力位问题已解决后，继续验证 `SAFEOP -> OP` 卡住是否由 SSC 状态机参数过严导致。重点验证：

| 参数 | 验证目的 |
| --- | --- |
| `OP_PD_REQUIRED` | 判断是否因为进入 OP 前强制要求收到 first output PDO，导致 `0x001B Sync manager watchdog` |
| `SAFEOP2OPTIMEOUT` | 判断从站侧 SafeOP 到 OP 的等待时间是否过短，导致主站 warm restart 后未等到 DC/输出稳定 |

#### 实验过程

生成一版测试固件，修改内容为：

```text
OP_PD_REQUIRED: 1 -> 0
SAFEOP2OPTIMEOUT: 增大到 0x4650，即 18000 ms
```

保持现场故障拓扑不变：

```text
主站 -> 珞石关节电机从站 -> 本设备 -> 后级从站
```

主站仍使用 DC 模式，复现方式为：

```text
第一次进入 OP 成功
停止/重启 IgH 主站
观察本设备是否能再次进入 OP
```

#### 实验现象 1：修改后仍会 OP timeout，但 0x001B 不再稳定出现

修改参数后的其中一次日志：

```text
EtherCAT: Requesting master 0...
EtherCAT: Successfully requested master 0.
EtherCAT 0: Domain0: Logical address 0x00000000, 24 byte, expected working counter 3.
EtherCAT 0:   Datagram domain0-0-main: Logical offset 0x00000000, 24 byte, type LRW.
EtherCAT 0: Starting EtherCAT-OP thread.
EtherCAT WARNING 0: 1 datagram UNMATCHED!
EtherCAT ERROR 0-2: AL status message 0x0011: "Invalid requested state change".
EtherCAT 0-2: Acknowledged state INIT.
EtherCAT WARNING 0-2: Slave did not sync after 5000 ms.
EtherCAT 0: Domain 0: Working counter changed to 3/3.
EtherCAT ERROR 0-2: Timeout while setting state OP.
EtherCAT 0: Slave states on main device: PREOP, SAFEOP.
```

观察点：

| 现象 | 解释 |
| --- | --- |
| `Domain WKC = 3/3` | 该轮次 PDO datagram 已经达到期望 WKC，不再是 `3/6` 或 `5/6` |
| 未打印 `0x001B Sync manager watchdog` | `OP_PD_REQUIRED=0` 可能绕过了 first output watchdog 分支 |
| 打印 `Slave did not sync after 5000 ms` | 卡点转向 DC sync / reference clock / Sync0 同步等待 |
| 仍然 `Timeout while setting state OP` | 修改参数未能解决最终无法进入 OP 的问题 |

#### 实验现象 2：回到修改前参数后，仍复现同类 OP timeout

将测试条件回到修改 `OP_PD_REQUIRED` 和 `SAFEOP2OPTIMEOUT` 之前后，现场仍复现：

```text
EtherCAT: Requesting master 0...
EtherCAT: Successfully requested master 0.
EtherCAT 0: Domain0: Logical address 0x00000000, 24 byte, expected working counter 3.
EtherCAT 0: Starting EtherCAT-OP thread.
EtherCAT WARNING 0: 1 datagram UNMATCHED!
EtherCAT 0: Domain 0: Working counter changed to 3/3.
EtherCAT ERROR 0-2: Timeout while setting state OP.
EtherCAT 0: Slave states on main device: PREOP, SAFEOP.
EtherCAT 0: Slave states on main device: PREOP, SAFEOP + ERROR.
```

此时尝试读取问题位置寄存器：

```bash
sudo timeout 3s ethercat reg_read -p 2 0x0134 2
sudo timeout 3s ethercat reg_read -p 2 0x0130 6
```

曾出现：

```text
Failed to read register: Input/output error
```

或无输出。

#### 实验结果

| 验证项 | 结果 |
| --- | --- |
| `OP_PD_REQUIRED=0` 是否彻底解决问题 | 否，仍可能 OP timeout |
| `SAFEOP2OPTIMEOUT` 增大是否彻底解决问题 | 否，IgH 侧仍约 5 秒报 `Timeout while setting state OP` |
| 问题是否完全由 first output watchdog 导致 | 否，后续出现 DC sync 等待和寄存器不可读现象 |
| 问题是否完全由从站侧 SafeOP->OP timeout 太短导致 | 否，主站侧 5 秒 timeout 更明显 |
| 当前更应关注方向 | DC reference / Sync0 / 相邻端口链路状态 / PHY 转发状态 |

#### 阶段结论

该 A/B 测试说明：

```text
OP_PD_REQUIRED 和 SAFEOP2OPTIMEOUT 会影响报错分支和等待窗口，
但不是该问题的最终根因。
```

修改 `OP_PD_REQUIRED=0` 后，`0x001B Sync manager watchdog` 不再稳定出现，说明 first output 条件确实参与过故障表现；但最终仍会出现 OP timeout、DC sync 等待或寄存器读取失败。因此根因更可能在 DC warm restart 后的参考时钟、Sync0 同步、主站状态流转，或珞石下游端口与本设备上游端口之间的链路/转发状态。

### 2026-06-17 补充实验：触发后寄存器不可读，插拔网线后恢复

#### 补充现象

现场进一步确认：

| 条件/操作 | 结果 |
| --- | --- |
| 珞石关节电机从站接在本设备前一级 | 第一次可成功进入 OP |
| 第一次 OP 后重启 IgH 主站 | 无论主站如何重启，本设备都不能再进入 OP，稳定卡入 `SAFEOP + ERROR` |
| 珞石关节电机从站接在本设备后面 | 不触发该问题 |
| 本设备重新上电 | 恢复，可重新稳定进入 OP |
| 将珞石关节电机从站换到其他位置 | 恢复 |
| 将本设备换到其他位置 | 恢复 |
| 故障触发后直接读本设备 ESC 寄存器 | 读取失败或无返回 |
| 故障触发后重新插拔网线 | ESC 寄存器重新可读 |

该现象说明问题具有很强的相邻拓扑依赖性，尤其依赖：

```text
珞石关节电机从站的下游端口 -> 本设备的上游端口
```

#### 实验过程

故障触发后，尝试在不断电条件下读取各从站 ESC 寄存器：

```bash
for p in 0 1 2 3 4; do
    echo "==== p$p ===="
    sudo timeout 2s ethercat reg_read -p $p 0x0110 2 || echo "DL status failed"
    sudo timeout 2s ethercat reg_read -p $p 0x0130 2 || echo "AL status failed"
    sudo timeout 2s ethercat reg_read -p $p 0x0134 2 || echo "AL code failed"
    sudo timeout 2s ethercat reg_read -p $p 0x0800 32 || echo "SM0 failed"
    sudo timeout 2s ethercat reg_read -p $p 0x0810 32 || echo "SM1 failed"
    sudo timeout 2s ethercat reg_read -p $p 0x0820 32 || echo "SM2 failed"
    sudo timeout 2s ethercat reg_read -p $p 0x0830 32 || echo "SM3 failed"
    sudo timeout 2s ethercat reg_read -p $p 0x0980 8 || echo "DC failed"
    sudo timeout 2s ethercat reg_read -p $p 0x0440 2 || echo "PD watchdog failed"
done
```

触发后直接读取本设备寄存器时，曾出现：

```text
Failed to read register: Input/output error
```

或读取无返回。重新插拔相关网线后，再执行上述读取命令，寄存器可恢复访问。

#### 实验结果

重新插拔网线恢复访问后，多个从站读到的 AL 状态均回到 PREOP 且 AL code 为 0：

| 从站位置 | `0x0130` AL status | `0x0134` AL code | 说明 |
| --- | --- | --- | --- |
| `p0` | `0x0002` | `0x0000` | PREOP，无 AL error |
| `p1` | `0x0002` | `0x0000` | PREOP，无 AL error |
| `p2` | `0x0002` | `0x0000` | PREOP，无 AL error |
| `p3` | `0x0002` | `0x0000` | PREOP，无 AL error |
| `p4` | `0x0002` | `0x0000` | PREOP，无 AL error |

注意：重新插拔网线本身会触发 PHY/link 重新建立，也会改变 ESC/DL 层状态。因此插拔后读到的 `0x0134=0x0000` 不能代表故障瞬间没有 AL error，只能说明链路恢复后从站已回到可访问、无 AL error 的状态。

#### 推测更新

该补充实验把问题优先级从 `OP_PD_REQUIRED`、`SAFEOP2OPTIMEOUT`、PDO/EEPROM 配置继续往下压到链路层/端口层：

```text
珞石关节电机从站接在本设备前一级
-> 第一次 OP 成功，说明基本 PDO、EEPROM、DC 配置并非一开始就错误
-> 主站 warm restart 后，珞石下游端口与本设备上游端口之间进入异常链路/转发状态
-> IgH 后续帧不能稳定到达本设备，或返回帧不能稳定经过珞石回到主站
-> 主站表现为 OP timeout / SAFEOP + ERROR / 寄存器读取失败
-> 插拔网线后 PHY/link 重新协商，寄存器重新可读，状态恢复
```

因此，当前更可能的根因不再是单一从站应用层状态机参数，而是以下方向之一：

| 方向 | 推测 |
| --- | --- |
| PHY/link 兼容性 | 珞石下游端口和本设备上游 PHY 在 DC warm restart 后进入异常 link 状态 |
| EtherCAT 端口转发 | 珞石从站在主站重启后对下游端口的转发状态异常，导致后级寄存器访问失败 |
| DC warm restart 时序 | DC 模式下主站停止/重启造成前级从站端口、参考时钟或传播延迟状态异常 |
| 本设备恢复策略 | 本设备没有在该异常链路状态下主动复位 PHY/ESC，只能靠断电、换位置或插拔网线恢复 |
| 相邻拓扑触发 | 珞石放在后级不触发，说明问题主要发生在“珞石下游端口 -> 本设备上游端口”这一段 |

#### 后续验证建议

为了进一步确认是相邻链路问题还是本设备内部状态残留，建议继续做以下实验：

| 实验 | 目的 |
| --- | --- |
| 故障后只插拔“珞石 -> 本设备”的网线 | 如果恢复，基本坐实相邻端口/PHY/link 问题 |
| 故障后只插拔“主站 -> 珞石”或珞石上游线 | 判断珞石整体转发状态是否被重置后恢复 |
| 故障后只插拔“本设备 -> 后级”的线 | 如果无效，说明问题集中在本设备上游方向 |
| 珞石在前但禁用珞石 DC，仅本设备使用 DC | 判断是否珞石 DC 参与触发 |
| 珞石在前但固定 DC reference clock 不选珞石 | 判断是否 IgH 自动选择参考时钟导致 |
| 珞石在前但不让珞石进入 OP，只配置本设备 | 判断是否珞石进入 OP 后端口行为触发 |
| 故障后执行 `ethercat rescan` | 若仍不能恢复，说明需要 PHY/link reset 级别恢复 |
| 本设备固件增加 UART/LED/对象字典诊断 | 在主站读不到寄存器时，仍能记录本地 ESC DL、AL、SM、DC、PHY 状态 |

固件侧可考虑的临时验证方向：

```text
检测到长时间无有效 EtherCAT 帧、link 异常、DC/SM watchdog 异常或 OP 后主站消失
-> 尝试复位本设备 PHY
-> 或复位 EtherCAT ESC/PDI 相关状态
-> 必要时触发 MCU soft reset
```

该方向的依据是：物理插拔网线可以恢复，而软件上最接近插拔效果的是 PHY/link reset 或 ESC/DL reset。

### 当前结论

本次问题的当前判断：

| 项目 | 结论 |
| --- | --- |
| 是否动态 PDO mapping 问题 | 否 |
| 直接 AL status | `0x001B Sync manager watchdog` |
| 触发条件 | DC 模式 + 前级插入珞石关节电机从站 + 主站 warm restart；SM 模式不触发，未插入珞石关节电机从站时不报该错误 |
| 上游信号 | Domain WKC 不满，`3/6` 或 `5/6` |
| 最可能根因 | 插入上游从站后 DC/传播延迟/参考时钟/周期 PDO 时序变化，导致本设备未在 OP 请求窗口内收到有效 output PDO |
| 本设备与其他厂家差异 | 本设备使用 SSC 严格路径：`OP_PD_REQUIRED=1`、ESC SM watchdog、DC sequence/first output 检查严格 |
| 优先解决方向 | 主站侧固定 DC reference、OP 前稳定 cyclic outputs、等待 WKC 满值、规范 ACK/INIT/PREOP/SAFEOP/OP 流程 |
| 从站侧验证方向 | 临时 `OP_PD_REQUIRED=0` 做 A/B；必要时延迟 watchdog 或增加 DC/first output 调试信息 |

后续补充实验表明，触发后本设备寄存器可能不可读，重新插拔网线后恢复。因此当前还需要把“相邻端口/PHY/link 转发状态异常”作为更高优先级方向排查；`OP_PD_REQUIRED` 和 `SAFEOP2OPTIMEOUT` 不是最终根因。

## 2026-06-17 其他待处理问题记录

当前待处理问题包括以下几类，需要后续分别排查和实现。

| 编号 | 问题 | 当前现象/需求 | 初步判断 | 后续方向 |
| --- | --- | --- | --- | --- |
| 1 | 珞石关节电机前置导致本设备无法再次进入 OP | 珞石关节电机从站接在本设备前一级时，第一次可进入 OP；主站 warm restart 后本设备稳定卡入 `SAFEOP + ERROR` 或 OP timeout，触发后本设备寄存器可能不可读；插拔网线、重上电或调整拓扑后恢复 | 当前更像相邻端口/PHY/link 转发状态异常，而不是 EEPROM、PDO、`OP_PD_REQUIRED` 或 `SAFEOP2OPTIMEOUT` 单点问题 | 继续做分段插拔、固定 DC reference、禁用/隔离珞石 DC、故障后 `rescan`、本设备本地 PHY/ESC 诊断；必要时验证 PHY/link reset 或 ESC/DL reset 恢复策略 |
| 2 | Vendor 对象调参未支持 | `0x2000~0x3FFF` 厂商对象目前未完整支持客户侧调参 | 需要和 Flash 参数保存/加载机制配合，否则 SDO 写入后无法可靠持久化 | 梳理 vendor object list，区分 RAM 即时参数、需掉电保存参数、只读诊断参数；实现 SDO 写入校验、应用层生效、Flash 保存和上电恢复 |
| 3 | 客户电机每圈卡 49 下 | 客户现场电机转动时每圈出现 49 次卡顿，次数刚好与减速器减速比相同；要求 `10 rpm` 低速下也能稳住转速 | 初步猜测电机侧每圈某些位置存在阻滞/力矩波动；由于次数等于减速比，也可能是电机侧一圈一次的问题经减速器映射到输出端 49 次 | 需要采集电机侧位置、输出侧位置、电流/力矩、速度波形；区分机械卡滞、齿槽/编码器误差、控制环补偿不足；控制侧可考虑摩擦/齿槽补偿、速度环/电流环参数优化，并以 `10 rpm` 稳速能力作为验收项 |
| 4 | 通信断联后的控制状态处理 | EtherCAT 通信断联或主站停止后，需要停止或重置控制状态 | 当前如果通信中断后控制状态未及时退出，可能存在安全和恢复风险 | 在 OP 退出、SM watchdog、link down、主站断联等路径中明确执行停止输出、清控制字/目标值、切换 CiA402 状态或触发安全停机；恢复通信时要求重新使能 |

### 珞石关节电机前置导致无法进入 OP 待验证要点

该问题目前是最高优先级的通信/链路类问题，和前文的详细实验记录对应。已知边界条件：

| 条件 | 结果 |
| --- | --- |
| SM 模式 | 不触发 |
| DC 模式 + 未插入珞石关节电机从站 | 不报该错误 |
| DC 模式 + 珞石关节电机从站接在本设备前一级 | 第一次 OP 成功后，主站 warm restart 会稳定复现本设备无法再次进入 OP |
| DC 模式 + 珞石关节电机从站接在本设备后级 | 不触发 |
| 故障触发后重启主站 | 不能恢复 |
| 故障触发后本设备重新上电 | 可恢复 |
| 故障触发后插拔相关网线 | 寄存器重新可读，可恢复 |
| 改 `OP_PD_REQUIRED` / `SAFEOP2OPTIMEOUT` | 不能彻底解决 |

当前判断：

```text
珞石下游端口与本设备上游端口在 DC warm restart 后可能进入异常 link/转发状态
-> IgH 对本设备 OP 状态切换超时
-> 触发后甚至无法稳定读取本设备 ESC 寄存器
-> 插拔网线触发 PHY/link 重新建立后恢复
```

后续应优先验证：

| 验证项 | 目的 |
| --- | --- |
| 只插拔“珞石 -> 本设备”的网线 | 判断是否该相邻链路直接导致 |
| 固定 DC reference clock，不选择珞石 | 判断是否参考时钟选择导致 |
| 珞石在前但禁用珞石 DC | 判断是否珞石 DC 参与导致 |
| 故障后执行 `ethercat rescan` | 判断主站重新扫描能否恢复，若不能则更接近 PHY/link reset 问题 |
| 本设备增加本地 UART/LED/对象字典诊断 | 在主站读不到寄存器时记录本地 PHY、DL status、AL status、SM、DC 状态 |
| 验证 PHY/link reset 或 ESC/DL reset | 模拟插拔网线效果，判断是否可软件恢复 |

### Vendor 对象调参待实现要点

`0x2000~0x3FFF` 厂商对象如果要支持客户调参，不能只增加对象字典条目，还需要完整闭环：

```text
SDO 写入
-> 参数范围/权限/状态检查
-> 写入 RAM 参数结构
-> 通知控制应用立即生效或等待重启生效
-> 按策略写入 Flash
-> 上电时从 Flash 加载并校验 CRC/版本
```

需要特别区分：

| 类型 | 行为 |
| --- | --- |
| 实时调试参数 | SDO 写入后立即生效，必要时不保存 Flash |
| 持久化参数 | SDO 写入后按对象或命令保存到 Flash |
| 通信/电机关键参数 | 需要状态限制，例如只允许 PREOP/SAFEOP 或伺服未使能时修改 |
| 诊断/状态对象 | 只读，不应写 Flash |

### 每圈 49 次卡顿问题待验证要点

该问题需要单独做运动控制侧排查。客户明确要求 `10 rpm` 低速运行时也能稳住转速，因此不能只用中高速运行效果作为判断依据。建议至少采集：

| 信号 | 目的 |
| --- | --- |
| 电机侧编码器位置 | 判断卡顿是否固定在电机机械角度 |
| 输出侧位置或估算输出角度 | 判断是否与减速器输出角度相关 |
| `0x6077` torque actual value 或等效电流 | 判断卡顿点是否有力矩尖峰 |
| `0x606C` velocity actual value | 判断速度纹波是否与 49 次/圈一致 |
| 目标位置/速度/控制模式 | 排除主站轨迹或 PDO 更新周期造成的节拍问题 |
| `10 rpm` 低速稳态速度误差和速度纹波 | 作为低速稳速能力的验收指标 |

当前推测：

```text
若输出端每圈卡 49 下，且减速比为 49，
则可能是电机侧每转一处阻滞或误差，经减速器映射为输出端 49 次周期性扰动。
```

但最终需要通过电机侧位置和力矩波形验证。控制上可能通过参数整定、摩擦补偿、齿槽补偿或速度环/电流环优化缓解。

建议后续单独建立 `10 rpm` 低速稳速测试项：

```text
目标速度：10 rpm
测试方向：正转、反转
测试时间：每个方向至少连续运行多圈
记录信号：目标速度、实际速度、位置、电流/力矩、控制模式、状态字
验收重点：速度不周期性卡顿，49 次/圈扰动被明显抑制，稳态速度纹波满足客户要求
```

### 通信断联控制状态处理待实现要点

通信断联、主站停止、SM watchdog 或 OP 退出时，需要明确控制策略。建议实现原则：

| 场景 | 建议动作 |
| --- | --- |
| OP -> SAFEOP | 停止接收新目标，保持或清零输出目标，调用安全停机路径 |
| SAFEOP + ERROR / SM watchdog | 立即撤销运行使能或进入 Quick Stop/Fault Reaction |
| 主站长时间无 PDO | 触发通信超时，停止电机输出或进入安全状态 |
| 通信恢复 | 不自动恢复使能，要求主站重新发送 CiA402 控制字完成状态机使能 |

该项需要和 CiA402 状态机、驱动使能、Quick Stop/Fault Reaction 行为统一，避免通信恢复后电机因旧目标值继续运动。
