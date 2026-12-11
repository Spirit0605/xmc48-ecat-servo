#include "h02_app\motor_Ecat2Ctrl.h"
#include "h02_app\BrakeControl.h"
#include "h02_app\motor_ctrl.h"
#include "SSC\Src\cia402appl.h"
#include "SSC\Src\union402appl.h"
#include <math.h>

/* motor_ctrl.c中的方向处理后19bit电机编码器值。 */
extern int32_t MU200;

/* 文件内部宏定义：PP指令、CST限速与力矩传感器修正。 */
#define CIA402_PP_NEW_SET_POINT_MASK          0x0010U
#define CIA402_PP_CHANGE_IMMEDIATELY_MASK     0x0020U
#define CIA402_PP_RELATIVE_MASK               0x0040U
#define CIA402_PP_NUDGE_ERROR_MIN                500
#define CIA402_PP_NUDGE_ERROR_MID               3000
#define CIA402_PP_NUDGE_ERROR_MAX               6000

#define CST_SPEED_REG_TARGET_RPM       3000U
#define CST_SPEED_REG_ENTER_RPM        2980U

/* 力传只修正原CST的Iq前馈，失效时自动退回原控制。 */
#define CST_TORQUE_SENSOR_KP_A_PER_NM          (0.05f)
#define CST_TORQUE_SENSOR_CORRECTION_PERCENT   (50) /* 最大修正为目标Iq的50%。 */
#define CST_TORQUE_SENSOR_SLEW_Q8              (5)  /* 每个控制周期最多变化约0.02 A。 */
#define CST_TORQUE_SENSOR_EXIT_NM               (60.0f)
#define CST_TORQUE_SENSOR_REENTER_NM            (55.0f)

/* ==================== 内部类型 ==================== */
typedef struct
{
    uint64_t elapsed_us; // 连续满足窗口的时间，us
    uint32_t window;     // 上次使用的到位窗口
    uint16_t time_ms;    // 上次使用的确认时间，ms
    int16_t mode;        // 上次使用的运动模式
} CiA402_PositionWindowState_t;

typedef struct
{
    int32_t target_position; // 用户坐标中的目标位置
    double profile_velocity; /* 缓存小数电机rpm，避免低速取整及重复换算。 */
    double profile_acceleration; // 电机rpm/s
    double profile_deceleration; // 电机rpm/s
    uint8_t internal_limit_active;
} CiA402_PpCommand_t;

typedef struct
{
    CiA402_PpCommand_t active;
    CiA402_PpCommand_t pending;
    int32_t last_accepted_target;
    uint8_t initialized;
    uint8_t target_accepted; /* 本次使能已接收PP目标，不能用运动结束标志代替。 */
    uint8_t previous_new_set_point; // 上次6040 bit4，用于检测上升沿
    uint8_t set_point_acknowledge; // PP目标接收应答，状态字bit12
    uint8_t motion_active;
    uint8_t pending_valid; // 存在待执行PP目标
} CiA402_PpState_t;

/* ==================== 状态与诊断变量 ==================== */
uint8_t g_u8PpTargetReached = 0;                  // PP轨迹到位标志
extern uint16_t g_u16FaultRecoveryCnt;            // protect.c中的故障重试计数
UINT32 errorType;                                // 当前映射的最低位故障，供调试观察
UINT16 cia402ErrorCode = 0x0000;                  // 最近一次映射的CiA402故障码

static uint8_t s_u8PositionLimitActive = 0;       // 位置指令触及软件限位
static uint8_t s_u8CstSpeedLimitActive = 0;       // CST速度限幅生效
static int32_t s_i32EffectivePositionTarget = 0;  // 限位后的有效位置目标，用户坐标
static uint64_t s_u64FollowingErrorElapsedUs = 0; // 跟随误差连续超时累计，us
static uint8_t s_u8FollowingErrorActive = 0;      // 当前误差超出6065窗口
static CiA402_PositionWindowState_t s_stPositionWindow; // 到位窗口连续确认状态
static CiA402_PpState_t s_stPpState;              // PP目标握手、运行与待执行指令
static uint8_t s_u8CstSpeedRegActive = 0;         // CST已接管速度调节
static int8_t s_i8CstSpeedRegDirection = 0;       // CST限速方向
static uint8_t brake_hold_active = 0U;           // 上周期等待抱闸释放，用于退出保持
static uint8_t operation_enabled_last = 0U;      // 上周期402使能，用于无扰接管

/* 仅用于0x5204监控：保存限流后、力传修正前的转矩目标。 */
static int32_t s_i32MonitorTorqueTargetIqQ8 = 0;
static uint8_t s_u8MonitorTorqueTargetUpdated = 0U;

uint8_t Motor0_u8TorqueSensorControlActive = 0U;  // 力传辅助修正生效
int32_t Motor0_i32Q8TorqueSensorCorrectionIq = 0; // 力传附加电流，Q8 A
#if (TorqueSensorEnable == 1U)
static uint8_t s_u8TorqueSensorOverRange = 0U;    // 力传超量程滞回状态
#endif

/* ==================== 机械零点坐标换算 ==================== */
/* EtherCAT使用用户零点，内部控制仍使用编码器原始坐标。 */
static int32_t CiA402_RawPositionToUser(int32_t raw_position)
{
    return Motor0_MechZeroRawToUser(raw_position);
}

static int32_t CiA402_UserPositionToRaw(int32_t user_position)
{
    return Motor0_MechZeroUserToRaw(user_position);
}

int32_t Motor_ReadMonitorPosition(void)
{
    return CiA402_RawPositionToUser(Motor_GetPosition());
}

void Motor_ReadMonitorTorque(float *TorqueNm, uint8_t *Source)
{
    if (TorqueNm == NULL || Source == NULL) return;
#if (TorqueSensorEnable == 1U)
    if (TorqueSensor.u8Valid != 0U && s_u8TorqueSensorOverRange == 0U)
    {
        *TorqueNm = TorqueSensor.fTorqueNm;
        *Source = 2U;
        return;
    }
#endif
    *TorqueNm = (float)Motor_GetTorque() / 256.0f;
    *Source = 1U;
}

/* ==================== CST力传修正与限速复位 ==================== */
static void CiA402_ResetTorqueSensorControl(void)
{
    Motor0_u8TorqueSensorControlActive = 0U;
    Motor0_i32Q8TorqueSensorCorrectionIq = 0;
#if (TorqueSensorEnable == 1U)
    s_u8TorqueSensorOverRange = 0U;
#endif
}

static int32_t CiA402_ApplyTorqueSensorControl(int32_t iq_target, int32_t iq_max)
{
#if (TorqueSensorEnable == 1U)
    int32_t correction_target = 0;
    int32_t correction_limit = (int32_t)(((int64_t)abs(iq_target) *
                                          CST_TORQUE_SENSOR_CORRECTION_PERCENT) / 100);
    float torque_target_nm = (float)iq_target * Iq2Torque_Factor / 256.0f;
    float torque_target_abs_nm = (torque_target_nm < 0.0f) ? -torque_target_nm : torque_target_nm;
    float torque_actual_abs_nm = (TorqueSensor.fTorqueNm < 0.0f) ?
                                 -TorqueSensor.fTorqueNm : TorqueSensor.fTorqueNm;

    /* 目标或有效实测转矩超过60 Nm后仅使用Iq；两者均降至55 Nm才恢复力传。 */
    if(s_u8TorqueSensorOverRange == 0U)
    {
        if((torque_target_abs_nm > CST_TORQUE_SENSOR_EXIT_NM) ||
           ((TorqueSensor.u8Valid != 0U) &&
            (torque_actual_abs_nm > CST_TORQUE_SENSOR_EXIT_NM)))
            s_u8TorqueSensorOverRange = 1U;
    }
    else if((torque_target_abs_nm <= CST_TORQUE_SENSOR_REENTER_NM) &&
            (TorqueSensor.u8Valid != 0U) &&
            (torque_actual_abs_nm <= CST_TORQUE_SENSOR_REENTER_NM))
    {
        s_u8TorqueSensorOverRange = 0U;
    }

    if((TorqueSensor.u8Valid != 0U) &&
       (s_u8TorqueSensorOverRange == 0U) &&
       (correction_limit > 0))
    {
        float torque_error_nm = torque_target_nm - TorqueSensor.fTorqueNm;

        correction_target = (int32_t)(torque_error_nm *
                                      CST_TORQUE_SENSOR_KP_A_PER_NM * 256.0f);
        if(correction_target > correction_limit)
            correction_target = correction_limit;
        else if(correction_target < -correction_limit)
            correction_target = -correction_limit;
        Motor0_u8TorqueSensorControlActive = 1U;
    }
    else
    {
        Motor0_u8TorqueSensorControlActive = 0U;
    }

    /* 有效、失效切换均限斜率，避免修正电流突变。 */
    if(correction_target > Motor0_i32Q8TorqueSensorCorrectionIq + CST_TORQUE_SENSOR_SLEW_Q8)
        Motor0_i32Q8TorqueSensorCorrectionIq += CST_TORQUE_SENSOR_SLEW_Q8;
    else if(correction_target < Motor0_i32Q8TorqueSensorCorrectionIq - CST_TORQUE_SENSOR_SLEW_Q8)
        Motor0_i32Q8TorqueSensorCorrectionIq -= CST_TORQUE_SENSOR_SLEW_Q8;
    else
        Motor0_i32Q8TorqueSensorCorrectionIq = correction_target;

    iq_target += Motor0_i32Q8TorqueSensorCorrectionIq;
    if(iq_target > iq_max)
        iq_target = iq_max;
    else if(iq_target < -iq_max)
        iq_target = -iq_max;
    return iq_target;
#else
    (void)iq_max;
    CiA402_ResetTorqueSensorControl();
    return iq_target;
#endif
}

static void CiA402_ResetCstSpeedGovernor(void)
{
    uint8_t was_active = s_u8CstSpeedRegActive;

    s_u8CstSpeedRegActive = 0;
    s_i8CstSpeedRegDirection = 0;
    s_u8CstSpeedLimitActive = 0;
    Motor0_SetCstSpeedIqLimit(0U, 0);
    if (was_active)
        Motor0_ResetSpeedPidState();
}

/* ==================== 位置限位与单位换算 ==================== */
/* 钳位到607D范围，并记录限位状态。 */
static int32_t CiA402_LimitPositionTarget(TCiA402Axis *axis,
                                          int32_t target,
                                          uint8_t *limit_active)
{
    int32_t min_limit = SoftwarePositionLimit0x607D.MinPositionLimit;
    int32_t max_limit = SoftwarePositionLimit0x607D.MaxPositionLimit;

    *limit_active = 0U;
    if (min_limit <= max_limit)
    {
        if (target < min_limit)
        {
            target = min_limit;
            *limit_active = 1U;
        }
        else if (target > max_limit)
        {
            target = max_limit;
            *limit_active = 1U;
        }
    }

    return target;
}

uint8_t Motor_IsPositionLimitExceeded(void)
{
    int32_t position = CiA402_RawPositionToUser(Motor_GetPosition());
    int32_t min_limit = SoftwarePositionLimit0x607D.MinPositionLimit;
    int32_t max_limit = SoftwarePositionLimit0x607D.MaxPositionLimit;

    return (min_limit <= max_limit) &&
           ((position < min_limit) || (position > max_limit));
}

void Motor_CheckPositionLimit(void)
{
    /* 只监控已接管的电机及正在更新的反馈，通信空闲和SPI释放时不误报。 */
    if ((Motor0_stcRunPar.u8ControlDoingFlag == 0U) ||
        (Motor0_u8EncoderSpiActive == 0U) ||
        (Motor0_u8EncoderSpiSyncPending != 0U) ||
        (Motor0_stcRunPar.i32Q0_Vbus <= 20) ||
        ((Motor0_stcRunPar.u32ErrorType & ERROR_POSITION_LIMIT) != 0U))
        return;

    if (Motor_IsPositionLimitExceeded())
    {
        Motor0_stcRunPar.u32ErrorType |= ERROR_POSITION_LIMIT;
        Motor0_stcRunPar.u32ErrorTypeBack = ERROR_POSITION_LIMIT;
    }
}

static int32_t CiA402_ClampPositionTarget(TCiA402Axis *axis, int32_t target)
{
    target = CiA402_LimitPositionTarget(axis, target, &s_u8PositionLimitActive);

    s_i32EffectivePositionTarget = target;
    return target;
}

static int32_t CiA402_PpAddPosition(int32_t base, int32_t increment)
{
    int64_t result = (int64_t)base + (int64_t)increment;

    if (result > 2147483647LL)
        return 2147483647;
    if (result < (-2147483647LL - 1LL))
        return (-2147483647 - 1);
    return (int32_t)result;
}

double Motor_OutputRateToMotor(uint32_t output_rate)
{
    return (double)output_rate * (60.0 * OVelo2Ivelo_Factor) /
           CIA402_POSITION_COUNTS_PER_REV;
}

int32_t Motor_GetOutputVelocity(void)
{
    int64_t velocity = (int64_t)Motor0_stcRunPar.i32Q8_EstimWmHzf *
                       CIA402_POSITION_COUNTS_PER_REV / (256LL * OVelo2Ivelo_Factor);

    if (velocity > INT32_MAX) return INT32_MAX;
    if (velocity < INT32_MIN) return INT32_MIN;
    return (int32_t)velocity;
}

static float CiA402_TargetVelocityToMotor(TCiA402Axis *axis, int32_t output_counts_s)
{
    double motor_rpm = (double)output_counts_s * (60.0 * OVelo2Ivelo_Factor) /
                       CIA402_POSITION_COUNTS_PER_REV;
    int32_t limit_rpm = ui_M0_i32SpdRpmMax >> 8;

    if (limit_rpm < 0)
        limit_rpm = 0;
    if (MaxMotorSpeed0x6080 < (uint32_t)limit_rpm)
        limit_rpm = (int32_t)MaxMotorSpeed0x6080;
    if (motor_rpm > limit_rpm)
        return limit_rpm;
    if (motor_rpm < -(int64_t)limit_rpm)
        return -limit_rpm;
    return (float)motor_rpm;
}

/* ==================== PP目标握手与轨迹 ==================== */
/* 综合6081、最大转速及位置环限速，得到有效轮廓速度。 */
static double CiA402_PpLimitVelocity(TCiA402Axis *axis,
                                       uint32_t requested_velocity,
                                       uint8_t *limit_active)
{
    int32_t internal_limit_rpm = ui_M0_i32SpdRpmMax >> 8;
    double velocity = requested_velocity;

    *limit_active = 0U;
    if (internal_limit_rpm <= 0)
    {
        *limit_active = 1U;
        return 0U;
    }
    if (velocity > MaxProfileVelocity0x607F)
    {
        velocity = MaxProfileVelocity0x607F;
        *limit_active = 1U;
    }
    velocity = Motor_OutputRateToMotor((uint32_t)velocity); /* 此处仍为协议整数count/s。 */
    if (velocity > MaxMotorSpeed0x6080)
    {
        velocity = MaxMotorSpeed0x6080;
        *limit_active = 1U;
    }
    if (velocity > (uint32_t)internal_limit_rpm)
    {
        velocity = (uint32_t)internal_limit_rpm;
        *limit_active = 1U;
    }

    return velocity;
}

static void CiA402_PpReset(void)
{
    s_stPpState.initialized = 0U;
    s_stPpState.target_accepted = 0U;
    s_stPpState.previous_new_set_point = 0U;
    s_stPpState.set_point_acknowledge = 0U;
    s_stPpState.motion_active = 0U;
    s_stPpState.pending_valid = 0U;
}

static void CiA402_PpInitialize(TCiA402Axis *axis, uint8_t new_set_point)
{
    int32_t actual_position = CiA402_RawPositionToUser(Motor_GetPosition());

    s_stPpState.active.target_position = actual_position;
    s_stPpState.active.profile_velocity = Motor_OutputRateToMotor(ProfileVelocity0x6081);
    s_stPpState.active.profile_acceleration = Motor_OutputRateToMotor(ProfileAcceleration0x6083);
    s_stPpState.active.profile_deceleration = Motor_OutputRateToMotor(ProfileDeceleration0x6084);
    s_stPpState.active.internal_limit_active = 0U;
    s_stPpState.last_accepted_target = actual_position;
    s_stPpState.previous_new_set_point = new_set_point;
    s_stPpState.set_point_acknowledge = 0U;
    s_stPpState.motion_active = 0U;
    s_stPpState.pending_valid = 0U;
    s_stPpState.initialized = 1U;
    s_stPpState.target_accepted = 0U;
    s_i32EffectivePositionTarget = actual_position;
    s_u8PositionLimitActive = 0U;
}

static void CiA402_PpActivate(const CiA402_PpCommand_t *command)
{
    s_stPpState.active = *command;
    s_stPpState.motion_active = 1U;
    s_stPpState.target_accepted = 1U;
    s_i32EffectivePositionTarget = command->target_position;
    s_stPositionWindow.elapsed_us = 0U;
    s_u8PositionLimitActive = command->internal_limit_active;
}

static uint8_t CiA402_PpAcceptSetPoint(TCiA402Axis *axis,
                                       uint8_t change_immediately,
                                       uint8_t relative)
{
    CiA402_PpCommand_t command;
    int32_t target = TargetPosition0x607A;
    uint8_t position_limit_active;
    uint8_t velocity_limit_active;

    /* A zero profile cannot produce a valid PP trajectory.  Leave bit12 low
       so the master can correct the parameters and issue a new bit4 edge. */
    if ((ProfileVelocity0x6081 == 0U) ||
        (ProfileAcceleration0x6083 == 0U) ||
        (ProfileDeceleration0x6084 == 0U))
        return 0U;

    command.profile_velocity = CiA402_PpLimitVelocity(axis,
                                                       ProfileVelocity0x6081,
                                                       &velocity_limit_active);
    if (command.profile_velocity == 0U)
        return 0U;

    if (relative != 0U)
        target = CiA402_PpAddPosition(s_stPpState.last_accepted_target, target);

    command.target_position = CiA402_LimitPositionTarget(axis, target,
                                                         &position_limit_active);
    command.internal_limit_active =
        (uint8_t)(position_limit_active | velocity_limit_active);
    command.profile_acceleration = Motor_OutputRateToMotor(ProfileAcceleration0x6083);
    command.profile_deceleration = Motor_OutputRateToMotor(ProfileDeceleration0x6084);

    if ((change_immediately != 0U) || (s_stPpState.motion_active == 0U))
    {
        CiA402_PpActivate(&command);
        if (change_immediately != 0U)
            s_stPpState.pending_valid = 0U;
    }
    else
    {
        if (s_stPpState.pending_valid != 0U)
            return 0U;
        s_stPpState.pending = command;
        s_stPpState.pending_valid = 1U;
    }

    s_stPpState.last_accepted_target = command.target_position;
    return 1U;
}

static int32_t CiA402_PpGetPlannerTarget(TCiA402Axis *axis)
{
    int32_t target = s_stPpState.active.target_position;
    int32_t actual = CiA402_RawPositionToUser(Motor_GetPosition());
    int64_t error = (int64_t)target - (int64_t)actual;
    int32_t nudge_step = 0;
    uint8_t nudge_limit_active = 0U;

    if (error < 0)
        error = -error;

    /* 按位置误差分档微调：3000～6000偏移2，500～3000偏移1。 */
    if ((s_stPpState.motion_active != 0U) &&
        (g_u8PpTargetReached == 0U))
    {
        if ((error >= CIA402_PP_NUDGE_ERROR_MID) &&
            (error <= CIA402_PP_NUDGE_ERROR_MAX))
            nudge_step = 2;
        else if ((error >= CIA402_PP_NUDGE_ERROR_MIN) &&
                 (error < CIA402_PP_NUDGE_ERROR_MID))
            nudge_step = 1;
    }

    /* 误差小于500或大于6000时步长为0，规划器自动恢复原目标。 */
    if (nudge_step != 0)
    {
        target = CiA402_PpAddPosition(
            target,
            (s_stPpState.active.target_position >= actual) ?
                nudge_step : -nudge_step);
    }

    target = CiA402_LimitPositionTarget(axis, target, &nudge_limit_active);
    s_u8PositionLimitActive =
        (uint8_t)(s_stPpState.active.internal_limit_active | nudge_limit_active);
    return target;
}

static void CiA402_PpControl(TCiA402Axis *axis)
{
    int32_t planner_target;
    uint16_t control_word = ControlWord0x6040;
    uint8_t new_set_point = (control_word & CIA402_PP_NEW_SET_POINT_MASK) ? 1U : 0U;
    uint8_t change_immediately = (control_word & CIA402_PP_CHANGE_IMMEDIATELY_MASK) ? 1U : 0U;
    uint8_t relative = (control_word & CIA402_PP_RELATIVE_MASK) ? 1U : 0U;

    if (s_stPpState.initialized == 0U)
        CiA402_PpInitialize(axis, new_set_point);

    if ((s_stPpState.motion_active != 0U) && (g_u8PpTargetReached != 0U))
        s_stPpState.motion_active = 0U;

    if ((s_stPpState.motion_active == 0U) && (s_stPpState.pending_valid != 0U))
    {
        CiA402_PpActivate(&s_stPpState.pending);
        s_stPpState.pending_valid = 0U;
    }

    if (new_set_point == 0U)
        s_stPpState.set_point_acknowledge = 0U;
    else if (s_stPpState.previous_new_set_point == 0U)
        s_stPpState.set_point_acknowledge =
            CiA402_PpAcceptSetPoint(axis, change_immediately, relative);

    s_stPpState.previous_new_set_point = new_set_point;

    /* 尚未收到bit4上升沿：只保持锁存位置，不规划运动，也不追随0x607A。 */
    if (s_stPpState.target_accepted == 0U)
    {
        /* 等待bit4时保持锁存位置，同样受PP速度上限约束，不能走全速CSP。 */
        uint8_t limit_active;
        Motor_SetPpTarget2(CiA402_UserPositionToRaw(s_stPpState.active.target_position),
                          CiA402_PpLimitVelocity(axis, ProfileVelocity0x6081,
                                                &limit_active),
                          Motor_OutputRateToMotor(ProfileAcceleration0x6083),
                          Motor_OutputRateToMotor(ProfileDeceleration0x6084),
                          axis->u32CycleTime);
        return;
    }

    planner_target = CiA402_PpGetPlannerTarget(axis);
    Motor_SetPpTarget2(CiA402_UserPositionToRaw(planner_target),
                       s_stPpState.active.profile_velocity,
                       s_stPpState.active.profile_acceleration,
                       s_stPpState.active.profile_deceleration,
                       axis->u32CycleTime);
}

/* ==================== CST速度保护与目标下发 ==================== */
static uint8_t Motor_TorqueSpeedHoldRequired(uint32_t max_speed, int32_t iq_target)
{
    int32_t speed_rpm = (int32_t)(((int64_t)Motor0_stcRunPar.i32Q8_EstimWmHzf * 60) >> 8);
    uint32_t speed_abs = (speed_rpm < 0) ? (uint32_t)(-(int64_t)speed_rpm) : (uint32_t)speed_rpm;
    uint32_t target_speed;
    uint32_t enter_speed;
    int8_t command_direction = (iq_target > 0) ? 1 : ((iq_target < 0) ? -1 : 0);
    uint8_t accelerates_same_direction;

    s_u8CstSpeedLimitActive = 0;
    if (max_speed == 0U || command_direction == 0)
    {
        CiA402_ResetCstSpeedGovernor();
        return 0U;
    }

    accelerates_same_direction = (uint8_t)(((speed_rpm > 0) && (iq_target > 0)) ||
                                           ((speed_rpm < 0) && (iq_target < 0)));
    if (!accelerates_same_direction)
    {
        /* Reverse/braking torque is never limited and resets the governor. */
        CiA402_ResetCstSpeedGovernor();
        return 0U;
    }

    target_speed = (max_speed < CST_SPEED_REG_TARGET_RPM) ? max_speed : CST_SPEED_REG_TARGET_RPM;
    enter_speed = (target_speed > (CST_SPEED_REG_TARGET_RPM - CST_SPEED_REG_ENTER_RPM)) ?
                  target_speed - (CST_SPEED_REG_TARGET_RPM - CST_SPEED_REG_ENTER_RPM) : 0U;
    if (s_i8CstSpeedRegDirection != command_direction)
    {
        s_u8CstSpeedRegActive = 0;
        s_i8CstSpeedRegDirection = command_direction;
    }

    if (!s_u8CstSpeedRegActive && speed_abs >= enter_speed)
    {
        /* Bumpless transfer into the project's already tuned speed PI. */
        s_u8CstSpeedRegActive = 1;
        Motor0_stcPidQ15_SpdReg.i32_OutPre = iq_target;
        Motor0_stcPidQ15_SpdReg.i32_Out = iq_target;
    }

    s_u8CstSpeedLimitActive = s_u8CstSpeedRegActive;
    return s_u8CstSpeedRegActive;
}

void Motor_ResetTorqueControl(void)
{
    s_i32MonitorTorqueTargetIqQ8 = 0;
    s_u8MonitorTorqueTargetUpdated = 0U;
    CiA402_ResetTorqueSensorControl();
    CiA402_ResetCstSpeedGovernor();
}

void Motor_ApplyTorqueControl(int32_t iq_target, int32_t iq_max,
                              uint32_t max_speed_rpm)
{
    uint32_t internal_speed_rpm = (uint32_t)(ui_M0_i32SpdRpmMax >> 8);

    if(iq_max < 0)
        iq_max = (int32_t)(-(int64_t)iq_max);
    if(iq_max > Motor0_stcRunPar.i32Q8CmdIqRefMax)
        iq_max = Motor0_stcRunPar.i32Q8CmdIqRefMax;
    if(iq_max > CV0_stcLimit.i32Q8_IqMax)
        iq_max = CV0_stcLimit.i32Q8_IqMax;
    if(iq_max < 0)
        iq_max = 0;

    if(iq_target > iq_max)
        iq_target = iq_max;
    else if(iq_target < -iq_max)
        iq_target = -iq_max;

    /* 监控保存原转矩请求，不把力传附加电流反算进目标转矩。 */
    s_i32MonitorTorqueTargetIqQ8 = iq_target;
    s_u8MonitorTorqueTargetUpdated = 1U;
    iq_target = CiA402_ApplyTorqueSensorControl(iq_target, iq_max);

    if((internal_speed_rpm > 0U) &&
       (max_speed_rpm > internal_speed_rpm))
        max_speed_rpm = internal_speed_rpm;

    if(Motor_TorqueSpeedHoldRequired(max_speed_rpm, iq_target))
    {
        int32_t hold_speed = (max_speed_rpm < CST_SPEED_REG_TARGET_RPM) ?
                             (int32_t)max_speed_rpm :
                             (int32_t)CST_SPEED_REG_TARGET_RPM;
        Motor0_SetCstSpeedIqLimit(1U, iq_target);
        /* CST限速接管沿用默认斜坡，不依赖CSV入口的隐式行为。 */
        Motor_SetPvTarget((iq_target >= 0) ? hold_speed : -hold_speed, 0U, 0U);
    }
    else
    {
        Motor_SetCstTarget(iq_target);
    }
}

/////////////////////////////////////////////////////////////////////////////////////////
/**YQY.030035——260403
 \brief    CiA402_RealMotionControl
 \brief this functions provides an simple feedback functionality
*////////////////////////////////////////////////////////////////////////////////////////
/* 清速度PI，并让速度斜坡从当前实际转速无扰接管。 */
/* ==================== EtherCAT运动仲裁与模式分发 ==================== */
/* 从当前反馈转速建立新的速度目标，清除旧PI状态。 */
static void CiA402_ResetSpeedEntryState(void)
{
    int32_t speed_hz_q8 = Motor0_stcRunPar.i32Q8_EstimWmHzf;

    Motor0_ResetSpeedPidState();
    Motor0_stcRunPar.i32CmdSpdRpm = 0;
    Motor0_stcRunPar.u32CmdSpdRpm = 0U;
    Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
    Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = speed_hz_q8;
    Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = speed_hz_q8 * 16384;
    Motor0_stcRunPar.i32TargetSpdRpm = (speed_hz_q8 * 60) >> 8;
}

uint8_t CiA402_IsMotionMode(int16_t mode)
{
    return ((mode == PROFILE_POSITION_MODE) ||
            (mode == PROFILE_VELOCITY_MODE) ||
            (mode == CYCLIC_SYNC_POSITION_MODE) ||
            (mode == CYCLIC_SYNC_VELOCITY_MODE) ||
            (mode == CYCLIC_SYNC_TORQUE_MODE)) ? 1U : 0U;
}

/* 将6071/6072/60B2额定转矩千分比换为Q8 Iq，再执行CST控制。 */
static void CiA402_ApplyCstCommand(TCiA402Axis *axis)
{
    int32_t Iq_offset;
    /* CiA402 per-mille → Iq Q8: ‰ × RatedTorque / 1000 / Iq2Torque */;
    int32_t RatedTorqueQ8 = Q8(ui_M0_f32RatedTorqueNm);
    int32_t torque_factor_q16 = (int32_t)(Iq2Torque_Factor * 65536.0f + 0.5f);
    int32_t Iq_target = (int32_t)(((int64_t)TargetTorqueValue0x6071 * RatedTorqueQ8 * 65536LL) /
                                  ((int64_t)1000 * torque_factor_q16));
    int32_t Iq_max = (int32_t)(((int64_t)MaxTorque0x6072 * RatedTorqueQ8 * 65536LL) /
                               ((int64_t)1000 * torque_factor_q16));
    /* 0x60B2与0x6071单位相同，均为额定转矩的千分比；
       保留主站给出的正负号，并换算为Q8 Iq后再叠加。 */
    Iq_offset = (int32_t)(((int64_t)TorqueOffset0x60B2 * RatedTorqueQ8 * 65536LL) /
                          ((int64_t)1000 * torque_factor_q16));
    Iq_target += Iq_offset;

    Motor_ApplyTorqueControl(Iq_target, Iq_max,
                             MaxMotorSpeed0x6080);
}

/* 检查功率级与抱闸条件，按当前模式下发目标；不满足时停机。 */
static void CiA402_ApplyMotionCommand(TCiA402Axis *axis)
{
    if (axis->bAxisFunctionEnabled&&
        axis->bLowLevelPowerApplied &&
        axis->bHighLevelPowerApplied &&
        !axis->bBrakeApplied&&
        Motor0_stcRunPar.u8Status <= MOTOR_RUNNING )
    {
        switch(ModesOfOperationDisplay0x6061)
        {

        case PROFILE_POSITION_MODE:
            CiA402_PpControl(axis);
            break;

        case PROFILE_VELOCITY_MODE:
             Motor_SetPvTarget(CiA402_TargetVelocityToMotor(axis, TargetVelocity0x60FF),
                 Motor_OutputRateToMotor(ProfileAcceleration0x6083),
                 Motor_OutputRateToMotor(ProfileDeceleration0x6084));
            break;

        case CYCLIC_SYNC_POSITION_MODE:
        {
            int32_t target = CiA402_ClampPositionTarget(axis, TargetPosition0x607A);
            Motor_SetCspTarget(CiA402_UserPositionToRaw(target),
                               MaxMotorSpeed0x6080);
            break;
        }

        case CYCLIC_SYNC_VELOCITY_MODE:
            Motor_SetCsvTarget(CiA402_TargetVelocityToMotor(axis, TargetVelocity0x60FF));
            break;

        case CYCLIC_SYNC_TORQUE_MODE:
        {
            CiA402_ApplyCstCommand(axis);
            break;
        }

        default:
            Motor_CommandStop();
            break;
        }
    }
    else
    {
        CiA402_ResetCstSpeedGovernor();
        Motor_CommandStop();
    }
}

/* 控制权、使能、校准和抱闸仲裁；返回1时本周期不下发运动目标。 */
static uint8_t CiA402_PrepareMotionControl(TCiA402Axis *axis)
{
    uint8_t ethercat_control_allowed =
        (ControlAuthority0x5000 == MOTOR_CONTROL_AUTHORITY_ETHERCAT) ? 1U : 0U;
    uint8_t motion_mode_valid = CiA402_IsMotionMode(ModesOfOperation0x6060);

    if((ethercat_control_allowed != 0U) &&
       ((ModesOfOperationDisplay0x6061 != CYCLIC_SYNC_TORQUE_MODE) ||
        (motion_mode_valid == 0U) ||
        (sElecCalib != 0) || (Set_RunMode == 1) || (Set_RunMode == 2) ||
        (Motor_BrakeIsMotionAllowed() == 0U)))
    {
        CiA402_ResetTorqueSensorControl();
    }

    if (ethercat_control_allowed == 0u)
    {
        /* CAN当前拥有控制权，EtherCAT不得改写控制模式和目标值。 */
        brake_hold_active = 0U;
        operation_enabled_last = 0U;
        CiA402_PpReset();
        return 1U;
    }

    /* Controlword仍为15时，SDO合闸也必须让出运动控制，直到明确写1恢复。 */
    if (Motor0_u8EthercatBrakeControl == 0U)
    {
        brake_hold_active = 0U;
        operation_enabled_last = 0U;
        CiA402_PpReset();
        CiA402_ResetTorqueSensorControl();
        /* 只退出CST限速，不能清掉抱闸管理器刚接管的承载电流积分。 */
        s_u8CstSpeedRegActive = 0U;
        s_i8CstSpeedRegDirection = 0;
        s_u8CstSpeedLimitActive = 0U;
        Motor0_SetCstSpeedIqLimit(0U, 0);
        if (Motor_BrakeNeedsTorqueHold() == 0U)
            Motor_CommandStop();
        return 1U;
    }

    if (axis->i16State != STATE_OPERATION_ENABLED)
    {
        /* 控制权不等于使能；退出使能即丢弃旧PP指令，抱闸停机流程仍照常执行。 */
        operation_enabled_last = 0U;
        CiA402_PpReset();
    }
    else if (operation_enabled_last == 0U)
    {
        /* 6→7→15重新使能时从实际转速接管，不能继承上次速度环输出。 */
        CiA402_ResetSpeedEntryState();
        operation_enabled_last = 1U;
    }

    /* 0x6060尚未选择有效运动模式时保持零输出，也不启动松闸。 */
    if (motion_mode_valid == 0U)
    {
        CiA402_ResetSpeedEntryState();
        if (Motor_BrakeNeedsTorqueHold() == 0U)
            Motor_CommandStop();
        return 1U;
    }

    /*
     * 电角度校准独占控制模式，校准停机完成前不能被EtherCAT运动指令覆盖。
     */
    if ((sElecCalib != 0) || (Set_RunMode == 1) || (Set_RunMode == 2))
    {
        brake_hold_active = 0U;
        CiA402_ResetCstSpeedGovernor();
        return 1U;
    }

    /* 合闸期间由抱闸管理器完成减速和位置保持，DC周期不得改写其目标。 */
    if ((axis->i16State != STATE_OPERATION_ENABLED) &&
        (Motor_BrakeNeedsTorqueHold() != 0U))
    {
        brake_hold_active = 0U;
        CiA402_ResetCstSpeedGovernor();
        return 1U;
    }

    if (Motor_BrakeIsMotionAllowed() == 0U)
    {
        /* 保持目标和减速过程由抱闸管理器接管。 */
        brake_hold_active = 1U;
        CiA402_ResetCstSpeedGovernor();
        return 1U;
    }

    if (brake_hold_active != 0U)
    {
        /*
         * 退出松闸保持时清除位置环留下的速度目标和PI状态。
         * 后续模式从零速重新接管，避免旧方向指令造成松闸瞬间反冲。
         */
        Motor_ResetPositionModeState();
        CiA402_ResetSpeedEntryState();
        brake_hold_active = 0U;
    }
    return 0U;
}

/* 切换模式前等待停机；完成后更新6061并重置目标和控制状态。 */
static uint8_t CiA402_UpdateMotionMode(TCiA402Axis *axis)
{
    if (ModesOfOperationDisplay0x6061 != ModesOfOperation0x6060)
    {
        /* 这里就是 0x6060 模式切换后，只执行一次的地方 */

        /* 做模式切换初始化、清目标、复位控制器等 */
        if( Motor_CommandStop())//停机完成
        {
            CiA402_PpReset();
            CiA402_ResetSpeedEntryState();
            ModesOfOperationDisplay0x6061 = ModesOfOperation0x6060;
            TargetPosition0x607A = PositionActualValue0x6064;
            /* 不覆盖0x60FF；下一周期由速度斜坡从零速接管主站目标。 */
            return 1U;
        }
        else
        {
            /*停机还没有完成，保持旧的模式，等待停机完成后再切换到新的模式*/
            ModesOfOperationDisplay0x6061 = ModesOfOperationDisplay0x6061;
             /*clear "Drive follows the command value" flag if the target values from the master overwritten by the local application*/
             return 1U;//不执行后续的控制代码，在停机模式下等待
        }
    }
    return 0U;
}

/* 运动入口：仲裁、模式切换，再分发本周期目标。 */
void CiA402_RealMotionControl(TCiA402Axis *axis)
{
    if (CiA402_PrepareMotionControl(axis) != 0U)
        return;

    if (CiA402_UpdateMotionMode(axis) != 0U)
        return;

    if (ModesOfOperationDisplay0x6061 != CYCLIC_SYNC_TORQUE_MODE)
        CiA402_ResetCstSpeedGovernor();
    if (ModesOfOperationDisplay0x6061 != PROFILE_POSITION_MODE)
        CiA402_PpReset();

    CiA402_ApplyMotionCommand(axis);
}

uint8_t Motor_IsTargetReached(void)
{
    if (Set_CtrlMode == FOC_POS)
        return g_u8PpTargetReached;
    return 1;
}

/* ==================== 实际值、跟随误差与状态反馈 ==================== */
static INT16 CiA402_CurrentActualPermille(void)
{
    /* Phase RMS in Q8 / rated Iq peak (75/30 Nm selected at motor init). */
    int32_t rated_rms_q8 = (int32_t)(((int64_t)Motor0_stcProtectOverload.i32RatedIqQ8 *
                                      7071 + 5000) / 10000);
    int64_t current_permille;

    if (rated_rms_q8 <= 0)
        return 0;

    current_permille = (int64_t)Motor_GetCurrent() * 1000 / rated_rms_q8;
    if (current_permille < 0)
        return 0;
    if (current_permille > 32767)
        return 32767;
    return (INT16)current_permille;
}

static void CiA402_UpdatePositionReached(TCiA402Axis *axis)
{
    int16_t mode = ModesOfOperationDisplay0x6061;
    uint32_t window = SubIndex0000x6067;
    uint16_t time_ms = PositionWindowTime0x6068;
    int64_t error;
    uint64_t required_us;

    /* Outside operation enabled, the CiA402 state machine owns bit 10. */
    if (axis->i16State != STATE_OPERATION_ENABLED)
    {
        s_stPositionWindow.mode = 0;
        s_stPositionWindow.elapsed_us = 0U;
        return;
    }

    if (ControlAuthority0x5000 != MOTOR_CONTROL_AUTHORITY_ETHERCAT ||
        (mode != PROFILE_POSITION_MODE && mode != CYCLIC_SYNC_POSITION_MODE))
    {
        s_stPositionWindow.mode = 0;
        s_stPositionWindow.elapsed_us = 0U;
        Statusword0x6041 &= ~STATUSWORD_TARGET_REACHED;
        return;
    }

    if (s_stPositionWindow.mode != mode || s_stPositionWindow.window != window ||
        s_stPositionWindow.time_ms != time_ms)
    {
        s_stPositionWindow.mode = mode;
        s_stPositionWindow.window = window;
        s_stPositionWindow.time_ms = time_ms;
        s_stPositionWindow.elapsed_us = 0U;
    }

    /* 0xFFFFFFFF disables position-window monitoring. */
    error = (int64_t)s_i32EffectivePositionTarget - PositionActualValue0x6064;
    if (error < 0)
        error = -error;
    if (window == 0xFFFFFFFFU || (uint64_t)error > window)
    {
        s_stPositionWindow.elapsed_us = 0U;
        Statusword0x6041 &= ~STATUSWORD_TARGET_REACHED;
        return;
    }

    required_us = (uint64_t)time_ms * 1000U;
    if (s_stPositionWindow.elapsed_us < required_us)
        s_stPositionWindow.elapsed_us += axis->u32CycleTime;
    if (s_stPositionWindow.elapsed_us >= required_us)
        Statusword0x6041 |= STATUSWORD_TARGET_REACHED;
    else
        Statusword0x6041 &= ~STATUSWORD_TARGET_REACHED;
}

/* 更新实际位置、速度、转矩和电流对象。 */
static void CiA402_UpdateActualValues(TCiA402Axis *axis)
{
    PositionActualValue0x6064 = CiA402_RawPositionToUser(Motor_GetPosition());
    PositionActualInternalValue0x6063 = PositionActualValue0x6064;
    VelocityActualValue0x606C = Motor_GetOutputVelocity();
#if (TorqueSensorEnable == 1U)
    if((TorqueSensor.u8Valid != 0U) &&
       (s_u8TorqueSensorOverRange == 0U))
    {
        int32_t torque_per_mille = (int32_t)(TorqueSensor.fTorqueNm * 1000.0f /
                                             ui_M0_f32RatedTorqueNm);
        if(torque_per_mille > 32767) torque_per_mille = 32767;
        if(torque_per_mille < -32768) torque_per_mille = -32768;
        TorqueActualValue0x6077 = (INT16)torque_per_mille;
    }
    else
#endif
    {
        /* 无力传或力传失效时，0x6077继续使用原Iq估算值。 */
        TorqueActualValue0x6077 =
            (INT16)(((int64_t)Motor_GetTorque() * 1000 / 256) /
                    Q0(ui_M0_f32RatedTorqueNm));
    }
    CurrentActualValue0x6078 = CiA402_CurrentActualPermille();
}

/* 按6065窗口及6066连续超时时间监控位置跟随误差。 */
static void CiA402_UpdateFollowingError(TCiA402Axis *axis)
{
    /* 0x6065/0x6066: position error must exceed the window continuously.
       u32CycleTime is in us; 0x6066 is in ms. Zero disables supervision. */
    if (axis->i16State == STATE_OPERATION_ENABLED &&
        (ModesOfOperationDisplay0x6061 == PROFILE_POSITION_MODE ||
         ModesOfOperationDisplay0x6061 == CYCLIC_SYNC_POSITION_MODE) &&
        FollowingErrorWindow0x6065 != 0U &&
        FollowingErrorTimeOut0x6066 != 0U &&
        axis->u32CycleTime != 0U &&
        (Motor0_stcRunPar.u32ErrorType & ERROR_FOLLOWING) == 0U)
    {
        int64_t following_error = (int64_t)PositionDemandValue0x6062 -
                                  (int64_t)PositionActualValue0x6064;
        uint64_t timeout_us = (uint64_t)FollowingErrorTimeOut0x6066 * 1000ULL;
        if (following_error < 0)
            following_error = -following_error;

        if ((uint64_t)following_error > (uint64_t)FollowingErrorWindow0x6065)
        {
            s_u8FollowingErrorActive = 1;
            if (s_u64FollowingErrorElapsedUs < timeout_us)
                s_u64FollowingErrorElapsedUs += (uint64_t)axis->u32CycleTime;

            if (s_u64FollowingErrorElapsedUs >= timeout_us)
            {
                s_u64FollowingErrorElapsedUs = timeout_us;
                Motor0_stcRunPar.u32ErrorType |= ERROR_FOLLOWING;
                Motor0_stcRunPar.u32ErrorTypeBack = ERROR_FOLLOWING;
            }
        }
        else
        {
            s_u8FollowingErrorActive = 0;
            s_u64FollowingErrorElapsedUs = 0;
        }
    }
    else
    {
        s_u8FollowingErrorActive = 0;
        if ((Motor0_stcRunPar.u32ErrorType & ERROR_FOLLOWING) == 0U)
            s_u64FollowingErrorElapsedUs = 0;
    }
}

static void CiA402_UpdateFaultFeedback(TCiA402Axis *axis)
{   
    /* QXZ.030079: 0x2016 Fault Count 计数 —— 新故障上升沿 sFaultCount++ (每周期检测) */
    static UINT8 sPrevHasFault = 0U;
    UINT8 curHasFault = (UINT8)(Motor_HasFault() != 0U);

    // 0x2016：从无故障变为有故障时计数一次。
    if (curHasFault != 0U && sPrevHasFault == 0U)
        ++sFaultCount;

    sPrevHasFault = curHasFault;

    // 有任何内部故障时，优先上报当前有效故障。
    if (curHasFault != 0U)
    {
        CiA402_LocalError(Motor_MapFaultToCia402());
        return;
    }

    // 运行到这里表示内部故障位已全部清除。
    // 若主站显示的是本次母线欠压，允许在轴仍处于 Fault 时清码。 
    if (ErrorCode0x603F == ERROR_DC_LINK_UNDER_VOLTAGE &&
        Motor0_stcProtectDc.cDCError == FALSE &&
        Motor0_stcProtectDc.u8DcLatched == 0U)
    {
        ErrorCode0x603F = 0U;
        return;
    }

    // 其他故障码沿用原流程，退出 Fault 后清零。 
    if (axis->i16State != STATE_FAULT && axis->i16State != STATE_FAULT_REACTION_ACTIVE)
    {
        ErrorCode0x603F = 0U;   /* QXZ.030079: 退出CiA402故障状态后才清零0x603F。 */
    }
}

/* 更新内部限幅bit11、PP应答bit12和跟随误差bit13。 */
static void CiA402_UpdateMotionStatusBits(TCiA402Axis *axis)
{
    /* Any active internal limitation shall set StatusWord bit11. */
    if ((Motor0_stcRunPar.u32ErrorType & ERROR_POSITION_LIMIT) != 0U ||
        Motor0_stcProtectIpmTemp.cTempWarn ||
        Motor0_stcProtectIpmTemp.i16DerateFactorQ8 < Q8(1.0f) ||
        ((ModesOfOperationDisplay0x6061 == PROFILE_POSITION_MODE ||
          ModesOfOperationDisplay0x6061 == CYCLIC_SYNC_POSITION_MODE) &&
         s_u8PositionLimitActive) ||
        (ModesOfOperationDisplay0x6061 == CYCLIC_SYNC_TORQUE_MODE &&
         s_u8CstSpeedLimitActive))
        Statusword0x6041 |= STATUSWORD_INTERNAL_LIMIT;
    else
        Statusword0x6041 &= ~STATUSWORD_INTERNAL_LIMIT;

    /* PP bit12 is Set-point acknowledge: set after accepting a bit4 rising
       edge and clear after the master returns bit4 to zero. */
    if (ModesOfOperationDisplay0x6061 == PROFILE_POSITION_MODE)
    {
        if ((axis->i16State == STATE_OPERATION_ENABLED) &&
            (s_stPpState.set_point_acknowledge != 0U))
            Statusword0x6041 |= STATUSWORD_DRIVE_FOLLOWS_COMMAND;
        else
            Statusword0x6041 &= ~STATUSWORD_DRIVE_FOLLOWS_COMMAND;
    }

    /* PP/CSP StatusWord bit13: following error currently outside 0x6065. */
    if ((ModesOfOperationDisplay0x6061 == PROFILE_POSITION_MODE ||
         ModesOfOperationDisplay0x6061 == CYCLIC_SYNC_POSITION_MODE) &&
        s_u8FollowingErrorActive)
        Statusword0x6041 |= STATUSWORD_OP_MODE_SPECIFIC_13;
    else
        Statusword0x6041 &= ~STATUSWORD_OP_MODE_SPECIFIC_13;
}

/* 反馈入口：实际值、跟随误差、诊断、故障和状态字。 */
void CiA402_RealMotionFeedBack(TCiA402Axis *axis)
{
    CiA402_UpdateActualValues(axis);
    /* 6062反馈实际送入位置环的目标：PP轨迹点或CSP限位后目标。 */
    if (Motor0_stcPosSet.i32PosCtrlEn == 1)
        PositionDemandValue0x6062 =
            CiA402_RawPositionToUser(Motor0_stcPosSet.i32PosAngleTargetValue);
    else
        PositionDemandValue0x6062 = PositionActualValue0x6064;

    CiA402_UpdateFollowingError(axis);
    /* 同步更新厂商自定义诊断对象 */
    ManufacturerObj_Update();

    CiA402_UpdateFaultFeedback(axis);
    CiA402_UpdateMotionStatusBits(axis);
    CiA402_UpdatePositionReached(axis);

}

/* ==================== 故障码映射 ==================== */
/* 保留现有故障优先级及重试次数判定。 */
UINT16 Motor_MapFaultToCia402(void)
{
  errorType = Motor0_stcRunPar.u32ErrorType;
  errorType = errorType & (~errorType + 1);   /* 提取最右侧第一个置位的bit */

  /* E2-11为0时不允许重试；计数达到上限后上报重复故障。 */
  if(g_u16FaultRecoveryCnt >= sFaultRetryLimit)
  {
      return 0xFF03;  // Repeated Recoverable Fault
  }

    //根据实际错误类型进行映射，以下是示例映射关系
    switch (errorType)
    {
      case ERROR_NONE:
          cia402ErrorCode = ERROR_NONE;
          break;

      case ERROR_LOCK:
          cia402ErrorCode = ERROR_MOTOR_BLOCKED;
          break;

      case ERROR_LOSE:
          cia402ErrorCode = ERROR_PHASE_FAILURE;
          break;

      case ERROR_SWOC:
          cia402ErrorCode = ERROR_OVER_CURRENT_IN_RAMP_FUNCTION;
          break;

      case ERROR_HWOC:
          cia402ErrorCode = ERROR_SHORT_CIRCUIT_DEVICE_INTERNAL;
          break;

      case ERROR_ADOFFSET:
          cia402ErrorCode = ERROR_CONTROL_MEASUREMENT_CIRCUIT;
          break;

      case ERROR_DCOVER:
          cia402ErrorCode = ERROR_DC_LINK_OVER_VOLTAGE;
          break;

      case ERROR_DCUNDER:
          cia402ErrorCode = ERROR_DC_LINK_UNDER_VOLTAGE;
          break;

      case ERROR_IPM_TEMP_OVER:
          cia402ErrorCode = ERROR_EXCESS_TEMPERATURE_DRIVE;
          break;

      case ERROR_COM_LOSE:
          cia402ErrorCode = ERROR_COMMUNICATION;
          break;

      case ERROR_POWER_OVER:
          cia402ErrorCode = ERROR_POWER_ERROR;
          break;

      case ERROR_OVERLOAD:
          cia402ErrorCode = ERROR_LOAD_LEVEL_FAULT_I2T_THERMAL_STATE;
          break;

      case ERROR_MOTORTEMP_OVER:
          cia402ErrorCode = ERROR_EXCESS_TEMPERATURE_DEVICE;
          break;

      case ERROR_VAC_UNDER:
          cia402ErrorCode = ERROR_MAINS_UNDER_VOLTAGE;
          break;

      case ERROR_CLASSB_ERROR:
          cia402ErrorCode = ERROR_COMPUTATION_CIRCUIT;
          break;

      case ERROR_AVER_SWOC:
          cia402ErrorCode = ERROR_CONTINUOUS_OVER_CURRENT;
          break;

      case ERROR_OVER_SPEED:
          cia402ErrorCode = ERROR_SPEED;
          break;

      case ERROR_ANGLE_SENSOR:
          cia402ErrorCode = ERROR_SENSOR_ERROR;
          break;

      case ERROR_FOLLOWING:
          cia402ErrorCode = ERROR_FOLLOWING_ERROR;
          break;

      case ERROR_POSITION_LIMIT:
          cia402ErrorCode = ERROR_REFERENCE_LIMIT; /* 0x8612 */
          break;

      default:
          cia402ErrorCode = ERROR_POWER_ERROR;
          break;
    }

    return cia402ErrorCode;
}

/* ==================== 0x5200~0x5207环路监控 ==================== */
/* 误差先用64位相减，避免极限位置或反馈值导致有符号溢出。 */
static int32_t Motor_MonitorClampI32(int64_t value)
{
    if (value > 2147483647LL) return 2147483647L;
    if (value < (-2147483647LL - 1LL)) return (-2147483647L - 1L);
    return (int32_t)value;
}

/* 转矩编码为0.001 N·m；半值远离零取整，饱和后再转换为整数。 */
static int32_t Motor_MonitorRoundI32(double value)
{
    if (value != value) return 0; /* NaN没有有效测量值。 */
    if (value >= 2147483647.0) return 2147483647L;
    if (value <= -2147483648.0) return (-2147483647L - 1L);
    return (int32_t)(value >= 0.0 ? value + 0.5 : value - 0.5);
}

static void Motor_UpdateLoopMonitorObjects(void)
{
    /* 每对给定/反馈先复制到局部值，派生误差与公布值保持一致。
     * 此入口按反馈周期采样，不表示全部字段来自同一个FOC周期。 */
    int32_t position_reference = Motor0_stcPosSet.i32PosAngleTargetValue;
    int32_t position_actual = Motor0_stcAngleSensor.i32MechAngleValue;
    int32_t speed_reference = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz;
    int32_t speed_actual = Motor0_stcRunPar.i32Q8_EstimWmHzf;
    int32_t id_reference = Motor0_stcIdqRef.i32Q8_Xd;
    int32_t id_actual = Motor0_stcIdq.i32Q8_Xd;
    int32_t iq_reference = Motor0_stcIdqRef.i32Q8_Xq;
    int32_t iq_actual = Motor0_stcIdq.i32Q8_Xq;
    int32_t torque_target_iq = s_i32MonitorTorqueTargetIqQ8;
    uint8_t torque_target_updated = s_u8MonitorTorqueTargetUpdated;
    uint32_t torque_status = 0U;
    double torque_sensor_nm = (double)TorqueSensor.fTorqueNm;
    uint8_t cst_target_valid = (uint8_t)(torque_target_updated != 0U &&
        ControlAuthority0x5000 == MOTOR_CONTROL_AUTHORITY_ETHERCAT &&
        ModesOfOperationDisplay0x6061 == CYCLIC_SYNC_TORQUE_MODE);

    /* 没有本反馈周期新目标时，不把旧CST目标继续标成有效。 */
    s_u8MonitorTorqueTargetUpdated = 0U;

    /* 0x5200：位置为原始Q19圈，最终速度输出为Q8 rpm。 */
    PositionLoopMonitor0x5200.PositionReference = position_reference;
    PositionLoopMonitor0x5200.PositionActual = position_actual;
    PositionLoopMonitor0x5200.PositionError = Motor_MonitorClampI32(
        (int64_t)position_reference - position_actual);
    PositionLoopMonitor0x5200.VelocityOutput = Motor0_stcRunPar.i32CmdSpdRpm;

    /* 0x5201：速度为Q8机械Hz，PI输出及Iq参考为Q8 A。 */
    SpeedLoopMonitor0x5201.SpeedReference = speed_reference;
    SpeedLoopMonitor0x5201.SpeedActual = speed_actual;
    SpeedLoopMonitor0x5201.SpeedError = Motor_MonitorClampI32(
        (int64_t)speed_reference - speed_actual);
    SpeedLoopMonitor0x5201.SpeedPiOutput = Motor0_stcPidQ15_SpdReg.i32_Out;
    SpeedLoopMonitor0x5201.IqReference = iq_reference;

    /* 0x5202/0x5203：电流为Q8 A，电压为矢量限幅后的Q8 V。 */
    IdLoopMonitor0x5202.IdReference = id_reference;
    IdLoopMonitor0x5202.IdActual = id_actual;
    IdLoopMonitor0x5202.IdError = Motor_MonitorClampI32(
        (int64_t)id_reference - id_actual);
    IdLoopMonitor0x5202.VdOutput = Motor0_stcVdqRef.i32Q8_Xd;
    IqLoopMonitor0x5203.IqReference = iq_reference;
    IqLoopMonitor0x5203.IqActual = iq_actual;
    IqLoopMonitor0x5203.IqError = Motor_MonitorClampI32(
        (int64_t)iq_reference - iq_actual);
    IqLoopMonitor0x5203.VqOutput = Motor0_stcAngleSensor.i32PosAngleValue;//暂时改为末端编码器数值，在上位机上看编码器曲线

    /* 0x5204：转矩统一为0.001 N·m，修正电流保持Q8 A。 */
    TorqueControlMonitor0x5204.TorqueReference = cst_target_valid != 0U ?
        Motor_MonitorRoundI32((double)torque_target_iq *
            (double)Iq2Torque_Factor * (1000.0 / 256.0)) : 0;
    TorqueControlMonitor0x5204.TorqueSensorActual = 0;
#if (TorqueSensorEnable == 1U)
    if (TorqueSensor.u8Valid != 0U && isfinite(torque_sensor_nm))
    {
        torque_status |= 0x00000001UL;
        TorqueControlMonitor0x5204.TorqueSensorActual =
            Motor_MonitorRoundI32(torque_sensor_nm * 1000.0);
    }
    if (TorqueSensor.u8ChannelMismatch != 0U)
        torque_status |= 0x00000002UL;
#endif
    if (Motor0_u8TorqueSensorControlActive != 0U)
        torque_status |= 0x00000004UL;
    if (cst_target_valid != 0U)
        torque_status |= 0x00000008UL;
    TorqueControlMonitor0x5204.TorqueEstimated = Motor_MonitorRoundI32(
        (double)CV0_stcLimit.i32Q8_Iqf *
        (double)Iq2Torque_Factor * (1000.0 / 256.0));
    TorqueControlMonitor0x5204.TorqueCorrectionIq =
        Motor0_i32Q8TorqueSensorCorrectionIq;
    TorqueControlMonitor0x5204.TorqueStatus = torque_status;

    /* 0x5205：三相及Clarke变换后的电流，均为Q8 A。 */
    CurrentFeedbackMonitor0x5205.PhaseUCurrent = Motor0_stcIuvw.i32Q8_Xu;
    CurrentFeedbackMonitor0x5205.PhaseVCurrent = Motor0_stcIuvw.i32Q8_Xv;
    CurrentFeedbackMonitor0x5205.PhaseWCurrent = Motor0_stcIuvw.i32Q8_Xw;
    CurrentFeedbackMonitor0x5205.AlphaCurrent = Motor0_stcIab.i32Q8_Xa;
    CurrentFeedbackMonitor0x5205.BetaCurrent = Motor0_stcIab.i32Q8_Xb;

    /* 0x5206：Q22电角度、19bit单圈原值及输出侧累计圈数。 */
    EncoderAngleMonitor0x5206.ElectricalAngle = Motor0_stcRunPar.i32Q22_ElecAngle;
    EncoderAngleMonitor0x5206.MotorEncoderSingleTurn = (uint32_t)MU200;
    EncoderAngleMonitor0x5206.OutputEncoderSingleTurn =
        (uint32_t)Motor0_stcAngleSensor.i32PosAngleValue;
    EncoderAngleMonitor0x5206.MultiTurnRounds = Motor0_stcAngleSensor.i32PosRound;

    /* 0x5207：Q8 V电压与PWM定时器导通计数。 */
    VoltageModulationMonitor0x5207.AlphaVoltageReference = Motor0_stcVabRef.i32Q8_Xa;
    VoltageModulationMonitor0x5207.BetaVoltageReference = Motor0_stcVabRef.i32Q8_Xb;
    VoltageModulationMonitor0x5207.DcBusVoltage = Motor0_stcRunPar.i32Q8_Vbus;
    VoltageModulationMonitor0x5207.PhaseUOnCount = Motor0_stcSvmCalc.u16Uon;
    VoltageModulationMonitor0x5207.PhaseVOnCount = Motor0_stcSvmCalc.u16Von;
    VoltageModulationMonitor0x5207.PhaseWOnCount = Motor0_stcSvmCalc.u16Won;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**QXZ.030079——260629
 \brief    将电机实时数据同步到厂商自定义 SDO 对象 (0x2001~0x2023)
 \note     当前仅填充诊断类和 FOC 调试类对象。
           自检类对象 (0x2001~0x2004) 由 Motor0_SelfCheck() 状态机负责更新。
           配置类对象 (0x2010~0x2015) 由 SDO 写入自动更新（RW 权限已配）。
           0x2014/0x2015 电压阈值在下方的同步逻辑中实时更新到保护结构体。
*////////////////////////////////////////////////////////////////////////////////////////
void ManufacturerObj_Update(void)
{
    /* ---- 配置类 SDO → 保护结构体同步 (0x2014~0x2015) ---- */
    Motor0_stcProtectDc.u16MaxV    = sOverVoltageThr;
    Motor0_stcProtectDc.u16MaxEmgV = sOverVoltageThr;  // 紧急=正常, SDO控制过压点
    Motor0_stcProtectDc.u16MinV    = sUnderVoltageThr;
    Motor0_stcProtectDc.u16MinEmgV = sUnderVoltageThr;  // 紧急=正常, SDO控制欠压点

    /* ---- 诊断数据 (0x2008~0x200D) ---- */
    sEncoderRaw      = (UINT32)Motor0_stcAngleSensor.i32PosAngleValue;
    sMultiTurnRounds = Motor0_stcAngleSensor.i32PosRound;
    sBoardTemp       = Motor0_stcProtectIpmTemp.i16Temperature;
    sDCBusVoltage    = (UINT16)Motor0_stcRunPar.i32Q0_Vbus;
    sMotorPower      = Motor0_stcPowerPar.i32PowerLpf;

    sMotorTemp = Motor0_stcProtectMotorTemp.i16Temperature;

    /* ---- FOC 调试数据 (0x2020~0x2023) ---- */
    sElecAngle = Motor0_stcRunPar.i32Q22_ElecAngle;
    sIqRef     = Motor0_stcIdqRef.i32Q8_Xq;
    sIdRef     = Motor0_stcIdqRef.i32Q8_Xd;
    sSpeedHz   = Motor0_stcRunPar.i32Q8_EstimWmHzf;

    /* 0x2025：速度PI输出，Q8电流。 */
    sSpdLoopOut = Motor0_stcPidQ15_SpdReg.i32_Out;

    /* ---- PID 监控 (0x2030~0x2039) Q15/Q12 原始值 ---- */
    sSpdKpMon      = Motor0_stcPidQ15_SpdReg.i32QN_Kp;
    sSpdKiMon      = Motor0_stcPidQ15_SpdReg.i32QN_Ki >> 9; /* 内部Q24，监控保持原Q15协议。 */
    sSpdKpStartMon = Q15(ui_M0_f32spdKp_start);
    sSpdKiStartMon = Q15(ui_M0_f32spdKi_start);
    sPosKpMon      = Motor0_stcPidQ15_PosReg.i32QN_Kp;
    sPosKiMon      = Motor0_stcPidQ15_PosReg.i32QN_Ki;
    sPosKp2Mon     = Q15(ui_M0_f32PosKp2);
    sPosKi2Mon     = Q15(ui_M0_f32PosKi2);
    sIqKpMon       = Motor0_stcPidQ12_IqReg.i32QN_Kp;
    sIqKiMon       = Motor0_stcPidQ12_IqReg.i32QN_Ki;

    /* 位置环输出 (Q0 rpm) */
    sPosOutRpm     = Motor0_stcPidQ15_PosReg.i32_Out;

    /* 0x2040：q轴电流PI输出Vq，Q8电压。 */
    sVqOut         = Motor0_stcPidQ12_IqReg.i32_Out;
    sI2tAccum      = Motor0_stcProtectOverload.i32Accum;

    Motor_UpdateLoopMonitorObjects();
}

