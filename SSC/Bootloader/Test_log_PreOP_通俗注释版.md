# IgH PREOP/OP 恢复问题排查日志（通俗注释版）

测试时间：2026-06-09 09:11 - 14:10 CST  
主站：Raspberry Pi `192.168.1.112`，IgH `1.6.9 unknown`  
目标设备：扫描顺序第 2 个设备，`-p 1`，`UNIONT_Cia402`  
测试目的：尝试复现客户反馈的问题：**主站程序退出后，从站不断电，再次启动时无法从 PREOP/SAFEOP 进入 OP，最终超时。**

> 说明：  
> EtherCAT 从站通常会经历 `INIT -> PREOP -> SAFEOP -> OP`。  
> `OP` 是正常运行状态；如果卡在 `PREOP` 或 `SAFEOP`，说明配置、同步或周期数据还没有满足运行条件。  
> 本次重点关注的是：主站退出后不重启从站，再次启动是否会卡住。

---

## 1. 总线扫描结果

```text
0  0:0  PREOP  +  XMC_ESC
1  0:1  PREOP  +  UNIONT_Cia402
2  0:2  PREOP  +  ZeroErr Driver
```

本次主要测试第二个从站：

```text
位置：0:1
命令参数：-p 1
设备名：UNIONT_Cia402
```

`UNIONT_Cia402(-p 1)` 基本信息：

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

通俗解释：

- 该设备支持 CoE/FoE。
- 该设备支持 DC（Distributed Clocks，分布式时钟）。
- 因此理论上可以测试普通 SM 同步模式，也可以测试 DC 同步模式。

---

## 2. 测试 1：使用 Pi 现有 `igh_op` 程序做 warm restart

### 2.1 测试目的

先用 Pi 上已有的程序做基准测试，确认在最简单路径下，从站是否能够反复进入 OP。

测试程序：

```text
/home/pi/Documents/igh/build/igh_op
```

该程序会同时配置 3 个从站，其中 `UNIONT_Cia402` 使用的是简化 PDO：

```text
RxPDO 0x1602:
  0x6040:00 / 16 bit
  0x60FF:00 / 32 bit

TxPDO 0x1A02:
  0x6041:00 / 16 bit
  0x606C:00 / 32 bit
```

> 注释：  
> 这组测试没有调用 `ecrt_slave_config_dc()`，也就是没有启用客户日志里那种 `AssignActivate = 0x0300` 的 DC 配置。  
> 所以它只能说明“简化 PDO + 非 DC 路径”是否正常，不能完全等同于客户现场配置。

### 2.2 测试步骤

```text
ethercat debug 1
timeout -s INT 8s /home/pi/Documents/igh/build/igh_op
sleep 2
timeout -s INT 8s /home/pi/Documents/igh/build/igh_op
```

执行 3 轮。每轮测试时，从站都保持不断电，只退出和重启主站程序。

### 2.3 结果

3 轮测试中，`UNIONT_Cia402` 都可以恢复到 OP。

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

通俗解释：

- `al=0x08` 表示从站已经进入 OP。
- `op=1` 表示程序侧也判断从站处于 OP。
- `0x0134 = 0x0000` 表示测试结束后没有保留错误码。

### 2.4 小结

在 Pi 现有 `igh_op` 的简化 PDO、非 DC 路径下，**没有复现客户反馈的 OP timeout 问题**。

---

## 3. 测试 2：按客户日志配置 `0x1600/0x1A00 + DC`

### 3.1 测试目的

为了更接近客户日志，临时编译了一个测试程序：

```text
/tmp/union_dc_op
```

该程序使用客户日志同类配置：

```text
Startup SDO:
  0x607F:00 = 0x03200000
  0x6083:00 = 0x03200000
  0x6084:00 = 0x03200000
  0x1C32:01 = 0x0002
  0x1C33:01 = 0x0002
```

RxPDO `0x1600`：

```text
0x6040:00 / 16 bit
0x607A:00 / 32 bit
0x60FF:00 / 32 bit
0x6081:00 / 32 bit
0x6071:00 / 16 bit
0x60B2:00 / 16 bit
0x6060:00 / 8 bit
0x6098:00 / 8 bit
```

TxPDO `0x1A00`：

```text
0x603F:00 / 16 bit
0x6041:00 / 16 bit
0x606C:00 / 32 bit
0x6064:00 / 32 bit
0x6077:00 / 16 bit
0x6061:00 / 8 bit
0x6061:00 / 8 bit
```

DC 配置：

```text
AssignActivate = 0x0300
cycle = 4000000 ns
shift = 600000 ns
```

> 注释：  
> 这组配置比测试 1 更接近客户现场，因为它使用了长 PDO，并启用了 DC。  
> 但后续排查发现：当前 Pi 上的实物从站并不支持这套长 PDO，因此这组测试最终暴露的是“配置不匹配”，不是客户现场的同类 timeout。

### 3.2 测试步骤

```text
ethercat debug 1
timeout -s INT 12s /tmp/union_dc_op
sleep 2
timeout -s INT 12s /tmp/union_dc_op
```

执行 3 轮。每轮测试时，从站都保持不断电。

### 3.3 结果

该路径没有进入客户描述的 `SAFEOP -> OP timeout`，而是在更早的 `PREOP -> SAFEOP` 阶段就被从站拒绝。

关键内核日志：

```text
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

通俗解释：

- 主站已经按 20 byte 的 RxPDO 和 16 byte 的 TxPDO 配置了 SM2/SM3。
- 从站在进入 SAFEOP 前检查配置，发现输入/输出过程数据尺寸与自身实际支持的不一致。
- 因此从站拒绝进入 SAFEOP，并返回 `0x001E Invalid input configuration`。
- 测试结束后，IgH 又把从站拉回 PREOP，所以随后直接读 `0x0134` 时看到的是 `0x0000`，不是原始错误码。

### 3.4 小结

这组测试失败了，但失败点和客户现场不同：

| 项目 | 客户现场问题 | 本次测试 2 现象 |
| --- | --- | --- |
| 进入 SAFEOP | 已进入 SAFEOP | 没有进入 SAFEOP |
| 失败阶段 | SAFEOP -> OP timeout | PREOP -> SAFEOP 被拒绝 |
| 错误码 | 需要客户现场进一步抓取 | `0x001E Invalid input configuration` |

因此，测试 2 **不能作为客户问题的有效复现**。它更像是主站 PDO 配置和当前从站固件/对象字典不匹配。

---

## 4. 当前从站对象字典确认

### 4.1 实物读取结果

Pi `192.168.1.112` 当前 `UNIONT_Cia402(-p 1)` 的实际 PDO mapping 如下。

RxPDO `0x1600`：

```text
0x1600:00 = 0x05
0x1600:01 = 0x60400010
0x1600:02 = 0x607A0020
0x1600:03 = 0x60FF0020
0x1600:04 = 0x60600008
0x1600:05 = 0x00000008
0x1600:06/07/08 = Subindex does not exist
```

TxPDO `0x1A00`：

```text
0x1A00:00 = 0x05
0x1A00:01 = 0x60410010
0x1A00:02 = 0x60640020
0x1A00:03 = 0x606C0020
0x1A00:04 = 0x60610008
0x1A00:05 = 0x00000008
0x1A00:06/07 = Subindex does not exist
```

通俗解释：

- 当前实物的 `0x1600` 只有 5 项，总长度 12 byte。
- 当前实物的 `0x1A00` 只有 5 项，总长度 12 byte。
- 客户日志中使用的长 PDO 是 Rx 20 byte、Tx 16 byte。
- 因此当前实物和客户日志中的 PDO 配置并不一致。

### 4.2 和客户日志的差异

客户日志中的 PDO：

```text
0x1600:
  6040/16, 607A/32, 60FF/32, 6081/32,
  6071/16, 60B2/16, 6060/8, 6098/8

0x1A00:
  603F/16, 6041/16, 606C/32, 6064/32,
  6077/16, 6061/8, 6061/8
```

对比表：

| 项目 | 客户日志 | Pi 当前实物 |
| --- | --- | --- |
| IgH 版本 | 1.5.3 | 1.6.9 unknown |
| `0x1600` | 8 项，20 byte | 5 项，12 byte |
| `0x1A00` | 7 项，16 byte | 5 项，12 byte |
| `0x6502` | 未在客户日志中确认 | `0x00000385` |
| DC | `AssignActivate = 0x0300`，客户侧能进 SAFEOP | 同类 DC 配置下因长 PDO 不匹配被拒绝在 PREOP |

### 4.3 固件/对象字典版本差异

当前 Pi 实物还读到：

```text
0x6502 = 0x00000385
0xF030:01 = 0x00119800
0xF050:01 = 0x00119800
0xF010:01 = 0x00000002
```

其中 `0x6502 = 0x385` 和之前 FoE 记录中验证过的 `0x3A5` 状态不同。

同时，当前工程 `SSC/Src/cia402appl.h` 中也能看到扩展字段被注释掉：

```text
0x1600 中 0x6081、0x6071、0x60B2、0x6098 被注释
0x1A00 中 0x603F、0x6077 被注释
```

通俗解释：

- 当前被测设备运行的更像是“短 PDO 版本”。
- 客户日志使用的更像是“长 PDO 版本”。
- 如果固件/对象字典不同，那么 warm restart 结果不能直接横向比较。

### 4.4 小结

测试 2 的 `0x001E Invalid input configuration` 根因基本明确：

```text
主站按长 PDO 配置：
  RxPDO = 20 byte
  TxPDO = 16 byte

当前从站实际只支持短 PDO：
  RxPDO = 12 byte
  TxPDO = 12 byte
```

所以从站认为输入/输出配置不合法，拒绝进入 SAFEOP。

这不是 DC 本身的问题，也不是客户现场 `SAFEOP -> OP timeout` 的同类复现。

---

## 5. 隔离验证：短 PDO + DC

### 5.1 测试目的

为了确认 DC 配置本身是否有问题，重新编译测试程序：

```text
/tmp/union_short_dc_op
```

该程序保留 DC 配置：

```text
AssignActivate = 0x0300
cycle = 4000000 ns
shift = 600000 ns
0x1C32:01 = 2
0x1C33:01 = 2
```

但 PDO 改成当前实物实际支持的短 mapping：

```text
0x1600:
  6040/16, 607A/32, 60FF/32, 6060/8, gap/8

0x1A00:
  6041/16, 6064/32, 606C/32, 6061/8, gap/8
```

> 注释：  
> 这一步是为了单独验证 DC。  
> 如果短 PDO + DC 可以进 OP，就说明前面的失败不是 DC 引起的，而是长 PDO 和当前从站不匹配。

### 5.2 结果

短 PDO + DC 可以正常进入 OP。

关键日志：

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

通俗解释：

- `SM2 Size 12` 和 `SM3 Size 12` 与当前从站实际 PDO 一致。
- DC 仍然启用。
- 从站先进入 SAFEOP，再进入 OP。
- 所以当前 Pi 实物上的 DC 配置是可用的。

### 5.3 小结

隔离结论：

```text
短 PDO + DC：可以进入 OP
长 PDO + DC：无法进入 SAFEOP
```

因此当前 Pi 实物上的失败不是 DC 配置本身导致，而是长 PDO 配置与当前从站实际对象字典/过程数据结构不一致导致。

---

## 6. 正确配置下的 warm restart 压力测试

### 6.1 测试配置

测试程序：

```text
/tmp/union_short_dc_op
```

配置：

```text
0x1600:
  6040/16, 607A/32, 60FF/32, 6060/8, gap/8

0x1A00:
  6041/16, 6064/32, 606C/32, 6061/8, gap/8

DC:
  AssignActivate = 0x0300
  cycle = 4 ms
  shift = 600 us

Startup SDO:
  0x1C32:01 = 2
  0x1C33:01 = 2
```

### 6.2 测试方法

保持从站不断电，连续测试 10 次：

```text
5 次正常退出：
timeout -s INT 6s /tmp/union_short_dc_op

5 次异常退出：
timeout -s KILL 6s /tmp/union_short_dc_op
```

### 6.3 测试结果

10 次启动均能进入 OP，未复现 `Timeout while setting state OP`。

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

### 6.4 退出阶段观察到的同步错误

在主站应用退出时，偶尔看到：

```text
EtherCAT DEBUG 0-1: OP -> SAFEOP + ERROR.
EtherCAT ERROR 0-1: AL status message 0x001A: "Synchronization error".
EtherCAT DEBUG 0-1: Changing state from SAFEOP to PREOP (forced).
```

通俗解释：

- 主站程序退出后，周期通信和 DC 同步停止。
- 从站可能短暂检测到同步中断，于是报 `0x001A Synchronization error`。
- 随后 IgH 会把从站强制拉回 PREOP。
- 下一次启动仍能正常进入 OP。

因此，当前日志不能证明 `0x001A` 是恢复失败根因。它更像是主站停止周期同步后的退出阶段现象。

### 6.5 小结

在当前实物支持的短 PDO + DC 配置下，`UNIONT_Cia402` 经 10 次 warm restart 都能正常进入 OP。

这说明：

```text
当前 Pi 实物 + 当前短 PDO 固件 + DC 配置
```

没有复现客户反馈的 OP timeout。

---

## 7. 第三个设备 ZeroErr 对比测试

### 7.1 测试目的

对总线上第三个设备 `ZeroErr Driver` 做同类测试，用于判断：

```text
退出阶段 0x001A Synchronization error
```

是否是 `UNIONT_Cia402` 独有问题。

### 7.2 设备信息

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

### 7.3 测试配置

测试程序：

```text
/tmp/zero_dc_op
```

配置：

```text
RxPDO 0x1600:
  607A/32, 60FE/32, 6040/16

TxPDO 0x1A00:
  6064/32, 60FD/32, 6041/16

DC:
  AssignActivate = 0x0300
  cycle = 4 ms
  shift = 600 us
```

### 7.4 测试方法

```text
3 次正常退出：
timeout -s INT 6s /tmp/zero_dc_op

3 次异常退出：
timeout -s KILL 6s /tmp/zero_dc_op
```

### 7.5 测试结果

6 次启动均能进入 OP，未复现 `Timeout while setting state OP`。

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

ZeroErr 退出阶段也可能出现：

```text
EtherCAT DEBUG 0-2: OP -> SAFEOP + ERROR.
EtherCAT ERROR 0-2: AL status message 0x001A: "Synchronization error".
EtherCAT DEBUG 0-2: Changing state from SAFEOP to PREOP (forced).
```

### 7.6 小结

ZeroErr 也会在主站退出阶段出现 `0x001A Synchronization error`，但下一次仍能正常进入 OP。

因此：

- `0x001A` 不是 `UNIONT_Cia402` 独有现象。
- 单独看到退出阶段 `0x001A`，不能直接判断它会导致下一次 `SAFEOP -> OP timeout`。
- 更合理的解释是：主站应用停止后，周期同步中断，从站短暂报同步错误。

---

## 8. 本次排查结论

### 8.1 已确认的结论

1. 当前 Pi 实物上，使用 `igh_op` 简化 PDO、非 DC 路径，`UNIONT_Cia402` 可以多次恢复到 OP。
2. 使用客户日志同类长 PDO + DC 配置时，从站在 `PREOP -> SAFEOP` 阶段拒绝进入 SAFEOP，错误为 `0x001E Invalid input configuration`。
3. 该 `0x001E` 的根因是：测试程序使用了当前实物不支持的长 PDO，导致主站配置的 SM 尺寸与从站实际过程数据尺寸不一致。
4. 将 PDO 改为当前实物实际支持的短 PDO 后，保留 DC 配置，设备可以进入 OP。
5. 正确短 PDO + DC 配置下，`UNIONT_Cia402` 连续 10 次 warm restart 均能进入 OP。
6. ZeroErr 对比设备在相同 DC warm restart 场景下，6 次启动也都能进入 OP。
7. 退出阶段出现的 `0x001A Synchronization error` 在 `UNIONT_Cia402` 和 ZeroErr 上都可能出现，但目前没有证据证明它会导致下一次启动失败。

### 8.2 尚未复现的客户问题

客户现场描述的问题是：

```text
从站已经进入 SAFEOP
然后 SAFEOP -> OP timeout
```

而本地目前看到的是：

```text
有效配置：SAFEOP -> OP 成功
无效长 PDO 配置：PREOP -> SAFEOP 被拒绝
```

所以本次本地测试 **没有真正复现客户现场的 SAFEOP -> OP timeout**。

### 8.3 当前最合理判断

当前测试结果更支持下面判断：

```text
本地 Pi 当前实物没有复现客户现场问题。
此前长 PDO + DC 失败不是同类问题，而是主站测试程序和当前从站对象字典不一致。
DC 配置本身在当前实物上是可用的。
退出阶段 0x001A 更像是主站停止周期同步后的正常伴随现象，而不是下一次启动失败的直接证据。
```

---

## 9. 后续建议

### 9.1 先确认客户现场对象字典和固件版本

需要客户现场读取：

```text
ethercat version
ethercat slaves -v
ethercat pdos -p 1

ethercat upload -p 1 0x1600 0
ethercat upload -p 1 0x1600 1
...
ethercat upload -p 1 0x1A00 0
ethercat upload -p 1 0x1A00 1
...

ethercat upload -p 1 0x6502 0
ethercat upload -p 1 0xF010 1
ethercat upload -p 1 0xF030 1
ethercat upload -p 1 0xF050 1
```

目标是确认客户现场到底是：

```text
长 PDO 20/16 byte
```

还是：

```text
短 PDO 12/12 byte
```

### 9.2 客户现场 timeout 时保留现场状态

建议客户测试程序在 OP timeout 后不要立刻释放 master，而是暂停一段时间，例如：

```c
printf("OP timeout, keep master alive for debug...\n");
sleep(30);
```

然后立即执行：

```text
ethercat slaves
ethercat reg_read -p 1 0x0130 2
ethercat reg_read -p 1 0x0134 2
dmesg | tail -n 200
```

> 注释：  
> 不建议等程序完全退出后再读错误码。  
> 因为 IgH 退出时可能会把从站拉回 PREOP，并清掉现场错误码。

### 9.3 重点抓 SAFEOP -> OP 期间的同步条件

如果客户现场确实是 `SAFEOP -> OP timeout`，下一步应重点检查：

```text
主站周期线程是否已经启动并稳定运行
domain WKC 是否达到 expected
是否持续调用 ecrt_master_application_time()
是否调用 ecrt_master_sync_reference_clock()
是否调用 ecrt_master_sync_slave_clocks()
输出 PDO 是否在 request OP 前已经写入有效初值
从站是否收到首帧输出
从站内部 bDcRunning 是否为真
从站内部 bEcatFirstOutputsReceived 是否为真
从站内部 bSmSyncSequenceValid 是否为真
i16WaitForPllRunningCnt 是否归零或满足条件
```

### 9.4 建议做的对比实验

后续建议按最小变量原则做以下实验：

| 实验 | 目的 |
| --- | --- |
| 客户固件 + 客户 PDO + IgH 1.5.3 | 复现客户现场基线 |
| 客户固件 + 客户 PDO + IgH 1.6.9 | 排除 IgH 版本差异 |
| DC on / DC off 对比 | 判断是否和 DC 同步有关 |
| request OP 前先跑周期线程 500 ms / 2 s | 判断是否是主站启动时序问题 |
| 正常退出 / SIGKILL / 显式 PREOP / 显式 INIT | 判断是否是退出残留状态问题 |

---

## 10. 原始日志位置

Pi 上保留的原始日志：

```text
/tmp/preop_repro_20260609_091107.log
/tmp/preop_repro_dc_20260609_091606.log
/tmp/preop_short_dc_restart_20260609_135351.log
/tmp/preop_zero_dc_restart_20260609_140223.log
```
