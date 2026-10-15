#include "h02_app\motor_Ecat2Ctrl.h"
#include "h02_app\motor_ctrl.h"
#include "SSC\Src\cia402appl.h"
#include "SSC\Src\union402appl.h"
#include "h02_app\f_funcCode.h"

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

uint8_t g_u8PpTargetReached = 0;  // PP到位, motor_SetRunMode置位
extern uint16_t g_u16FaultRecoveryCnt;  // 全局故障恢复计数, 定义在protect.c

/* CiA402 internal-limit state shared by the command and feedback paths. */
static uint8_t s_u8PositionLimitActive = 0;
static uint8_t s_u8CstSpeedLimitActive = 0;
static int32_t s_i32EffectivePositionTarget = 0;
static uint64_t s_u64FollowingErrorElapsedUs = 0;
static uint8_t s_u8FollowingErrorActive = 0;

typedef struct
{
    uint64_t elapsed_us;
    uint32_t window;
    uint16_t time_ms;
    int16_t mode;
} CiA402_PositionWindowState_t;

static CiA402_PositionWindowState_t s_stPositionWindow;

typedef struct
{
    int32_t target_position;
    double profile_velocity; /* 缓存小数电机rpm，避免低速取整及重复换算。 */
    double profile_acceleration;
    double profile_deceleration;
    uint8_t internal_limit_active;
} CiA402_PpCommand_t;

typedef struct
{
    CiA402_PpCommand_t active;
    CiA402_PpCommand_t pending;
    int32_t last_accepted_target;
    uint8_t initialized;
    uint8_t target_accepted; /* 本次使能已接收PP目标，不能用运动结束标志代替。 */
    uint8_t previous_new_set_point;
    uint8_t set_point_acknowledge;
    uint8_t motion_active;
    uint8_t pending_valid;
} CiA402_PpState_t;

static CiA402_PpState_t s_stPpState;

/* EtherCAT uses the user mechanical-zero coordinate.  Motor control and the
 * encoder keep using the raw coordinate, so conversion stays at this boundary. */
static int32_t CiA402_RawPositionToUser(int32_t raw_position)
{
    return Motor0_MechZeroRawToUser(raw_position);
}

static int32_t CiA402_UserPositionToRaw(int32_t user_position)
{
    return Motor0_MechZeroUserToRaw(user_position);
}

static uint8_t s_u8CstSpeedRegActive = 0;
static int8_t s_i8CstSpeedRegDirection = 0;

uint8_t Motor0_u8TorqueSensorControlActive = 0U;
int32_t Motor0_i32Q8TorqueSensorCorrectionIq = 0;
#if (TorqueSensorEnable == 1U)
static uint8_t s_u8TorqueSensorOverRange = 0U;
#endif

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

static int32_t CiA402_LimitPositionTarget(TCiA402Axis *axis,
                                          int32_t target,
                                          uint8_t *limit_active)
{
    int32_t min_limit = axis->Objects.objSoftwarePositionLimit.i32MinLimit;
    int32_t max_limit = axis->Objects.objSoftwarePositionLimit.i32MaxLimit;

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
    int32_t min_limit = LocalAxes[0].Objects.objSoftwarePositionLimit.i32MinLimit;
    int32_t max_limit = LocalAxes[0].Objects.objSoftwarePositionLimit.i32MaxLimit;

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
    if (axis->Objects.objMaxMotorSpeed < (uint32_t)limit_rpm)
        limit_rpm = (int32_t)axis->Objects.objMaxMotorSpeed;
    if (motor_rpm > limit_rpm)
        return limit_rpm;
    if (motor_rpm < -(int64_t)limit_rpm)
        return -limit_rpm;
    return (float)motor_rpm;
}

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
    if (velocity > axis->Objects.objMaxProfileVelocity)
    {
        velocity = axis->Objects.objMaxProfileVelocity;
        *limit_active = 1U;
    }
    velocity = Motor_OutputRateToMotor((uint32_t)velocity); /* 此处仍为协议整数count/s。 */
    if (velocity > axis->Objects.objMaxMotorSpeed)
    {
        velocity = axis->Objects.objMaxMotorSpeed;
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
    s_stPpState.active.profile_velocity = Motor_OutputRateToMotor(axis->Objects.objProfileVelocity);
    s_stPpState.active.profile_acceleration = Motor_OutputRateToMotor(axis->Objects.objProfileAcceleration);
    s_stPpState.active.profile_deceleration = Motor_OutputRateToMotor(axis->Objects.objProfileDeceleration);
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
    int32_t target = axis->Objects.objTargetPosition;
    uint8_t position_limit_active;
    uint8_t velocity_limit_active;

    /* A zero profile cannot produce a valid PP trajectory.  Leave bit12 low
       so the master can correct the parameters and issue a new bit4 edge. */
    if ((axis->Objects.objProfileVelocity == 0U) ||
        (axis->Objects.objProfileAcceleration == 0U) ||
        (axis->Objects.objProfileDeceleration == 0U))
        return 0U;

    command.profile_velocity = CiA402_PpLimitVelocity(axis,
                                                       axis->Objects.objProfileVelocity,
                                                       &velocity_limit_active);
    if (command.profile_velocity == 0U)
        return 0U;

    if (relative != 0U)
        target = CiA402_PpAddPosition(s_stPpState.last_accepted_target, target);

    command.target_position = CiA402_LimitPositionTarget(axis, target,
                                                         &position_limit_active);
    command.internal_limit_active =
        (uint8_t)(position_limit_active | velocity_limit_active);
    command.profile_acceleration = Motor_OutputRateToMotor(axis->Objects.objProfileAcceleration);
    command.profile_deceleration = Motor_OutputRateToMotor(axis->Objects.objProfileDeceleration);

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
    uint16_t control_word = axis->Objects.objControlWord;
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
                          CiA402_PpLimitVelocity(axis, axis->Objects.objProfileVelocity,
                                                &limit_active),
                          Motor_OutputRateToMotor(axis->Objects.objProfileAcceleration),
                          Motor_OutputRateToMotor(axis->Objects.objProfileDeceleration),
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

void CiA402_RealMotionControl(TCiA402Axis *axis)
{
    static uint8_t brake_hold_active = 0U;
    static uint8_t operation_enabled_last = 0U;
    static int32_t brake_hold_position = 0;
    uint8_t ethercat_control_allowed =
        (fc_controlAuthority == MOTOR_CONTROL_AUTHORITY_ETHERCAT) ? 1U : 0U;
    uint8_t motion_mode_valid = CiA402_IsMotionMode(axis->Objects.objModesOfOperation);

    if((ethercat_control_allowed != 0U) &&
       ((axis->Objects.objModesOfOperationDisplay != CYCLIC_SYNC_TORQUE_MODE) ||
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
        return;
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
        return;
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
        return;
    }

    /*
     * 电角度校准独占控制模式，校准停机完成前不能被EtherCAT运动指令覆盖。
     */
    if ((sElecCalib != 0) || (Set_RunMode == 1) || (Set_RunMode == 2))
    {
        brake_hold_active = 0U;
        CiA402_ResetCstSpeedGovernor();
        return;
    }

    /* 合闸期间由抱闸管理器完成减速和位置保持，DC周期不得改写其目标。 */
    if ((axis->i16State != STATE_OPERATION_ENABLED) &&
        (Motor_BrakeNeedsTorqueHold() != 0U))
    {
        brake_hold_active = 0U;
        CiA402_ResetCstSpeedGovernor();
        return;
    }

    if (Motor_BrakeIsMotionAllowed() == 0U)
    {
        /*
         * 松闸前只锁存一次当前位置并建立位置保持，不能持续跟随反馈更新目标，
         * 否则负载带动关节移动时位置环不会产生恢复力矩。
         */
        if (brake_hold_active == 0U)
        {
            brake_hold_position = Motor0_stcAngleSensor.i32MechAngleValue;
            brake_hold_active = 1U;
        }
        Motor_SetCspTarget(brake_hold_position,
                           (uint32_t)Motor0_stcPidQ15_PosReg.i32_OutMax);
        CiA402_ResetCstSpeedGovernor();
        return;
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

    
    if (axis->Objects.objModesOfOperationDisplay != axis->Objects.objModesOfOperation)
    {
        /* 这里就是 0x6060 模式切换后，只执行一次的地方 */
       
        /* 做模式切换初始化、清目标、复位控制器等 */
        if( Motor_CommandStop())//停机完成
        {
            CiA402_PpReset();
            CiA402_ResetSpeedEntryState();
            axis->Objects.objModesOfOperationDisplay = axis->Objects.objModesOfOperation;
            axis->Objects.objTargetPosition = axis->Objects.objPositionActualValue;
            /* 不覆盖0x60FF；下一周期由速度斜坡从零速接管主站目标。 */
            return;
        }
        else
        {
            /*停机还没有完成，保持旧的模式，等待停机完成后再切换到新的模式*/
            axis->Objects.objModesOfOperationDisplay = axis->Objects.objModesOfOperationDisplay;
             /*clear "Drive follows the command value" flag if the target values from the master overwritten by the local application*/
             return ;//不执行后续的控制代码，在停机模式下等待
        }
    }

    if (axis->Objects.objModesOfOperationDisplay != CYCLIC_SYNC_TORQUE_MODE)
        CiA402_ResetCstSpeedGovernor();
    if (axis->Objects.objModesOfOperationDisplay != PROFILE_POSITION_MODE)
        CiA402_PpReset();

    //需改成切换模式时先停机复位初始化后再传回当前模式，目前直接传回设置的模式

    int32_t Iq_offset;
    //还没有抱闸，先放着
    // Motor_SetBrake(axis->bBrakeApplied);
    // Motor_SetPowerStage(axis->bHighLevelPowerApplied);

    if (axis->bAxisFunctionEnabled&&    
        axis->bLowLevelPowerApplied &&
        axis->bHighLevelPowerApplied &&
        !axis->bBrakeApplied&&
        Motor0_stcRunPar.u8Status <= MOTOR_RUNNING )
    {        
        switch(axis->Objects.objModesOfOperationDisplay)
        {        
//        case NO_MODE:
//          Motor_CommandStop();
//            break;

        case PROFILE_POSITION_MODE:
            CiA402_PpControl(axis);
            break;

        // case VELOCITY_MODE:
        //     Motor_SetVlTarget(axis->Objects.objTargetVelocity);
        //     break;    

        case PROFILE_VELOCITY_MODE:
             Motor_SetPvTarget(CiA402_TargetVelocityToMotor(axis, axis->Objects.objTargetVelocity),
                 Motor_OutputRateToMotor(axis->Objects.objProfileAcceleration),
                 Motor_OutputRateToMotor(axis->Objects.objProfileDeceleration));
            break;

        // case PROFILE_TORQUE_MODE:
        //     Motor_SetTqTarget(axis->Objects.objTargetTorqueValue);
        //     break;        
            
        case CYCLIC_SYNC_POSITION_MODE:
        {
            int32_t target = CiA402_ClampPositionTarget(axis, axis->Objects.objTargetPosition);
            Motor_SetCspTarget(CiA402_UserPositionToRaw(target),
                               axis->Objects.objMaxMotorSpeed);
            break;
        }

        case CYCLIC_SYNC_VELOCITY_MODE:
            Motor_SetCsvTarget(CiA402_TargetVelocityToMotor(axis, axis->Objects.objTargetVelocity));
            break;

        case CYCLIC_SYNC_TORQUE_MODE:
        {
           /* CiA402 per-mille → Iq Q8: ‰ × RatedTorque / 1000 / Iq2Torque */;
           int32_t RatedTorqueQ8 = Q8(ui_M0_f32RatedTorqueNm);
           int32_t torque_factor_q16 = (int32_t)(Iq2Torque_Factor * 65536.0f + 0.5f);
           int32_t Iq_target = (int32_t)(((int64_t)axis->Objects.objTargetTorqueValue * RatedTorqueQ8 * 65536LL) /
                                         ((int64_t)1000 * torque_factor_q16));
           int32_t Iq_max = (int32_t)(((int64_t)axis->Objects.objMaxTorque * RatedTorqueQ8 * 65536LL) /
                                      ((int64_t)1000 * torque_factor_q16));
           /* 0x60B2与0x6071单位相同，均为额定转矩的千分比；
              保留主站给出的正负号，并换算为Q8 Iq后再叠加。 */
           Iq_offset = (int32_t)(((int64_t)axis->Objects.objTorqueOffset * RatedTorqueQ8 * 65536LL) /
                                 ((int64_t)1000 * torque_factor_q16));
           Iq_target += Iq_offset;

           Motor_ApplyTorqueControl(Iq_target, Iq_max,
                                    axis->Objects.objMaxMotorSpeed);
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


uint8_t Motor_IsTargetReached(void)
{
    if (Set_CtrlMode == FOC_POS)
        return g_u8PpTargetReached;
    return 1;
}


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
    int16_t mode = axis->Objects.objModesOfOperationDisplay;
    uint32_t window = axis->Objects.objPositionWindow;
    uint16_t time_ms = axis->Objects.objPositionWindowTime;
    int64_t error;
    uint64_t required_us;

    /* Outside operation enabled, the CiA402 state machine owns bit 10. */
    if (axis->i16State != STATE_OPERATION_ENABLED)
    {
        s_stPositionWindow.mode = 0;
        s_stPositionWindow.elapsed_us = 0U;
        return;
    }

    if (fc_controlAuthority != MOTOR_CONTROL_AUTHORITY_ETHERCAT ||
        (mode != PROFILE_POSITION_MODE && mode != CYCLIC_SYNC_POSITION_MODE))
    {
        s_stPositionWindow.mode = 0;
        s_stPositionWindow.elapsed_us = 0U;
        axis->Objects.objStatusWord &= ~STATUSWORD_TARGET_REACHED;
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
    error = (int64_t)s_i32EffectivePositionTarget - axis->Objects.objPositionActualValue;
    if (error < 0)
        error = -error;
    if (window == 0xFFFFFFFFU || (uint64_t)error > window)
    {
        s_stPositionWindow.elapsed_us = 0U;
        axis->Objects.objStatusWord &= ~STATUSWORD_TARGET_REACHED;
        return;
    }

    required_us = (uint64_t)time_ms * 1000U;
    if (s_stPositionWindow.elapsed_us < required_us)
        s_stPositionWindow.elapsed_us += axis->u32CycleTime;
    if (s_stPositionWindow.elapsed_us >= required_us)
        axis->Objects.objStatusWord |= STATUSWORD_TARGET_REACHED;
    else
        axis->Objects.objStatusWord &= ~STATUSWORD_TARGET_REACHED;
}

void CiA402_RealMotionFeedBack(TCiA402Axis *axis)
{
    axis->Objects.objPositionActualValue = CiA402_RawPositionToUser(Motor_GetPosition());
    axis->Objects.objPositionActualInternalValue = axis->Objects.objPositionActualValue;
    axis->Objects.objVelocityActualValue = Motor_GetOutputVelocity();
#if (TorqueSensorEnable == 1U)
    if((TorqueSensor.u8Valid != 0U) &&
       (s_u8TorqueSensorOverRange == 0U))
    {
        int32_t torque_per_mille = (int32_t)(TorqueSensor.fTorqueNm * 1000.0f /
                                             ui_M0_f32RatedTorqueNm);
        if(torque_per_mille > 32767) torque_per_mille = 32767;
        if(torque_per_mille < -32768) torque_per_mille = -32768;
        axis->Objects.objTorqueActualValue = (INT16)torque_per_mille;
    }
    else
#endif
    {
        /* 无力传或力传失效时，0x6077继续使用原Iq估算值。 */
        axis->Objects.objTorqueActualValue =
            (INT16)(((int64_t)Motor_GetTorque() * 1000 / 256) /
                    Q0(ui_M0_f32RatedTorqueNm));
    }
    axis->Objects.objCurrentActualValue = CiA402_CurrentActualPermille();

    /* 0x6062 is the demand actually presented to the position controller.
       PP uses its virtual trajectory target here; CSP uses the clamped target. */
    if (Motor0_stcPosSet.i32PosCtrlEn == 1)
        axis->Objects.objPositionDemandValue =
            CiA402_RawPositionToUser(Motor0_stcPosSet.i32PosAngleTargetValue);
    else
        axis->Objects.objPositionDemandValue = axis->Objects.objPositionActualValue;

    /* 0x6065/0x6066: position error must exceed the window continuously.
       u32CycleTime is in us; 0x6066 is in ms. Zero disables supervision. */
    if (axis->i16State == STATE_OPERATION_ENABLED &&
        (axis->Objects.objModesOfOperationDisplay == PROFILE_POSITION_MODE ||
         axis->Objects.objModesOfOperationDisplay == CYCLIC_SYNC_POSITION_MODE) &&
        axis->Objects.objFollowingErrorWindow != 0U &&
        axis->Objects.objFollowingErrorTimeOut != 0U &&
        axis->u32CycleTime != 0U &&
        (Motor0_stcRunPar.u32ErrorType & ERROR_FOLLOWING) == 0U)
    {
        int64_t following_error = (int64_t)axis->Objects.objPositionDemandValue -
                                  (int64_t)axis->Objects.objPositionActualValue;
        uint64_t timeout_us = (uint64_t)axis->Objects.objFollowingErrorTimeOut * 1000ULL;
        if (following_error < 0)
            following_error = -following_error;

        if ((uint64_t)following_error > (uint64_t)axis->Objects.objFollowingErrorWindow)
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
  
    /* 同步更新厂商自定义诊断对象 */
    ManufacturerObj_Update();

    /* QXZ.030079: 0x2016 Fault Count 计数 —— 新故障上升沿 sFaultCount++ (每周期检测) */
    {
        static UINT8 sPrevHasFault = 0;
        UINT8 curHasFault = (UINT8)(Motor0_stcRunPar.u32ErrorType != 0);
        if (curHasFault && !sPrevHasFault)
        {
            sFaultCount++;
        }
        sPrevHasFault = curHasFault;
    }

    if (Motor_HasFault())
    {
        CiA402_LocalError(Motor_MapFaultToCia402());
    }
    else if (axis->i16State != STATE_FAULT &&
             axis->i16State != STATE_FAULT_REACTION_ACTIVE)
    {
        /* QXZ.030079: 退出CiA402故障状态后才清零0x603F。 */
        axis->Objects.objErrorCode = 0;
    }

    /* Any active internal limitation shall set StatusWord bit11. */
    if ((Motor0_stcRunPar.u32ErrorType & ERROR_POSITION_LIMIT) != 0U ||
        Motor0_stcProtectIpmTemp.cTempWarn ||
        Motor0_stcProtectIpmTemp.i16DerateFactorQ8 < Q8(1.0f) ||
        ((axis->Objects.objModesOfOperationDisplay == PROFILE_POSITION_MODE ||
          axis->Objects.objModesOfOperationDisplay == CYCLIC_SYNC_POSITION_MODE) &&
         s_u8PositionLimitActive) ||
        (axis->Objects.objModesOfOperationDisplay == CYCLIC_SYNC_TORQUE_MODE &&
         s_u8CstSpeedLimitActive))
        axis->Objects.objStatusWord |= STATUSWORD_INTERNAL_LIMIT;
    else
        axis->Objects.objStatusWord &= ~STATUSWORD_INTERNAL_LIMIT;

    /* PP bit12 is Set-point acknowledge: set after accepting a bit4 rising
       edge and clear after the master returns bit4 to zero. */
    if (axis->Objects.objModesOfOperationDisplay == PROFILE_POSITION_MODE)
    {
        if ((axis->i16State == STATE_OPERATION_ENABLED) &&
            (s_stPpState.set_point_acknowledge != 0U))
            axis->Objects.objStatusWord |= STATUSWORD_DRIVE_FOLLOWS_COMMAND;
        else
            axis->Objects.objStatusWord &= ~STATUSWORD_DRIVE_FOLLOWS_COMMAND;
    }

    /* PP/CSP StatusWord bit13: following error currently outside 0x6065. */
    if ((axis->Objects.objModesOfOperationDisplay == PROFILE_POSITION_MODE ||
         axis->Objects.objModesOfOperationDisplay == CYCLIC_SYNC_POSITION_MODE) &&
        s_u8FollowingErrorActive)
        axis->Objects.objStatusWord |= STATUSWORD_OP_MODE_SPECIFIC_13;
    else
        axis->Objects.objStatusWord &= ~STATUSWORD_OP_MODE_SPECIFIC_13;

    CiA402_UpdatePositionReached(axis);
    
}

// typedef struct OBJ_STRUCT_PACKED_START
// {
//     TOBJ1600 sRxPDOMap0; /**< \brief csv/csp RxPDO (0x1600)*/
//     TOBJ1601 sRxPDOMap1; /**< \brief csp RxPDO (0x1601)*/
//     TOBJ1602 sRxPDOMap2; /**< \brief csv RxPDO (0x1602)*/
//     TOBJ1A00 sTxPDOMap0; /**< \brief csv/csp TxPDO (0x1A00)*/
//     TOBJ1A01 sTxPDOMap1; /**< \brief csp TxPDO (0x1A01)*/
//     TOBJ1A02 sTxPDOMap2; /**< \brief csv TxPDO (0x1A02)*/

//     UINT16 objErrorCode; /**< \brief Error Code (0x603F)*/
//     UINT16 objControlWord; /**< \brief Control Word (0x6040)*/
//     UINT16 objStatusWord; /**< \brief Status Word (0x6041)*/
//     INT16 objQuickStopOptionCode; /**< \brief Quick Stop Option Code (0x605A)*/
//     INT16 objShutdownOptionCode; /**< \brief Shutdown Option Code (0x605B)*/
//     INT16 objDisableOperationOptionCode; /**< \brief Disable Operation Option Code (0x605C)*/
//     INT16 objFaultReactionCode; /**< \brief Fault Reaction Code (0x605E)*/
//     INT16 objModesOfOperation; /**< \brief Modes of Operation (0x6060)*/
//     INT16 objModesOfOperationDisplay; /**< \brief Mode of Operation Display (0x6061)*/
//     INT32 objPositionActualValue; /**< \brief Position Actual Value (0x6064)*/
//     INT32 objVelocityActualValue; /**< \brief Actual Velocity Value (0x606C)*/
//     INT16 objTargetTorqueValue; /**< \brief Target Torque Value (0x6071)*/
//     UINT16 objMaxTorque;            /**< \brief Max Torque (0x6072)*/
//     INT16 objTorqueActualValue; /**< \brief Torque Actual Value (0x6077)*/
//     INT16 objCurrentActualValue; /**< \brief Current Actual Value (0x6078)*/
//     INT32 objTargetPosition; /**< \brief Target Position (0x607A)*/
//     TOBJ607D objSoftwarePositionLimit; /**< \brief Software Position limit (0x607D)*/
//     UINT32 objProfileVelocity;      /**< \brief Profile Velocity (0x6081)*/
//     UINT32 objProfileAcceleration;      /**< \brief Profile Acceleration (0x6083)*/
//     UINT32 objProfileDeceleration;      /**< \brief Profile Deceleration (0x6084)*/
//     UINT32 objQuickStopDeclaration; /**< \brief Quick Stop Declaration (0x6085)*/
//     INT8   objHomingMethod;         /**< \brief Homing Method (0x6098)*/
//     INT16  objTorqueOffset;         /**< \brief Torque Offset (0x60B2)*/
//     TOBJ60C2 objInterpolationTimePeriod; /**< \brief Interpolation Time Period (0x60C2)*/
//     INT32 objTargetVelocity; /**< \brief Target Velocity (0x60FF)*/
//     UINT32 objSupportedDriveModes; /**< \brief Supported Drive Modes (0x6502)*/
// }OBJ_STRUCT_PACKED_END
// CiA402Objects;


//基于EtherCat CIA402协议的参数返回对应故障码，具体映射关系需要根据实际错误类型进行定义
UINT32 errorType  ;//放在外面方便观察
UINT16 cia402ErrorCode = 0x0000; //默认无错误
UINT16 Motor_MapFaultToCia402(){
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
}

