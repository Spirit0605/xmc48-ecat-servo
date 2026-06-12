# IgH SSH 命令行测试操作手册

本文用于让刚接手的人只通过 SSH 命令行快速完成 EtherCAT / IgH 现场排查。当前测试主机为树莓派 `192.168.1.112`，IgH 工具为 `/usr/local/bin/ethercat`。

## 1. 登录树莓派

Windows PowerShell 示例：

```powershell
$kh = Join-Path $env:TEMP 'codex_pi_192_168_1_112_known_hosts'
ssh -o StrictHostKeyChecking=no -o UserKnownHostsFile="$kh" -i $HOME\.ssh\id_ed25519 pi@192.168.1.112
```

Linux / macOS 示例：

```bash
ssh -i ~/.ssh/id_ed25519 pi@192.168.1.112
```

登录后先确认工具和时间：

```bash
hostname
date -Is
which ethercat
ethercat version
```

本次环境读取结果：

```text
hostname: raspberry
IgH EtherCAT master 1.6.9 unknown
```

## 2. 快速识别总线拓扑

```bash
ethercat slaves
ethercat slaves -v
ethercat pdos
ethercat cstruct
```

当前实测拓扑：

```text
0  0:0  INIT/PREOP  +  XMC_ESC
1  0:1  PREOP       +  ZeroErr Driver
2  0:2  PREOP       +  UNIONT_Cia402
```

注意：`-p` 后面用的是从站位置号。连接顺序调整后位置号会变化，测试前必须先用 `ethercat slaves` 重新确认，不能照抄旧位置。

## 3. 读取 PDO 和对象字典

读取某个从站当前 PDO：

```bash
ethercat pdos -p 2
ethercat cstruct -p 2
```

读取 PDO mapping 对象：

```bash
ethercat upload -p 2 -t uint8  0x1600 0
ethercat upload -p 2 -t uint32 0x1600 1
ethercat upload -p 2 -t uint32 0x1600 2
```

批量读取 UNIONT_Cia402 的 PDO mapping：

```bash
for idx in 0x1600 0x1601 0x1602 0x1A00 0x1A01 0x1A02; do
  echo "--- $idx ---"
  for sub in 0 1 2 3 4 5 6 7 8 9 10; do
    if [ "$sub" = "0" ]; then type=uint8; else type=uint32; fi
    printf "%s:%02d " "$idx" "$sub"
    ethercat upload -p 2 -t "$type" "$idx" "$sub" 2>&1 || true
  done
done
```

读取 PDO assignment：

```bash
for idx in 0x1C12 0x1C13; do
  echo "--- $idx ---"
  for sub in 0 1 2 3 4; do
    if [ "$sub" = "0" ]; then type=uint8; else type=uint16; fi
    printf "%s:%02d " "$idx" "$sub"
    ethercat upload -p 2 -t "$type" "$idx" "$sub" 2>&1 || true
  done
done
```

判断 `PDO 允许添加对象数量到 10 个` 是否生效：

```text
生效表现：
0x1600:06 ~ 0x1600:10 能读到值，未使用项通常为 0x00000000。
0x1A00:06 ~ 0x1A00:10 能读到值，未使用项通常为 0x00000000。

未生效表现：
读到 SDO abort 0x06090011: Subindex does not exist。
```

本次实测结论：当前接在线上的 UNIONT_Cia402 还没有暴露 10 个 PDO subindex。`0x1600/0x1A00` 在 subindex 6 以后返回 `0x06090011`，`0x1602/0x1A02` 在 subindex 3 以后返回 `0x06090011`。这说明本地 `MAX_PDO_ENTRIES=10` 改动尚未烧录到当前被测从站，或者当前运行的不是这版固件。

原始日志：

```text
/tmp/igh_cli_pdo_check_20260611_135548.log
```

## 4. 打开和关闭 IgH debug

打开 debug：

```bash
ethercat debug 1
```

关闭 debug：

```bash
ethercat debug 0
```

查看内核日志：

```bash
dmesg | tail -200
```

筛选关键状态：

```bash
dmesg | grep -E "EtherCAT|SAFEOP|PREOP|OP|Timeout|AL status|Finished configuration|Slave did not sync" | tail -200
```

关键字解释：

```text
Now in SAFEOP.
Now in OP. Finished configuration.
    目标从站已经成功进入 OP。

Timeout while setting state OP
    典型 SAFEOP -> OP 超时，需要重点排查从站 OP 进入条件。

AL status 0x001E: Invalid input configuration
    PDO/SM 输入输出尺寸或 mapping 与从站实际对象字典不匹配。

AL status 0x001A: Synchronization error
    常见于主站停止周期同步或 DC/SM 同步中断场景。

Slave did not sync after 5000 ms
    DC 同步等待超过 5 秒。若随后仍出现 Now in OP，不等同于 OP timeout。
```

## 5. 当前 UNIONT_Cia402 OP 测试

当前拓扑下 UNIONT_Cia402 在 `0:2`，主站读取到的当前启用 PDO 为：

```text
RxPDO 0x1602:
  0x6040:00 / 16 bit
  0x60FF:00 / 32 bit

TxPDO 0x1A02:
  0x6041:00 / 16 bit
  0x606C:00 / 32 bit
```

本次临时测试程序：

```text
/tmp/union_csv_pos2_op
/tmp/union_csv_pos2_op.c
```

运行：

```bash
ethercat debug 1
timeout -s INT 10s /tmp/union_csv_pos2_op
ethercat slaves
dmesg | tail -200
ethercat debug 0
```

成功表现：

```text
[251] m_al=0x0a wc=3/2 union_al=0x08 op=1 sw=0x1221 vel=0
EtherCAT DEBUG 0-2: SM2: Addr 0x1100, Size   6, Ctrl 0x64, En 1
EtherCAT DEBUG 0-2: SM3: Addr 0x1400, Size   6, Ctrl 0x20, En 1
EtherCAT DEBUG 0-2: Now in SAFEOP.
EtherCAT DEBUG 0-2: Now in OP. Finished configuration.
```

本次结论：UNIONT_Cia402 使用当前 `0x1602/0x1A02` 简化 CSV PDO 可进入 OP，未复现 `SAFEOP -> OP timeout`。

原始日志：

```text
/tmp/igh_cli_op_test_20260611_135911.log
```

## 6. 当前 ZeroErr OP 测试

当前拓扑下 ZeroErr 在 `0:1`，主站读取到的 PDO 为：

```text
RxPDO 0x1600:
  0x607A:00 / 32 bit
  0x60FE:00 / 32 bit
  0x6040:00 / 16 bit

TxPDO 0x1A00:
  0x6064:00 / 32 bit
  0x60FD:00 / 32 bit
  0x6041:00 / 16 bit

DC:
  AssignActivate 0x0300
  Cycle 4 ms
  Shift 600 us
```

本次临时测试程序：

```text
/tmp/zero_dc_op_pos1
/tmp/zero_dc_op_pos1.c
```

运行：

```bash
ethercat debug 1
timeout -s INT 20s /tmp/zero_dc_op_pos1
ethercat slaves
dmesg | tail -220
ethercat debug 0
```

成功表现：

```text
[1501] m_al=0x0a wc=3/2 zero_al=0x08 op=1 sw=0x1250
EtherCAT WARNING 0-1: Slave did not sync after 5000 ms.
EtherCAT DEBUG 0-1: Setting DC AssignActivate to 0x0300.
EtherCAT DEBUG 0-1: Now in SAFEOP.
EtherCAT DEBUG 0-1: Now in OP. Finished configuration.
```

本次结论：ZeroErr 仍会出现 DC 同步等待超过 5 秒，但随后能进入 SAFEOP 和 OP。该现象不是 `SAFEOP -> OP timeout`。

原始日志：

```text
/tmp/igh_cli_zero_pos1_20260611_140037.log
```

## 7. 推荐排查流程

1. 先确认拓扑：

```bash
ethercat slaves
```

2. 确认目标从站身份：

```bash
ethercat slaves -p <pos> -v
```

3. 确认当前 PDO：

```bash
ethercat pdos -p <pos>
ethercat cstruct -p <pos>
```

4. 确认对象字典 subindex 是否存在：

```bash
ethercat upload -p <pos> -t uint8  0x1600 0
ethercat upload -p <pos> -t uint32 0x1600 10
ethercat upload -p <pos> -t uint8  0x1A00 0
ethercat upload -p <pos> -t uint32 0x1A00 10
```

5. 跑 OP 测试，并打开 debug：

```bash
ethercat debug 1
timeout -s INT 10s <test_app>
dmesg | tail -200
ethercat debug 0
```

6. 根据日志分类：

```text
PREOP -> SAFEOP 被拒绝，0x001E:
    优先查 PDO mapping、SM2/SM3 size、主站配置和从站对象字典是否一致。

SAFEOP 后 Timeout while setting state OP:
    优先查 DC 同步、首帧输出 PDO、WKC、从站内部 OP 条件。

退出后 0x001A:
    先判断是否只是主站停止周期同步导致；看下一次是否能重新进 OP。

Slave did not sync after 5000 ms 后仍 Now in OP:
    属于 DC 同步等待偏长，不等同于 OP timeout。
```

## 8. 常用一键采集命令

```bash
LOG=/tmp/igh_snapshot_$(date +%Y%m%d_%H%M%S).log
{
  date -Is
  ethercat version
  ethercat slaves
  ethercat slaves -v
  ethercat pdos
  ethercat cstruct
  dmesg | tail -300
} 2>&1 | tee "$LOG"
echo "$LOG"
```

## 9. 本次测试结论

```text
日期：2026-06-11
主站：Raspberry Pi 192.168.1.112
IgH：1.6.9 unknown

UNIONT_Cia402：
  当前位于 0:2。
  当前启用 0x1602/0x1A02，SM2/SM3 各 6 byte。
  可进入 OP。
  当前在线固件未暴露 10 个 PDO mapping subindex。

ZeroErr Driver：
  当前位于 0:1。
  DC 同步等待可能超过 5 秒。
  随后可进入 OP。

当前没有复现客户描述的 SAFEOP -> OP timeout。
```
