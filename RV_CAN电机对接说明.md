# RV CAN 协议与现有电机工程对接说明

## 1. 文档目的

本文描述 `rv_can_slave` 与当前 XMC4800 FOC/CiA402 电机工程之间的第一版适配关系。

设计原则是把三层职责分开：

1. `rv_can_slave.c`：只负责 CAN 协议帧的解析、组帧和协议对象维护。
2. `rv_motor_bridge.c`：负责协议语义、单位、方向、减速比与工程控制接口之间的转换。
3. 原电机工程：继续通过 `Motor_SetPpTarget1`、`Motor_SetPvTarget`、`Motor_SetCstTarget` 和 `Motor_CommandStop` 控制 FOC。

协议后续变化时，应优先修改协议层和桥接层，不应在 FOC 中断、电流环、速度环中直接解析 CAN 字段。

## 2. 当前数据流

### 2.1 控制方向

```text
CAN RX 中断
  -> RV_CAN_Slave_Process() 解析报文
  -> g_rv_motor.command 保存协议命令
  -> 主循环低优先级 1 ms 任务
  -> RV_MotorBridge_1msTask() 做单位/语义转换
  -> Motor_SetPpTarget1 / Motor_SetPvTarget / Motor_SetCstTarget
  -> Set_MechPos / Set_Spd / Set_Iq
  -> PWM/FOC 中断执行实际闭环
```

### 2.2 反馈方向

```text
编码器、速度估算、Iq、功率、温度、保护状态
  -> RV_MotorBridge_UpdateFeedback()
  -> g_rv_motor.feedback 原子发布反馈快照
  -> rv_can_slave.c 按当前协议格式组帧
  -> CAN TX
```

响应模式在 CAN 中断中使用最近一次 1 ms 反馈快照，最大约滞后一个 1 ms 周期。自动反馈在桥接层刷新之后重新组帧。

## 3. 控制字段映射

| RV 模式 | 当前实际控制 | 当前换算/说明 |
|---|---|---|
| `RV_CTRL_POSITION` | `Motor_SetPpTarget1` | 输出端位置 `deg -> Q19`；输出端轮廓速度乘 49 转成电机侧 rpm；`acceleration` 同时作为加/减速度 |
| `RV_CTRL_SPEED` | `Motor_SetPvTarget` | 输出端 rpm 乘 49 转成电机侧 rpm，再按工程最大速度限幅 |
| 电流子模式 | `Motor_SetCstTarget` | `A -> Q8`，即 `Iq = A * 256`，并按工程峰值电流限幅 |
| 转矩子模式 | `Motor_SetCstTarget` | `Iq = torque / torque_constant * 256` |
| `RV_CTRL_MIT` | 1 ms MIT 外环 + CST | `torque = kp*(pd-p)+kd*(vd-v)+torque_ff`，再转换为 Iq |
| 心跳停止 | `Motor_CommandStop` | 500 ms 无有效控制命令后执行真实电机停机并释放 CAN 控制权 |

当前位置换算：

```text
target_q19 = target_deg * 524288 / 360 * position_direction + zero_offset_q19
```

速度和加速度换算：

```text
motor_speed_rpm = protocol_output_speed_rpm * 49
motor_acceleration_rpm_s = acceleration_raw / 100 * 60 / (2*pi) * 49
```

协议加速度 `0～2000` 按原文解释为输出端 `0～20 rad/s²`。默认值 2000 因此约等于电机侧 `9358 rpm/s`。这项量纲若后续协议确认有变化，只需修改桥接层宏和换算函数。

注意：`angle_sensor.h` 中存在“Q22”旧注释，但位置控制、EtherCAT 接口和 `position_set.c` 实际均按一圈 `524288` 的 Q19 使用。本桥接层按实际实现使用 Q19。

速度斜坡使能现在由目标接口决定：`Motor_SetPvTarget()` 启用斜坡，`Motor_SetCsvTarget()` 关闭斜坡，`FOC_SPEED` 通用分支不再每个 PWM 周期覆盖该选择。因此 CAN 速度模式使用的 `acceleration` 能进入原工程的 1 ms 速度斜坡。

位置模式增加了零轨迹参数保护：调用 `Motor_SetPpTarget1()` 时，只要目标速度、加速度或减速度任一项换算后为 0，固件就取消当前 PP 轨迹，以编码器当前位置作为保持目标，并将位置环速度限幅及速度闭环给定清零；不会把远端目标位置直接交给位置环，也不会恢复系统最高速度。参数重新变为有效非零值后，下一周期重新建立轨迹。

## 4. 反馈字段映射

| 协议反馈 | 工程实时变量 | 当前语义 |
|---|---|---|
| `position_deg/rad` | `Motor0_stcAngleSensor.i32MechAngleValue` | Q19 多圈机械位置，减去 CAN 零位偏置后换算 |
| `speed_rpm/rad_s` | `Motor0_stcRunPar.i32SpdRpmLpf / 49` | 电机侧滤波机械转速换算为减速器输出端速度 |
| `phase_current_a` | `CV0_stcLimit.i32Q8_IsUse / 256` | 电机相电流有效值，用于类型 1/2/3 和“当前电流”查询 |
| `torque_current_a` | `CV0_stcLimit.i32Q8_Iqf / 256` | 有符号滤波 Iq，用于自动报文的“实际转矩电流” |
| `torque_nm` | `Iq * RV_BRIDGE_TORQUE_NM_PER_AMP` | 当前为估算值 |
| `power_w` | `Motor0_stcPowerPar.i32PowerLpf` | 工程滤波功率 |
| `motor_temperature_c` | 暂无传感器 | 明确置 0 ℃，编码值为 50；不再拿板温冒充电机温度 |
| `mos_temperature_c` | `Motor0_stcProtectIpmTemp.i16Temperature` | 当前板上 NTC/IPM 温度，作为 MOS 温度反馈 |
| `error_code` | `Motor0_stcRunPar.u32ErrorType` | 按协议 0～7 的故障类别显式映射，5 保留不用 |

### 4.1 当前基准：问答返回报文类型 1

以最新提供的 64 位版式为准，CAN ID 为 `MotorID`，DLC 固定为 8：

| 字节 | 位 | 内容 | 编码 |
|---|---|---|---|
| Byte0 | [7:5] | 报文类 | 固定 `0x01` |
| Byte0 | [4:0] | 错误信息 | 当前有效值 0、1、2、3、4、6、7 |
| Byte1～2 | 16 bit | 输出端位置 | `0～65535 <-> -12.5～12.5 rad`，大端 |
| Byte3 + Byte4[7:4] | 12 bit | 输出端速度 | `0～4095 <-> -18～18 rad/s` |
| Byte4[3:0] + Byte5 | 12 bit | 电机相电流 | `0～4095 <-> -30～30 A` |
| Byte6 | 8 bit | 电机温度 | `Raw = T(℃) * 2 + 50` |
| Byte7 | 8 bit | MOS 温度 | `Raw = T(℃) * 2 + 50` |

12 位速度和电流共用 Byte4，具体打包关系为：

```text
Byte3 = speed_raw[11:4]
Byte4 = speed_raw[3:0] << 4 | current_raw[11:8]
Byte5 = current_raw[7:0]
```

当前相电流取 RMS 幅值，因此正常值非负；协议仍保留双极性 `-30～30 A` 编码，0 A 位于量程中点附近。若后续表 9-1 修改电流范围，只修改 `RV_FBD_CURRENT_MIN/MAX`，无需改位打包。

### 4.2 错误信息映射

协议错误字段是类别码，不是工程错误位序号。多个故障同时存在时按下表从上到下选择一个返回：

| 协议码 | 协议含义 | 当前工程故障 |
|---:|---|---|
| 0 | 无错误 | `ERROR_NONE` |
| 1 | 过热 | `ERROR_IPM_TEMP_OVER`、`ERROR_MOTORTEMP_OVER` |
| 2 | 过流 | `ERROR_SWOC`、`ERROR_HWOC`、`ERROR_CLASSB_ERROR`、`ERROR_AVER_SWOC` |
| 3 | 欠压 | `ERROR_DCUNDER`、`ERROR_VAC_UNDER` |
| 4 | 编码器 | `ERROR_ANGLE_SENSOR` |
| 5 | 保留 | 永不主动输出 |
| 6 | 刹车电压高 | 暂映射 `ERROR_DCOVER`（直流母线过压） |
| 7 | DRV 驱动错误 | 其余非零工程故障的兜底类别 |

### 4.3 电机控制参数查询与监控参数

查询请求使用 CAN ID `MotorID`，DLC 允许 `2～8`：

```text
Byte0[7:5] = 0x07
Byte0[4:0] = 保留数据域，当前忽略
Byte1       = 查询代码 / 监控参数 index
Byte2..7    = 保留扩展数据，当前忽略
```

回复沿用类型 5 格式，CAN ID 仍为 `MotorID`：

```text
Byte0[7:5] = 0x05
Byte0[4:0] = 错误信息
Byte1       = 原查询代码 / index
Byte2..     = 查询值，大端
```

原参数查询：

| 查询码 | 查询内容 | 回复数据 | DLC | 当前数据源/单位 |
|---:|---|---|---:|---|
| 0 | 保留 | 不回复 | — | 当前无效 |
| 1 | 当前位置 | float32 | 6 | 输出端位置，deg |
| 2 | 当前速度 | float32 | 6 | 输出端速度，rpm |
| 3 | 当前电流 | float32 | 6 | 相电流 RMS，A |
| 4 | 当前功率 | float32 | 6 | `Motor0_stcPowerPar.i32PowerLpf` |
| 5 | 当前加速度 | uint16 | 4 | 协议原始值，100 对应 1 rad/s² |
| 6 | 当前磁链观测增益 | uint16 | 4 | 当前仅保存在协议参数对象 |
| 7 | 当前扰动补偿系数 | uint16 | 4 | 当前仅保存在协议参数对象 |
| 8 | 反馈补偿系数 | uint16 | 4 | 当前仅保存在协议参数对象 |
| 9 | 阻尼系数 | uint16 | 4 | 当前仅保存在协议参数对象 |

新增监控参数：

| index | 监控内容 | 回复数据 | DLC | 当前工程数据源与量纲 |
|---:|---|---|---:|---|
| 64 (`0x40`) | 位置实际值 | int32 | 6 | pos；`i32MechAngleValue` 经CAN零位和方向换算，一圈524288 pos |
| 65 (`0x41`) | 速度实际值 | int32 | 6 | pos/s；输出端 rpm × 524288 / 60 |
| 66 (`0x42`) | 母线电压 | uint32 | 6 | mV；`i32Q0_Vbus × 1000`，负数钳制为 0 |
| 67 (`0x43`) | 电流 | int32 | 6 | mA；相电流 RMS `i32Q8_IsUse × 1000 / 256` |
| 68 (`0x44`) | 温度 | int32 | 6 | 板载 NTC/IPM（MOS）温度，单位 ℃ |
| 69 (`0x45`) | 统一伺服使能状态 | uint32 | 6 | 当前控制协议的实际状态：0=DISABLED、1=ENABLING、2=ENABLED、3=DISABLING、4=FAULT；CAN/CiA402映射规则与伺服使能回复Byte5一致 |
| 70 (`0x46`) | EtherCAT 状态 | uint16 | 4 | AL 状态：1=INIT、2=PREOP、4=SAFEOP、8=OP |

新增可读写运行参数：

| index | 参数 | 数据类型 | 查询回复 DLC | 单位/说明 |
|---:|---|---|---:|---|
| 71 (`0x47`) | 加速度 | uint32 | 6 | `pos/s²`，协议原始值 |
| 72 (`0x48`) | 减速度 | uint32 | 6 | `pos/s²`，协议原始值 |
| 73 (`0x49`) | 目标速度 | uint32 | 6 | `pos/s`，协议原始值 |
| 74 (`0x4A`) | 加速时间 | uint16 | 4 | ms |
| 75 (`0x4B`) | 减速时间 | uint16 | 4 | ms |
| 76 (`0x4C`) | 停止时间 | uint16 | 4 | ms |
| 77 (`0x4D`) | 目标位置1 | int32 | 6 | pos，大端二进制补码 |
| 78 (`0x4E`) | 目标位置2 | int32 | 6 | pos，大端二进制补码 |
| 79 (`0x4F`) | 磁极电角度偏置 | int32 | 6 | Q22，一圈=`4194304`；电角度=`value×360/4194304` |
| 80 (`0x50`) | 磁极寻相状态 | uint16 | 4 | 0未标定、1已排队、2寻相中、3参数有效、4失败 |
| 81 (`0x51`) | CiA402完整故障码 | uint16 | 4 | 与对象`0x603F Error Code`使用同一个`Motor_MapFaultToCia402()`映射；无故障返回`0x0000` |

所有 int32/uint32 值均按大端发送；负数采用 32 位二进制补码。32 位数据由于还包含类型 5 头和 index，查询回复总长为 6 字节；uint16 数据查询回复总长为 4 字节。

71～78 的写入使用配置模式 `0x06`，配置码与查询 index 相同；79～81只读：

```text
Byte0[7:5] = 0x06
Byte0[4:2] = 0，保留
Byte0[1:0] = 返回状态：0=不返回，1=返回类型4确认
Byte1       = 参数 index（0x47～0x4E）
Byte2..5    = uint32/int32 参数，大端；int32 使用二进制补码；此时报文 DLC=6
Byte2..3    = uint16 参数，大端；此时报文 DLC=4
```

写入成功后，类型 4 应答的 Byte2 为 `1`；长度错误或不支持的 index 返回 `0`。64～70、79～81 的动态监控值和 71～78 的可读写值均放在 `g_rv_motor.parameter`。动态值由电机桥接层周期刷新且不会置位 `parameter_dirty`；71～78 写入成功后会置位 `parameter_dirty`。

索引81查询示例（MotorID=1）：请求`E0 51`，回复`Ax 51 yy yy`。回复Byte0高3位固定为类型5，低5位`x`仍为原紧凑故障分类；`yy yy`为与CiA402对象`0x603F`一致的16位大端故障码。

### 4.3.1 CAN磁极寻相

磁极寻相使用通用设置 CAN ID `0x7FF`，设置代码为 `0x08`。该命令只排队请求，实际电机状态切换在1 ms桥接任务中完成，CAN中断内不会直接启动PWM或写Flash。

启动请求 DLC 固定为5：

```text
Byte0～1 = 目标MotorID，uint16大端
Byte2    = 0x00（控制器发送）
Byte3    = 0x08（磁极寻相）
Byte4    = 0x01（启动）
```

回复 CAN ID 为 `0x7FF`、DLC固定为6：

```text
Byte0～1 = MotorID，uint16大端
Byte2    = 0x01（电机回复）
Byte3    = 0x08
Byte4    = 寻相状态：0未标定、1已排队、2寻相中、3参数有效、4失败
Byte5    = 请求结果
```

请求结果定义：

| 值 | 含义 |
|---:|---|
| 0 | 已接受并排队 |
| 1 | 参数或DLC错误 |
| 2 | 当前控制权属于EtherCAT |
| 3 | 电机尚未停止 |
| 4 | CiA402仍处于Operation Enabled |
| 5 | 无CAN控制权、存在电机故障或其他安全拒绝 |
| 6 | 抱闸未释放 |
| 7 | 已有寻相/停机流程正在进行 |

MotorID=1触发示例：

```text
请求：00 01 00 08 01
接受：00 01 01 08 01 00
```

触发前必须把通信控制权设为CAN、使电机处于`MOTOR_STOP`、退出CiA402 Operation Enabled并释放抱闸。上位机收到“已接受”后，应轮询参数`0x50`；状态变为3后读取`0x4F`，状态4表示标定或Flash读回验证失败。

### 4.4 电机试运行配置指令：手动点动模式

该功能使用原保留电机模式 `0x04`，CAN ID 为 `MotorID`，DLC 固定为 8：

| 字段 | 位宽 | 位置 | 定义 |
|---|---:|---|---|
| 电机模式 | uint3 | Byte0[7:5] | 固定 `0x04` |
| 控制状态 | uint3 | Byte0[4:2] | 0停止、1正转、2反转；3～7无效 |
| 报文返回状态 | uint2 | Byte0[1:0] | 0不返回、1返回类型1；2/3无效 |
| 预留 | uint8 | Byte1 | 必须为 `0x00` |
| 加速度 | uint16 | Byte2～3 | `pulse/s²`，大端 |
| 减速度 | uint16 | Byte4～5 | `pulse/s²`，大端 |
| 目标速度 | uint16 | Byte6～7 | 按 `pulse/s` 实现，大端 |

> 原表目标速度单位只写了 `pulse`。速度必须带时间量纲，固件按 `pulse/s` 实现；若厂家后续确认是其他内部标度，只修改 `RV_BRIDGE_TRIAL_PULSES_PER_REV` 和桥接换算。

控制状态行为：

| 状态 | 固件行为 |
|---:|---|
| 0 | 目标速度置零，使用本帧减速度进入 PV 减速；实际速度进入停机阈值后执行 `Motor_CommandStop()` 并释放 CAN 控制权 |
| 1 | 按目标速度正转 |
| 2 | 按目标速度反转 |

数值换算：

```text
output_rpm       = target_speed_pulse_s * 60 / trial_pulses_per_rev
motor_rpm        = output_rpm * 49
motor_acc_rpm_s  = acceleration_pulse_s2 * 60 / trial_pulses_per_rev * 49
motor_dec_rpm_s  = deceleration_pulse_s2 * 60 / trial_pulses_per_rev * 49
```

当前 `trial_pulses_per_rev = 524288`，与输出位置 Q19 一致。转换后的电机侧速度和加减速度送入 `Motor_SetPvTarget()`，并继续受电机最大速度、保护状态、EtherCAT/CAN仲裁限制。

ACK=1 时按问答控制指令语义回复类型1，DLC为8；位置、速度、电流、电机温度和MOS温度格式见4.1。该回复表示指令已经被协议层接收，不表示电机一定已经开始转动。

示例：正转、ACK=1、加速度1000、减速度800、目标速度5000 pulse/s：

```text
请求：85 00 03 E8 03 20 13 88
回复：类型1反馈帧（8字节）
```

界面建议：

- 点动触发：按钮按下后每100 ms重复发送状态1或2；按钮释放立即发送状态0。
- 连续运动：根据方向每100 ms重复发送状态1或2；点击停止发送状态0。点动和连续的区别由上位机决定，驱动协议不再使用单独的状态3。
- 任意运动状态超过500 ms没有收到新的有效控制帧，现有心跳保护执行停机。
- 协议ACK仅表示已接受；电机是否实际开始运动应结合监控65、错误码和控制权状态判断。

#### 当前协议量程限制

在一圈524288 pulse的定义下，uint16目标速度最大只能表示：

```text
65535 * 60 / 524288 ≈ 7.5 输出端 rpm
```

因此界面示例中的100 rpm无法通过当前字段表示，需要在协议定稿前选择一种修订：

1. 推荐：目标速度改为 `uint16，0.1 rpm/LSB`，范围0～6553.5 rpm；加减速度也直接定义为 `rpm/s`。
2. 或将目标速度扩展为 `uint32 pulse/s`，此时8字节帧放不下三个参数，需要拆成“参数配置”和“运行触发”两帧。

当前固件严格按图片中的16位 pulse字段执行，没有静默改成rpm，避免上下位机对同一个Raw产生不同解释。

### 4.5 电机试运行配置指令：位置点到点模式

该功能使用电机模式 `0x05`，CAN ID 为 `MotorID`，DLC 固定为1：

| 字段 | 位宽 | 位置 | 定义 |
|---|---:|---|---|
| 电机模式 | uint3 | Byte0[7:5] | 固定 `0x05` |
| 控制状态 | uint3 | Byte0[4:2] | 0停止、1运行到位置2、2运行到位置1、3位置1/2持续往复 |
| 报文返回状态 | uint2 | Byte0[1:0] | 0不返回、1返回类型1；2/3无效 |

控制使用参数71～78中的以下字段：

| index | 参数 | 点到点控制用途 |
|---:|---|---|
| 73 | 目标速度，pos/s | 换算为输出端rpm，再乘减速比得到电机侧PP速度上限 |
| 74 | 加速时间，ms | `电机侧目标rpm × 1000 / 加速时间` 得到rpm/s |
| 75 | 减速时间，ms | `电机侧目标rpm × 1000 / 减速时间` 得到rpm/s |
| 76 | 停止时间，ms | 持续往复模式到达端点后的保持时间 |
| 77 | 目标位置1，int32 pos | 反向单次目标、持续往复端点1 |
| 78 | 目标位置2，int32 pos | 正向单次目标、持续往复端点2 |

状态行为：

| 状态 | 行为 |
|---:|---|
| 0 | 取消点到点控制并执行 `Motor_CommandStop()` |
| 1 | 使用PP轨迹单次运行到位置2，到位后位置环保持 |
| 2 | 使用PP轨迹单次运行到位置1，到位后位置环保持 |
| 3 | 先运行到位置2，保持“停止时间”，再运行到位置1，如此往复 |

目标位置以CAN零位为原点，一圈为524288 pos，并经过 `RV_BRIDGE_POSITION_DIRECTION` 方向映射。到位阈值由 `RV_BRIDGE_PTP_ARRIVE_THRESHOLD_POS` 配置，当前为50 pos。目标速度、加速时间或减速时间为0时拒绝启动并执行安全停机。

ACK=1时回复类型1、DLC=8。应答表示协议层已经接收触发状态；轨迹是否实际执行还需结合监控64/65、故障码和CAN控制权状态判断。

请求Byte0示例：

```text
A4  状态1，运行到位置2，不返回
A5  状态1，运行到位置2，返回类型1
A8  状态2，运行到位置1，不返回
AC  状态3，位置1/2持续往复，不返回
A0  停止，不返回
```

持续运行时上位机应在500ms心跳超时前重复发送 `AC`。重复的相同状态帧只刷新心跳，不会重新开始轨迹或把往复目标强制重置为位置2。

### 4.6 CAN/EtherCAT通信控制权配置（新增）

通信控制权使用现有通用设置CAN ID `0x7FF`，不占用已经用满的3 bit电机模式。**上电默认值为 2（仅 EtherCAT 可控制）**，可直接用 EtherCAT 主站控制电机；如需切换为 CAN 控制，通过 `0x7FF` 发送设置帧即可。

控制权定义：

| 值 | 定义 |
|---:|---|
| 0 | 无法控制：CAN和EtherCAT运动控制均被屏蔽 |
| 1 | 仅CAN可以控制 |
| 2 | 仅EtherCAT可以控制 |

设置请求DLC固定为5：

| 字节 | 内容 |
|---:|---|
| Byte0～1 | 目标MotorID，uint16大端 |
| Byte2 | 控制器发送固定为`0x00` |
| Byte3 | 控制权设置代码固定为`0x06` |
| Byte4 | 控制权配置值：0、1或2 |

查询请求DLC固定为4：Byte0～1为目标MotorID，Byte2为`0x00`，Byte3为`0x83`。

设置和查询都使用同一种回复，CAN ID为`0x7FF`、DLC固定为4：

| 字节 | 内容 |
|---:|---|
| Byte0～1 | MotorID，uint16大端 |
| Byte2 | 电机回复固定为`0x01` |
| Byte3 | 当前配置控制权：0无、1 CAN、2 EtherCAT |

MotorID=1示例：

```text
禁止两路控制：   请求 00 01 00 06 00    回复 00 01 01 00
设置仅CAN：      请求 00 01 00 06 01    回复 00 01 01 01
设置仅EtherCAT： 请求 00 01 00 06 02    回复 00 01 01 02
查询控制权：     请求 00 01 00 83       回复 00 01 01 xx
```

设置值大于2或DLC错误时不改变原控制权，回复Byte3仍返回当前有效配置。控制权发生变化时，1 ms桥接任务先停止当前控制者并清除旧运动命令；切换后需要由新接口重新发送使能和运动指令。当前配置只保存在RAM，重新上电恢复为2（EtherCAT）。

### 4.7 CAN伺服使能协议

CAN伺服使能使用通用设置CAN ID `0x7FF`。设置代码为`0x09`，查询代码为`0x85`。控制权和伺服使能彼此独立：控制权为CAN只代表CAN有权请求控制，只有实际使能状态进入`ENABLED`后才允许执行运动命令。

设置请求DLC固定为5：

| 字节 | 内容 |
|---:|---|
| Byte0～1 | 目标MotorID，uint16大端 |
| Byte2 | 控制器发送固定为`0x00` |
| Byte3 | 伺服使能设置代码固定为`0x09` |
| Byte4 | CAN控制字：bit0为使能请求，bit7为故障复位，其余位必须为0 |

查询请求DLC固定为4：Byte0～1为目标MotorID，Byte2为`0x00`，Byte3为`0x85`。

设置和查询回复CAN ID均为`0x7FF`、DLC固定为7：

| 字节 | 内容 |
|---:|---|
| Byte0～1 | MotorID，uint16大端 |
| Byte2 | 电机回复固定为`0x01` |
| Byte3 | 固定为伺服使能代码`0x09` |
| Byte4 | 当前CAN控制字 |
| Byte5 | 统一实际伺服状态 |
| Byte6 | 请求结果码 |

统一实际伺服状态定义：

| 值 | 状态 | 含义 |
|---:|---|---|
| 0 | DISABLED | 已去使能 |
| 1 | ENABLING | 正在执行使能前置流程 |
| 2 | ENABLED | 已使能，允许运动 |
| 3 | DISABLING | 正在停机、锁闸 |
| 4 | FAULT | 因故障退出使能 |

Byte5是唯一的上位机伺服状态显示：控制权为CAN时，它来自CAN使能状态机；控制权为EtherCAT时，它由CiA402状态机映射而来。CiA402原始StatusWord（0x6041）不作修改，仍用于EtherCAT协议。映射关系为：`Operation Enabled`→`ENABLED`，`Ready to Switch On`/`Switched On`→`ENABLING`，`Quick Stop Active`/`Fault Reaction Active`→`DISABLING`，`Fault`→`FAULT`，其余状态→`DISABLED`。

请求结果码定义：

| 值 | 含义 |
|---:|---|
| 0 | 请求接受/查询成功 |
| 1 | 参数或DLC错误 |
| 2 | 当前不是CAN控制权 |
| 3 | CiA402处于Operation Enabled |
| 4 | 电机存在故障 |
| 5 | 校准、停机或其他忙状态 |
| 6 | 抱闸正在释放 |
| 7 | 电角度校准无效 |

MotorID=1示例：

```text
请求使能：  请求 00 01 00 09 01    回复 00 01 01 09 01 ss rr
请求去使能：请求 00 01 00 09 00    回复 00 01 01 09 00 ss rr
故障复位：  请求 00 01 00 09 80    回复 00 01 01 09 80 ss rr
复位位归零：请求 00 01 00 09 00    回复 00 01 01 09 00 ss rr
查询状态：  请求 00 01 00 85       回复 00 01 01 09 cw ss 00
```

其中`cw`为当前控制字、`ss`为实际状态、`rr`为结果码。控制字定义为：

| 位 | 掩码 | 语义 |
|---:|---:|---|
| bit0 | `0x01` | 电平有效：0=去使能，1=请求使能 |
| bit7 | `0x80` | 上升沿有效：0→1触发一次故障复位 |
| 其余位 | `0x7E` | 保留，必须写0 |

故障复位采用与CiA402 ControlWord bit7相同的边沿语义。连续发送`0x80`只产生一次复位事件；下一次复位前必须先发送bit7=0的控制字。故障复位时bit0应保持0，完成复位并确认无故障后再单独写`0x01`请求使能，避免复位后自动产生转矩。

设置回复只代表请求是否被协议层接受，不代表使能或故障复位动作已经完成；上位机必须轮询到Byte5=`2`后才能发送运动命令。

当前1 ms桥接状态机已经接入：使能请求先释放抱闸，确认抱闸实际进入Released后才报告`ENABLED`并开放运动命令；显式去使能、故障或控制权切换会撤销运动命令，执行停机并在低速后锁闸。运动控制报文心跳超时只停止当前运动并释放CAN活动命令，保持控制字bit0、`ENABLED`状态和松闸请求，后续收到新运动命令可直接恢复运行。Fault Reset上升沿由1 ms任务消费，复位后保持`DISABLED`，不会自动重新使能。

## 5. 集中配置项

配置位于 `User/h03_user/rv_motor_bridge.h`：

| 宏 | 当前值 | 修改场景 |
|---|---:|---|
| `RV_BRIDGE_POSITION_COUNTS_PER_REV` | 524288 | 工程位置格式变化时修改 |
| `RV_BRIDGE_PTP_ARRIVE_THRESHOLD_POS` | 50 | 点到点持续运行的端点到位阈值，单位pos |
| `RV_BRIDGE_POSITION_DIRECTION` | 1 | CAN 正方向与编码器正方向相反时改为 -1 |
| `RV_BRIDGE_SPEED_DIRECTION` | 1 | CAN 正转与工程正转相反时改为 -1 |
| `RV_BRIDGE_CURRENT_DIRECTION` | 1 | CAN 正电流/正转矩与工程正 Iq 相反时改为 -1 |
| `RV_BRIDGE_REDUCTION_RATIO` | 49 | 机械减速比变化时修改 |
| `RV_BRIDGE_SPEED_COMMAND_MULTIPLIER` | 49 | 输出端速度指令转电机侧速度 |
| `RV_BRIDGE_SPEED_FEEDBACK_DIVISOR` | 49 | 电机侧速度反馈转输出端速度 |
| `RV_BRIDGE_ACCELERATION_RAW_PER_RAD_S2` | 100 | 协议加速度原始值标度变化时修改 |
| `RV_BRIDGE_ACCELERATION_COMMAND_MULTIPLIER` | 49 | 输出端加速度转电机侧加速度 |
| `RV_BRIDGE_TORQUE_NM_PER_AMP` | 5 | 根据实测转矩常数、减速比和效率重新标定 |

当前工程 `OVelo2Ivelo_Factor` 明确为 49，`i32SpdRpmLpf` 和速度控制接口均是电机侧 rpm，而协议控制/反馈文字均指输出端速度，因此命令和反馈分别乘、除 49。若后续实机确认速度估算已经是输出侧，应同时把命令乘数、反馈除数和加速度乘数改为 1。

## 6. EtherCAT/CAN 控制权仲裁

CAN 与 CiA402 最终都会写入 `Set_CtrlMode`、`Set_MechPos`、`Set_Spd` 和 `Set_Iq`，因此不能并行控制。

当前规则：

1. 控制权为0时，CAN运动命令和EtherCAT运动控制都不能写入底层`Set_*`。
2. 控制权为1时，仅CAN运动命令可以取得控制权，EtherCAT即使进入`STATE_OPERATION_ENABLED`也不能覆盖CAN给定。
3. 控制权为2时，仅EtherCAT可以控制；CAN运动命令只增加`rejected_by_authority_count`，不会执行，也不会停止EtherCAT电机。
4. 控制权配置改变时先停止并释放旧控制者，禁止携带旧速度、位置或转矩命令直接切换接口。
5. CAN心跳超时、电机故障或进入停止流程时，执行真实停机并释放CAN实际控制状态，但不会改变配置控制权。

可通过`g_rv_motor_bridge_status.configured_control_authority`和`active_control_owner`在IAR Watch中区分“配置给谁”和“当前谁正在控制”。

## 7. 当前明确没有强行映射的字段

以下字段虽然已经被协议层解析，但第一版没有直接写入底层控制器：

### 7.1 位置/速度报文中的电流字段

`target_current_a` 很可能表示位置或速度模式的最大电流，而不是直接电流命令。当前未修改速度 PID/Iq 限幅，避免协议语义未确定时改变现有保护链。

确认协议后，应在桥接层实现一个独立的 `ApplyIqLimit()`，同时受以下工程安全上限约束：

- `ui_M0_f32CloseLoopIpeakMaxA`
- `CV0_stcLimit.i32Q8_IqMax`
- 温度降额系数
- 软件和硬件过流保护

### 7.2 `linkage_kp`、`speed_ki`、`feedback_kp/kd`

这些厂家协议参数与当前速度 PID、位置 PID、观测器参数的量纲和定标关系尚未确认，目前只保存在 `g_rv_motor.parameter`，不写入实际 PID。

后续确认时必须说明：

- 对应哪个控制环；
- 参数是浮点、Q12、Q15 还是厂家内部标度；
- 是否允许运行中修改；
- 修改时是否需要清积分器；
- 是否需要掉电保存。

### 7.3 制动子模式 2～4

可变阻尼、动态制动和再生制动在当前电机工程中没有一一对应的安全接口。收到这些子模式时桥接层执行停机并记录 `unsupported_command_count`，不会把它们误当成普通电流指令。

## 8. 零位、ID 和参数保存

- “设置零位”当前实现为 RAM 坐标偏置：记录当时 `i32MechAngleValue`，不直接篡改编码器反馈。
- 设置零位会先停止并释放正在进行的 CAN 控制，防止旧的相对目标在新坐标系下引起跳动；设置后需要重新发送运动命令。
- CAN 目标位置和反馈位置使用同一个零位坐标系。
- 重新上电后零位恢复为 0，尚未写 Flash。
- 电机ID、通信模式、通信控制权和配置参数目前都只在RAM中修改，`parameter_dirty`仅表示存在待保存数据。
- Flash 保存应放在主循环低优先级后台任务中，禁止在 CAN 中断里擦写 Flash。

## 9. 协议层当前限制

1. 自动反馈位置帧仍按协议实现限制在 `-180～180 deg`；多圈位置超过范围后会饱和。若协议要求单圈，应改为 wrap；若要求多圈，应修改自动反馈帧格式。
2. MIT 反馈和控制范围仍使用 `rv_can_slave.h` 中的厂家协议范围。
3. 浮点位置/速度报文可能携带 NaN/Inf。桥接层对 NaN 最终转换为零并对数值做工程限幅，但协议层后续最好直接拒绝非有限数。
4. 响应 ACK 表示“协议已经接收”，不等价于“电机已经执行”。后续协议若增加状态位，应区分接收、排队、执行、拒绝和故障。

## 10. 推荐联调顺序

### 阶段 A：不上功率

1. 确认 `g_rv_can_status.rx_count/tx_count` 正常增长。
2. 发送查询报文，检查位置、速度、温度、故障反馈。
3. 手动转动轴，确认位置和速度方向。
4. 检查设置零位后反馈接近 0，重新上电后恢复未保存状态。
5. 控制权配置为0或2时发送CAN运动命令，确认`rejected_by_authority_count`增长且电机不动作。

### 阶段 B：低电流、脱载

1. 先测试电流模式，限流建议不超过 0.5 A。
2. 测试正负电流方向和反馈符号。
3. 测试低速 PV，例如正负 30 rpm。
4. 停止发送控制报文，确认约 500 ms 后实际 PWM/运行状态进入停止流程。

### 阶段 C：位置和 MIT

1. 位置速度限制从低值开始，确认目标 Q19 和实际位置方向一致。
2. MIT 首次测试应令 `kp=0`、`kd=0`、小 `torque_ff`。
3. 先增加阻尼 `kd`，确认速度反馈方向正确后再逐步增加 `kp`。
4. 在外部急停和硬件限流有效的情况下完成带载标定。

## 11. 协议修改时的代码边界

- CAN ID、DLC、bit 编排、大小端、ACK：修改 `rv_can_slave.c/.h`。
- 单位、方向、减速比、控制模式对应关系：修改 `rv_motor_bridge.c/.h`。
- CAN 外设和消息对象：修改 `rv_can_xmc.c/.h`。
- FOC/PID/保护本身：仅在确认控制需求确实变化时修改原电机工程。

这样可以避免协议版本迭代反复影响已经验证过的电机控制内核。
