#include "DAVE.h"

#include "h03_user\rv_motor_bridge.h"
#include "h03_user\rv_can_slave.h"

#include "h02_app\Motor_ctrlInit.h"
#include "h02_app\limitation.h"
#include "h02_app\motor_Ecat2Ctrl.h"
#include "h02_app\motor_SetRunMode.h"
#include "h02_app\protect.h"
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"
#include "SSC\Src\ecatslv.h"
#include "SSC\Src\objdef.h"
#include "SSC\Src\sdoserv.h"

#define RV_BRIDGE_Q8_SCALE             256.0f
#define RV_BRIDGE_DEG_TO_RAD           0.01745329251994329577f
#define RV_BRIDGE_RAD_S_TO_RPM         9.549296585513720146f

volatile RV_MOTOR_BRIDGE_STATUS_T g_rv_motor_bridge_status;

static uint32_t s_last_command_count;
static uint32_t s_last_stop_count;
static uint32_t s_last_zero_count;
static uint32_t s_last_pole_alignment_request_count;
static uint32_t s_last_authority_change_count;
static uint32_t s_last_fault_reset_request_count;
static uint8_t s_can_control_active;
static uint8_t s_ethercat_operation_enabled;
static uint8_t s_control_authority;
static uint8_t s_can_servo_enable_state;
static uint8_t s_ethercat_servo_enable_state;
static int32_t s_position_zero_q19;
static uint8_t s_ptp_target_select;
static uint8_t s_ptp_dwelling;
static uint16_t s_ptp_dwell_remaining_ms;

extern uint8_t g_u8FaultRecoveryCnt;

uint8_t RV_MotorBridge_ODRead(uint16_t index,
                              uint8_t subindex,
                              uint16_t *data,
                              uint32_t data_capacity,
                              uint32_t *actual_size)
{
    OBJCONST TOBJECT OBJMEM *object;
    UINT32 object_size;

    if (data == NULL)
    {
        return ABORTIDX_PARAM_IS_INCOMPATIBLE;
    }

    object = OBJ_GetObjectHandle((UINT16)index);
    if (object == NULL)
    {
        return ABORTIDX_OBJECT_NOT_EXISTING;
    }

    object_size = OBJ_GetObjectLength((UINT16)index,
                                      (UINT8)subindex,
                                      object,
                                      FALSE);
    if (object_size > data_capacity)
    {
        return ABORTIDX_PARAM_LENGTH_TOO_SHORT;
    }

    if (actual_size != NULL)
    {
        *actual_size = (uint32_t)object_size;
    }

    return OBJ_Read((UINT16)index,
                    (UINT8)subindex,
                    object_size,
                    object,
                    (UINT16 MBXMEM *)data,
                    FALSE);
}

uint8_t RV_MotorBridge_ODWrite(uint16_t index,
                               uint8_t subindex,
                               uint16_t *data,
                               uint32_t data_size)
{
    OBJCONST TOBJECT OBJMEM *object;
    UINT32 object_size;

    if (data == NULL)
    {
        return ABORTIDX_PARAM_IS_INCOMPATIBLE;
    }

    object = OBJ_GetObjectHandle((UINT16)index);
    if (object == NULL)
    {
        return ABORTIDX_OBJECT_NOT_EXISTING;
    }

    object_size = OBJ_GetObjectLength((UINT16)index,
                                      (UINT8)subindex,
                                      object,
                                      FALSE);
    if (data_size < object_size)
    {
        return ABORTIDX_PARAM_LENGTH_TOO_SHORT;
    }
    if (data_size > object_size)
    {
        return ABORTIDX_PARAM_LENGTH_TOO_LONG;
    }

    return OBJ_Write((UINT16)index,
                     (UINT8)subindex,
                     object_size,
                     object,
                     (UINT16 MBXMEM *)data,
                     FALSE);
}

uint8_t RV_MotorBridge_ODTestU16(uint16_t index,
                                 uint8_t subindex,
                                 uint16_t *readback)
{
    uint16_t original_value = 0u;
    uint16_t verified_value = 0u;
    uint32_t object_size = 0u;
    uint8_t result;

    result = RV_MotorBridge_ODRead(index,
                                   subindex,
                                   &original_value,
                                   sizeof(original_value),
                                   &object_size);
    if (result != 0u)
    {
        return result;
    }
    if (object_size != sizeof(original_value))
    {
        return ABORTIDX_PARAM_LENGTH_ERROR;
    }

    /* Write the original value back so the test does not change a parameter. */
    result = RV_MotorBridge_ODWrite(index,
                                    subindex,
                                    &original_value,
                                    sizeof(original_value));
    if (result != 0u)
    {
        return result;
    }

    result = RV_MotorBridge_ODRead(index,
                                   subindex,
                                   &verified_value,
                                   sizeof(verified_value),
                                   &object_size);
    if (result != 0u)
    {
        return result;
    }
    if (verified_value != original_value)
    {
        return ABORTIDX_GENERAL_ERROR;
    }

    if (readback != NULL)
    {
        *readback = SWAPWORD(verified_value);
    }

    return 0u;
}

static float RV_Bridge_AbsFloat(float value)
{
    return (value >= 0.0f) ? value : -value;
}

static float RV_Bridge_LimitFloat(float value, float min_value, float max_value)
{
    if (value < min_value)
    {
        return min_value;
    }
    if (value > max_value)
    {
        return max_value;
    }
    return value;
}

static int32_t RV_Bridge_FloatToI32(float value)
{
    if (value != value)
    {
        /* Reject NaN received through protocol float fields. */
        return 0;
    }
    if (value >= 2147483520.0f)
    {
        return 2147483647;
    }
    if (value <= -2147483520.0f)
    {
        return (-2147483647 - 1);
    }

    return (value >= 0.0f) ? (int32_t)(value + 0.5f) : (int32_t)(value - 0.5f);
}

static int32_t RV_Bridge_PositionDegToQ19(float position_deg)
{
    float position_q19 = position_deg *
                         (RV_BRIDGE_POSITION_COUNTS_PER_REV / 360.0f) *
                         RV_BRIDGE_POSITION_DIRECTION;
    int64_t target_q19 = (int64_t)RV_Bridge_FloatToI32(position_q19) +
                         (int64_t)s_position_zero_q19;

    if (target_q19 > 2147483647LL)
    {
        return 2147483647;
    }
    if (target_q19 < (-2147483647LL - 1LL))
    {
        return (-2147483647 - 1);
    }
    return (int32_t)target_q19;
}

static int32_t RV_Bridge_PositionPosToProject(int32_t position_pos)
{
    int64_t target_position = (int64_t)position_pos;

    if (RV_BRIDGE_POSITION_DIRECTION < 0.0f)
    {
        target_position = -target_position;
    }
    target_position += (int64_t)s_position_zero_q19;

    if (target_position > 2147483647LL)
    {
        return 2147483647;
    }
    if (target_position < (-2147483647LL - 1LL))
    {
        return (-2147483647 - 1);
    }
    return (int32_t)target_position;
}

static int32_t RV_Bridge_PositionProjectToPos(int32_t position_project)
{
    int64_t position_pos = (int64_t)position_project -
                           (int64_t)s_position_zero_q19;

    if (RV_BRIDGE_POSITION_DIRECTION < 0.0f)
    {
        position_pos = -position_pos;
    }
    if (position_pos > 2147483647LL)
    {
        return 2147483647;
    }
    if (position_pos < (-2147483647LL - 1LL))
    {
        return (-2147483647 - 1);
    }
    return (int32_t)position_pos;
}

static uint32_t RV_Bridge_PositionErrorAbs(int32_t target, int32_t actual)
{
    int64_t error = (int64_t)target - (int64_t)actual;

    if (error < 0)
    {
        error = -error;
    }
    return (error > 0xFFFFFFFFLL) ? 0xFFFFFFFFu : (uint32_t)error;
}

static float RV_Bridge_PositionQ19ToDeg(int32_t position_q19)
{
    int64_t relative_position = (int64_t)position_q19 -
                                (int64_t)s_position_zero_q19;

    return ((float)relative_position * 360.0f /
            RV_BRIDGE_POSITION_COUNTS_PER_REV) * RV_BRIDGE_POSITION_DIRECTION;
}

static float RV_Bridge_GetProjectMaxCurrentA(void)
{
    return (ui_M0_f32CloseLoopIpeakMaxA > 0.0f) ?
           ui_M0_f32CloseLoopIpeakMaxA : 0.0f;
}

static int32_t RV_Bridge_CurrentAToQ8(float current_a)
{
    float max_current_a = RV_Bridge_GetProjectMaxCurrentA();

    current_a *= RV_BRIDGE_CURRENT_DIRECTION;
    if (max_current_a > 0.0f)
    {
        current_a = RV_Bridge_LimitFloat(current_a,
                                         -max_current_a,
                                         max_current_a);
    }

    return RV_Bridge_FloatToI32(current_a * RV_BRIDGE_Q8_SCALE);
}

static int32_t RV_Bridge_SpeedRpmToProject(float speed_rpm)
{
    float max_speed_rpm = (float)ui_M0_i32SpdRpmMax / RV_BRIDGE_Q8_SCALE;

    speed_rpm *= RV_BRIDGE_SPEED_DIRECTION *
                 RV_BRIDGE_SPEED_COMMAND_MULTIPLIER;
    if (max_speed_rpm > 0.0f)
    {
        speed_rpm = RV_Bridge_LimitFloat(speed_rpm,
                                         -max_speed_rpm,
                                         max_speed_rpm);
    }

    return RV_Bridge_FloatToI32(speed_rpm);
}

static uint32_t RV_Bridge_SpeedLimitRpmToProject(float speed_rpm)
{
    float max_speed_rpm = (float)ui_M0_i32SpdRpmMax / RV_BRIDGE_Q8_SCALE;

    speed_rpm = RV_Bridge_AbsFloat(speed_rpm) *
                RV_BRIDGE_SPEED_COMMAND_MULTIPLIER;
    if (max_speed_rpm > 0.0f)
    {
        speed_rpm = RV_Bridge_LimitFloat(speed_rpm, 0.0f, max_speed_rpm);
    }

    return (uint32_t)RV_Bridge_FloatToI32(speed_rpm);
}

static uint32_t RV_Bridge_AccelerationToProject(uint16_t acceleration_raw)
{
    float raw_per_rad_s2 = RV_BRIDGE_ACCELERATION_RAW_PER_RAD_S2;
    float acceleration_rpm_s;

    if (raw_per_rad_s2 <= 0.0f)
    {
        raw_per_rad_s2 = 100.0f;
    }

    acceleration_rpm_s = ((float)acceleration_raw / raw_per_rad_s2) *
                         RV_BRIDGE_RAD_S_TO_RPM *
                         RV_BRIDGE_ACCELERATION_COMMAND_MULTIPLIER;
    return (uint32_t)RV_Bridge_FloatToI32(acceleration_rpm_s);
}

static int32_t RV_Bridge_TrialSpeedToProject(uint32_t speed_pulse_s,
                                             int8_t direction)
{
    float output_speed_rpm;

    output_speed_rpm = (float)speed_pulse_s * 60.0f /
                       RV_BRIDGE_TRIAL_PULSES_PER_REV;
    if (direction < 0)
    {
        output_speed_rpm = -output_speed_rpm;
    }

    return RV_Bridge_SpeedRpmToProject(output_speed_rpm);
}

static int32_t RV_Bridge_TrialAccelerationToProject(uint32_t pulse_s2)
{
    float motor_acceleration_rpm_s;
    int32_t acceleration;

    motor_acceleration_rpm_s = (float)pulse_s2 * 60.0f /
                               RV_BRIDGE_TRIAL_PULSES_PER_REV *
                               RV_BRIDGE_ACCELERATION_COMMAND_MULTIPLIER;
    acceleration = RV_Bridge_FloatToI32(motor_acceleration_rpm_s);

    /* Preserve a non-zero configured ramp after conversion to integer rpm/s. */
    if ((pulse_s2 != 0u) && (acceleration == 0))
    {
        acceleration = 1;
    }
    return acceleration;
}

static uint32_t RV_Bridge_PtpSpeedToProject(uint32_t speed_pos_s)
{
    float output_speed_rpm;

    if (RV_BRIDGE_POSITION_COUNTS_PER_REV <= 0.0f)
    {
        return 0u;
    }
    output_speed_rpm = (float)speed_pos_s * 60.0f /
                       RV_BRIDGE_POSITION_COUNTS_PER_REV;
    return RV_Bridge_SpeedLimitRpmToProject(output_speed_rpm);
}

static uint32_t RV_Bridge_PtpRampToProject(uint32_t target_speed_rpm,
                                           uint16_t ramp_time_ms)
{
    int32_t ramp_rpm_s;

    if ((target_speed_rpm == 0u) || (ramp_time_ms == 0u))
    {
        return 0u;
    }
    ramp_rpm_s = RV_Bridge_FloatToI32((float)target_speed_rpm * 1000.0f /
                                      (float)ramp_time_ms);
    return (ramp_rpm_s > 0) ? (uint32_t)ramp_rpm_s : 1u;
}

static float RV_Bridge_GetFeedbackSpeedRpm(void)
{
    float divisor = RV_BRIDGE_SPEED_FEEDBACK_DIVISOR;

    if (divisor <= 0.0f)
    {
        divisor = 1.0f;
    }

    return (float)Motor0_stcRunPar.i32SpdRpmLpf *
           RV_BRIDGE_SPEED_DIRECTION / divisor;
}

static uint8_t RV_Bridge_MapError(uint32_t error_type)
{
    if (error_type == 0u)
    {
        return (uint8_t)RV_MOTOR_ERR_NONE;
    }

    /* The protocol has compact categories, not project fault-bit indexes. */
    if ((error_type & (ERROR_IPM_TEMP_OVER | ERROR_MOTORTEMP_OVER)) != 0u)
    {
        return (uint8_t)RV_MOTOR_ERR_OVER_TEMPERATURE;
    }
    if ((error_type & (ERROR_SWOC | ERROR_HWOC |
                       ERROR_CLASSB_ERROR | ERROR_AVER_SWOC)) != 0u)
    {
        return (uint8_t)RV_MOTOR_ERR_OVER_CURRENT;
    }
    if ((error_type & (ERROR_DCUNDER | ERROR_VAC_UNDER)) != 0u)
    {
        return (uint8_t)RV_MOTOR_ERR_UNDER_VOLTAGE;
    }
    if ((error_type & ERROR_ANGLE_SENSOR) != 0u)
    {
        return (uint8_t)RV_MOTOR_ERR_ENCODER;
    }
    if ((error_type & ERROR_DCOVER) != 0u)
    {
        return (uint8_t)RV_MOTOR_ERR_BRAKE_OVER_VOLTAGE;
    }

    return (uint8_t)RV_MOTOR_ERR_DRIVER;
}

static void RV_Bridge_ReadProtocolSnapshot(RV_MOTOR_COMMAND_T *command,
                                           RV_MOTOR_PARAMETER_T *parameter,
                                           uint32_t *command_count,
                                           uint32_t *stop_count,
                                           uint32_t *zero_count,
                                           uint32_t *pole_alignment_request_count,
                                           uint8_t *control_authority,
                                           uint32_t *authority_change_count,
                                           uint8_t *servo_enable_request,
                                           uint32_t *fault_reset_request_count)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    *command = g_rv_motor.command;
    *parameter = g_rv_motor.parameter;
    *command_count = g_rv_motor.command_count;
    *stop_count = g_rv_motor.stop_count;
    *zero_count = g_rv_motor.zero_count;
    *pole_alignment_request_count = g_rv_motor.pole_alignment_request_count;
    *control_authority = g_rv_motor.control_authority;
    *authority_change_count = g_rv_motor.authority_change_count;
    *servo_enable_request = g_rv_motor.servo_enable_request;
    *fault_reset_request_count = g_rv_motor.fault_reset_request_count;
    if (primask == 0u)
    {
        __enable_irq();
    }
}

static uint8_t RV_Bridge_SelectServoEnableState(void)
{
    if (Motor0_stcRunPar.u32ErrorType != ERROR_NONE)
    {
        return (uint8_t)RV_SERVO_STATE_FAULT;
    }

    if (s_control_authority == (uint8_t)RV_CONTROL_AUTHORITY_CAN)
    {
        return s_can_servo_enable_state;
    }
    if (s_control_authority == (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT)
    {
        return s_ethercat_servo_enable_state;
    }

    return (uint8_t)RV_SERVO_STATE_DISABLED;
}

static void RV_Bridge_PublishServoEnableState(void)
{
    uint8_t state = RV_Bridge_SelectServoEnableState();

    /* The CAN receive ISR reads this byte while it builds a reply. */
    g_rv_motor.servo_enable_state = state;
    g_rv_motor_bridge_status.servo_enable_state = state;
}

static void RV_Bridge_PublishControlOwner(void)
{
    uint8_t owner = (uint8_t)RV_CONTROL_OWNER_NONE;

    if (s_can_control_active != 0u)
    {
        owner = (uint8_t)RV_CONTROL_OWNER_CAN;
    }
    else if ((s_control_authority == (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT) &&
             (s_ethercat_operation_enabled != 0u))
    {
        owner = (uint8_t)RV_CONTROL_OWNER_ETHERCAT;
    }

    g_rv_motor_bridge_status.can_control_active = s_can_control_active;
    g_rv_motor_bridge_status.ethercat_operation_enabled =
        s_ethercat_operation_enabled;
    g_rv_motor_bridge_status.configured_control_authority =
        s_control_authority;
    g_rv_motor_bridge_status.active_control_owner = owner;
    RV_Bridge_PublishServoEnableState();
}

static void RV_Bridge_ClearServoEnableRequest(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    g_rv_motor.servo_control_flags &=
        (uint8_t)(~RV_SERVO_CONTROL_ENABLE_MASK);
    g_rv_motor.servo_enable_request = (uint8_t)RV_SERVO_REQUEST_DISABLE;
    if (primask == 0u)
    {
        __enable_irq();
    }
}

static void RV_Bridge_ResetMotorFaults(void)
{
    Motor0_stcRunPar.u32ErrorType = ERROR_NONE;
    Motor0_stcRunPar.u8StopFlag = 0u;
    Motor0_stcProtectDc.cDCError = FALSE;
    Motor0_stcProtectDc.cDCOver = FALSE;
    Motor0_stcProtectDc.cDCUnder = FALSE;
    Motor0_stcProtectDc.u8DcLatched = 0u;
    g_u8FaultRecoveryCnt = 0u;
}

static void RV_Bridge_ServoStateMachine(uint8_t enable_request,
                                        uint32_t fault_reset_request_count)
{
    uint8_t state = s_can_servo_enable_state;

    if (fault_reset_request_count != s_last_fault_reset_request_count)
    {
        s_last_fault_reset_request_count = fault_reset_request_count;
        if (((state == (uint8_t)RV_SERVO_STATE_FAULT) ||
             (state == (uint8_t)RV_SERVO_STATE_DISABLED)) &&
            (Motor0_stcRunPar.u8Status == MOTOR_STOP))
        {
            RV_Bridge_ResetMotorFaults();
            RV_Bridge_ClearServoEnableRequest();
            sBrakeCtrl = 0u;
            state = (uint8_t)RV_SERVO_STATE_DISABLED;
        }
    }

    if (Motor0_stcRunPar.u32ErrorType != ERROR_NONE)
    {
        if (state != (uint8_t)RV_SERVO_STATE_FAULT)
        {
            s_can_control_active = 0u;
            Motor_CommandStop();
            RV_Bridge_ClearServoEnableRequest();
            sBrakeCtrl = 0u;
        }
        state = (uint8_t)RV_SERVO_STATE_FAULT;
    }
    else if (s_control_authority != (uint8_t)RV_CONTROL_AUTHORITY_CAN)
    {
        if (state != (uint8_t)RV_SERVO_STATE_DISABLED)
        {
            s_can_control_active = 0u;
            RV_Bridge_ClearServoEnableRequest();
            sBrakeCtrl = 0u;
            if (Motor_BrakeNeedsTorqueHold() == 0u)
            {
                Motor_CommandStop();
            }
            state = (uint8_t)RV_SERVO_STATE_DISABLING;
            if ((Motor0_stcRunPar.u8Status == MOTOR_STOP) &&
                (Motor_BrakeIsEngaged() != 0u))
            {
                state = (uint8_t)RV_SERVO_STATE_DISABLED;
            }
        }
    }
    else
    {
        switch (state)
        {
            case RV_SERVO_STATE_DISABLED:
                if ((enable_request != 0u) &&
                    (s_ethercat_operation_enabled == 0u) &&
                    (Set_RunMode == RUN_MODE) &&
                    (Motor0_stcRunPar.u8Status == MOTOR_STOP))
                {
                    sBrakeCtrl = 1u;
                    state = (uint8_t)RV_SERVO_STATE_ENABLING;
                }
                break;

            case RV_SERVO_STATE_ENABLING:
                if ((enable_request == 0u) ||
                    (s_ethercat_operation_enabled != 0u) ||
                    (Set_RunMode != RUN_MODE))
                {
                    RV_Bridge_ClearServoEnableRequest();
                    sBrakeCtrl = 0u;
                    state = (uint8_t)RV_SERVO_STATE_DISABLING;
                }
                else if (Motor_BrakeIsReleased() != 0u)
                {
                    state = (uint8_t)RV_SERVO_STATE_ENABLED;
                }
                break;

            case RV_SERVO_STATE_ENABLED:
                if ((enable_request == 0u) ||
                    (s_ethercat_operation_enabled != 0u) ||
                    (Motor_BrakeIsReleased() == 0u))
                {
                    s_can_control_active = 0u;
                    RV_Bridge_ClearServoEnableRequest();
                    sBrakeCtrl = 0u;
                    if (Motor_BrakeNeedsTorqueHold() == 0u)
                    {
                        Motor_CommandStop();
                    }
                    state = (uint8_t)RV_SERVO_STATE_DISABLING;
                }
                break;

            case RV_SERVO_STATE_DISABLING:
                s_can_control_active = 0u;
                sBrakeCtrl = 0u;
                if (Motor_BrakeNeedsTorqueHold() == 0u)
                {
                    Motor_CommandStop();
                }
                if ((Motor0_stcRunPar.u8Status == MOTOR_STOP) &&
                    (Motor_BrakeIsEngaged() != 0u))
                {
                    state = (uint8_t)RV_SERVO_STATE_DISABLED;
                }
                break;

            case RV_SERVO_STATE_FAULT:
            default:
                s_can_control_active = 0u;
                sBrakeCtrl = 0u;
                break;
        }
    }

    s_can_servo_enable_state = state;
    RV_Bridge_PublishServoEnableState();
}

static uint8_t RV_Bridge_ApplyCurrentTorque(const RV_MOTOR_COMMAND_T *command)
{
    float current_a;

    if (command->sub_mode == RV_BRAKE_CURRENT)
    {
        current_a = command->target_current_a;
    }
    else if (command->sub_mode == RV_BRAKE_TORQUE)
    {
        if (RV_BRIDGE_TORQUE_NM_PER_AMP <= 0.0f)
        {
            return 0u;
        }
        current_a = command->target_torque_nm / RV_BRIDGE_TORQUE_NM_PER_AMP;
    }
    else
    {
        /* Variable damping/dynamic/regenerative braking are not implemented. */
        return 0u;
    }

    Motor_SetCstTarget(RV_Bridge_CurrentAToQ8(current_a));
    return 1u;
}

static uint8_t RV_Bridge_ApplyMit(const RV_MOTOR_COMMAND_T *command)
{
    float actual_position_rad;
    float actual_speed_rad_s;
    float torque_nm;
    float current_a;

    if (RV_BRIDGE_TORQUE_NM_PER_AMP <= 0.0f)
    {
        return 0u;
    }

    actual_position_rad = RV_Bridge_PositionQ19ToDeg(
                              Motor0_stcAngleSensor.i32MechAngleValue) *
                          RV_BRIDGE_DEG_TO_RAD;
    actual_speed_rad_s = RV_Bridge_GetFeedbackSpeedRpm() /
                         RV_BRIDGE_RAD_S_TO_RPM;

    torque_nm = command->kp * (command->target_position_rad - actual_position_rad) +
                command->kd * (command->target_speed_rad_s - actual_speed_rad_s) +
                command->target_torque_nm;
    current_a = torque_nm / RV_BRIDGE_TORQUE_NM_PER_AMP;

    Motor_SetCstTarget(RV_Bridge_CurrentAToQ8(current_a));
    return 1u;
}

static uint8_t RV_Bridge_ApplyTrialRun(
    const RV_MOTOR_COMMAND_T *command,
    const RV_MOTOR_PARAMETER_T *parameter)
{
    int32_t target_speed_rpm = 0;
    int32_t acceleration_rpm_s;
    int32_t deceleration_rpm_s;

    if (command->sub_mode > (uint8_t)RV_TRIAL_JOG_REVERSE)
    {
        return 0u;
    }

    if (command->sub_mode != (uint8_t)RV_TRIAL_STOP)
    {
        target_speed_rpm = RV_Bridge_TrialSpeedToProject(
                               parameter->target_speed_pos_s,
                               (command->sub_mode ==
                                (uint8_t)RV_TRIAL_JOG_REVERSE) ? -1 : 1);
    }

    acceleration_rpm_s = RV_Bridge_TrialAccelerationToProject(
                             parameter->profile_acceleration_pos_s2);
    deceleration_rpm_s = RV_Bridge_TrialAccelerationToProject(
                             parameter->profile_deceleration_pos_s2);
    Motor_SetPvTarget(target_speed_rpm,
                      acceleration_rpm_s,
                      deceleration_rpm_s);
    return 1u;
}

static void RV_Bridge_ResetPointToPointState(const RV_MOTOR_COMMAND_T *command)
{
    s_ptp_dwelling = 0u;
    s_ptp_dwell_remaining_ms = 0u;
    s_ptp_target_select =
        (command->sub_mode == (uint8_t)RV_PTP_TO_POSITION1) ? 1u : 2u;
}

static uint8_t RV_Bridge_ApplyPointToPoint(
    const RV_MOTOR_COMMAND_T *command,
    const RV_MOTOR_PARAMETER_T *parameter)
{
    uint32_t target_speed_rpm;
    uint32_t acceleration_rpm_s;
    uint32_t deceleration_rpm_s;
    int32_t target_position;

    if (command->sub_mode > (uint8_t)RV_PTP_CONTINUOUS)
    {
        return 0u;
    }
    if (command->sub_mode == (uint8_t)RV_PTP_STOP)
    {
        Motor_CommandStop();
        return 1u;
    }

    target_speed_rpm = RV_Bridge_PtpSpeedToProject(
                           parameter->target_speed_pos_s);
    acceleration_rpm_s = RV_Bridge_PtpRampToProject(
                             target_speed_rpm,
                             parameter->acceleration_time_ms);
    deceleration_rpm_s = RV_Bridge_PtpRampToProject(
                             target_speed_rpm,
                             parameter->deceleration_time_ms);
    if ((target_speed_rpm == 0u) ||
        (acceleration_rpm_s == 0u) ||
        (deceleration_rpm_s == 0u))
    {
        return 0u;
    }

    target_position = RV_Bridge_PositionPosToProject(
                          (s_ptp_target_select == 1u) ?
                          parameter->target_position1_pos :
                          parameter->target_position2_pos);
    Motor_SetPpTarget1(target_position,
                       target_speed_rpm,
                       acceleration_rpm_s,
                       deceleration_rpm_s);

    if (command->sub_mode != (uint8_t)RV_PTP_CONTINUOUS)
    {
        return 1u;
    }

    if (s_ptp_dwelling != 0u)
    {
        if (s_ptp_dwell_remaining_ms > 0u)
        {
            s_ptp_dwell_remaining_ms--;
        }
        if (s_ptp_dwell_remaining_ms == 0u)
        {
            s_ptp_dwelling = 0u;
            s_ptp_target_select = (s_ptp_target_select == 1u) ? 2u : 1u;
        }
    }
    else if (RV_Bridge_PositionErrorAbs(
                 target_position,
                 Motor0_stcAngleSensor.i32MechAngleValue) <=
             (uint32_t)RV_BRIDGE_PTP_ARRIVE_THRESHOLD_POS)
    {
        if (parameter->stop_time_ms == 0u)
        {
            s_ptp_target_select = (s_ptp_target_select == 1u) ? 2u : 1u;
        }
        else
        {
            s_ptp_dwelling = 1u;
            s_ptp_dwell_remaining_ms = parameter->stop_time_ms;
        }
    }
    return 1u;
}

static uint8_t RV_Bridge_ApplyCommand(
    const RV_MOTOR_COMMAND_T *command,
    const RV_MOTOR_PARAMETER_T *parameter)
{
    uint32_t acceleration = RV_Bridge_AccelerationToProject(
                                parameter->acceleration);
    uint32_t target_speed_rpm;

    switch (command->mode)
    {
        case RV_CTRL_MIT:
            return RV_Bridge_ApplyMit(command);

        case RV_CTRL_POSITION:
            target_speed_rpm = RV_Bridge_SpeedLimitRpmToProject(
                                   command->target_speed_rpm);
            Motor_SetPpTarget1(RV_Bridge_PositionDegToQ19(
                                   command->target_position_deg),
                               target_speed_rpm,
                               acceleration,
                               acceleration);
            return 1u;

        case RV_CTRL_SPEED:
            Motor_SetPvTarget(RV_Bridge_SpeedRpmToProject(
                                  command->target_speed_rpm),
                              (int32_t)acceleration,
                              (int32_t)acceleration);
            return 1u;

        case RV_CTRL_CURRENT_TORQUE:
            return RV_Bridge_ApplyCurrentTorque(command);

        case RV_CTRL_TRIAL_RUN:
            return RV_Bridge_ApplyTrialRun(command, parameter);

        case RV_CTRL_POINT_TO_POINT:
            return RV_Bridge_ApplyPointToPoint(command, parameter);

        case RV_CTRL_STOP:
            Motor_CommandStop();
            return 1u;

        default:
            return 0u;
    }
}

void RV_MotorBridge_Init(void)
{
    s_last_command_count = g_rv_motor.command_count;
    s_last_stop_count = g_rv_motor.stop_count;
    s_last_zero_count = g_rv_motor.zero_count;
    s_last_pole_alignment_request_count =
        g_rv_motor.pole_alignment_request_count;
    s_last_authority_change_count = g_rv_motor.authority_change_count;
    s_last_fault_reset_request_count = g_rv_motor.fault_reset_request_count;
    s_can_control_active = 0u;
    s_ethercat_operation_enabled = 0u;
    s_control_authority = g_rv_motor.control_authority;
    s_can_servo_enable_state = (uint8_t)RV_SERVO_STATE_DISABLED;
    s_ethercat_servo_enable_state = (uint8_t)RV_SERVO_STATE_DISABLED;
    s_position_zero_q19 = 0;
    s_ptp_target_select = 2u;
    s_ptp_dwelling = 0u;
    s_ptp_dwell_remaining_ms = 0u;

    g_rv_motor_bridge_status.can_control_active = 0u;
    g_rv_motor_bridge_status.ethercat_operation_enabled = 0u;
    g_rv_motor_bridge_status.configured_control_authority =
        s_control_authority;
    g_rv_motor_bridge_status.active_control_owner =
        (uint8_t)RV_CONTROL_OWNER_NONE;
    g_rv_motor_bridge_status.servo_enable_state =
        (uint8_t)RV_SERVO_STATE_DISABLED;
    g_rv_motor_bridge_status.last_control_mode = (uint8_t)RV_CTRL_STOP;
    g_rv_motor_bridge_status.last_control_sub_mode = 0u;
    g_rv_motor_bridge_status.applied_command_count = 0u;
    g_rv_motor_bridge_status.applied_stop_count = 0u;
    g_rv_motor_bridge_status.applied_zero_count = 0u;
    g_rv_motor_bridge_status.applied_pole_alignment_count = 0u;
    g_rv_motor_bridge_status.rejected_pole_alignment_count = 0u;
    g_rv_motor_bridge_status.rejected_by_authority_count = 0u;
    g_rv_motor_bridge_status.rejected_not_ready_count = 0u;
    g_rv_motor_bridge_status.unsupported_command_count = 0u;
    g_rv_motor_bridge_status.applied_authority_change_count = 0u;
    g_rv_motor_bridge_status.position_zero_q19 = 0;
}

void RV_MotorBridge_UpdateFeedback(void)
{
    RV_MOTOR_FEEDBACK_T feedback;
    uint32_t primask;
    uint32_t dc_bus_voltage_mv;
    int32_t position_actual_pos;
    int32_t speed_actual_pos_s;
    int32_t phase_current_ma;
    int32_t temperature_c;
    uint32_t servo_enable_state;
    uint16_t ecat_al_state;
    uint16_t cia402_error_code;
    float torque_current_a;

    feedback.position_deg = RV_Bridge_PositionQ19ToDeg(
                                Motor0_stcAngleSensor.i32MechAngleValue);
    feedback.position_rad = feedback.position_deg * RV_BRIDGE_DEG_TO_RAD;
    feedback.speed_rpm = RV_Bridge_GetFeedbackSpeedRpm();
    feedback.speed_rad_s = feedback.speed_rpm / RV_BRIDGE_RAD_S_TO_RPM;

    /* Type 1 requires motor phase RMS current, while auto mode requires Iq. */
    feedback.phase_current_a = (float)CV0_stcLimit.i32Q8_IsUse /
                               RV_BRIDGE_Q8_SCALE;
    torque_current_a = (float)CV0_stcLimit.i32Q8_Iqf /
                       RV_BRIDGE_Q8_SCALE * RV_BRIDGE_CURRENT_DIRECTION;
    feedback.torque_current_a = torque_current_a;
    feedback.torque_nm = torque_current_a * RV_BRIDGE_TORQUE_NM_PER_AMP;
    feedback.power_w = (float)Motor0_stcPowerPar.i32PowerLpf;
    /* No motor winding sensor is present; keep its explicit placeholder at 0 C. */
    feedback.motor_temperature_c = 0.0f;
    feedback.mos_temperature_c =
        (float)Motor0_stcProtectIpmTemp.i16Temperature;
    feedback.error_code = RV_Bridge_MapError(Motor0_stcRunPar.u32ErrorType);

    position_actual_pos = RV_Bridge_PositionProjectToPos(
                              Motor0_stcAngleSensor.i32MechAngleValue);
    speed_actual_pos_s = RV_Bridge_FloatToI32(
                             feedback.speed_rpm *
                             RV_BRIDGE_POSITION_COUNTS_PER_REV / 60.0f);
    dc_bus_voltage_mv = (Motor0_stcRunPar.i32Q0_Vbus > 0) ?
                        (uint32_t)Motor0_stcRunPar.i32Q0_Vbus * 1000u : 0u;
    phase_current_ma = RV_Bridge_FloatToI32(feedback.phase_current_a * 1000.0f);
    temperature_c = (int32_t)Motor0_stcProtectIpmTemp.i16Temperature;
    /* Same 0..4 state reported in Byte5 of CAN setting/query 0x09/0x85. */
    servo_enable_state = (uint32_t)g_rv_motor.servo_enable_state;
    ecat_al_state = (uint16_t)(nAlStatus & STATE_MASK);
    cia402_error_code = (Motor0_stcRunPar.u32ErrorType != ERROR_NONE) ?
                        (uint16_t)Motor_MapFaultToCia402() : 0u;

    /* CAN responses can read this object in an interrupt: publish atomically. */
    primask = __get_PRIMASK();
    __disable_irq();
    g_rv_motor.feedback = feedback;
    g_rv_motor.parameter.monitor_position_actual_pos = position_actual_pos;
    g_rv_motor.parameter.monitor_speed_actual_pos_s = speed_actual_pos_s;
    g_rv_motor.parameter.monitor_dc_bus_voltage_mv = dc_bus_voltage_mv;
    g_rv_motor.parameter.monitor_phase_current_ma = phase_current_ma;
    g_rv_motor.parameter.monitor_temperature_c = temperature_c;
    g_rv_motor.parameter.monitor_servo_enable_state = servo_enable_state;
    g_rv_motor.parameter.monitor_ecat_al_state = ecat_al_state;
    g_rv_motor.parameter.electrical_angle_offset_q22 =
        ui_M0_i32AngleSenOffsetAngleCW;
    g_rv_motor.parameter.electrical_angle_alignment_state =
        (uint16_t)Motor0_u8ElecAlignState;
    g_rv_motor.parameter.monitor_cia402_error_code = cia402_error_code;
    if (primask == 0u)
    {
        __enable_irq();
    }
}

void RV_MotorBridge_1msTask(void)
{
    RV_MOTOR_COMMAND_T command;
    RV_MOTOR_PARAMETER_T parameter;
    uint32_t command_count;
    uint32_t stop_count;
    uint32_t zero_count;
    uint32_t pole_alignment_request_count;
    uint32_t authority_change_count;
    uint8_t control_authority;
    uint8_t servo_enable_request;
    uint32_t fault_reset_request_count;
    uint8_t new_command;

    RV_Bridge_ReadProtocolSnapshot(&command,
                                   &parameter,
                                   &command_count,
                                   &stop_count,
                                   &zero_count,
                                   &pole_alignment_request_count,
                                   &control_authority,
                                   &authority_change_count,
                                   &servo_enable_request,
                                   &fault_reset_request_count);

    if (authority_change_count != s_last_authority_change_count)
    {
        s_last_authority_change_count = authority_change_count;
        sBrakeCtrl = 0u;
        if ((s_can_control_active != 0u) ||
            ((s_control_authority == (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT) &&
             (s_ethercat_operation_enabled != 0u)))
        {
            if (Motor_BrakeNeedsTorqueHold() == 0u)
            {
                Motor_CommandStop();
            }
            g_rv_motor_bridge_status.applied_stop_count++;
        }
        s_can_control_active = 0u;
        RV_Bridge_ClearServoEnableRequest();
        servo_enable_request = 0u;
        s_ptp_dwelling = 0u;
        s_ptp_dwell_remaining_ms = 0u;
        s_control_authority = control_authority;
        g_rv_motor_bridge_status.applied_authority_change_count =
            authority_change_count;
        RV_Bridge_PublishControlOwner();
    }

    RV_Bridge_ServoStateMachine(servo_enable_request,
                                fault_reset_request_count);

    if (pole_alignment_request_count !=
        s_last_pole_alignment_request_count)
    {
        s_last_pole_alignment_request_count = pole_alignment_request_count;
        s_can_control_active = 0u;
        s_ptp_dwelling = 0u;
        s_ptp_dwell_remaining_ms = 0u;

        if ((s_control_authority == (uint8_t)RV_CONTROL_AUTHORITY_CAN) &&
            (Motor0_stcRunPar.u8Status == MOTOR_STOP) &&
            (s_ethercat_operation_enabled == 0u) &&
            (Motor0_stcRunPar.u32ErrorType == 0u) &&
            (sBrakeCtrl != 0u) &&
            (Motor_RequestElecAngleCalibration() != 0u))
        {
            g_rv_motor_bridge_status.applied_pole_alignment_count++;
        }
        else
        {
            g_rv_motor_bridge_status.rejected_pole_alignment_count++;
        }
        RV_Bridge_PublishControlOwner();
    }

    if (zero_count != s_last_zero_count)
    {
        s_last_zero_count = zero_count;
        if (s_can_control_active != 0u)
        {
            s_can_control_active = 0u;
            Motor_CommandStop();
        }
        s_ptp_dwelling = 0u;
        s_ptp_dwell_remaining_ms = 0u;
        s_position_zero_q19 = Motor0_stcAngleSensor.i32MechAngleValue;
        g_rv_motor_bridge_status.applied_zero_count++;
        g_rv_motor_bridge_status.position_zero_q19 = s_position_zero_q19;
    }

    if (stop_count != s_last_stop_count)
    {
        uint8_t can_was_active = s_can_control_active;

        s_last_stop_count = stop_count;
        s_can_control_active = 0u;
        s_ptp_dwelling = 0u;
        s_ptp_dwell_remaining_ms = 0u;
        /* A rejected CAN command must never stop an EtherCAT-owned motor. */
        if (can_was_active != 0u)
        {
            Motor_CommandStop();
            g_rv_motor_bridge_status.applied_stop_count++;
        }
    }

    new_command = (command_count != s_last_command_count) ? 1u : 0u;
    if (new_command != 0u)
    {
        s_last_command_count = command_count;
        if (s_control_authority != (uint8_t)RV_CONTROL_AUTHORITY_CAN)
        {
            s_can_control_active = 0u;
            g_rv_motor_bridge_status.rejected_by_authority_count++;
        }
        else if ((s_can_servo_enable_state !=
                  (uint8_t)RV_SERVO_STATE_ENABLED) ||
                 (Motor_BrakeIsMotionAllowed() == 0u) ||
                 (Set_RunMode != RUN_MODE) ||
                 (Motor0_stcRunPar.u32ErrorType != 0u))
        {
            /* Do not interrupt zero alignment, stopping, or fault handling. */
            s_can_control_active = 0u;
            g_rv_motor_bridge_status.rejected_not_ready_count++;
        }
        else
        {
            s_can_control_active = 1u;
            if (command.mode == RV_CTRL_POINT_TO_POINT)
            {
                RV_Bridge_ResetPointToPointState(&command);
            }
            else
            {
                s_ptp_dwelling = 0u;
                s_ptp_dwell_remaining_ms = 0u;
            }
        }
    }

    if ((s_can_control_active != 0u) &&
        ((s_can_servo_enable_state !=
          (uint8_t)RV_SERVO_STATE_ENABLED) ||
         (Motor_BrakeIsMotionAllowed() == 0u) ||
         (Set_RunMode != RUN_MODE) ||
         (Motor0_stcRunPar.u32ErrorType != 0u)))
    {
        s_can_control_active = 0u;
        Motor_CommandStop();
        g_rv_motor_bridge_status.rejected_not_ready_count++;
    }

    if (s_can_control_active != 0u)
    {
        if (RV_Bridge_ApplyCommand(&command, &parameter) == 0u)
        {
            s_can_control_active = 0u;
            Motor_CommandStop();
            g_rv_motor_bridge_status.unsupported_command_count++;
        }
        else
        {
            g_rv_motor_bridge_status.applied_command_count = command_count;
            g_rv_motor_bridge_status.last_control_mode = (uint8_t)command.mode;
            g_rv_motor_bridge_status.last_control_sub_mode = command.sub_mode;

            if ((command.mode == RV_CTRL_TRIAL_RUN) &&
                (command.sub_mode == (uint8_t)RV_TRIAL_STOP) &&
                (Motor0_stcRunPar.i32SpdRpmLpf <=
                 (int32_t)ui_M0_u16StopNormalDownSpdRpm) &&
                (Motor0_stcRunPar.i32SpdRpmLpf >=
                 -(int32_t)ui_M0_u16StopNormalDownSpdRpm))
            {
                Motor_CommandStop();
                s_can_control_active = 0u;
                g_rv_motor_bridge_status.applied_stop_count++;
            }
            else if ((command.mode == RV_CTRL_POINT_TO_POINT) &&
                     (command.sub_mode == (uint8_t)RV_PTP_STOP))
            {
                s_can_control_active = 0u;
                g_rv_motor_bridge_status.applied_stop_count++;
            }
        }
    }

    RV_Bridge_PublishControlOwner();
    RV_MotorBridge_UpdateFeedback();
}

uint8_t RV_MotorBridge_EthercatControlAllowed(uint8_t operation_enabled)
{
    s_ethercat_operation_enabled = (operation_enabled != 0u) ? 1u : 0u;

    if (s_control_authority != (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT)
    {
        RV_Bridge_PublishControlOwner();
        return 0u;
    }

    if (s_ethercat_operation_enabled != 0u)
    {
        if (s_can_control_active != 0u)
        {
            s_can_control_active = 0u;
            g_rv_motor_bridge_status.can_control_active = 0u;
            Motor_CommandStop();
        }
    }

    RV_Bridge_PublishControlOwner();
    return 1u;
}

void RV_MotorBridge_UpdateCiA402ServoState(uint16_t cia402_state)
{
    /* Values are the CiA402 STATE_* masks from cia402appl.h. */
    switch (cia402_state)
    {
        case 0x0010u: /* STATE_OPERATION_ENABLED */
            s_ethercat_servo_enable_state = (uint8_t)RV_SERVO_STATE_ENABLED;
            break;

        case 0x0004u: /* STATE_READY_TO_SWITCH_ON */
        case 0x0008u: /* STATE_SWITCHED_ON */
            s_ethercat_servo_enable_state = (uint8_t)RV_SERVO_STATE_ENABLING;
            break;

        case 0x0020u: /* STATE_QUICK_STOP_ACTIVE */
        case 0x0040u: /* STATE_FAULT_REACTION_ACTIVE */
            s_ethercat_servo_enable_state = (uint8_t)RV_SERVO_STATE_DISABLING;
            break;

        case 0x0080u: /* STATE_FAULT */
            s_ethercat_servo_enable_state = (uint8_t)RV_SERVO_STATE_FAULT;
            break;

        case 0x0001u: /* STATE_NOT_READY_TO_SWITCH_ON */
        case 0x0002u: /* STATE_SWITCH_ON_DISABLED */
        default:
            s_ethercat_servo_enable_state = (uint8_t)RV_SERVO_STATE_DISABLED;
            break;
    }

    if (s_control_authority == (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT)
    {
        RV_Bridge_PublishControlOwner();
    }
}

uint8_t RV_MotorBridge_CanServoEnableState(void)
{
    return s_can_servo_enable_state;
}

uint8_t RV_MotorBridge_CanControlActive(void)
{
    return s_can_control_active;
}
