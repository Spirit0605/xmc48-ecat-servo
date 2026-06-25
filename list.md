# 问题清单

> 项目：`-fwlib-ethcat_ssc_aut_base_xmc48_servo_v0.3.3`
> 芯片：XMC4800，伺服电机 EtherCAT 从站
> 编码器：MU200 (19bit 单圈) + MU128 (多圈)，多摩川协议

---

## 问题 1：位置环定位后每 ~2 秒左右晃动一次

### 现象
电机定位到目标位置后，每隔约 2 秒，轴会左右晃一下（类似"抽动"），然后稳定，再过 ~2 秒又晃一下，周期性重复。

### 代码路径
- 位置环主函数：`User/s02_app/motor_ctrl.c` → `Motor0_PosReg()`（第 450 行）
- 位置 PI 算法：`User/s01_module/pid.c` → `Pid_Pos()`（第 52 行）
- 参数初始化：`User/s02_app/motor_ctrlInit.c`（第 288~302 行）
- 位置命令结构：`User/h02_app/position_set.h` → `stc_posSet_t`
- 多圈角度读取：`User/s02_app/position_set.c` → `Read_MultiRound_Angle()`

### 根因分析

这是典型的 **积分饱和 + 静摩擦力极限环（stiction limit cycle）** 问题。

**控制链路**：位置环 (Pid_Pos) → 速度命令 → 速度环 (Pid_Inc) → 电流环

当到达目标位置附近（误差 < 编码器 1~2 LSB），过程如下：

1. **P 项失效**：误差太小，比例项输出 `Kp × Error` 低于静摩擦力对应的电流阈值，电机不动
2. **I 项慢速累积**：`Pid_Pos` 的积分累加器 `i32QN_Iout` 以 `Ki × Error / 32768` 的速率缓慢增长（~2 秒）
3. **突然释放**：积分输出超过静摩擦阈值 → 电机突然移动 → 必然过冲
4. **反向累积**：过冲后出现负误差 → I 项反向积分 → ~2 秒后又反向抽动
5. **循环往复**：形成周期约 2 秒的极限环振荡

**估算**：若 Ki = 0.5 (Q15 = 16384)，残余误差 1 LSB (Q8)，积分限幅 = ±3000 rpm：
- 每周期积分增量 = `16384 × 1 / 32768 = 0.5` (Q15 内部累加)
- 要填满输出限幅需要很长时间，但在低误差区实际是摩擦补偿过程
- ~2s 周期意味着系统在位置误差 1~3 LSB 之间来回震荡，频率由机械时间常数 + 积分速率共同决定

**代码层面的具体嫌疑点**：

#### a. Pid_Pos 积分抗饱和有 bug
```c
// pid.c 第 72~81 行
// 5. 积分限幅（抗积分饱和）
if (pstcPid->i32_Iout > pstcPid->i32_IOutMax)
{
    pstcPid->i32_Iout = pstcPid->i32_IOutMax;
}
else if (pstcPid->i32_Iout < pstcPid->i32_IOutMin)
{
    pstcPid->i32_Iout = pstcPid->i32_IOutMin;
}
```
> ⚠️ `if` 行尾没有 `{`（`{` 在下一行），这在 C 里语法上没问题（换行是空白符），但编码显示有乱码字符 `?` (`抗积分饱和?`)，可能源文件编码损坏导致实际编译行为异常。**建议用十六进制编辑器确认该区域字节**。

#### b. 积分幅值过大，无定位完成后的积分冻结机制
```c
// motor_ctrlInit.c 第 297~298 行
Motor0_stcPidQ15_PosReg.i32_IOutMax =  ui_M0_i32SpdRpmMax;   // 积分上限 = 最大转速
Motor0_stcPidQ15_PosReg.i32_IOutMin = -ui_M0_i32SpdRpmMax;
```
位置环 PI 输出直接作为速度命令（第 469 行），积分限幅等于最大转速。在定位完成（误差极小）时没有"锁定"机制，积分会持续在残余误差上累积。

#### c. 没有定位到位死区（in-position window）
当前逻辑中没有"已到位"判断 —— 不设死区，也没有到位后冻结积分或切换为保持模式的处理。只要 `i32PosCtrlEn == 1`，PI 就在持续计算。

#### d. 误差定标链分辨率损失
```c
// motor_ctrl.c 第 463~464 行
int32_t TempPosError = 
    (Motor0_stcPosSet.i32PosAngleTargetValue - Motor0_stcAngleSensor.i32MechAngleValue) / Q4(1);
    // Q19 → Q8 转换，/Q4(1) = /16
```
目标位置 (Q19) 和反馈位置 (Q19) 做差后 `/Q4(1)` 转为 Q8。Q19 的 1 LSB = 1/524288 圈 = 0.00069°。经过 `/16` 后，Q8 的 1 LSB = 0.011°。在定位精度要求 < 0.01° 的场景，这个量化误差会导致 PI 输出在 0 和某个非零值之间跳动。

### 建议修复方案（按优先级）

#### 方案 1：增加定位到位死区 + 积分冻结（推荐先做）
```c
// 在 Motor0_PosReg() 中，Pid_Pos() 调用之前：

#define POS_ARRIVED_THRESHOLD  Q19(0.005)  // 到位阈值：0.005 圈 ≈ 1.8°

if (ABS(Motor0_stcPosSet.i32PosAngleTargetValue - Motor0_stcAngleSensor.i32MechAngleValue) 
    < POS_ARRIVED_THRESHOLD)
{
    // 已到位：清零积分，保持当前位置，不更新 PI
    Motor0_stcPidQ15_PosReg.i32_Iout = 0;
    Motor0_stcPidQ15_PosReg.i32QN_Iout = 0;
    Motor0_stcPidQ15_PosReg.i32_Out = 0;
    Motor0_stcRunPar.i32CmdSpdRpm = 0;
    // 直接 return，不执行 Pid_Pos
}
else
{
    // 正常 PI 运算
    int32_t TempPosError = ...;
    Pid_Pos(TempPosError, &Motor0_stcPidQ15_PosReg, 15);
    Motor0_stcRunPar.i32CmdSpdRpm = Motor0_stcPidQ15_PosReg.i32_Out;
}
```

#### 方案 2：增加速度前馈 + 摩擦补偿
在定位接近目标时，叠加一个与方向相关的摩擦补偿值，使 PI 输出不需要单独克服静摩擦：
```c
// 接近目标时，加一个方向性的 torque offset
#define FRICTION_COMP  Q8(0.5)  // 根据实际摩擦标定
if (TempPosError > 0) {
    Motor0_stcRunPar.i32CmdSpdRpm += FRICTION_COMP;
} else if (TempPosError < 0) {
    Motor0_stcRunPar.i32CmdSpdRpm -= FRICTION_COMP;
}
```

#### 方案 3：缩小积分限幅
将位置环的积分输出限幅从最大转速缩小到一个合理范围，防止积分累积过多：
```c
Motor0_stcPidQ15_PosReg.i32_IOutMax =  ui_M0_i32SpdRpmMax / 10;  // 积分最多贡献 10% 转速
Motor0_stcPidQ15_PosReg.i32_IOutMin = -ui_M0_i32SpdRpmMax / 10;
```

#### 方案 4：检查并修复 pid.c 编码问题
用十六进制编辑器检查 `pid.c` 第 72 行附近是否有非 ASCII 字节。IAR EWARM 对源文件编码敏感，GB2312/UTF-8 混合可能导致 `if` 条件被误解析。

### 验证方法
1. 用探针/ProbeScope 抓取定位后的 **位置误差**（Target - Feedback）和 **PI 积分输出** `i32_Iout` 两个变量
2. 预期看到：误差在几个 LSB 之间摆动，积分呈锯齿波，周期 ~2s
3. 修复后：到位后误差保持为 0，积分冻结为 0，无周期性抖动

---

