#ifndef RV_CAN_SLAVE_H
#define RV_CAN_SLAVE_H

#include <stdint.h>
#include "define.h"

#define RV_CAN_ID_SETTING            0x7FFu

/* Generic setting-frame command codes used by the CAN servo-enable protocol. */
#define RV_SETTING_SERVO_ENABLE      0x09u
#define RV_QUERY_SERVO_ENABLE        0x85u
#define RV_SERVO_CONTROL_ENABLE_MASK      0x01u
#define RV_SERVO_CONTROL_FAULT_RESET_MASK 0x80u
#define RV_SERVO_CONTROL_VALID_MASK       0x81u
#define RV_CAN_ID_AUTO_CURRENT_1_4   0x1FFu
#define RV_CAN_ID_AUTO_CURRENT_5_8   0x2FFu
#define RV_CAN_ID_AUTO_FEEDBACK_BASE 0x204u

/** @brief RC_Para 请求帧固定部分，目标地址填入 Bit[15:8]。 */
#define RV_CAN_ID_RC_PARA_BASE        0x1C210000UL
/** @brief FB_Para 应答帧固定部分，从机地址填入 Bit[7:0]。 */
#define RV_CAN_ID_FB_PARA_BASE        0x18130000UL
/** @brief 生成指定 8 位从机地址的 RC_Para 请求扩展帧 ID。 */
#define RV_CAN_ID_RC_PARA(address_) \
    (RV_CAN_ID_RC_PARA_BASE | ((uint32_t)((uint8_t)(address_)) << 8))
/** @brief 生成指定 8 位从机地址的 FB_Para 应答扩展帧 ID。 */
#define RV_CAN_ID_FB_PARA(address_) \
    (RV_CAN_ID_FB_PARA_BASE | (uint32_t)((uint8_t)(address_)))

/** @brief RC_Para/FB_Para 协议数据类型编码。 */
typedef enum
{
    RV_CAN_PARA_TYPE_U16 = 2u,
    RV_CAN_PARA_TYPE_S16 = 3u,
    RV_CAN_PARA_TYPE_U32 = 4u,
    RV_CAN_PARA_TYPE_S32 = 5u,
    RV_CAN_PARA_TYPE_F32 = 6u
} RV_CAN_PARA_TYPE_E;

/** @brief RC_Para 的读写操作编码。 */
typedef enum
{
    RV_CAN_PARA_READ  = 0u,
    RV_CAN_PARA_WRITE = 1u,
    RV_CAN_PARA_RESET = 2u
} RV_CAN_PARA_RW_E;

/** @brief FB_Para 的执行状态编码。 */
typedef enum
{
    RV_CAN_PARA_STATUS_OK                    = 0u,
    RV_CAN_PARA_STATUS_NEED_REBOOT           = 1u,
    RV_CAN_PARA_STATUS_INVALID_INDEX         = 2u,
    RV_CAN_PARA_STATUS_INVALID_VALUE         = 3u,
    RV_CAN_PARA_STATUS_TYPE_MISMATCH         = 4u,
    RV_CAN_PARA_STATUS_READ_ONLY             = 5u,
    RV_CAN_PARA_STATUS_STOP_REQUIRED         = 6u,
    RV_CAN_PARA_STATUS_EEPROM_ERROR           = 7u,
    RV_CAN_PARA_STATUS_UNSUPPORTED_OPERATION = 8u,
    RV_CAN_PARA_STATUS_BUSY                  = 9u,
    RV_CAN_PARA_STATUS_INTERNAL_ERROR        = 10u
} RV_CAN_PARA_STATUS_E;

#define RV_HEARTBEAT_TIMEOUT_MS      500u
#define RV_AUTO_FEEDBACK_PERIOD_MS   1u

/* 厂家例程实际使用 KD_MAX=5.0f，虽然注释/协议部分位置写成 50。 */
#define RV_MIT_KP_MIN                0.0f
#define RV_MIT_KP_MAX                500.0f
#define RV_MIT_KD_MIN                0.0f
#define RV_MIT_KD_MAX                5.0f
#define RV_MIT_POS_MIN              -12.5f
#define RV_MIT_POS_MAX               12.5f
#define RV_MIT_SPD_MIN              -18.0f
#define RV_MIT_SPD_MAX               18.0f
#if (MOTOR_TYPE == 1) /* 75 Nm */
#define RV_MIT_TOR_MIN              -75.0f
#define RV_MIT_TOR_MAX               75.0f
#define RV_FBD_CURRENT_MIN           -55.0f
#define RV_FBD_CURRENT_MAX            55.0f
#elif (MOTOR_TYPE == 2) /* 30 Nm */
#define RV_MIT_TOR_MIN              -30.0f
#define RV_MIT_TOR_MAX               30.0f
#define RV_FBD_CURRENT_MIN           -30.0f
#define RV_FBD_CURRENT_MAX            30.0f
#endif

typedef enum
{
    RV_CAN_IGNORED = 0,
    RV_CAN_ACCEPTED,
    RV_CAN_REPLY_READY
} RV_CAN_RESULT_E;

typedef union
{
    uint8_t  can_data_byte[8];
    uint16_t can_data_word[4];
    uint32_t can_data[2];
    uint64_t can_data_long;
} RV_CAN_DATA_U;

typedef struct
{
    uint32_t can_id;          /* 11 位标准 ID 或 29 位扩展 ID。 */
    uint8_t  can_data_length; /* DLC，范围 0~8 */
    RV_CAN_DATA_U data;
} RV_CAN_MSG_T;


void RV_CAN_Slave_Init(uint16_t motor_id);

/*
 * 输入一帧接收报文。
 * 返回 RV_CAN_REPLY_READY 时，tx_message 中有一帧待发送数据。
 */
RV_CAN_RESULT_E RV_CAN_Slave_Process(const RV_CAN_MSG_T *rx_message,
                                    RV_CAN_MSG_T *tx_message);

/*
 * 每 1 ms 调用一次：
 * 1. 实现 500 ms 控制心跳保护；
 * 2. 自动报文模式下按周期构造反馈帧。
 * 返回 1 表示 auto_tx_message 需要发送。
 */
uint8_t RV_CAN_Slave_1msTask(RV_CAN_MSG_T *auto_tx_message);

/* 单独构造自动反馈，便于测试。 */
void RV_CAN_Slave_BuildAutoFeedback(RV_CAN_MSG_T *tx_message);

#define RV_MOTOR_ID_MIN          0x001u
#define RV_MOTOR_ID_MAX          0x7FEu

#define RV_COMM_RESPONSE_MODE     0x02u
#define RV_COMM_AUTO_MODE         0x01u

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

void RV_Motor_Init(uint16_t motor_id);

uint8_t RV_Motor_SetCommunicationMode(uint8_t communication_mode);
uint8_t RV_Motor_SetControlAuthority(uint8_t control_authority);
uint8_t RV_Motor_SetServoControlFlags(uint8_t control_flags);
uint8_t RV_Motor_SetId(uint16_t new_motor_id);
uint8_t RV_Motor_SetZero(void);
uint8_t RV_Motor_RequestPoleAlignment(void);

void RV_Motor_SetMit(float kp, float kd, float position_rad,
                     float speed_rad_s, float torque_nm);
void RV_Motor_SetPosition(float position_deg, float speed_rpm, float current_a);
void RV_Motor_SetSpeed(float speed_rpm, float current_a);
void RV_Motor_SetCurrentTorque(uint8_t control_status, float value);
uint8_t RV_Motor_SetTrialRun(uint8_t control_status);
uint8_t RV_Motor_SetPointToPoint(uint8_t control_status);
void RV_Motor_Stop(void);

uint8_t RV_Motor_SetAcceleration(uint16_t acceleration);
uint8_t RV_Motor_SetObserver(uint16_t linkage_kp, uint16_t speed_ki);
uint8_t RV_Motor_SetFeedbackGain(uint16_t feedback_kp, uint16_t feedback_kd);

/* 仅用于当前无真实电机时的联调。 */
void RV_Motor_TestSetFeedback(float position_deg,
                              float speed_rpm,
                              float phase_current_a,
                              float torque_current_a,
                              float motor_temperature_c,
                              float mos_temperature_c,
                              uint8_t error_code);

#endif
