# 工程交接文档

> 项目：`ETHCAT_SSC_AUT_BASE_XMC48_Servo_V0.3.3`
> 日期：2026-08-17
> 作者：QXZ.030079
> 分支：**master** (基于 `定位精度以及各种修改` → 7.23J 起)
> 当前版本：**8.17A**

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
| **0x100A** Software Version | `ecat_def.h` → `DEVICE_SW_VERSION` | **`"8.17A"`** | 固件版本 |
| `0x1018:01` Vendor ID | `ecat_def.h` | `0x00001555` | 不可修改 |
| `0x1018:02` Product Code | `ecat_def.h` | `0x00004800` | 英飞凌 0x4800 |
| `0x1018:03` Revision Number | `ecat_def.h` | `0x1` | 7.30A PDO 布局含 CST |
| `0x1018:04` Serial Number | `ecat_def.h` | `0x0` | 量产时逐台写入 |
| Manufacturer SW Version (SSC internal) | `ecat_def.h` → `DEVICE_SW_VERSION` | `"8.17A"` | 同上 0x100A |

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

## 4. 速度环 PID 分类控制（7.29C）

### 5.1 设计动机

原先速度环 Kp/Ki 不分模式，PP/CSP/CSV/PV 共用一套参数。问题：

| 场景 | 矛盾 |
|------|------|
| CSV/PV 速度启动 | Kp 太高 → 电流过冲；Kp 太低 → 响应慢 |
| PP/CSP 位置跟踪 | Kp 太低 → 跟随滞后；Kp 太高 → 超调振荡 |

### 5.2 实现方案

`Motor0_SpdReg()` 根据 `i32PosCtrlEn` 标志自动切换：

| 模式 | `i32PosCtrlEn` | Kp | Ki | 效果 |
|------|:--:|:--:|:--:|------|
| **PP / CSP** | 1 | **0.85** | **0.00015** | 高刚度，位置跟踪快而紧 |
| **CSV / PV** | 0 | **0.2** | **0.0002** | 低刚度，启动平滑、电流不过冲 |

### 5.3 参数配置

```c
/* customer_interface.c, MOTOR_TYPE == 1 */

/* 速度模式 (CSV/PV) */
float ui_M0_f32spdKp       = 0.2;      // 速度模式 Kp
float ui_M0_f32spdKi       = 0.0002;   // 速度模式 Ki
float ui_M0_f32spdKp_start = 0.2;
float ui_M0_f32spdKi_start = 0.0002;

/* 位置模式 (PP/CSP) */
float ui_M0_f32spdKp_pos   = 0.85;     // 位置模式 Kp（用固定值，不插值）
float ui_M0_f32spdKi_pos   = 0.00015;  // 位置模式 Ki
```

### 5.4 关键代码

```c
/* motor_ctrl.c, Motor0_SpdReg() */
if (Motor0_stcPosSet.i32PosCtrlEn == 1)
{
    /* 位置环在跑 → 用高刚度参数 */
    Motor0_stcPidQ15_SpdReg.i32QN_Kp = Q15(ui_M0_f32spdKp_pos);
    Motor0_stcPidQ15_SpdReg.i32QN_Ki = Q15(ui_M0_f32spdKi_pos);
}
else
{
    /* 纯速度/转矩模式 → 用原参数 + 速度插值 */
    Motor0_stcPidQ15_SpdReg.i32QN_Kp = Spd_PID_para_Linear(ui_M0_f32spdKp, ui_M0_f32spdKp_start);
    Motor0_stcPidQ15_SpdReg.i32QN_Ki = Spd_PID_para_Linear(ui_M0_f32spdKi, ui_M0_f32spdKi_start);
}
```

---

## 5. 添加 PDO 映射条目流程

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

## 6. PDO 映射——客户 IGH 主站对齐（7.29D 完成）

### 6.1 客户 IGH 主站 PDO 布局

客户 IGH 主站期望的标准 CiA 402 PDO mapping，**7.29D 已对齐**：

#### RxPDO (主站 → 从站, TOBJ1600, 10 条)

| # | PDO 编码 | 对象 | 说明 | 位宽 |
|:--:|------|------|------|:--:|
| 1 | `0x60400010` | `0x6040` | Control Word | 16 |
| 2 | `0x607A0020` | `0x607A` | Target Position | 32 |
| 3 | `0x60FF0020` | `0x60FF` | Target Velocity | 32 |
| 4 | `0x60810020` | `0x6081` | Profile Velocity | 32 |
| 5 | `0x60710010` | `0x6071` | Target Torque | 16 |
| 6 | `0x60B20010` | `0x60B2` | Torque Offset | 16 |
| 7 | `0x60720010` | `0x6072` | Max Torque | 16 |
| 8 | `0x60600008` | `0x6060` | Mode of Operation | 8 |
| 9 | `0x60980008` | `0x6098` | Homing Method | 8 |
| 10 | `0x00000008` | (padding) | 占位对齐 | 8 |

#### TxPDO (从站 → 主站, TOBJ1A00, 8 条)

| # | PDO 编码 | 对象 | 说明 | 位宽 |
|:--:|------|------|------|:--:|
| 1 | `0x603F0010` | `0x603F` | Error Code | 16 |
| 2 | `0x60410010` | `0x6041` | Status Word | 16 |
| 3 | `0x606C0020` | `0x606C` | Velocity Actual Value | 32 |
| 4 | `0x60640020` | `0x6064` | Position Actual Value | 32 |
| 5 | `0x60770010` | `0x6077` | Torque Actual Value | 16 |
| 6 | `0x60780010` | `0x6078` | Current Actual Value | 16 |
| 7 | `0x60610008` | `0x6061` | Mode of Operation Display | 8 |
| 8 | `0x00000008` | (padding) | 占位对齐 | 8 |

### 6.2 PDO 映射编码规则

```
0xIIII00SS
  IIII = 对象索引 (如 0x6040, 0x607A)
  SS   = 位宽 (0x20=32bit, 0x10=16bit, 0x08=8bit)
```

padding 条目用 `0x00000008`，index=0 即无实际对象，纯粹凑字节对齐。

### 6.3 修改位置

`SSC/Src/cia402appl.h` → `DefCiA402ObjectValues` 数组：

```c
/* RxPDO */
{10, {0x60400010,0x607A0020,0x60FF0020,0x60810020,0x60710010,
      0x60B20010,0x60720010,0x60600008,0x60980008,0x00000008,
      0,0,0,0,0,0}},

/* TxPDO */
{8, {0x603F0010,0x60410010,0x606C0020,0x60640020,0x60770010,
     0x60780010,0x60610008,0x00000008,
     0,0,0,0,0,0,0,0}},
```

`MAX_PDO_ENTRIES = 16` 已足够，无需扩容。

### 6.4 经验：PDO 映射变更的版本管理

> ⚠️ PDO 布局属于 EtherCAT 接口的一部分，修改后 **Revision (0x1018:03) 必须递增**。

| 修改内容 | SW Version | Revision | XML RevisionNo |
|------|:--:|:--:|:--:|
| 仅改内部算法 | 递增 | 不变 | 不变 |
| 新增/修改 PDO 条目 | 递增 | **递增** | **递增** |

本次从 5 条→10 条 PDO 属于 PDO 布局变更，因此：
- `ecat_def.h`: `REVISION_NUMBER 0x0 → 0x1`
- XML: `RevisionNo="#x00000001"`
- SW: `7.29C → 7.29D`

三处必须一致，否则 TwinCAT 无法匹配 ESI。

### 6.5 CiA402 对象量纲基准（8.13A 确认）

> 本关节（49:1 减速，额定输出 30Nm）CiA402 对象量纲基准如下，主站换算务必一致：

| 对象 | 基准 | 说明 |
|------|------|------|
| `0x607A` Target Position | **电机轴** | Q19，524288 = 电机轴 1 圈 |
| `0x6064` Position Actual Value | **电机轴** | Q19，同上 |
| `0x60FF` Target Velocity | **电机轴** | rpm，电机轴转速 |
| `0x606C` Velocity Actual Value | **电机轴** | rpm，同上 |
| `0x6071` Target Torque | **输出端** | ‰，额定输出转矩 30Nm 的千分比 |
| `0x6077` Torque Actual Value | **输出端** | ‰，同上 |

**关节输出端换算**：输出位置 = 电机轴值 ÷ 49；输出转速 = 电机轴 rpm ÷ 49；输出转矩 = 对象值直接按 30Nm 的千分比。

---

## 7. 厂商自定义对象字典（0x2000~0x3FFF）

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

## 8. 当前已知问题 & 状态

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
| 9 | PDO 布局与客户 IGH 主站对齐 | ✅ 已解决 (7.29D) | RxPDO 5→10条, TxPDO 5→8条, 对齐客户 IGH 主站 PDO |
| 10 | `CIA402_Debug_Close=0` 手动开关 | ⚠️ 待处理 | 应改为根据 EtherCAT OP 状态自动使能 |
| 11 | PDO mapping 容量 8→10 项 | ⚠️ 待部署 | 代码已改，在线固件未更新 |
| 12 | `bDcSyncActive=0` 时无法运行 | ✅ 保持现状 | 当前只跑 DC 模式，不兼容 FreeRun |
| 13 | 板子温度 (0x200B) 读数 25°C 不变 | ✅ 已解决 (7.29) | NTC 已接通，新增温度降额保护 |
| 14 | PP 模式定位精度优化 | ✅ 7.28P 修复 | 到位阈值 50、到位后全速限幅+关闭速度斜坡消除相移振荡，见 §14 |
| 15 | 抱闸（Brake）控制 | ✅ 已加入 | commit 26fdff0 / a66c325，见 §15 |
| 16 | 扭矩传感器（Torque Sensor） | ✅ 已加入 | ADC3 CH4 采样，一阶低通滤波，见 §16 |
| 17 | **36V/48V 满载到不了 60rpm** | ⚠️ 根因确认:欠压(电源功率不足) | 母线跌落<30V→ERROR_DCUNDER |
| 18 | TwinCAT: 0x2016/0x2017 SDO Abort | ⚠️ 待固件实现 | XML已声明,不影响功能 |
| 19 | **保护恢复缺陷:Status Word与0x603F脱节** | ✅ 7.30C已修复 | §23 |

---

## 9. 关键代码路径速查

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

## 10. Debug 常用变量速查

| 变量 | 含义 | 换算 |
|------|------|------|
| `CV0_stcLimit.i32Q8_Iqf` | Iq 电流 Q8 (A) | ÷256×5 = 末端转矩 Nm |
| `Motor0_stcRunPar.u8Status` | 电机状态 | 0=STOP, 1=RUNNING, 2=INIT, 3=STOPPING |
| `Motor0_stcRunPar.u32ErrorType` | 故障码 | 0=无故障, 0x0004=SW过流, 0x0008=HW过流 |
| `Motor0_stcAngleSensor.i32MechAngleValue` | 机械角度 Q19 | ÷524288 = 圈数 |
| `LocalAxes[0].Objects.objStatusWord` | CiA 402 状态字 | 5687 = 正常使能+到位 |
| `LocalAxes[0].Objects.objModesOfOperationDisplay` | 当前模式 | 0x6061, 1=PP, 8=CSP... |
| `bDcSyncActive` | DC 同步激活标志 | TRUE/FALSE |

### STATUS Word 速查表

> 读 0x6041 得到的 decimal 值对应以下状态：

| Dec | 状态 | 下一步 |
|-----|------|--------|
| **0** | 未就绪 | 等 |
| 33 | 准备就绪 | 写 Control Word = 6（Shutdown） |
| 35 | 已上电 | 写 Control Word = 7（Switch On） |
| 39 | 已使能 | 写 Control Word = 15（Enable Operation） |
| **561** | 准备就绪（远程） | 同上，主站接管 |
| **563** | 已上电（远程） | 写 Ctrl = 15 进入使能 |
| 4663 | ⚠️ 使能中，未到位 | 等到达，或检查模式是否正确切换 |
| **5687** | ✅ 正常运转 | 已使能 + 已到位 + 远程控制 |
| 8 | ❌ 故障 | 读 0x603F 查故障码 |
| 5695 | ⚠️ 正常运转但有警告 | 查 Warning 原因 |

> **排障口诀**：不是 5687 → 看 603F → 看 6061 → 查电机层

---

## 11. 保护功能清单（7.29A 更新）

### 11.1 全部保护功能总览

| # | 保护类型 | 检测函数 | 执行周期 | 故障码 | 0x603F | 自动清除 | 使能标志 |
|---|----------|----------|:--:|------|------|:--:|------|
| 1 | DC 过压 | `Protect_DcVoltage0` | 1ms | `ERROR_DCOVER` (0x0020) | 0x3210 | ✅ | `ui_M0_u8VbusProtectEn` |
| 2 | DC 欠压 | `Protect_DcVoltage0` | 1ms | `ERROR_DCUNDER` (0x0040) | 0x3220 | ✅ | `ui_M0_u8VbusProtectEn` |
| 3 | 软件瞬时过流 | `Protect_SwOverCurrent0` | PWM/4 | `ERROR_SWOC` (0x0004) | 0x2310 | ✅ | `ui_M0_u8SwOcProtectEn` |
| 4 | 软件平均过流 | `Protect_SwOverAverCurrent0` | 50ms | `ERROR_AVER_SWOC` | 0x2310 | ✅ | 同 #3 |
| 5 | 硬件过流 | FO 引脚中断 | 即时 | `ERROR_HWOC` (0x0008) | 0xFF01 | ✅ | 硬件 |
| 6 | **堵转 (Lock Rotor)** | `Protect_LockRotor0` | 每 4 个 PWM | `ERROR_LOCK` | 0x7100 | ✅ | `ui_M0_u8LockProtectEn` |
| 7 | **缺相 (Lose Phase)** | `Protect_LosePhase0` | 每 4 个 PWM | `ERROR_LOSE` | 0x7200 | ✅ | `ui_M0_u8LoseProtectEn` |
| 8 | IPM 过温 | `Protect_IpmTemperature0` | 50ms | `ERROR_IPM_TEMP_OVER` | 0x4310 | ✅ | `ui_M0_u8IpmTempProtectEn` |
| 9 | **Iq 温度降额** | `Protect_IpmTemperature0` 内 | 50ms | — (软降额) | — | 自动恢复 | 同上 #8 |
| 10 | 功率超限 | `Motor_PowerFaultClear` | 5ms | `ERROR_POWER_OVER` | 0xFF02 | ✅ | — |
| 11 | 通信丢失 | (预留) | — | `ERROR_COM_LOSE` | — | — | `ui_M0_u8UartProtectEn` |

### 11.2 堵转保护 (Lock Rotor)

**检测原理**：双重判断——速度判断 + 反电动势判断

| 检测方式 | 判定条件 | 参数 |
|----------|----------|------|
| 速度判断 | 转速 < `i16SpdMin`(200rpm) 持续 > `u16SpdLockCntMax`(100×10ms=1s) | `ui_M0_u16LockRotorRpm`, `ui_M0_u16LockRotorTimeMs` |
| 反电动势判断 | EMF 比值 `tan(θ_err)` > 0.8 持续一定时间 | `ui_M0_f32StepOutEmfRatio`, `ui_M0_u16StepOutTimeMs` |

> **注意**：反电动势判断依赖 `Motor0_stcPll`，当前 PLL 观测器未启用（`Motor0_stcPll` 声明被注释），因此实际只有速度判断生效。

**可配置参数** (`customer_interface.c`)：

| 参数 | 默认值 | 说明 |
|------|:--:|------|
| `ui_M0_u8LockProtectEn` | **1** | 堵转保护使能 |
| `ui_M0_u16LockRotorRpm` | 200 rpm | 堵转判定最低转速 |
| `ui_M0_u16LockRotorTimeMs` | 1000 ms | 堵转响应时间 |
| `ui_M0_u8LockRetryTimes` | 5 | 自动重试次数 |
| `ui_M0_u16LockRestartTime5Ms` | 600/5 | 重试间隔 (5ms 单位) |
| `ui_M0_u16LockClearRetryTime5Ms` | 30000/5 | 重试计数器清零时间 |

### 11.3 缺相保护 (Lose Phase)

**检测原理**：比较三相电流差异——正常时三相电流对称，缺相时某两相电流差显著大于第三相。

```
if (max(UV_err, UW_err, VW_err) - min(...) > min(...))
    → 缺相类型1 (电流不平衡)
else if (三相电流均 < 检测上限 且 Iq参考 > 检测上限)
    → 缺相类型2 (有指令但无电流)
```

**可配置参数** (`customer_interface.c`)：

| 参数 | 默认值 | 说明 |
|------|:--:|------|
| `ui_M0_u8LoseProtectEn` | **1** | 缺相保护使能 |
| `ui_M0_LoseShiftBit` | 13 | 检测周期 = 2^13 次采样 |
| `ui_M0_LoseDetectDelayMs` | 1000 ms | 上电后延迟检测时间 |
| `ui_M0_LoseDetectLowLimtA` | Q8(0.3) | 电流检测下限(8.13A: 0.3A以下跳过,防空载低速误报) |
| `ui_M0_LoseDetectUpLimtA` | Q8(0.3) | 电流检测上限 |
| `ui_M0_u8LoseRetryTimes` | 5 | 自动重试次数 |

### 11.4 保护阈值汇总

| 保护类型 | 阈值变量 | 默认值 | 单位 | 可运行时修改 |
|----------|------|:--:|------|:--:|
| 软件瞬时过流 | `ui_M0_f32CurrentMaxA` | 30 | A | ❌ |
| 软件平均过流 | `ui_M0_f32CurrentAverMaxA` | 25 (>200ms) | A | ❌ |
| 电流环输出上限 | `ui_M0_f32CloseLoopIpeakMaxA` | 55 | A | ❌ (CST 模式由 0x6072 改写) |
| 硬件过流 | FO 引脚 | — | — | ❌ |
| DC 过压 | `ui_M0_u16VbusMaxV` | 80 | V | ✅ SDO 0x2014 |
| DC 欠压 | `ui_M0_u16VbusMinV` | 30 | V | ✅ SDO 0x2015 |
| 紧急过压 | `ui_M0_u16VbusEmgMaxV` | 65 | V | ❌ |
| 紧急欠压 | `ui_M0_u16VbusEmgMinV` | 18 | V | ❌ |
| IPM 过温 | `ui_M0_u8IpmTempMax` | 100 | ℃ | ❌ |
| 温度降额起始 | `ui_M0_i16TempDerateStart` | 85 | ℃ | ❌ |
| 温度降额最低% | `ui_M0_u8TempDerateMinPct` | 40 | % | ❌ |
| 堵转最低转速 | `ui_M0_u16LockRotorRpm` | 200 | rpm | ❌ |

### 11.5 错误码完整对照表

| 内部故障码 | 值 | CiA 402 Error Code (0x603F) | TwinCAT 显示 | 说明 |
|-----------|:--:|------|------|------|
| `ERROR_NONE` | 0x0000 | 0x0000 | — | 无故障 |
| `ERROR_SWOC` | 0x0004 | 0x2213 | Over Current (ramp) | 软件瞬时过流 |
| `ERROR_HWOC` | 0x0008 | 0x2250 | Short Circuit (device) | 硬件过流/短路 |
| `ERROR_ADOFFSET` | 0x0010 | 0x5210 | Measurement Circuit | ADC 偏置异常 |
| `ERROR_DCOVER` | 0x0020 | 0x3210 | DC Link Over Voltage | DC 母线过压 |
| `ERROR_DCUNDER` | 0x0040 | 0x3220 | DC Link Under Voltage | DC 母线欠压 |
| `ERROR_IPM_TEMP_OVER` | 0x0080 | 0x4310 | Excess Temp (Drive) | IPM 过温 |
| `ERROR_COM_LOSE` | 0x0100 | 0x7500 | Communication | 通信丢失 |
| `ERROR_POWER_OVER` | 0x0200 | 0x7100 | Power Error | 功率超限 |
| `ERROR_MOTORTEMP_OVER` | 0x0400 | 0x4210 | Excess Temp (Device) | 电机过温（预留） |
| `ERROR_VAC_UNDER` | 0x0800 | 0x3120 | Mains Under Voltage | 交流欠压（预留） |
| `ERROR_CLASSB_ERROR` | 0x1000 | 0x7400 | Computation Circuit | IEC 60730 B类安全 |
| `ERROR_AVER_SWOC` | 0x2000 | 0x2310 | Continuous Over Current | 软件平均过流 |
| `ERROR_OVER_SPEED` | 0x4000 | 0x7310 | Speed Error | 超速 |
| `ERROR_ANGLE_SENSOR` | 0x8000 | 0x7300 | Sensor Error | 编码器故障（预留） |
| `ERROR_LOCK` | 0x0001 | 0x7121 | Motor Blocked | 堵转 |
| `ERROR_LOSE` | 0x0002 | 0x3130 | Phase Failure | 缺相 |

---

## 12. 历史版本演变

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
| **V0.3.3 (7.29A)** | **过温保护+Iq降额、启用堵转/缺相保护(修正函数名)、保护功能清单+错误码对照表** |
| **V0.3.3 (7.29B)** | **修复Iq降额误改i32_E0Max致位置环震荡、降额移至CV0_LimitCtrl、LED P0.11 GPIO修复、堵转加位置误差门限** |
| **V0.3.3 (7.29C)** | **速度环位置/速度模式独立KpKi参数、XML对齐ecat_def.h(ProductCode+Revision)** |
| **V0.3.3 (7.29D)** | **PDO映射对齐客户IGH主站(RxPDO 10条+TxPDO 8条)、CST 3000rpm速度PI限速、启动完成前跳过堵转检测** |
| **V0.3.3 (7.30A)** | **CST标准CiA402 PDO映射(RxPDO 7条+TxPDO 6条)、死区500ns→70ns GaN适配、0x6502=901含CST、add_cst.xml ESI升级** |
| **V0.3.3 (7.30C)** | **修复保护恢复缺陷:DC/OC清u32ErrorType前加固故障标志检查,防止State与ErrorCode脱节** |

---

## 13. 下一步待办

1. **[高优先]** ~~按客户 IGH 主站 PDO 布局对齐对象字典和 ESI XML~~ ✅ 7.29D 已完成：RxPDO 10条+TxPDO 8条，Revision→0x1
2. **[高优先]** `CIA402_Debug_Close` 改为根据 EtherCAT OP 状态自动使能
3. **[中优先]** 编码器校零边界保护 + 校零成功验证
4. **[中优先]** 部署 PDO mapping 10 项容量到在线固件
5. **[中优先]** 扭矩传感器标定系数实测确认（`fScaleFactor` 当前为 0）
6. **[低优先]** 相序自动检测
7. **[低优先]** ~~排查板子温度 ADC 读数（P15.4 NTC）~~ ✅ 7.29 已完成：NTC 已接通，新增温度降额保护
8. **[低优先]** 验证抱闸在高负载重力轴上的制动效果

---

## 14. DC 过/欠压故障自恢复机制（7.24A 修复）

### 14.1 问题背景

原代码 DC 过/欠压触发后存在 **3 层死锁**，导致无法自恢复：

| 层级 | 死锁原因 | 涉及文件 |
|------|----------|----------|
| ① DC保护层 | 恢复要求 `MOTOR_STOP`，但故障处理 `return` 阻断了停机流程 | `protect.c`, `speed_set.c` |
| ② CiA402层 | Fault Reset (0x0080) 清状态机 FAULT，但 `u32ErrorType` 未清，下一周期 `CiA402_RealMotionFeedBack` 重新推入 FAULT | `cia402appl.c`, `motor_Ecat2Ctrl.c` |
| ③ 停机标志 | 故障恢复后 `u8StopFlag` 保持 1，`Motor0_SpdSetCmd` 持续清零速度命令 | `speed_set.c` |

### 14.2 修复方案（两步恢复）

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

### 14.3 恢复阈值（可通过 SDO 实时修改）

| 参数 | 触发 | 恢复 | 延迟 | SDO |
|------|------|------|:--:|------|
| 过压 | > 80V | < 80V | 50ms / 2000ms | `0x2014` |
| 欠压 | < 30V | > 30V | 200ms / 2000ms | `0x2015` |
| 紧急过压 | > 65V | < 80V | 立即 | — |
| 紧急欠压 | < 18V | > 30V | 立即 | — |

### 14.4 自恢复完整流程（7.24A）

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

## 15. PP 模式定位精度优化（7.28P）

### 15.1 问题

PP 模式下目标位置到达后，电机在末端出现抽动/抖振，根因有**两层**：

| 层级 | 原因 | 现象 |
|------|------|------|
| ① 速度斜坡相移 | 位置环输出经速度斜坡（IncTs/DecTs，本质一阶低通）产生相位滞后，形成正反馈振荡 | 周期性晃动 |
| ② **积分器残留** | 轨迹追踪阶段位置PID积分器累积到较大值（~600 rpm 等效），到位时位置误差骤降为0，但积分器未清零 → 输出瞬时速度脉冲 | **到位瞬间抽动一下** |

### 15.2 解决方案

| 措施 | 说明 | 解决层级 |
|------|------|:--:|
| 到位阈值收紧 | `PP_ARRIVE_THRESHOLD = 50`（原 500，Q19≈0.034°） | ① |
| 到位后全速限幅 | 统一恢复 `i32SpdRpmMax`，不再仅限 `vf==0` 情况 | ① |
| 关闭速度斜坡 | `IncTs/DecTs = 0x7FFFFFFF`，消除相移 | ① |
| **清位置PID积分器** | `Motor_PpClearPositionIntegral()` 在到位时清零 Iout | **②** |
| PID 参数线性插值 | `Spd_PID_para_Linear()` 低速段用 `_start` 参数 | ① |

> **核心原理②**：PP1 轨迹规划通过虚拟目标制造较大的位置误差来驱动速度，位置PID积分器在此过程中持续累积。到位后位置误差骤降至 <50 Q19，P 项≈0，但 I 项未清零会产生瞬时速度脉冲。清零积分器后让其从 0 重新累积来补偿负载转矩，无抽动过渡。

### 15.3 相关配置

| 参数 | 含义 | 默认值 |
|------|------|--------|
| `PP_ARRIVE_THRESHOLD` | 到位阈值 (Q19) | 50 (~0.034°) |
| `ui_M0_i32Q8SpdLow` | 低速段阈值 (Q8 Hz) | — |
| `ui_M0_i32Q8SpdHigh` | 高速段阈值 (Q8 Hz) | — |
| `ui_M0_f32spdKp_start` | 低速段 Kp | — |
| `ui_M0_f32spdKi_start` | 低速段 Ki | — |

---

## 16. 抱闸（Brake）控制（7.13B+）

### 16.1 功能说明

抱闸通过 GPIO 控制电磁制动器，在以下场景自动动作：

| 状态 | 抱闸动作 | 说明 |
|------|:--:|------|
| 电机 STOP | **闭合** (制动) | 防止轴因重力下滑 |
| 电机 RUNNING | **打开** (释放) | 允许电机转动 |
| 故障发生 | **闭合** (制动) | 安全保护 |
| 故障自恢复后 | **保持闭合** | 需先进入 STOP 再切到 RUNNING 才释放 |

### 16.2 相关代码

- `customer_interface.c`: 抱闸 GPIO 配置和开关函数
- `speed_set.c`: `Motor0_SpdSetCmd()` 中判断电机状态控制抱闸

---

## 17. 扭矩传感器（Torque Sensor）

### 17.1 硬件接口

| 项目 | 值 |
|------|-----|
| ADC 模块 | VADC3 |
| ADC 通道 | CH4 (Group 3) |
| 信号类型 | 模拟电压 → ADC → 扭矩 Nm |
| 采样频率 | 建议 1kHz（FOC 中断中调用） |

### 17.2 数据结构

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

### 17.3 关键函数

| 函数 | 位置 | 说明 |
|------|------|------|
| `TorqueSensor_Init()` | `motor_ctrl.c` | 初始化传感器参数 |
| `TorqueSensor_Read()` | `motor_ctrl.c` | 读 ADC + 一阶低通滤波 → 扭矩值 |

### 17.4 标定方法

1. 零点标定：无负载时记录 `fZeroOffset`（默认 2048）
2. 量程标定：施加已知扭矩，计算 `fScaleFactor = 已知扭矩 / (ADC - fZeroOffset)`

---

## 18. IPM 过温保护与温度降额（7.29 新增）

### 18.1 设计思路：为什么降 Iq 电流而不是直接降功率

伺服驱动器过温保护有 3 种常见方案：

| 方案 | 做法 | 优点 | 缺点 |
|------|------|------|------|
| **① Iq 电流降额** ← 本工程采用 | 温度升高 → 线性降低 `i32_E0Max`（Iq PI 输入限幅） | 直接抑制发热根源（$I^2R$）；实现简单；与转矩成正比、线性好 | 高速轻载时可能过度限制 |
| ② 功率降额 | 温度升高 → 限制 $P = T \times \omega$ | 理论上最优 | 需要额外的功率计算和二维查表，实现复杂 |
| ③ 速度-电流二维降额 | 低速段不降额，高速段降额 | 兼顾低速大力矩需求 | 标定工作量大，需要二维曲线 |

**选择方案①的理由**：

- IPM 模块的发热主因是导通损耗 $P_{cond} = I^2 \times R_{ds(on)}$，与电流平方成正比
- 降 Iq 电流 = 直接减少发热量，是温升最有效的负反馈手段
- 代码改动最小：只需修改 `Motor0_stcPidQ12_IqReg.i32_E0Max/Min`，电流环本身已有完善的限幅机制
- 对于本关节电机（75Nm、49:1 减速比），大部分工况是低速大转矩，Iq 降额等价于实际功率降额

> **工程经验**：工业伺服（如汇川、台达、松下）普遍采用 Iq 降额方案。真正需要二维功率降额的是主轴电机（高速+恒功率区），关节电机用 Iq 降额足够。

### 18.2 降额曲线

```
IqMax(%)
 100% ┤────────┐                    ← T ≤ 85℃: 正常工作区, 不降额
      │         ＼
      │          ＼                  ← 85~100℃: 线性降额区
      │           ＼                  IqMax = 100% → 40%
  40% ┤            ────────────     ← T ≥ 100℃: 触发 ERROR_IPM_TEMP_OVER
      │            │           │       但 Iq 仍保持 40% 最低限幅
      └────────────┼───────────┼──→ 温度(℃)
                85℃         100℃
             (DerateStart)  (MaxTemp)
```

> 注意：即使触发过温故障，Iq 仍保留 40% 最低输出——目的是让电机在不过热的前提下仍能提供最小保持力矩，防止重力轴坠落。这是工业伺服的常见做法。

### 18.3 降额公式

设 $T$ 为当前温度，$T_{start}$ 为降额起始温度，$T_{end}$ 为降额终止温度，$P_{min}$ 为最低百分比：

$$DerateFactor = \begin{cases}
1.0 & T \leq T_{start} \\
1.0 - \dfrac{(1.0 - P_{min}) \times (T - T_{start})}{T_{end} - T_{start}} & T_{start} < T < T_{end} \\
P_{min} & T \geq T_{end}
\end{cases}$$

$$Iq_{max\_derated} = Iq_{max\_nominal} \times DerateFactor$$

代码中全部用 Q8 定点运算，避免浮点：

```c
// 标称值: Q8(ui_M0_f32CloseLoopIpeakMaxA)  → 例: Q8(55.0) = 14080
// 降额系数: i16DerateFactorQ8               → 例: 256=100%, 102≈40%
// 降额后: (14080 × 102) >> 8 = 5610        → Q8(21.9A)
i32DeratedMax = (i32IqMaxNominal * i16DerateFactorQ8) >> 8;
```

### 18.4 可配置参数

| 参数 | 默认值 | 说明 | 定义位置 |
|------|:--:|------|----------|
| `ui_M0_u8IpmTempProtectEn` | **1** (开启) | 过温保护总使能；=0 则恢复满额、不报故障 | `customer_interface.c` |
| `ui_M0_u8IpmTempMax` | 100℃ | 过温故障触发阈值 | `customer_interface.c` |
| `ui_M0_u8IpmTempExtHigh` | 90℃ | 故障恢复阈值（回差 10℃ 防抖） | `customer_interface.c` |
| `ui_M0_i16TempDerateStart` | 85℃ | 降额起始温度 | `customer_interface.c` |
| `ui_M0_u8TempDerateMinPct` | 40% | 最低电流百分比（防止重力轴坠落） | `customer_interface.c` |

> **调参建议**：
> - `DerateStart` 建议设为 IPM 额定温度 −15℃，让降额有足够的缓冲区间
> - `DerateMinPct` 对于重力轴不能设太低（保持力矩），水平轴可设到 20%
> - `RecoverTemperature` 建议比 `MaxTemp` 低 10℃（回差），避免边界抖动

### 18.5 执行流程

```
Timer0_Event() [50ms 周期]
  └→ Protect_IpmTemperature0(ADC值, &Motor0_stcProtectIpmTemp)
       ├─ 读 ADC → 一阶低通滤波
       ├─ 查 Board_NTC_table[] → i16Temperature (℃)
       ├─ [u8En==0] → 恢复满额, return
       ├─ 计算 DerateFactorQ8 (线性插值)
       ├─ 写入 Motor0_stcPidQ12_IqReg.i32_E0Max/Min
       └─ [T > MaxTemp] → ERROR_IPM_TEMP_OVER
          [T < RecoverTemp && cTempOver] → 清除故障
```

CST 模式额外保护（`motor_Ecat2Ctrl.c`）：
```
CiA402_RealMotionControl() [每个 EtherCAT 周期]
  └→ case CST:
       ① 根据 objMaxTorque 计算 IqMax
       ② 叠加温度降额: i32_E0Max = (IqMax × DerateFactorQ8) >> 8
       ③ 限幅后写入 Iq_target
```

### 18.6 关键实现文件

| 函数/代码 | 位置 | 说明 |
|-----------|------|------|
| `Protect_IpmTemperature0()` | `protect.c:663` | 温度读取 + 降额计算 + 故障判断，50ms 周期 |
| CST 模式降额叠加 | `motor_Ecat2Ctrl.c:92` | CST 模式下在 `objMaxTorque` 限幅基础上叠加温度降额 |
| 降额系数存储 | `stc_ProtectIpm_t.i16DerateFactorQ8` | Q8 格式, 256=100%, 102≈40% |
| 降额参数初始化 | `motor_ctrlInit.c:153` | 从 customer_interface 读配置到 protect 结构体 |

### 18.7 调试监控

| 监控点 | 变量/SDO | 说明 |
|--------|----------|------|
| SDO `0x200B` | `sBoardTemp` | 当前板子温度 (℃) |
| IAR Watch | `Motor0_stcProtectIpmTemp.i16DerateFactorQ8` | 当前降额系数 (Q8, 256=100%) |
| IAR Watch | `Motor0_stcPidQ12_IqReg.i32_E0Max` | 当前 Iq 电流限幅 (Q8 A) |
| IAR Watch | `Motor0_stcProtectIpmTemp.i32TempAdLpf` | NTC ADC 滤波值 |
| IAR Watch | `Motor0_stcProtectIpmTemp.cTempOver` | 过温故障标志 |

### 18.8 验证方法

1. **常温验证**：确认 `i16DerateFactorQ8 = 256`，IqMax = 55A 满额
2. **降额区验证**：用热风枪加热 NTC 到 90℃，观察 `i16DerateFactorQ8` 线性下降、IqMax 随之降低
3. **故障区验证**：加热到 100℃+，确认 `ERROR_IPM_TEMP_OVER` 置位、SDO `0x603F = 0x4310`
4. **恢复验证**：降温到 90℃ 以下，确认故障自动清除、IqMax 恢复

---

## 19. TwinCAT 调试速查

### 19.1 故障诊断三件套

| SDO | 说明 | 正常值 |
|-----|------|--------|
| `0x6041` | STATUS word | 5687 (0x1637) |
| `0x6061` | Mode of Operation Display | 1 (PP) / 8 (CSP) … |
| `0x603F` | Error Code | 0 |

### 19.2 故障码对照

| 0x603F | 含义 | 内部故障码 |
|--------|------|-----------|
| `0x0000` | 无故障 | ERROR_NONE |
| `0x3210` | DC 过压 | ERROR_DCOVER (0x0020) |
| `0x3220` | DC 欠压 | ERROR_DCUNDER (0x0040) |
| `0x2310` | 过流 | ERROR_SWOC (0x0004) |
| `0xFF01` | HW 过流/短路 | ERROR_HWOC (0x0008) |
| `0x4310` | IPM 过温 | ERROR_IPM_TEMP_OVER |

### 19.3 控制不了电机的排查顺序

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

---

## 20. PWM 死区时间配置与 GaN 适配（7.30）

### 20.1 死区时间计算

```
死区 tick = ui_M0_f32DeadTimeUs × PWM_FREQUENCY_Mhz
实际死区  = tick × (1 / 72MHz) = tick × 13.89ns
```

| 参数 | 值 | 说明 |
|------|-----|------|
| `PWM_FREQUENCY_Mhz` | 72 | XMC4800 CCU8 死区时钟 (DTC_DIV_1) |
| CCU8 计数器 | 8-bit (0-255) | 最大死区 255 × 13.89ns ≈ 3.54µs |

### 20.2 死区时间变更历史

| 日期 | `ui_M0_f32DeadTimeUs` | tick | 实际死区 | 适用器件 | 备注 |
|------|:--:|:--:|:--:|------|------|
| 原始 | 0.5 | 36 | **500 ns** | IPM/IGBT | 原厂默认，适合大功率 IPM |
| 7.30 | 0.153 | 11 | **153 ns** | GaN | 首次 GaN 适配，运转正常 |
| **7.30 (当前)** | **0.07** | **5** | **69.4 ns** | GaN | 进一步收紧，留合理余量 |

### 20.3 死区改动影响链

修改 `customer_interface.c` 中 `ui_M0_f32DeadTimeUs` 一处，以下三处自动同步：

| # | 受影响的代码 | 作用 |
|---|-------------|------|
| 1 | `chip_init.c:104` → `PWM_CCU8_SetDeadTime()` | CCU8 硬件死区寄存器 (DC1R) |
| 2 | `motor_ctrlInit.c:402` → `Motor0_stcSvmGen.i16DeadTime` | SVPWM 软件死区基准 |
| 3 | `motor_ctrlInit.c:455` → `stc_DtCfg.u16PwmDeadTime` | 死区补偿算法 (DtComp) |

### 20.4 GaN vs IPM 死区选择建议

| 器件 | 推荐死区 | 推荐 tick | 原因 |
|------|:--:|:--:|------|
| IPM/IGBT | 500ns - 2µs | 36-144 | 关断延迟大 (200-500ns) |
| GaN HEMT | 50ns - 100ns | 4-7 | 关断极快 (5-15ns) |

### 20.5 GaN 死区验证注意事项

1. **验证死区寄存器**：IAR Memory 窗口读 `0x40020150` (CCU80_CC80_DC1R)，值为 `0xRRFF`（RR=上升沿 tick, FF=下降沿 tick），5 tick 时应为 `0x0505`
2. **初次校准电流**：死区改小后有效输出电压升高，初始校准电流会上升（实测 +40%），属于正常现象
3. **满载高温测试**：高温下 GaN 关断延迟增加 50-100%，满载跑一段时间确认管子无异常温升
4. **死区补偿状态**：当前 `ui_M0_u8DtCompEn = 0`（关闭），70ns 死区非线性极小，一般不需要开启
5. **谨慎设到 ≤4 tick (55ns)**：此时余量仅 20-35ns，高温+满载下可能不够

---

## 21. CST 标准 CiA 402 PDO 映射（7.30A）

### 21.1 背景

原固件 CST 模式通过 vendor 自定义 PDO 传递扭矩指令（非标准 0x6071），在 TwinCAT 中需手动配置 PDO mapping。7.30A 将 CST 相关对象加入 ESI XML 的标准 PDO 映射，实现 TwinCAT NC 轴即插即用。

### 21.2 修改文件

| 文件 | 修改内容 |
|------|----------|
| `SSC/UNIONT_ECT_Cia402_V26072000_add_cst.xml` | 取消注释 CST PDO 条目，更新映射对象 |
| `SSC/Src/ecat_def.h` | `DEVICE_SW_VERSION` → `"7.30A"` |

### 21.3 PDO 映射变更

**RxPDO `0x1600` (7 entries)：**

| # | 对象 | 位宽 | 用途 | 变更 |
|:--:|------|:--:|------|:--:|
| 1 | `0x6040` Control Word | 16 | 状态机控制 | 不变 |
| 2 | `0x6060` Mode of Operation | 8 | 写 10=CST | 不变 |
| 3 | pad | 8 | 对齐 | 不变 |
| 4 | `0x607A` Target Position | 32 | PP/CSP 用 | 不变 |
| 5 | `0x60FF` Target Velocity | 32 | CSV/PV 用 | 不变 |
| 6 | **`0x6071` Target Torque** | 16 | **CST 扭矩指令** | **新增** |
| 7 | `0x60B2` Torque Offset | 16 | 扭矩偏置 | **新增** |
| 8 | `0x6072` Max Torque | 16 | 扭矩限制 | **新增** |

**TxPDO `0x1A00` (6 entries)：**

| # | 对象 | 位宽 | 用途 | 变更 |
|:--:|------|:--:|------|:--:|
| 1 | `0x6041` Status Word | 16 | 状态反馈 | 不变 |
| 2 | pad | 16 | 对齐 | 不变 |
| 3 | `0x6064` Position Actual | 32 | 位置反馈 | 不变 |
| 4 | `0x606C` Velocity Actual | 32 | 速度反馈 | 不变 |
| 5 | **`0x6077` Torque Actual** | 16 | **CST 扭矩反馈** | **新增** |
| 6 | **`0x6078` Current Actual** | 16 | **电流反馈** | **新增** |
| 7 | `0x6061` Mode Display | 8 | 当前模式 | 不变 |
| 8 | pad | 8 | 对齐 | 不变 |

### 21.4 XML 关键改动

- `0x1600` 名称: `csp/csv/pp RxPDO` → `csp/csv/pp/cst RxPDO`
- `0x1A00` 名称: `csp/csv/pp TxPDO` → `csp/csv/pp/cst TxPDO`
- `0x1600` 条目: 4→7, BitSize 144 不变 (已预留)
- `0x1A00` 条目: vendor(0x2021/0x2024) → 标准(0x6077/0x6078), BitSize 176→144
- `0x6502` Supported Modes: 256→901 (增加 CST)
- 模块字典中 `0x6071/0x6072/0x60B2/0x6077/0x6078` 已注册 (PdoMapping=r/t)

### 21.5 TwinCAT 效果对比

| 操作 | 旧 ESI | 新 ESI (add_cst) |
|------|--------|------|
| 切 CST 模式 | 手动 SDO `CoeWrite 0x6060 10` | NC 任务自动 |
| 设扭矩指令 | 手动 SDO 或自定义 PDO | `Drive.Torque` 直接 link |
| 读实际扭矩 | SDO 轮询 | PDO 自动更新 |
| 读实际电流 | 不支持 | PDO 自动更新 |
| NC 轴 activate | 可能报错 | 0x6502=901 声明支持 |

---

## 22. TwinCAT 已知问题

### 22.1 0x2016/0x2017 SDO Abort（7.30 发现）

**现象**：
```
'TwnCAT' InitUp 0x2016:00 SDO Abort (0x06020000 - Object does not exist)
'TwnCAT' InitUp 0x2017:00 SDO Abort (0x06020000 - Object does not exist)
```

**原因**：`add_cst.xml` 设备字典中声明了 `0x2016` (Fault Count) 和 `0x2017` (Fault Retry Limit)，但固件 SSC 对象字典未注册这两个对象。TwinCAT NC 初始化时尝试读取，从站返回对象不存在。

**影响**：不影响功能，NC 轴仍能正常进入 OP。仅日志报错。

**状态**：✅ 已在 8.17A 修复（2026-08-17）。固件已注册 0x2016/0x2017，TwinCAT InitUp abort 消除。

**处理方案（已实现）**：
- `union402appl.h`: 已声明 `sFaultCount` (UINT16, RO, 默认0) 与 `sFaultRetryLimit` (UINT16, RW, 默认10)
- `cia402appl.h`: 已在 SDO 数组注册 0x2016/0x2017（DEFTYPE_UNSIGNED16）
- `motor_Ecat2Ctrl.c` `CiA402_RealMotionFeedBack`: 新故障上升沿 `sFaultCount++`，0x2016 实时反映故障累计次数

**验证**：重新编译烧录后 TwinCAT InitUp 读 0x2016/0x2017 不再 SDO Abort；0x2016 返回故障累计次数，0x2017 可写重试上限（默认 10）。

---

## 23. CiA402 SSC 示例代码缺陷修复（7.30C）

### 23.0 背景

`cia402appl.c` 来自 **Beckhoff SSC V5.13 示例代码**（`SSC/Src/cia402appl.c` 头注释：`Beckhoff Automation GmbH`）。Beckhoff 提供的仅是可编译的骨架，多处逻辑为桩代码（如 ramp 函数全部 `#warning "Implement..."` + `return TRUE`）。7.30C 修复了导致 Status Word 与 0x603F 脱节的 4 个关键缺陷。

### 23.1 缺陷清单

| # | 缺陷 | 位置(L) | 现象 |
|---|------|:--:|------|
| ① | FAULT_REACTION 中 `return` 跳过 `objStatusWord` 赋值 | 583 | 故障后 Status Word 保持旧值(1591) |
| ② | `CiA402_LocalError` 每周期覆盖 `i16State` | 694 | 状态锁在 FAULT_REACTION,进不了 FAULT |
| ③ | FAULT 状态 `\|= 0x0008` 不清理残留位 | 597 | 显示 5640 而非 520 |
| ④ | 过渡 ramp 全是 `return TRUE` 桩代码 | 789 | 无实际 ramp,瞬间完成(对本应用无影响) |

### 23.2 修复

| # | 修复方案 |
|---|------|
| ① | `return` 前加 `objStatusWord = (StatusWord \| REMOTE)` |
| ② | 加判断: `i16State != FAULT_REACTION && != FAULT` 才写入 |
| ③ | 先 `&= ~STATUSWORD_STATE_MASK` 再 `\|=` |
| `protect.c` | DC 恢复: +check `!cDCError && !cDCUnder && !cDCOver` |
| `protect.c` | OC 恢复: +check `!cSwOver && !cHwOver` |

---

## 24. 速度环启动超调修复（lings）

### 24.1 现象

CSV/PV 模式启动时，速度环输出 `i32_Out` 和 IqRef 同时冲高（约 2.5× 稳态值），调节 Kp/Ki 无效。

### 24.2 诊断过程

1. Scope 确认 **IqRef 先跳** → 问题在速度环上游
2. Pout 监控显示 **极其高** → P 项 `(E0-E1)×Kp` 异常
3. 排除速度环 PI 正常输出（Kp=0.2、Ki=0.0002 数学上不可能短时间推到观测值）
4. 定位根因：**E1 预置时机错误**

### 24.3 根因

`Motor0_SetCtrlMode()` 在 main 循环中设置 `u8SpeedPiEn=1`，触发 E1 预置。但此时启动尚未开始。启动库 `Motor0_Startup()` 管理电机 100ms+ 后完成，速度环接管时 E1 已不等于当前误差，`(E0-E1)×Kp` 产生巨大 Pout。

```
时间轴：
  T0: Motor0_SetCtrlMode → u8SpeedPiEn=1 → E1=误差A
  T0~T100ms: 启动库管理电机（速度环输出被忽略，E1 过期）
  T100ms: 启动完成，PI 接管 → 误差已变为 B ≠ A → Pout=(B-A)×Kp → 💥
```

### 24.4 修复

`motor_ctrl.c` → `Motor0_SpdReg()`，在启动完成瞬间重新预置 E1：

```c
// 新增变量
static uint8_t u8StartupDonePrev = 0;

// Motor0_SpdReg() 内，Pid_Inc 之前：
/* 启动完成瞬间重新预置E1 */
if (u8StartupDonePrev == 0 && Motor0_stcRunPar.u8StartupCompleteFlag == 1)
{
    Motor0_stcPidQ15_SpdReg.i32_E1 = TempSpeedError;
}
u8StartupDonePrev = Motor0_stcRunPar.u8StartupCompleteFlag;
```

### 24.5 配套修复

| 文件 | 修改 | 说明 |
|------|------|------|
| `motor_SetRunMode.c` | CSV 补斜坡参数 | `Motor_SetCsvTarget` 新增 IncTs/DecTs 设置，避免继承旧模式值 |
| `motor_SetRunMode.c` | PP1 死代码清理 | 删除到达后无效的 `0x7FFFFFFF` 赋值（`u8ChangeSpeedEn=0` 已跳过标准斜坡） |
| `motor_ctrlInit.c` | 停波清零电流 PI | `Motor0_Stop()` Stage 3 清零 Id/Iq PI 的 Out/OutPre/QN_Iout |

### 24.6 后续优化（8.05A）

**速度 LPF 自适应**：原 20Hz 固定截止在 3000rpm（50Hz）时严重衰减速度反馈，导致速度环振荡。改为 min=5Hz / max=150Hz，比例自适应。

**增量 PID 抗积分饱和**：`pid.c` → `Pid_Inc()`，输出限幅时清零 `i32QN_Iout`，防止反向时积分"泄洪"延迟。

**正反转 P 项尖峰**：`motor_ctrl.c` → `Motor0_SpdReg()`，误差突变 >0.5Hz 时预置 E1=当前误差，消除方向切换时的 Pout 冲击。

**过温分级保护**：90°C 触发 StatusWord bit11 警告+降额，100°C 触发故障停机。

**其他修复**：
| 文件 | 修改 |
|------|------|
| `pid.c` | 抗积分饱和（限幅清零 i32QN_Iout） |
| `motor_ctrl.c` | 误差突变 E1 预置（正反转保护） |
| `customer_interface.c` | LPF 5~150Hz 自适应、功率上限 200→400W |
| `motor_Ecat2Ctrl.c` | 过温警告 bit11、DC 过/欠压 SDO 同步 |
| `protect.c` | 平均过流改用 IsUse(RMS)、缺相低电流门限 |
| `motor_Ecat2Ctrl.c` | objCurrentActualValue 直写 IsUse（宏展开 bug） |

### 24.7 硬件故障锁存（8.05A）

**HWOC（硬件过流）锁存**：`protect.c` → `Protect_OverCurrentErrorClear0`，从自动清除列表中移除 ERROR_HWOC。FO 引脚触发 = 硬件短路，仅下电或 FaultReset 可清除。

**LOCK（堵转）锁存**：`protect.c` → `Protect_LockRotorErrorClear0` 整函数 `#if 0` 禁用自动恢复。堵转 = 机械故障，仅下电或 FaultReset 可清除。

**错误码对照表更新**：`错误码对照表_V2.xlsx`，17 个故障码全部对齐 CiA402 标准（含 hex/dec/恢复条件）。

**CST per-mille 适配**：`motor_Ecat2Ctrl.c`，0x6071/0x6072/0x6077 按 CiA402 千分比额定转矩映射，MOTOR_TYPE 切换额定值。

### 24.8 版本

SW Version → `"8.06A"`

---

## 25. DC 反复故障锁存 + 缺相 2-Shunt 修复（8.05B）

### 25.1 DC 过/欠压重试计数器拆分

**问题**：`protect.h` 中 DC 保护结构体原来 `u8RetryCnt` 一个计数器被过压和欠压共用。过压 2 次 + 欠压 1 次 = 3 次 → 锁存，但过压和欠压性质不同，不应互相累加。

**修复**：

| 文件 | 修改 |
|------|------|
| `protect.h` | `u8RetryCnt` 拆为 `u8OverRetryCnt` + `u8UnderRetryCnt` |
| `protect.c` | DC 恢复时根据 `ERROR_DCOVER`/`ERROR_DCUNDER` 分别递增对应计数器；任一 >= `u8RetryTimes` 即锁存 |
| `motor_ctrlInit.c` | 初始化两个计数器为 0 |

**逻辑**：
```
过压恢复 → u8OverRetryCnt++
欠压恢复 → u8UnderRetryCnt++
if (OverCnt >= 3 || UnderCnt >= 3) → u8DcLatched = 1
```

### 25.2 全局反复故障码 0xFF03

**机制**：`g_u8FaultRecoveryCnt` 跨故障类型累加（DC/OC/温度恢复各 +1），>=5 时 `Motor_MapFaultToCia402()` 优先返回 `0xFF03`（Repeated Recoverable Fault）。

**清除**：下电复位 或 上位机清 0x603F 时同步清零。

### 25.3 缺相检测 2-Shunt 盲区修复

**问题**：当前 `SHUNT_M0_NUM = 2`（双电阻采样），W 相电流由 KCL 计算 `Iw = -(Iu+Iv)`。缺相检测算法对三个 pairwise 差 `|Iu-Iv|, |Iu-Iw|, |Iv-Iw|` 做不平衡判断。

2-Shunt 下的盲区：

| 断相 | 数学特征 | 原算法结果 |
|------|----------|-----------|
| U 相 | Iu=0, Iv=I, Iw=-I → 差值为 I, I, 2I | `temp0==temp1` → `(temp1-temp0)>=temp0` 失败 |
| V 相 | Iu=I, Iv=0, Iw=-I → 差值为 I, I, 2I | 同上 |
| W 相 | Iw=-(Iu+Iv) 计算值，永远"平衡" | 算法完全看不见 |

**修复**（`protect.c` → `Protect_LosePhase0`）：

1. 排序改为三值全排（temp0=min, temp1=mid, temp2=max）
2. 新增 2-Shunt 特判：`(temp1 - temp0) < temp0 && temp2 > (temp0 << 1) && temp0 > 0`
   - min≈mid 且 max≈2×min → 一相电流为零的数学特征
   - 记为 `LoseFlgRe = 3`
3. 原通用判据保留（3-Shunt 兼容）

**配套**：`ui_M0_LoseShiftBit` 从 12 改 11，检测窗口 819ms → 410ms，抢在堵转（500ms）前报缺相。

### 25.4 经验教训

1. **2-Shunt 架构下 KCL 计算值会"伪造"平衡**：任何依赖三相电流对称性的算法都要注意，被计算的那相永远符合 KCL，物理断线不可见。
2. **共享计数器陷阱**：不同故障类型共享计数器会导致错误的锁存时机。DC 过/欠压拆分后，各自独立 3 次才锁存。
3. **保护检测时序竞争**：缺相（410ms）vs 堵转（500ms），检测窗口必须短于可能的次级故障触发时间。

---

## 26. 缺相检测优化 + 48V 电压利用率 + Vq 饱和 IqRef 限幅（8.06B）

### 26.1 缺相检测优化

**2-Shunt pairwise 盲区修复**（`protect.c`）：
- 排序改为三值全排（temp0=min, temp1=mid, temp2=max）
- 新增 2-Shunt 特判：`(temp1-temp0) < temp0 && temp2 > (temp0<<1) && temp0 > 0`
- `>`（严格大于）用于 AC 运行，噪声天然破精确 2:1 盲区

**缺相开机无法检测**：VPos 校准期间 `CmdSpdRpm=0`，缺相检测被跳过。尝试启动窗口绕过 → 误报（校准角度 36° 时 Iv 自然小电流触发 U/V 对比误判）→ 已回退。当前**缺相开机依赖校准失败或其他保护链**（过流等）。

**低电流门限**：`customer_interface.c` 0.05→0.03A，覆盖空载缺相运行。
**低电流改用 RMS**：`i32Q8_IqRef` → `CV0_stcLimit.i32Q8_IsUse`（实际 RMS）。
**配套**：`ui_M0_LoseShiftBit` 12→11，检测窗口 819ms→410ms，抢在堵转（500ms）前。

### 26.2 48V 电压利用率优化

**问题**：60V 可跑满 3000rpm 满载，48V 只能 ~2500rpm。

| 参数 | 改前 | 改后 | 效果 |
|------|:--:|:--:|------|
| `VdUseRate` | 0.65 | 0.50 | VqMax +14%，Id 耦合 ~8.5V 仍有 2× 裕量 |
| `VsUseBoost` | 1.10 | 1.25 | Vs +14%，PWM 比较值 0↔1800 满摆 = 方波极限 |

**ADC 采样窗口测试**：双电阻相采样，T0 窗口 1.6→0.8→0μs 逐级测试，占空比 96.8%→100%。0μs 无异常。正式版保留 1.6μs。

### 26.3 Vq 饱和时速度环 IqRef 限幅

**问题**：空载设 4000rpm，速度环积分饱和推 IqRef 到 55A，IR 压降吃掉 Vq → 极速反降至 3500。

**修复**（`motor_ctrl.c` → `Motor0_SpdReg`）：

```
实际 > 3000rpm + Vq > 90% → IqRef 压至 25% IqMax
```

仅速度模式。满载 48V 最大 ~2500rpm（<3000）不触发。CST/位置模式不经过。

**失败方案记录**：全局 IsMax 降额（SpdErr 门槛）→ 满载时误触发恶性循环 → 已删除。

### 26.4 经验教训

1. **缺相启动窗口绕过速度门限不可行**：VPos 校准角度自然过零与断线数学特征相同，独立判据无法区分。
2. **Vq 饱和降额要分场景**：全局降 IsMax 误伤满载；限速度环输出 + 高转速门槛才是正解。
3. **48V 该电机已到物理极限**：PWM 0↔1800 满摆、VsUseRate=0.80、VdUseRate=0.50，再无可优化空间。

---

## 27. 0x60F4 跟随误差（8.06C，已回退）

> **状态**：PDO 增加条目导致 EtherCAT 通信超时（0x1C13 timeout），已回退。`sFollowingError` 变量和 SDO 条目保留但注释，待后续用替换方式（不增条目数）重新加入。

---

## 28. 反复故障 0xFF03 修复 + 过载阈值（8.07A）

### 28.1 DC 锁存时 g_u8FaultRecoveryCnt 漏计数

**问题**：DC 过/欠压达到 `u8RetryTimes` 次数后锁存，`g_u8FaultRecoveryCnt` 不再递增。纯 DC 故障永远不会触发 0xFF03。

**修复**（`protect.c`）：锁存分支也加 `g_u8FaultRecoveryCnt++`。

### 28.2 extern 链接修正

**问题**：`extern uint8_t g_u8FaultRecoveryCnt` 声明在 `Motor_MapFaultToCia402()` 函数体内部，IAR 可能链接不一致。

**修复**（`motor_Ecat2Ctrl.c`）：`extern` 移到文件头。

### 28.3 DC 锁存阈值调整

`motor_ctrlInit.c`：`u8RetryTimes` 3→4。

### 28.4 过载阈值调整

`customer_interface.c`：`PowerMaxW` 200→50W。

### 28.5 堵转/缺相互斥（抱闸误报缺相修复）

**问题**：150rpm 运行时突然抱闸，缺相检测（410ms）先于堵转检测（500ms）触发，报 `ERROR_LOSE` 而非 `ERROR_LOCK`。根因：刹停瞬间转子卡在某角度，某相电流自然为零，pairwise 差与断相数学特征相同。

**修复**（`protect.c` → `Protect_LosePhase0`）：判定缺相前加堵转互斥：

```
转速 < 100rpm + 实际Iq > 4A → 堵转特征 → 抑制缺相 → 让堵转接管
```

| 场景 | 结果 |
|------|------|
| 抱闸/机械堵转 | 互斥抑制缺相 → `ERROR_LOCK` ✅ |
| 高速真断相（能维持转速） | 互斥不触发 → `ERROR_LOSE` ✅ |
| 断相导致停转 | 本质是堵转 → `ERROR_LOCK` ✅ |

### 28.6 经验教训

1. **函数内 `extern` 不可靠**：IAR 编译器对函数体内 `extern` 的链接行为不确定，应统一放文件头或 `.h`。
2. **锁存分支也需计入全局计数**：否则纯 DC 故障永远凑不够 5 次，0xFF03 形同虚设。
3. **保护判据需互斥**：缺相和堵转的数学特征可能重叠，低速高电流时堵转优先，高速低电流时缺相优先。

---

## 30. 8.10C 修改汇总（2026-08-10）

### 30.1 编码器零位校准未保存到 Flash（Bug 修复）

**问题**：`EleAngle_Zero_Align()` 校准完只更新 RAM 变量 `ui_M0_i32AngleSenOffsetAngleCW`，未调用 `E_EEPROM_XMC4_WriteArray`。掉电后 Flash 读到 0，校准丢失。

**修复**（`motor_SetRunMode.c:317`）：校准成功后立即写 Flash。

```c
E_EEPROM_XMC4_WriteArray(0x800, (uint8_t*)&ui_M0_i32AngleSenOffsetAngleCW, 4);
```

### 30.2 Flash 布局

| 地址 | 大小 | 内容 |
|------|------|------|
| `0x000~0x7FF` | 2048B | EtherCAT SSC SII 数据 (`ESC_EEPROM_SIZE=0x800`) |
| `0x800~0x803` | 4B | 编码器零位偏移 (`ui_M0_i32AngleSenOffsetAngleCW`) |
| `0x804` 起 | 可用 | 预留（回零 Home Offset 等） |

> Flash 是 XMC4800 片内 Flash 模拟 EEPROM（`E_EEPROM_XMC4`），位于 `0x10000~0x24000`，通过逻辑偏移 0x000~0xFFF 寻址。

### 30.3 位置模式堵转/缺相保护修正

| 文件 | 修改 |
|------|------|
| `protect.c` | 缺相检测：位置模式 (`i32PosCtrlEn==1`) 直接跳过，堵转兜底 |
| `motor_ctrl.c` | 堵转检测：位置模式用 180°+速度误差>50rpm+电流>4A，500ms延迟；速度模式保持原逻辑 |

### 30.4 电机功率计算修正

| 版本 | 公式 | 问题 |
|------|------|------|
| 旧 | `1.5×(\|IaVa\|+\|IbVb\|)` | `abs`虚高，`>>16`截断小功率 |
| 新 | `1.5×(Ia×Va+Ib×Vb)`, int64 | 去abs、用VabReal实际电压、全精度 |

### 30.5 PP 虚拟目标 Q 格式修正

`Motor_Pp1CalcVirtualTarget`：`*16` → `*8`，对齐 `Motor0_PosReg` 中 `/Q2(1)=/4` 的缩放。

### 30.6 参数变更

| 参数 | 旧值 | 新值 | 原因 |
|------|------|------|------|
| `ui_M0_u8SwOcPwmCycle` | 2 | 3 | 过滤 ADC 毛刺误报过流 |
| `ui_M0_f32PosKp` (MOTOR_TYPE=2) | 0.4 | 0.8→**0.4** | CSP 阶跃过流, 回退 |
| `ui_M0_f32PosKi` (MOTOR_TYPE=2) | 0.001 | **0.01** | 10x 加速积分对抗重力矩 |
| `ui_M0_f32spdKp` (MOTOR_TYPE=2) | 0.8 | 0.2→**已回退 0.8** | 0.2 响应太慢 |

### 30.7 遗留问题

- **速度环 3000rpm 空载输出周期性纹波**（§29.2）：LPF/PI速率/输出滤波均无效，待用探针示波器定位原始速度信号

## 29. 速度环振荡调优（8.10A 部分解决，遗留问题）

### 29.1 已完成的修复

| # | 文件 | 修改 | 效果 |
|---|------|------|------|
| 1 | `pid.c` | `Pid_Inc` 条件积分抗饱和 | 输出饱和且同向时冻结 I 累加，仅留 P 拉回 |
| 2 | `motor_ctrl.c` | E1 预设仅 ramp 期间生效（CmdSpdHz≠TargetSpeedWmHz） | 稳态不误触发，瞬态保留 P 尖峰抑制 |
| 3 | `motor_ctrl.c` | Vq→IqRef 硬钳位改为线性斜坡（85%~100% Vq） | 消除 Vq 饱和时的极限环振荡 |
| 4 | `limitation.c` | IqReg OutMax 从 VqMax×1.2 改为 VqMax | 电流环 PI 限幅与外部 VqRef 钳位对齐，抗积分饱和生效 |
| 5 | `motor_ctrl.c` | Vq 饱和 IqRef 限幅去掉 >3000rpm 条件 | 中高速（2000~3000rpm）也受 Vq 限幅保护 |

### 29.2 当前问题：3000rpm 空载速度环输出周期性纹波

**症状**：
- 1500rpm：波形良好
- 3000rpm 空载：TwinCAT ActualVelocity ±5.5rpm，速度环输出（IqRef）呈 10 次/周期三角波
- Target Velocity 恒定（平的）
- Kp=0.2（已从 0.8 降低测试）

**已排除的原因**：

| 诊断测试 | 结果 | 结论 |
|----------|------|------|
| 速度 LPF 压到 10Hz（ratio=0.2, min=5Hz） | 波形没变化 | 不是速度测量噪声 |
| PI 执行率降到 2kHz（CycleMs=10） | 波形没变化 | 不是 PI 高频自激 |
| IqRef 输出加 500Hz LPF | 波形没变化 | 纹波是低频（<500Hz），不是高频毛刺 |
| Kp 0.8→0.2 | 待确认 | 待看波形是否变化 |

**当前参数状态**（`customer_interface.c` MOTOR_TYPE=2）：

```c
float ui_M0_f32spdKi         = 0.0002;
float ui_M0_f32spdKp         = 0.2;     // 从0.8降低测试中
float ui_M0_f32spdKi_start   = 0.00005;
float ui_M0_f32spdKp_start   = 0.05;
float ui_M0_f32SpdHzFiterCutoffFreqRatio = 1.0f;   // 已回退
float ui_M0_f32SpdHzFiterCutoffFreqMin   = 15.0f;
float ui_M0_f32SpdHzFiterCutoffFreqMax   = 150.0f;
uint8_t ui_M0_u8SpdPiCycleMs = 1;        // 已回退
```

**待查方向**：
1. 编码器速度计算（`AngleSensor_SpeedCalculate` 在库中，无法直接调试）→ 用 Vofa 探针示波器捕获原始速度 `i32Q8_EstimWmHz` 看是否有 10 次/圈纹波
2. 电流环 2-Shunt 采样在高调制比下可能丢相 → 尝试 `AdcMultiShuntSampleWindowUs` 从 0→1.5μs
3. 弱磁未开启 → 3000rpm 时 Vq 已近物理极限，即使空载

### 29.3 condition积分抗饱和详细说明（pid.c）

`Pid_Inc` 原抗饱和只清零分数累加器 `i32QN_Iout`（Q15 分数部分），增量式 PI 积分固化在 `i32_Out` 中无法消除。修复后：

```c
// 输出已饱和且误差与饱和同向 → 跳过 I 累加，只累加 P（让 P 拉回）
if (!((pstcPid->i32_OutPre >= pstcPid->i32_OutMax && pstcPid->i32_E0 > 0) ||
      (pstcPid->i32_OutPre <= pstcPid->i32_OutMin && pstcPid->i32_E0 < 0)))
{
    pstcPid->i32QN_Iout += (pstcPid->i32_Pout + pstcPid->i32_Iout);
}
else
{
    pstcPid->i32QN_Iout += pstcPid->i32_Pout; // 仅累加 P
}
```

### 29.4 Vq→IqRef 线性斜坡说明（motor_ctrl.c）

```
IqRef 上限
  ↑
100% ┤                      ● Vq<85%: 不限制
     ┤                    ●
 62% ┤                  ●  ← Vq=92.5%
 25% ┤──────────────●  ← Vq=100%
     └──────┬──────┬────→ Vq/VqMax
           85%    100%
```

公式：`ratio = 256 - (Vq-85%)/(15%) × 192`，下限 25%。

---

## 31. 8.11A 修改汇总（2026-08-11）

### 31.1 电机温度保护新增

| 文件 | 修改 |
|------|------|
| `hardware_config.h` | 取消注释 `ADC_CH_MOTOR_TEMP=6` → P15.14, VADC3 G3.CH6 |
| `chip_init.c` | 取消注释电机温度 ADC 读数 |
| `protect.h` | 声明 `Motor0_stcProtectMotorTemp` + `Protect_MotorTemperature0` |
| `protect.c` | 新增 `Motor_NTC_table` + 温度保护函数（开路>4080/短路=0 跳过） |
| `timer_event.c` | 50ms 定时器调用电机温度保护 |
| `motor_ctrlInit.c` | 变量声明 + 初始化（默认25°C, 120°C保护/110°C恢复） |
| `motor_Ecat2Ctrl.c` | `sMotorTemp` 从 0→实际温度 |
| `customer_interface.c/.h` | 新增 `ui_M0_u8MotorTempProtectEn=0`（默认关）、阈值参数 |

**经验**：
- 电机温度默认**关闭**（`u8En=0`），NTC 接好 + 标定表后改 1
- 当前 `Motor_NTC_table` 是占位表（抄 IPM 的），需要根据实际 NTC 分压电路重新标定
- ADC 读数 7~10 说明 NTC 正常但分压电路不同，需更换 NTC 表
- 开路（>4080）和短路（0）有过滤保护，不会误报故障

### 31.2 Vq 限幅只限正不限负（减速慢修复）

`motor_ctrl.c` Vq 饱和 IqRef 限幅器：去掉 `else if (Xq < -limit) Xq = -limit`，制动方向不限流。

**原因**：高速减速时 Vq 高（反电动势），限幅把制动 IqRef 也压了→制动转矩不足→减速慢。再生制动不需要电压余量。

### 31.3 ramp 期间清零 I 累加器

`motor_ctrl.c`：E1 预设时同步清 `i32QN_Iout=0`，加速积分从新工作点开始积累。

### 31.4 E_EEPROM_XMC4 Block Size 扩容

| 项目 | 旧值 | 新值 |
|------|------|------|
| DAVE `E_EEPROM_XMC4` Data Block Size | 2048 | **4096** |
| EtherCAT SII | 0x000~0x7FF (占满) | 0x000~0x7FF |
| 零位偏移 | 0x800 (越界!) | 0x800~0x803 ✅ |

**经验**：
- 2048 时 ESC_EEPROM_SIZE=0x800 刚好占满，0x800 越界写不进
- 扩容到 4096 后 0x800~0xFFF 都是空闲区域
- `E_EEPROM_XMC4_WriteArray` 有断言 `offset+length < DATA_BLOCK_SIZE`，debug 模式下越界会 crash

### 31.5 零位偏移校准写 Flash（Bug 修复）

`motor_SetRunMode.c`：`EleAngle_Zero_Align` 校准成功后调用 `E_EEPROM_XMC4_WriteArray(0x800, ...)` 写 Flash。

**根因**：之前只更新 RAM 变量 `ui_M0_i32AngleSenOffsetAngleCW`，没写 Flash，掉电丢失。

### 31.6 电机功率计算修正

`motor_ctrl.c`：从 `|IaVa_ref|+|IbVb_ref|`（abs 虚高）→ `1.5×(Ia×Va+Ib×Vb)`，用实际 VabReal + 去 abs + int64 全精度。

### 31.7 参数变更

| 参数 | 旧值 | 新值 |
|------|------|------|
| `ui_M0_u8MotorTempProtectEn` | 无 | 0（待标定后改1） |
| `ui_M0_u8MotorTempMax` | 无 | 120°C |
| `ui_M0_u8MotorTempExtHigh` | 无 | 110°C |

---

## 32. StatusWord bit10 + PP 定位精度修复（8.12E）

> 日期：2026-08-12
> 核心问题：空载/重载 PP 小位置移动后 StatusWord 永远 4919（bit10=0），主站误判未到位；重载下小位置有残余误差，位置 PI 不追赶。

### 32.1 根因分析

**问题 1：StatusWord bit10 永远为 0**

`motor_Ecat2Ctrl.h:39` 原来写死 `#define Motor_IsTargetReached() (1)`，永远返回 true。但 `CiA402_RealMotionControl` 中设置 bit10 的代码被 `cia402appl.c` 状态机在 `CiA402_RealMotionControl` 之后覆盖了。

**修复**：将 bit10 更新移到 `CiA402_RealMotionFeedBack`（每 EtherCAT 周期无条件执行），直接计算位置误差：

```c
/* CiA402_RealMotionFeedBack, motor_Ecat2Ctrl.c */
int32_t pos_err = axis->Objects.objTargetPosition - axis->Objects.objPositionActualValue;
if (pos_err < 0) pos_err = -pos_err;
if (pos_err <= 100)  // 100 Q19 ≈ 0.07°
    axis->Objects.objStatusWord |= STATUSWORD_TARGET_REACHED;
else
    axis->Objects.objStatusWord &= ~STATUSWORD_TARGET_REACHED;
```

- CSP 模式：`Motor_SetCspTarget` 设置 `g_u8PpTargetReached = 1`（CSP 始终跟随指令）
- PP 模式：`Motor_SetPpTarget1` arrival 分支设置 `g_u8PpTargetReached = 1`，new_plan 清零

**问题 2：重载小位置 I 项不累积**

三层根因叠加：

| 层次 | 原因 | 修复 |
|------|------|------|
| ① PID 被反复清零 | `new_plan` 在 profile 参数微变时也触发 `Motor_PpResetPositionPid()` | 只 `pos_changed` 时才复位 |
| ② I 项限幅太低 | `Motor_PpApplySpeedLimit(profile_velocity)` 把 `i32_IOutMax` 限在 profile velocity | 下限设为 `MaxRpm/2` |
| ③ 位置环跑太慢 | `PosPiCycleMs=20`（每 20ms 一次）→ I 累积 20× 慢 | 改为 `1`（每 1ms 一次） |

**问题 3：PP 内部 PI 推不动（最终方案）**

即使 I 项能累积，小位移时速度规划已停（`plan_speed_rpm=0`），位置 PI 输出的速度指令受 `profile_velocity` 限幅，恒定电流不够克服静摩擦。

**最终方案——内部 nudge ±1**：

在 `CiA402_RealMotionControl` 的 `PROFILE_POSITION_MODE` 分支中，当 `500 < 位置误差 < 3000` 且 `g_u8PpTargetReached=0` 时，内部将传给 `Motor_SetPpTarget1` 的 target ±1。这触发跟主站发 ±1 完全相同的 `new_plan → PID复位 → 速度规划` 流程。误差 <500 时恢复原目标。

```c
/* motor_Ecat2Ctrl.c, PROFILE_POSITION_MODE 分支 */
static int32_t s32NudgeOrigTarget = 0;
static uint8_t s8NudgeActive = 0;
int32_t target = axis->Objects.objTargetPosition;

/* 主站换目标 → 取消 nudge */
if (s8NudgeActive && target != s32NudgeOrigTarget)
    s8NudgeActive = 0;

/* 到位或误差<500 → 取消 nudge */
if (s8NudgeActive && (g_u8PpTargetReached || pos_err < 500))
    s8NudgeActive = 0;

/* 500<误差<3000 且未到位 → 启动 nudge */
if (!s8NudgeActive && !g_u8PpTargetReached && pos_err > 500 && pos_err < 3000)
{
    s32NudgeOrigTarget = target;
    s8NudgeActive = 1;
}

/* nudge 活跃 → 每周期用原始值 ±1，不受 PDI 覆盖影响 */
if (s8NudgeActive)
{
    int32_t dir = (s32NudgeOrigTarget >= Motor_GetPosition()) ? 1 : -1;
    target = s32NudgeOrigTarget + dir;
}

Motor_SetPpTarget1(target, ...);
```

**关键设计点**：
- 改的是局部变量 `target`，**不动** `axis->Objects.objTargetPosition`，PDI 每周期覆盖不了
- `Motor_SetPpTarget1` 收到的参数和主站直接发 ±1 **完全一样**（target, ProfileVelocity, acc, dec）
- nudge 活跃期间每周期从 `s32NudgeOrigTarget` 重新计算，不受 PDI 覆盖影响
- 主站换目标或到位后自动取消

### 32.2 参数变更

| 参数 | 旧值 | 新值 | 原因 |
|------|------|------|------|
| `ui_M0_f32PosKi` | 0.001 | **0.005** | I 项累积 5× 加速 |
| `ui_M0_u8PosPiCycleMs` | 20 | **1** | 位置环 20× 加速 |
| `Motor0_stcPidQ15_PosReg.i32_IOutMax` 下限 | profile_velocity | **MaxRpm/2** | 小误差时 I 项有空间涨 |
| `Motor0_stcPidQ15_PosReg.i32_OutMax` 下限 | profile_velocity | **MaxRpm/2** | 同上 |

### 32.3 PP1 PID 复位条件收紧

```c
/* motor_SetRunMode.c, Motor_SetPpTarget1 */
if (new_plan)
{
    uint8_t pos_changed = (Motor0_stcPpPlan1.target_position != TargetPosition);
    // ... 更新 plan 参数 ...
    if (pos_changed)
        Motor_PpResetPositionPid();   // 只有目标位置变了才复位 PID
}
```

### 32.4 CSP 到位标志

```c
/* motor_SetRunMode.c, Motor_SetCspTarget */
void Motor_SetCspTarget(int32_t TargetPosition)
{
    // ...
    g_u8PpTargetReached = 1;   // CSP 始终跟随指令，视为到位
}
```

### 32.5 IAR 编译踩坑记录

| 问题 | 现象 | 根因 | 解决 |
|------|------|------|------|
| 新增函数符号找不到 | `Error[Li005]: no definition for "Motor_PpTargetReached1"` | IAR ICF 把 `Motor_PpTargetReached1` 和 `Motor_PpTargetReached0` 合并（机器码相同） | 改函数体使字节码不同；或移到不同 .c 文件 |
| 新增全局变量找不到 | `Error[Li005]: no definition for "g_u8PpTargetReached"` | `motor_SetRunMode.o` 拒绝生成新符号（.pbi 预编译缓存） | 变量定义移到 `motor_Ecat2Ctrl.c`（该文件能正常生成新符号），原文件用 `extern` 引用 |
| 只 Linking 不编译 | Build 输出无 .c 文件 | IAR 增量编译缓存（.pbi, .pbi.dep）未更新 | 删 `Debug\Obj\*`、`Debug\Exe\*`、`Debug\List\*`，再 Rebuild All |

**核心教训**：`motor_SetRunMode.c` 的 IAR 编译产物对新增符号极度不友好。新增全局符号优先放在 `motor_Ecat2Ctrl.c` 或 `customer_interface.c`。

### 32.6 涉及文件

| 文件 | 改动 |
|------|------|
| `motor_Ecat2Ctrl.c` | bit10 直接位置误差判断；PP nudge ±1 逻辑；`g_u8PpTargetReached` 定义 |
| `motor_Ecat2Ctrl.h` | `#define Motor_IsTargetReached() (1)` → `uint8_t Motor_IsTargetReached(void);` |
| `motor_SetRunMode.c` | PP1 PID 只 pos_changed 复位；`Motor_SetCspTarget` 设到位标志；IOutMax/OutMax 下限 |
| `motor_SetRunMode.h` | 新增 `Motor_PpTargetReached1/Any` 声明 |
| `motor_ctrl.c` | 位置环诊断代码（已回退干净） |
| `customer_interface.c` | PosKi 0.001→0.005；PosPiCycleMs 20→1；PosKp2 0.0005→0.05 |

---

## 33. 0x6077 扭矩显示校准（8.12F）

> QXZ.030079, 2026-08-12

### 33.1 问题

`0x6077`（Torque Actual Value）显示值比扭矩传感器高 50%+。根因：`Motor_GetTorque()` 用了 Q8 格式的 `i32Q8_Iqf` 直接乘 `Iq2TorqueFactor`，没除 256。

### 33.2 修复

**修复 1**：`motor_Ecat2Ctrl.c` — 加 `/256` 去 Q8：
```c
axis->Objects.objTorqueActualValue = (INT16)(((int64_t)Motor_GetTorque() * 1000 / 256) / Q0(ui_M0_f32RatedTorqueNm));
```

**修复 2**：`motor_Ecat2Ctrl.h` — 根据扭矩传感器实测校正因子：
```c
#define Iq2Torque_Factor  2.9255f  // 8.13A扭矩机实测: 30Nm≈1000‰ (3.3/2.75时显示偏高→×1000/940)
```

**校准依据**：
| 转速 | 修正前 0x6077 | 扭矩传感器 | 修正后 0x6077 |
|------|:--:|:--:|:--:|
| 1000rpm | -1442‰ (≈43Nm) | 30Nm | ~990‰ |
| 3000rpm | -1546‰ (≈46Nm) | 30Nm | ~990‰ |

### 33.3 涉及文件

| 文件 | 改动 |
|------|------|
| `motor_Ecat2Ctrl.c` | 0x6077 公式 + `/256` |
| `motor_Ecat2Ctrl.h` | `Iq2Torque_Factor` 8.13A→2.9255 (扭矩机实测) |

---

## 34. Vq 饱和限流门槛调整（8.12F）

### 34.1 问题

48V 满载 3000rpm 正常，60V 满载 3000rpm 速度环振荡、电机抖动。

### 34.2 根因

| | 48V | 60V |
|---|---|---|
| VqMax | 27.7V | 34.6V |
| 原 85% 阈值 | 23.5V | 29.4V |
| 实际 Vq (3000rpm) | ~25V → **触发限流** | ~25V → **不触发** |

48V 时限流压住振荡，60V 时不限流 → 自由振荡。

### 34.3 修复

`motor_ctrl.c` — Vq 饱和线性限流门槛从 **85%→75%**：

```c
int32_t i32VqTh75 = (CV0_stcLimit.i32Q8_VqMax * Q8(0.75)) >> 8;
// Vq 75%→100% 连续映射: IqRef 上限 100%→25%
```

### 34.4 涉及文件

| 文件 | 改动 |
|------|------|
| `motor_ctrl.c` | Vq 限流门槛 85%→75% |

---

## 35. I²t 过载保护（8.12F）

### 35.1 设计依据

基于实测过载曲线（48V 供电，扭矩传感器标定）：

| 过载倍数 | 最大时间 | 备注 |
|------|------|------|
| 1.0× (9A) | 连续 | 实测 30Nm 时 Iq≈9A |
| 1.1× | ~200s | |
| 1.2× | ~124s | |
| 1.5× | ~76s | |
| 2.0× | ~15s | 30s 轻微损害 |
| 3.0× | ~1s | 5s 严重损害 |

### 35.2 实现

`protect.c` → `Protect_Overload0()`，每 1ms 调用一次（启动完成后）：

```
Iq ≥ 1.0× → 累积: accum += ((Iq/9.0)² - 1) × 256
              2.0× 加 1.5× 权重, 2.8× 以上 3× 权重
Iq < 1.0× → 冷却: <0.5×满速, 0.5~0.7×半速, 0.7~1.0×1/4速
accum > 10,752,000 → 报 ERROR_OVERLOAD (0x00010000)
```

### 35.3 参数

| 参数 | 值 | 含义 |
|------|------|------|
| `ui_M0_u8OverloadProtectEn` | 1 | 使能 |
| `ui_M0_f32OverloadRatedIqA` | 10.25 | 实测 30Nm 对应 Iq (Kt=2.9255) |
| `ui_M0_f32OverloadTripS` | 208 | 1.0× 基准过载时间 |
| `ui_M0_f32OverloadCoolDownS` | 300 | 满→0 冷却约 5 分钟 |

### 35.4 监控

| 方式 | 地址/变量 |
|------|------|
| TwinCAT SDO | `0x2050:0` "I2t Overload Accum" (INT32) |
| IAR watch | `Motor0_stcProtectOverload.i32Accum` |

### 35.5 涉及文件

| 文件 | 改动 |
|------|------|
| `protect.h` | `stc_ProtectOverload_t` 结构 + 声明 |
| `protect.c` | `Protect_Overload0()` 实现 |
| `customer_interface.c/h` | 4 个配置参数 |
| `motor_ctrl.c` | ISR 调用（`u8StartupCompleteFlag` 后） |
| `motor_ctrlInit.c/h` | 变量声明 + 初始化 |
| `hardware_config.h` | `ERROR_OVERLOAD` (0x00010000) |
| `cia402appl.h` | SDO 0x2050 注册 |
| `union402appl.h` | `sI2tAccum` 声明 |
| `motor_Ecat2Ctrl.c` | `sI2tAccum` 实时更新 |
| `*.xml` | SDO 0x2050 对象 |

---

## 36. 8.13A 版本改动汇总

> 记录本次 8.13A 的关键改动（2026-08）。涉及启动序列、CST 模式、转矩标定、缺相保护、电机过温、零位校准持久化。

### 36.1 改动清单

| # | 改动 | 文件 | 说明 |
|---|------|------|------|
| 1 | **CiA402 启动序列严格化** | `cia402appl.c` | 删除 `skip transition 1/2` 逻辑。启动必须 `6→7→15(0x0F)`，直接写 15 无法使能（符合 CiA402 标准）。主站一键使能（只写 15）会失败。 |
| 2 | **CST 限速撤销** | `motor_Ecat2Ctrl.c` + `customer_interface.c/h` | 删除 CST 限速状态机（`s8CstSpdLimit/s8CstSpdHold`）及 `ui_M0_i32CstMaxSpdRpm`。CST 恢复纯转矩模式：`0x6071→Iq→限幅→降额→Motor_SetCstTarget`。空载大转矩会飞车，注意限流。 |
| 3 | **转矩系数标定** | `motor_Ecat2Ctrl.h` + `customer_interface.c` | `Iq2Torque_Factor`: 2.75→**2.9255**（扭矩机实测 30Nm≈1000‰）；`OverloadRatedIqA`: 10.91→**10.25**（配套）。 |
| 4 | **缺相检测下限** | `customer_interface.c` | `ui_M0_LoseDetectLowLimtA`: Q8(0.03)→**Q8(0.3)**。空载低速（RMS<0.3A）跳过缺相检测，防齿槽/采样噪声误报。轻载真断相检测不到，由堵转/过流兜底。 |
| 5 | **电机过温故障位清除** | `protect.c` | `Protect_MotorTemperature0`：保护关闭(`u8En==0`)或温度恢复时清除 `ERROR_MOTORTEMP_OVER`，解决 0x603F 锁存 0x4210。 |
| 6 | **零位校准 Flash 持久化** | `motor_SetRunMode.c` + `motor_ctrlInit.c` | 见 36.2 |
| 7 | **校准采样数增加** | `motor_SetRunMode.c` | `EleAngle_Zero_Align` 5 点→**15 点**（5 位置×3 次，`CALIB_SAMPLES_PER_POS=3`），平均值更稳。 |
| 8 | **校准强拖增强** | `motor_SetRunMode.c` | `Set_Ud`: 622→**800**，增强 D 轴强拖定位，减小校准值波动。 |

### 36.2 零位校准 Flash 持久化（关键）

**背景**：原 `EleAngle_Zero_Align` 校准只更新 RAM 变量，掉电丢失；且 EEPROM `DATA_BLOCK_SIZE=2048`，0x800 越界写不进（handoff.md 旧记录"扩容到 4096"未生效）。

**修复**：

1. **DAVE 扩容**：`E_EEPROM_XMC4` Data block size 2048→**4096**（`DATA_BLOCK_SIZE=4096U`，`ACTUAL_FLASH_BLOCK_SIZE=8192U`）。清空 EEPROM 模拟区一次（`0xC0010000~0xC0020000` 填 0xFF），否则旧结构不兼容导致读不到。

2. **校准成功写 Flash**（`motor_SetRunMode.c`）：
```c
E_EEPROM_XMC4_WriteArray(0x800, (uint8_t*)&ui_M0_i32AngleSenOffsetAngleCW, 4);
E_EEPROM_XMC4_UpdateFlashContents();  /* 关键: RAM→Flash 刷写, 否则掉电丢失 */
```

3. **上电偏移有效则跳过校准**（`motor_ctrlInit.c`）：
```c
if (saved_offset > 0 && saved_offset <= Q22(1))  // 0=从未标定, 必须校准
{
    ui_M0_i32AngleSenOffsetAngleCW = saved_offset;
    Set_RunMode = 0;  // 跳过上电强拖校准(带抱闸安全, 上电不转)
}
```

4. **写后读回验证**：`sVerifyOffset`（全局变量，IAR watch）——校准写 Flash 后读回，非 0 且=偏移值即写成功。

**工作流程**：
```
首次上电(Flash=0) → 释放抱闸 → 上电校准(Set_Ud=800强拖) → 写Flash(0x800)
                                                              ↓
后续每次上电(Flash>0) → 直接读偏移, Set_RunMode=0, 上电不转, 抱闸安全
```

**注意**：校准的是**电角度**偏移（`ui_M0_i32AngleSenOffsetAngleCW`，Q22，0~360°电），不是机械零点。10 对极，1 机械圈=10 电周期，机械零点未标定。0x6064 位置对象 = 电机轴机械角度（Q19，524288=电机轴1圈），输出端 = ÷49。

### 36.3 关键参数现状

| 参数 | 值 | 说明 |
|------|-----|------|
| `Iq2Torque_Factor` | 2.9255 | 30Nm≈1000‰（扭矩机实测） |
| `ui_M0_f32OverloadRatedIqA` | 10.25 | 30Nm 对应 Iq |
| `ui_M0_LoseDetectLowLimtA` | Q8(0.3) | 缺相检测下限 |
| `Set_Ud`（校准强拖） | 800 | D 轴电压 |
| `CALIB_SAMPLES_PER_POS` | 3 | 校准每位置采样次数 |
| `ui_M0_u8MotorTempProtectEn` | 0 | 电机过温保护关闭(NTC未标定) |
| `ui_M0_i32AngleSenOffsetAngleCW` | Flash 恢复 | 电角度偏移, Q22 |

### 36.4 校准值波动说明

连续校准 `ui_M0_i32AngleSenOffsetAngleCW` 有 ±2~4°电波动（0.2~0.4°机械），属正常强拖定位误差（容差 9°/点），对 FOC 运行无碍，无需处理。若波动突然变大（几十度机械），检查编码器机械装配。

### 36.5 待办/注意

- 机械零点未标定：如需 0x6064 精确对应关节 0 位，需另做机械零点偏移标定
- 0x6091/0x6092 齿轮比对象未实现：主站需自行按减速比 49 折算关节端
- 首次校准须释放抱闸（`sBrakeCtrl=1` 或 `g_u8BkCtrl=1`）
- 若 DAVE 重新生成会覆盖 `e_eeprom_xmc4_conf.h`，需重新确认 `DATA_BLOCK_SIZE=4096`

