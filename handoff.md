# 工程交接文档

> 项目：`ETHCAT_SSC_AUT_BASE_XMC48_Servo_V0.3.3`
> 日期：2026-07-28
> 作者：QXZ.030079
> 分支：`定位精度以及各种修改` (基于 `ppmode-7.13B`)

---

## 1. 工程概述

基于 Infineon XMC4800 的 EtherCAT 伺服驱动固件，集成 Beckhoff SSC、CiA 402 设备模型和电机 FOC 控制。

| 项目 | 内容 |
|------|------|
| MCU | XMC4800-E196x2048 |
| IDE | IAR EWARM 8.40+ / DAVE 4.5 |
| EtherCAT | Beckhoff SSC V5.13 |
| 协议 | CiA 402, CoE, FoE |
| 电机 | 75Nm (MOTOR_TYPE=1), 减速比 49:1 |
| 编码器 | MU128 (多圈) + MU200 (19bit 单圈)，多摩川协议 |
| 主站 | IgH 1.5.3 / TwinCAT |
| 同步模式 | **仅 DC 模式** |

---

## 2. 版本管理（0x100A & 0x1018）

### 2.1 版本号对应关系

| 对象 | 定义位置 | 当前值 | 说明 |
|------|----------|--------|------|
| `0x1000` Device Type | `ecat_def.h` | `0x00000402` | CiA 402 驱动 |
| `0x1008` Device Name | `ecat_def.h` | `"UNION_DRIVE"` | 设备名称 |
| `0x1009` Hardware Version | `ecat_def.h` | `"1.0"` | 硬件版本 |
| **0x100A** Software Version | `ecat_def.h` → `DEVICE_SW_VERSION` | **`"7.28P"`** | 固件版本（日期格式 MM.DD）+ 字母迭代 |
| `0x1018:01` Vendor ID | `ecat_def.h` | `0x00001555` | 不可修改 |
| `0x1018:02` Product Code | `ecat_def.h` | `0x00004800` | 英飞凌 0x4800 |
| `0x1018:03` Revision Number | `ecat_def.h` | `0x0` | EtherCAT 接口修订号 |
| `0x1018:04` Serial Number | `ecat_def.h` | `0x0` | 量产时逐台写入 |
| Manufacturer SW Version (SSC internal) | `ecat_def.h` → `DEVICE_SW_VERSION` | `"7.28P"` | 同上 0x100A |

### 2.2 版本递增规则（何金辉提供）

| 修改内容 | Product Code | Revision (0x1018:03) | SW Version (0x100A) |
|----------|:--:|:--:|:--:|
| 仅修复内部算法，不改 EtherCAT 接口 | 不变 | 通常不变 | **递增** |
| 新增兼容对象，不影响既有 PDO | 不变 | 建议递增 | **递增** |
| 修改 PDO 布局、对象类型或 SyncManager | 不变 | **必须递增** | **递增** |
| 完全不同的产品型号 | **新值** | 从初始值开始 | 独立管理 |

### 2.3 发版前需同步的 3 处

每次版本发布前，以下 3 处必须一致：

| # | 文件 | 字段 | 说明 |
|---|------|------|------|
| 1 | `SSC/Src/ecat_def.h` | `DEVICE_SW_VERSION` | 固件版本字符串 |
| 2 | `SSC/UNIONT_ECT_Cia402*.xml` (ESI) | `RevisionNo` | 对应 0x1018:03 |
| 3 | EEPROM / SII | Vendor ID + Product Code + Revision | 与 ESI XML 一致 |

---

## 3. 当前支持的控制模式

| 模式 | CiA 402 编号 | 状态 | 实现函数 |
|------|:---:|:--:|------|
| **PP** (Profile Position) | 1 | ✅ | `Motor_SetPpTarget1` — 梯形轨迹规划版 |
| **PV** (Profile Velocity) | 3 | ✅ | `Motor_SetPvTarget` |
| **CSP** (Cyclic Sync Position) | 8 | ✅ | `Motor_SetCspTarget` |
| **CSV** (Cyclic Sync Velocity) | 9 | ✅ | `Motor_SetCsvTarget` |
| **CST** (Cyclic Sync Torque) | 10 | ✅ 本次新增 | `Motor_SetCstTarget` (commit b50a943) |
| VL (Velocity) | 2 | ❌ 已注释 | — |
| TQ (Profile Torque) | 4 | ❌ 已注释 | — |
| HM (Homing) | 6 | ❌ 未实现 | — |

> PP 使用 PP1 版本（`motor_SetRunMode.c:666`），按梯形轨迹规划速度曲线，再反推位置环虚拟目标。PP0 为实验版，已不用。

---

## 4. 添加 PDO 映射条目流程

以添加 `0x2024`（Position Loop Out RPM）为例，**4 步走**：

### 步骤 1：定义对象字典条目 → `union402appl.h`

```c
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2024[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2024[] = "Position Loop Out RPM\000\377";
#endif
UNION402_PROTO INT32 sPosOutRpm
#ifdef _CiA402_
= 0
#endif
;
```

### 步骤 2：注册到对象字典 + 默认 PDO 映射 → `cia402appl.h`

**2.1 注册对象字典**：在 `SDO_Entry` 数组中添加：
```c
{NULL,NULL, 0x2024, {DEFTYPE_INTEGER32, 0 | (OBJCODE_VAR << 8)},
    asEntryDesc0x2024, aName0x2024, &sPosOutRpm, NULL, NULL, 0x0000},
```

**2.2 加入默认 TxPDO (0x1A00)**：修改 `DefCiA402ObjectValues` 中的 `TOBJ1A00`：
```c
// PDO 条目编码格式：0xIIII00SS
//   IIII = 对象索引（0x2024）
//   SS   = 位宽（0x20 = 32-bit, 0x10 = 16-bit, 0x08 = 8-bit）
{7, {0x60410010,0x60640020,0x606C0020,0x60610008,0x00000008,
     0x20210020,0x20240020, 0}},   // entry count + 条目列表
```

### 步骤 3：实时更新变量 → `motor_Ecat2Ctrl.c`

在 `CiA402_RealMotionControl()` 或 `CiA402_RealMotionFeedBack()` 中更新：
```c
sPosOutRpm = Motor0_stcPidQ15_PosReg.i32_Out;
```

### 步骤 4：更新 ESI XML → `SSC/UNIONT_ECT_Cia402*.xml`

在 `<TxPdo>` 段中添加：
```xml
<Entry>
    <Index>#x2024</Index>
    <SubIndex>0</SubIndex>
    <BitLen>32</BitLen>
    <Name>Position Loop Out RPM</Name>
    <DataType>DINT</DataType>
</Entry>
```

---

## 5. 目标 PDO 布局（客户 IGH 主站期望）

客户 IGH 主站期望的标准 CiA 402 PDO mapping：

### RxPDO (主站 → 从站)

| 对象 | 说明 | 位宽 |
|------|------|:--:|
| `0x6040` | Control Word | 16 |
| `0x607A` | Target Position | 32 |
| `0x60FF` | Target Velocity | 32 |
| `0x6081` | Profile Velocity | 32 |
| `0x6071` | Target Torque | 16 |
| `0x60B2` | Torque Offset | 16 |
| `0x6072` | Max Torque | 16 |
| `0x6060` | Mode of Operation | 8 |
| `0x6098` | Homing Method | 8 |

### TxPDO (从站 → 主站)

| 对象 | 说明 | 位宽 |
|------|------|:--:|
| `0x603F` | Error Code | 16 |
| `0x6041` | Status Word | 16 |
| `0x606C` | Velocity Actual Value | 32 |
| `0x6064` | Position Actual Value | 32 |
| `0x6077` | Torque Actual Value | 16 |
| `0x6078` | Current Actual Value | 16 |
| `0x6061` | Mode of Operation Display | 8 |

> ⚠️ 注意：当前实际固件 PDO 布局（`cia402appl.h` 中 `TOBJ1600/TOBJ1A00`）与客户期望的可能不一致，需要对比对齐。

---

## 6. 厂商自定义对象字典（0x2000~0x3FFF）

详见 `厂商自定义对象字典.md`，当前已有 **32 个自定义对象**，涵盖：

| 范围 | 分类 | 数量 |
|------|------|:--:|
| `0x2000` | 设备信息（序列号、版本等） | 1 (RECORD, 11 子索引) |
| `0x2001~0x2004` | 自检控制/状态（预留框架） | 4 |
| `0x2008~0x200D` | 诊断数据（PDO 可映射） | 6 |
| `0x2010~0x2015` | 配置参数（可读写） | 6 |
| `0x2020~0x2024` | FOC 调试数据（PDO 可映射） | 5 |
| `0x2030~0x2039` | PID 参数监控（只读） | 10 |

---

## 7. 当前已知问题 & 状态

| # | 问题 | 状态 | 备注 |
|---|------|:--:|------|
| 1 | 主站退出后重新 OP timeout | ✅ 已解决 | 屏蔽处理 |
| 2 | 位置环定位后周期性晃动 (~2s) | ✅ 已解决 | 见 `位置环改动说明.md` |
| 3 | DC 过/欠压自恢复（3层死锁） | ✅ 7.24A 进一步优化 | 两步恢复：先解DC锁→等停机→清故障，见 §13 |
| 4 | Fault Reset 被 RealMotionFeedBack 重新推入 FAULT | ✅ 已解决 | Fault Reset 时同步清 u32ErrorType |
| 5 | 欠压恢复后 u8StopFlag 不归零，电机无法再控制 | ✅ 已解决 | 自恢复时清 u8StopFlag |
| 6 | 编码器校零 0 边界溢出 | ⚠️ 待处理 | 见 `问题分析与解决方案_v2.md` #1 |
| 7 | 校零失败报错机制 | ⚠️ 待处理 | 见 `问题分析与解决方案_v2.md` #2 |
| 8 | 相序自动检测 | ⚠️ 待处理 | 见 `问题分析与解决方案_v2.md` #3 |
| 9 | PDO 布局与客户 IGH 主站对齐 | ⚠️ 待处理 | 见本文第 5 节 |
| 10 | `CIA402_Debug_Close=0` 手动开关 | ⚠️ 待处理 | 应改为根据 EtherCAT OP 状态自动使能 |
| 11 | PDO mapping 容量 8→10 项 | ⚠️ 待部署 | 代码已改，在线固件未更新 |
| 12 | `bDcSyncActive=0` 时无法运行 | ✅ 保持现状 | 当前只跑 DC 模式，不兼容 FreeRun |
| 13 | 板子温度 (0x200B) 读数 25°C 不变 | ⚠️ 待排查 | ADC (P15.4) 读数为 0，可能 NTC 未接 |
| 14 | PP 模式定位精度优化 | ✅ 7.28P 修复 | 到位阈值 50、到位后全速限幅+关闭速度斜坡消除相移振荡，见 §14 |
| 15 | 抱闸（Brake）控制 | ✅ 已加入 | commit 26fdff0 / a66c325，见 §15 |
| 16 | 扭矩传感器（Torque Sensor） | ✅ 已加入 | ADC3 CH4 采样，一阶低通滤波，见 §16 |

---

## 8. 关键代码路径速查

```
SSC/Src/
├── cia402appl.c          ← CiA 402 状态机 + 应用入口
├── cia402appl.h          ← 对象字典注册、PDO 映射、STATUSWORD/CONTROLWORD 宏
├── union402appl.h        ← 厂商自定义对象变量声明
├── ecatappl.c            ← EtherCAT 应用调度（ECAT_Application、主循环）
├── ecat_def.h            ← 版本号、Vendor ID、Product Code 等
├── coeappl.c             ← CoE 对象字典读取入口（0x100A 等在此定义）

User/
├── define.h              ← 全局宏定义（MOTOR_TYPE, MOTOR_STOP/RUNNING 等）
├── s02_app/
│   ├── motor_Ecat2Ctrl.c ← CiA402_RealMotionControl / RealMotionFeedBack
│   ├── motor_SetRunMode.c← 模式切换、PP/PV/CSV/CSP/CST 实现
    ├── motor_ctrl.c      ← FOC 主控制、位置环 Motor0_PosReg()、扭矩传感器
    ├── motor_ctrlInit.c  ← 电机初始化、保护参数初始化
    ├── position_set.c    ← 多圈位置跟踪 Read_MultiRound_Angle()
    ├── protect.c         ← 软件过流、过压、欠压保护（含 DC 自恢复）
│   └── limitation.c      ← 电流限幅
├── h02_app/
│   ├── motor_Ecat2Ctrl.h ← Motor_GetTorque/Position/Velocity 宏
│   ├── motor_SetRunMode.h← 控制模式枚举、PP 结构体
│   └── limitation.h      ← CV0_stcLimit 声明（含 i32Q8_Iqf）
├── h03_user/
│   ├── customer_interface.c ← 用户参数（过流阈值 60A、IpeakMax 55A 等）
│   └── hardware_config.h ← 故障码 ERROR_*
└── s03_user/
    ├── isr.c             ← FOC 中断 ISR_Motor0MainCtrlHandler
    └── main.c            ← main()

SSC/
└── UNIONT_ECT_Cia402*.xml ← ESI 设备描述文件
```

---

## 9. Debug 常用变量速查

| 变量 | 含义 | 换算 |
|------|------|------|
| `CV0_stcLimit.i32Q8_Iqf` | Iq 电流 Q8 (A) | ÷256×5 = 末端转矩 Nm |
| `Motor0_stcRunPar.u8Status` | 电机状态 | 0=STOP, 1=RUNNING, 2=INIT, 3=STOPPING |
| `Motor0_stcRunPar.u32ErrorType` | 故障码 | 0=无故障, 0x0004=SW过流, 0x0008=HW过流 |
| `Motor0_stcAngleSensor.i32MechAngleValue` | 机械角度 Q19 | ÷524288 = 圈数 |
| `LocalAxes[0].Objects.objStatusWord` | CiA 402 状态字 | 5687 = 正常使能+到位 |
| `LocalAxes[0].Objects.objModesOfOperationDisplay` | 当前模式 | 0x6061, 1=PP, 8=CSP... |
| `bDcSyncActive` | DC 同步激活标志 | TRUE/FALSE |

### STATUS word 快速判断

| 值 | 含义 |
|-----|------|
| `5687` (0x1637) | ✅ 正常：Operation Enabled + Target Reached |
| `4663` (0x1237) | ⚠️ Operation Enabled，但 Target Reached 未置位（模式切换未完成或 CIA402_Debug_Close=0） |
| `0x0231` | Ready to Switch On |
| `0x0233` | Switched On |

---

## 10. 保护参数

| 保护类型 | 阈值 | 变量 |
|----------|------|------|
| 软件瞬时过流 | **60A** | `ui_M0_f32CurrentMaxA` |
| 软件平均过流 | **55A** (>200ms) | `ui_M0_f32CurrentAverMaxA` |
| 电流环输出上限 | **55A** | `ui_M0_f32CloseLoopIpeakMaxA` |
| 硬件过流 | FO 引脚触发 | `ERROR_HWOC (0x0008)` |
| 过压 | **80V** | `ui_M0_u16VbusOverV` (SDO 0x2014 可调) |
| 欠压 | **30V** | `ui_M0_u16VbusUnderV` (SDO 0x2015 可调) |

---

## 11. 历史版本演变

从 `note.txt` 摘录，完整版本链：

| 版本 | 关键变更 |
|------|----------|
| V0.0.0 | 客户原始代码 |
| V0.0.1~V0.0.9 | Trap→FOC, SPI, MT6835/MT6825, 无感FOC, 编码器 |
| V0.1.0~V0.1.9 | 双向运行, 移植XMC4800+6ED2747, 抱闸, S30→S40→MG10015, MT6816 |
| V0.2.0~V0.2.9 | 位置PID, 速度PID, 绝对位置, 编码器保护, 代码整理 |
| V0.3.0 | 增加 ADC 通道 |
| V0.3.1 | 移植到优联硬件 |
| V0.3.2 | 优联硬件到货前发版 |
| **V0.3.3** | **基于客户板卡调试** |
| V0.3.3 (7.13B) | ppMode 分支，不掉 OP |
| V0.3.3 (7.14G) | DC 自愈，故障自动恢复 |
| V0.3.3 (7.16A) | 过/欠压点可通过 SDO 设定 |
| V0.3.3 (7.22D) | 抱闸支持，CST 模式，PP 末端抖振修复 |
| V0.3.3 (7.23J) | 定位精度以及各种修改 分支：PP 精度优化，扭矩传感器 |
| V0.3.3 (7.24A) | DC 欠压/过压恢复两步走：先解DC锁→等停机→清故障，恢复阈值改用触发阈值 |
| **V0.3.3 (7.28P)** | **PP 到位阈值 50、到位后关闭速度斜坡消除相移振荡** |

---

## 12. 下一步待办

1. **[高优先]** 按客户 IGH 主站 PDO 布局对齐对象字典和 ESI XML
2. **[高优先]** `CIA402_Debug_Close` 改为根据 EtherCAT OP 状态自动使能
3. **[中优先]** 编码器校零边界保护 + 校零成功验证
4. **[中优先]** 部署 PDO mapping 10 项容量到在线固件
5. **[中优先]** 扭矩传感器标定系数实测确认（`fScaleFactor` 当前为 0）
6. **[低优先]** 相序自动检测
7. **[低优先]** 排查板子温度 ADC 读数（P15.4 NTC）
8. **[低优先]** 验证抱闸在高负载重力轴上的制动效果

---

## 13. DC 过/欠压故障自恢复机制（7.24A 修复）

### 13.1 问题背景

原代码 DC 过/欠压触发后存在 **3 层死锁**，导致无法自恢复：

| 层级 | 死锁原因 | 涉及文件 |
|------|----------|----------|
| ① DC保护层 | 恢复要求 `MOTOR_STOP`，但故障处理 `return` 阻断了停机流程 | `protect.c`, `speed_set.c` |
| ② CiA402层 | Fault Reset (0x0080) 清状态机 FAULT，但 `u32ErrorType` 未清，下一周期 `CiA402_RealMotionFeedBack` 重新推入 FAULT | `cia402appl.c`, `motor_Ecat2Ctrl.c` |
| ③ 停机标志 | 故障恢复后 `u8StopFlag` 保持 1，`Motor0_SpdSetCmd` 持续清零速度命令 | `speed_set.c` |

### 13.2 修复方案（两步恢复）

**① `protect.c` — 两步恢复：先解DC锁，等停机再清故障**

```c
/* 步骤①: 电压回到触发阈值(u16MaxV/u16MinV)以下→先解DC内部锁 */
pstc->cDCError = FALSE;
pstc->cDCOver  = FALSE;
pstc->cDCUnder = FALSE;
/* 步骤②: 等电机停稳(u8Status==MOTOR_STOP)再清总故障 */
if (Motor0_stcRunPar.u8Status == MOTOR_STOP) {
    Motor0_stcRunPar.u32ErrorType &= ~ERROR_DCOVER;
    Motor0_stcRunPar.u32ErrorType &= ~ERROR_DCUNDER;
}
```

> **7.24A 核心改进**：恢复阈值改用触发阈值（`u16MaxV`/`u16MinV`）而非独立恢复阈值（`u16MaxClearV`/`u16MinClearV`），且总故障标志在电机停机后才清除，避免 SpdSetCmd 的故障→停机流程被提前截断。

**② `cia402appl.c` — 三层联动**
- Fault Reset (0x0080): 同步清 `u32ErrorType` + DC 标志
- 自恢复: `!Motor_HasFault()` → 自动退出 FAULT → `OPERATION_ENABLED` + 清 `u8StopFlag`

**③ `motor_Ecat2Ctrl.c` — 故障消失后清 0x603F**
```c
if (!Motor_HasFault())  axis->Objects.objErrorCode = 0;
```

### 13.3 恢复阈值（可通过 SDO 实时修改）

| 参数 | 触发 | 恢复 | 延迟 | SDO |
|------|------|------|:--:|------|
| 过压 | > 80V | < 80V | 50ms / 2000ms | `0x2014` |
| 欠压 | < 30V | > 30V | 200ms / 2000ms | `0x2015` |
| 紧急过压 | > 65V | < 80V | 立即 | — |
| 紧急欠压 | < 18V | > 30V | 立即 | — |

### 13.4 自恢复完整流程（7.24A）

```
欠压触发 (V < 30V)
  → protect.c: u32ErrorType = 0x0040
  → motor_Ecat2Ctrl: CiA402_LocalError → FAULT, 0x603F = 0x3220
  → 电机自动停机 (SpdSetCmd 依赖 Error 标志走停机流程)
  → 电压恢复 (V > 30V)
  → 稳定 2s 后 protect.c: 步骤① 解DC锁 (cDCError=FALSE)
  → 电机继续停机中...
  → protect.c: 步骤② u8Status==MOTOR_STOP → 清 u32ErrorType
  → motor_Ecat2Ctrl: 0x603F = 0
  → cia402appl: !Motor_HasFault() → 清 u8StopFlag → OPERATION_ENABLED
  → STATUS word = 5687, 电机可正常控制 ✅
```

---

## 14. PP 模式定位精度优化（7.28P）

### 14.1 问题

PP 模式下目标位置到达后，电机在末端出现抽动/抖振，根因有**两层**：

| 层级 | 原因 | 现象 |
|------|------|------|
| ① 速度斜坡相移 | 位置环输出经速度斜坡（IncTs/DecTs，本质一阶低通）产生相位滞后，形成正反馈振荡 | 周期性晃动 |
| ② **积分器残留** | 轨迹追踪阶段位置PID积分器累积到较大值（~600 rpm 等效），到位时位置误差骤降为0，但积分器未清零 → 输出瞬时速度脉冲 | **到位瞬间抽动一下** |

### 14.2 解决方案

| 措施 | 说明 | 解决层级 |
|------|------|:--:|
| 到位阈值收紧 | `PP_ARRIVE_THRESHOLD = 50`（原 500，Q19≈0.034°） | ① |
| 到位后全速限幅 | 统一恢复 `i32SpdRpmMax`，不再仅限 `vf==0` 情况 | ① |
| 关闭速度斜坡 | `IncTs/DecTs = 0x7FFFFFFF`，消除相移 | ① |
| **清位置PID积分器** | `Motor_PpClearPositionIntegral()` 在到位时清零 Iout | **②** |
| PID 参数线性插值 | `Spd_PID_para_Linear()` 低速段用 `_start` 参数 | ① |

> **核心原理②**：PP1 轨迹规划通过虚拟目标制造较大的位置误差来驱动速度，位置PID积分器在此过程中持续累积。到位后位置误差骤降至 <50 Q19，P 项≈0，但 I 项未清零会产生瞬时速度脉冲。清零积分器后让其从 0 重新累积来补偿负载转矩，无抽动过渡。

### 14.3 相关配置

| 参数 | 含义 | 默认值 |
|------|------|--------|
| `PP_ARRIVE_THRESHOLD` | 到位阈值 (Q19) | 50 (~0.034°) |
| `ui_M0_i32Q8SpdLow` | 低速段阈值 (Q8 Hz) | — |
| `ui_M0_i32Q8SpdHigh` | 高速段阈值 (Q8 Hz) | — |
| `ui_M0_f32spdKp_start` | 低速段 Kp | — |
| `ui_M0_f32spdKi_start` | 低速段 Ki | — |

---

## 15. 抱闸（Brake）控制（7.13B+）

### 15.1 功能说明

抱闸通过 GPIO 控制电磁制动器，在以下场景自动动作：

| 状态 | 抱闸动作 | 说明 |
|------|:--:|------|
| 电机 STOP | **闭合** (制动) | 防止轴因重力下滑 |
| 电机 RUNNING | **打开** (释放) | 允许电机转动 |
| 故障发生 | **闭合** (制动) | 安全保护 |
| 故障自恢复后 | **保持闭合** | 需先进入 STOP 再切到 RUNNING 才释放 |

### 15.2 相关代码

- `customer_interface.c`: 抱闸 GPIO 配置和开关函数
- `speed_set.c`: `Motor0_SpdSetCmd()` 中判断电机状态控制抱闸

---

## 16. 扭矩传感器（Torque Sensor）

### 16.1 硬件接口

| 项目 | 值 |
|------|-----|
| ADC 模块 | VADC3 |
| ADC 通道 | CH4 (Group 3) |
| 信号类型 | 模拟电压 → ADC → 扭矩 Nm |
| 采样频率 | 建议 1kHz（FOC 中断中调用） |

### 16.2 数据结构

```c
typedef struct {
    int16_t i16RawAdc;       // ADC 原始值
    float   fTorqueNm;       // 滤波后扭矩值 (Nm)
    float   fVoltage;        // ADC 电压 (V)
    float   fZeroOffset;     // 零点 ADC 值 (默认 2048)
    float   fScaleFactor;    // 标定系数 (Nm/LSB)
    float   fLowpassCoeff;   // 低通滤波系数 (默认 0.05)
    uint8_t u8Valid;         // 数据有效标志
} stc_TorqueSensor_t;
```

### 16.3 关键函数

| 函数 | 位置 | 说明 |
|------|------|------|
| `TorqueSensor_Init()` | `motor_ctrl.c` | 初始化传感器参数 |
| `TorqueSensor_Read()` | `motor_ctrl.c` | 读 ADC + 一阶低通滤波 → 扭矩值 |

### 16.4 标定方法

1. 零点标定：无负载时记录 `fZeroOffset`（默认 2048）
2. 量程标定：施加已知扭矩，计算 `fScaleFactor = 已知扭矩 / (ADC - fZeroOffset)`

---

## 17. TwinCAT 调试速查

### 17.1 故障诊断三件套

| SDO | 说明 | 正常值 |
|-----|------|--------|
| `0x6041` | STATUS word | 5687 (0x1637) |
| `0x6061` | Mode of Operation Display | 1 (PP) / 8 (CSP) … |
| `0x603F` | Error Code | 0 |

### 17.2 故障码对照

| 0x603F | 含义 | 内部故障码 |
|--------|------|-----------|
| `0x0000` | 无故障 | ERROR_NONE |
| `0x3210` | DC 过压 | ERROR_DCOVER (0x0020) |
| `0x3220` | DC 欠压 | ERROR_DCUNDER (0x0040) |
| `0x2310` | 过流 | ERROR_SWOC (0x0004) |
| `0xFF01` | HW 过流/短路 | ERROR_HWOC (0x0008) |

### 17.3 控制不了电机的排查顺序

1. 看 `0x6041` → 不是 5687 → CiA 402 状态异常
2. 看 `0x603F` → 非 0 → 有故障未恢复
3. 看 `0x6061` → 是 0 → 模式没切过去（`CIA402_Debug_Close=0`？）
4. 都正常 → 电机层问题（看 `Motor0_stcRunPar.u8Status`）

---

## 附录：相关文档索引

| 文档 | 内容 |
|------|------|
| `README.md` | 工程总览 |
| `添加pdo.md` | 添加 PDO 条目详细步骤 |
| `厂商自定义对象字典.md` | 0x2000~0x3FFF 全部对象说明 |
| `位置环改动说明.md` | 位置环改造详情（多圈跟踪、PI 控制） |
| `问题分析与解决方案.md` | 6 大问题分析（V1） |
| `问题分析与解决方案_v2.md` | 6 大问题分析（V2，含实施记录） |
| `YQY030035-XMC-Ethercat关节电机工程交接文档.md` | 原版交接文档 |
| `note.txt` | 版本历史记录 |
| `list.md` | 问题清单（位置环晃动分析） |
| `错误码对照表.xlsx` | 故障码与 CiA 402 Error Code 对照 |
| `保护功能清单.xlsx` | 保护功能完整清单 |
| `UNIONT_vs_Marvin_功能差距.xlsx` | 竞品功能差距对比 |
