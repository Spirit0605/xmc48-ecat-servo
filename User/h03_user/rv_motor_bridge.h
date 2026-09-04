#ifndef RV_MOTOR_BRIDGE_H
#define RV_MOTOR_BRIDGE_H

#include <stdint.h>

/*
 * Protocol-to-motor conversion parameters.
 * Keep protocol parsing out of this file: when the protocol changes, only
 * these conversions and the command mapping below should need adjustment.
 */
#ifndef RV_BRIDGE_POSITION_COUNTS_PER_REV
#define RV_BRIDGE_POSITION_COUNTS_PER_REV   524288.0f
#endif

/* Pulse base used by trial-run speed/acceleration fields. */
#ifndef RV_BRIDGE_TRIAL_PULSES_PER_REV
#define RV_BRIDGE_TRIAL_PULSES_PER_REV      RV_BRIDGE_POSITION_COUNTS_PER_REV
#endif

#ifndef RV_BRIDGE_PTP_ARRIVE_THRESHOLD_POS
#define RV_BRIDGE_PTP_ARRIVE_THRESHOLD_POS  50
#endif

#ifndef RV_BRIDGE_POSITION_DIRECTION
#define RV_BRIDGE_POSITION_DIRECTION        1.0f
#endif

#ifndef RV_BRIDGE_SPEED_DIRECTION
#define RV_BRIDGE_SPEED_DIRECTION           1.0f
#endif

#ifndef RV_BRIDGE_CURRENT_DIRECTION
#define RV_BRIDGE_CURRENT_DIRECTION         1.0f
#endif

/* Current mechanism: motor side to reducer output side is 49:1. */
#ifndef RV_BRIDGE_REDUCTION_RATIO
#define RV_BRIDGE_REDUCTION_RATIO            49.0f
#endif

/* Protocol speed commands are output-side values; motor API uses motor rpm. */
#ifndef RV_BRIDGE_SPEED_COMMAND_MULTIPLIER
#define RV_BRIDGE_SPEED_COMMAND_MULTIPLIER  RV_BRIDGE_REDUCTION_RATIO
#endif

#ifndef RV_BRIDGE_SPEED_FEEDBACK_DIVISOR
#define RV_BRIDGE_SPEED_FEEDBACK_DIVISOR    RV_BRIDGE_REDUCTION_RATIO
#endif

/* Protocol acceleration raw 0..2000 represents 0..20 rad/s^2. */
#ifndef RV_BRIDGE_ACCELERATION_RAW_PER_RAD_S2
#define RV_BRIDGE_ACCELERATION_RAW_PER_RAD_S2  100.0f
#endif

#ifndef RV_BRIDGE_ACCELERATION_COMMAND_MULTIPLIER
#define RV_BRIDGE_ACCELERATION_COMMAND_MULTIPLIER RV_BRIDGE_REDUCTION_RATIO
#endif

/* Current project approximation: reducer-output torque per motor Iq ampere. */
#ifndef RV_BRIDGE_TORQUE_NM_PER_AMP
#define RV_BRIDGE_TORQUE_NM_PER_AMP         5.0f
#endif

typedef struct
{
    uint8_t can_control_active;
    uint8_t ethercat_operation_enabled;
    uint8_t configured_control_authority;
    uint8_t active_control_owner;
    uint8_t servo_enable_state;
    uint8_t last_control_mode;
    uint8_t last_control_sub_mode;
    uint32_t applied_command_count;
    uint32_t applied_stop_count;
    uint32_t applied_zero_count;
    uint32_t applied_pole_alignment_count;
    uint32_t rejected_pole_alignment_count;
    uint32_t rejected_by_authority_count;
    uint32_t rejected_not_ready_count;
    uint32_t unsupported_command_count;
    uint32_t applied_authority_change_count;
    int32_t position_zero_q19;
} RV_MOTOR_BRIDGE_STATUS_T;

extern volatile RV_MOTOR_BRIDGE_STATUS_T g_rv_motor_bridge_status;

/*
 * Internal object-dictionary access helpers. The data buffer must be aligned
 * to uint16_t because the SSC object API operates on mailbox words. Return 0
 * on success or an ABORTIDX_* value from sdoserv.h on failure.
 */
uint8_t RV_MotorBridge_ODRead(uint16_t index,
                              uint8_t subindex,
                              uint16_t *data,
                              uint32_t data_capacity,
                              uint32_t *actual_size);
uint8_t RV_MotorBridge_ODWrite(uint16_t index,
                               uint8_t subindex,
                               uint16_t *data,
                               uint32_t data_size);

/* Read a UINT16 object, write the same value back, then verify it by reading. */
uint8_t RV_MotorBridge_ODTestU16(uint16_t index,
                                 uint8_t subindex,
                                 uint16_t *readback);

void RV_MotorBridge_Init(void);

/*
 * Run from a low-priority deterministic 1 ms task, never from the CAN ISR.
 * It consumes the protocol command, drives the existing motor API and then
 * publishes a coherent feedback snapshot for CAN responses.
 */
void RV_MotorBridge_1msTask(void);

/* Refresh feedback without applying a new command (diagnostics/test helper). */
void RV_MotorBridge_UpdateFeedback(void);

/*
 * Called by the CiA402 control path every control cycle.
 * Return 1 only when EtherCAT is the configured control interface.
 * Disabled/CAN authority returns 0 so CiA402 cannot overwrite Set_*.
 */
uint8_t RV_MotorBridge_EthercatControlAllowed(uint8_t operation_enabled);

/*
 * Map the raw CiA402 state-machine state to the common actual servo status.
 * CiA402 still exposes its full, unmodified 0x6041 StatusWord separately.
 */
void RV_MotorBridge_UpdateCiA402ServoState(uint16_t cia402_state);

/* Internal CAN enable state, used for validating CAN enable requests. */
uint8_t RV_MotorBridge_CanServoEnableState(void);

/* Read-only helper for EtherCAT paths that would otherwise issue a stop. */
uint8_t RV_MotorBridge_CanControlActive(void);


#define RV_SERVO_CONTROL_ENABLE_MASK       0x01u
#define RV_SERVO_CONTROL_FAULT_RESET_MASK  0x80u
#define RV_SERVO_CONTROL_VALID_MASK        0x81u
/* CAN/EtherCAT motion-control authority. Power-on default is EtherCAT. */
typedef enum
{
    RV_CONTROL_AUTHORITY_DISABLED  = 0u,
    RV_CONTROL_AUTHORITY_CAN       = 1u,
    RV_CONTROL_AUTHORITY_ETHERCAT  = 2u
} RV_CONTROL_AUTHORITY_E;

typedef enum
{
    RV_CONTROL_OWNER_NONE      = 0u,
    RV_CONTROL_OWNER_CAN       = 1u,
    RV_CONTROL_OWNER_ETHERCAT  = 2u
} RV_CONTROL_OWNER_E;

/*
 * Unified actual servo-enable status displayed to the host.
 *
 * CAN and CiA402 retain their own enable procedures, but the active control
 * authority maps its procedure into this common state set.  This does not
 * replace the CiA402 StatusWord (0x6041), which remains protocol compliant.
 */
typedef enum
{
    RV_SERVO_STATE_DISABLED   = 0u,
    RV_SERVO_STATE_ENABLING   = 1u,
    RV_SERVO_STATE_ENABLED    = 2u,
    RV_SERVO_STATE_DISABLING  = 3u,
    RV_SERVO_STATE_FAULT      = 4u
} RV_SERVO_STATE_E;

typedef enum
{
    RV_SERVO_REQUEST_DISABLE = 0u,
    RV_SERVO_REQUEST_ENABLE  = 1u
} RV_SERVO_REQUEST_E;

typedef enum
{
    RV_SERVO_RESULT_OK                    = 0u,
    RV_SERVO_RESULT_INVALID_PARAMETER     = 1u,
    RV_SERVO_RESULT_NOT_CAN_AUTHORITY      = 2u,
    RV_SERVO_RESULT_CIA402_ENABLED         = 3u,
    RV_SERVO_RESULT_MOTOR_FAULT            = 4u,
    RV_SERVO_RESULT_BUSY                   = 5u,
    RV_SERVO_RESULT_BRAKE_RELEASING        = 6u,
    RV_SERVO_RESULT_ALIGNMENT_INVALID      = 7u
} RV_SERVO_RESULT_E;

/* 与协议中的 3 bit 电机模式一致。 */
typedef enum
{
    RV_CTRL_MIT             = 0x00,
    RV_CTRL_POSITION        = 0x01,
    RV_CTRL_SPEED           = 0x02,
    RV_CTRL_CURRENT_TORQUE  = 0x03,
    RV_CTRL_TRIAL_RUN       = 0x04,
    RV_CTRL_POINT_TO_POINT  = 0x05,
    RV_CTRL_CONFIG          = 0x06,
    RV_CTRL_QUERY           = 0x07,
    RV_CTRL_STOP            = 0xFF
} RV_CONTROL_MODE_E;

typedef enum
{
    RV_BRAKE_CURRENT        = 0,
    RV_BRAKE_TORQUE         = 1,
    RV_BRAKE_VARIABLE_DAMP  = 2,
    RV_BRAKE_DYNAMIC        = 3,
    RV_BRAKE_REGENERATIVE   = 4
} RV_CURRENT_CTRL_E;

typedef enum
{
    RV_TRIAL_STOP            = 0,
    RV_TRIAL_JOG_FORWARD     = 1,
    RV_TRIAL_JOG_REVERSE     = 2
} RV_TRIAL_RUN_STATUS_E;

typedef enum
{
    RV_PTP_STOP              = 0,
    RV_PTP_TO_POSITION2      = 1,
    RV_PTP_TO_POSITION1      = 2,
    RV_PTP_CONTINUOUS        = 3
} RV_POINT_TO_POINT_STATUS_E;

/* Byte0[4:0] compact error code used by response frames. */
typedef enum
{
    RV_MOTOR_ERR_NONE                = 0,
    RV_MOTOR_ERR_OVER_TEMPERATURE    = 1,
    RV_MOTOR_ERR_OVER_CURRENT        = 2,
    RV_MOTOR_ERR_UNDER_VOLTAGE       = 3,
    RV_MOTOR_ERR_ENCODER             = 4,
    RV_MOTOR_ERR_RESERVED_5          = 5,
    RV_MOTOR_ERR_BRAKE_OVER_VOLTAGE  = 6,
    RV_MOTOR_ERR_DRIVER              = 7
} RV_MOTOR_ERROR_E;

typedef struct
{
    RV_CONTROL_MODE_E mode;
    uint8_t sub_mode;

    float kp;
    float kd;

    float target_position_rad;
    float target_position_deg;
    float target_speed_rad_s;
    float target_speed_rpm;
    float target_current_a;
    float target_torque_nm;

} RV_MOTOR_COMMAND_T;

typedef struct
{
    float position_rad;
    float position_deg;
    float speed_rad_s;
    float speed_rpm;
    float phase_current_a;
    float torque_current_a;
    float torque_nm;
    float power_w;
    float motor_temperature_c;
    float mos_temperature_c;
    uint8_t error_code;
} RV_MOTOR_FEEDBACK_T;

typedef struct
{
    uint16_t acceleration;
    uint16_t linkage_kp;
    uint16_t speed_ki;
    uint16_t feedback_kp;
    uint16_t feedback_kd;

    /* Read-only dynamic parameter indexes 64..70. */
    int32_t monitor_position_actual_pos;
    int32_t monitor_speed_actual_pos_s;
    uint32_t monitor_dc_bus_voltage_mv;
    int32_t monitor_phase_current_ma;
    int32_t monitor_temperature_c;
    /* Index 69: unified CAN/CiA402 actual servo state (RV_SERVO_STATE_E). */
    uint32_t monitor_servo_enable_state;
    uint16_t monitor_ecat_al_state;

    /* Read/write parameter indexes 71..78; values retain protocol units. */
    uint32_t profile_acceleration_pos_s2;
    uint32_t profile_deceleration_pos_s2;
    uint32_t target_speed_pos_s;
    uint16_t acceleration_time_ms;
    uint16_t deceleration_time_ms;
    uint16_t stop_time_ms;
    int32_t target_position1_pos;
    int32_t target_position2_pos;

    /* Read-only diagnostic parameters 79..81. */
    int32_t electrical_angle_offset_q22;
    uint16_t electrical_angle_alignment_state;
    /* Index 81: complete CiA402 object 0x603F Error Code. */
    uint16_t monitor_cia402_error_code;
} RV_MOTOR_PARAMETER_T;

typedef struct
{
    uint16_t motor_id;
    uint8_t communication_mode;
    uint8_t control_authority;
    uint8_t servo_control_flags;
    uint8_t servo_enable_request;
    /* Unified actual servo status; reported by the CAN 0x09/0x85 reply. */
    uint8_t servo_enable_state;

    RV_MOTOR_COMMAND_T command;
    RV_MOTOR_FEEDBACK_T feedback;
    RV_MOTOR_PARAMETER_T parameter;

    uint32_t command_count;
    uint32_t stop_count;
    uint32_t zero_count;
    uint32_t pole_alignment_request_count;
    uint32_t authority_change_count;
    uint32_t servo_enable_request_count;
    uint32_t fault_reset_request_count;
    uint8_t parameter_dirty;
} RV_MOTOR_OBJECT_T;

extern RV_MOTOR_OBJECT_T g_rv_motor;

#endif
