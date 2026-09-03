#include "h03_user\rv_can_slave.h"
#include "h03_user\rv_motor_bridge.h"
#include "h02_app\Motor_ctrlInit.h"
#include "h02_app\motor_SetRunMode.h"
#include "h02_app\f_funcCode.h"
#include "h03_user\hardware_config.h"
#include "define.h"


#include <string.h>

#define RV_SETTING_SRC_CONTROLLER  0x00u
#define RV_SETTING_SRC_MOTOR       0x01u

#define RV_SETTING_AUTO_MODE       0x01u
#define RV_SETTING_RESPONSE_MODE   0x02u
#define RV_SETTING_ZERO            0x03u
#define RV_SETTING_ID              0x04u
#define RV_SETTING_ID_RESET        0x05u
#define RV_SETTING_CONTROL_AUTHORITY 0x06u
#define RV_SETTING_BRAKE_CONTROL   0x07u
#define RV_SETTING_POLE_ALIGNMENT  0x08u
#define RV_QUERY_COMM_MODE         0x81u
#define RV_QUERY_MOTOR_ID          0x82u
#define RV_QUERY_CONTROL_AUTHORITY 0x83u
#define RV_QUERY_BRAKE_STATUS      0x84u

#define RV_BRAKE_ENGAGE            0x00u
#define RV_BRAKE_RELEASE           0x01u

#define RV_BRAKE_RESULT_OK                 0x00u
#define RV_BRAKE_RESULT_INVALID_PARAMETER  0x01u
#define RV_BRAKE_RESULT_ETHERCAT_OWNER     0x02u
#define RV_BRAKE_RESULT_MOTOR_NOT_STOPPED  0x03u
#define RV_BRAKE_RESULT_CIA402_ENABLED     0x04u
#define RV_BRAKE_RESULT_SAFETY_REJECTED    0x05u

#define RV_ALIGN_ACTION_START                0x01u
#define RV_ALIGN_RESULT_OK                   0x00u
#define RV_ALIGN_RESULT_INVALID_PARAMETER    0x01u
#define RV_ALIGN_RESULT_ETHERCAT_OWNER       0x02u
#define RV_ALIGN_RESULT_MOTOR_NOT_STOPPED    0x03u
#define RV_ALIGN_RESULT_CIA402_ENABLED       0x04u
#define RV_ALIGN_RESULT_SAFETY_REJECTED      0x05u
#define RV_ALIGN_RESULT_BRAKE_ENGAGED        0x06u
#define RV_ALIGN_RESULT_BUSY                 0x07u

#define RV_CONFIG_ACCELERATION     0x01u
#define RV_CONFIG_OBSERVER         0x02u
#define RV_CONFIG_FEEDBACK_GAIN    0x03u
/** 功能码数据库写入测试命令。 */
#define RV_CONFIG_FUNCCODE_WRITE   0x60u

#define RV_QUERY_POSITION          0x01u
#define RV_QUERY_SPEED             0x02u
#define RV_QUERY_CURRENT           0x03u
#define RV_QUERY_POWER             0x04u
#define RV_QUERY_ACCELERATION      0x05u
#define RV_QUERY_LINKAGE_KP        0x06u
#define RV_QUERY_SPEED_KI          0x07u
#define RV_QUERY_FEEDBACK_KP       0x08u
#define RV_QUERY_FEEDBACK_KD       0x09u
/** 读取功能码参数当前值，Byte2=group，Byte3=grade。 */
#define RV_QUERY_FUNCCODE_VALUE    0x60u
/** 读取功能码完整属性字，Byte2=group，Byte3=grade。 */
#define RV_QUERY_FUNCCODE_ATTRIBUTE 0x61u

#define RV_MONITOR_POSITION_ACTUAL 0x40u
#define RV_MONITOR_SPEED_ACTUAL    0x41u
#define RV_MONITOR_DC_BUS_VOLTAGE  0x42u
#define RV_MONITOR_PHASE_CURRENT   0x43u
#define RV_MONITOR_TEMPERATURE     0x44u
#define RV_MONITOR_SERVO_STATE     0x45u
#define RV_MONITOR_ECAT_STATE      0x46u

#define RV_PARAMETER_ACCELERATION  0x47u
#define RV_PARAMETER_DECELERATION  0x48u
#define RV_PARAMETER_TARGET_SPEED  0x49u
#define RV_PARAMETER_ACCEL_TIME    0x4Au
#define RV_PARAMETER_DECEL_TIME    0x4Bu
#define RV_PARAMETER_STOP_TIME     0x4Cu
#define RV_PARAMETER_TARGET_POS1   0x4Du
#define RV_PARAMETER_TARGET_POS2   0x4Eu
#define RV_PARAMETER_ELEC_OFFSET   0x4Fu
#define RV_MONITOR_ELEC_ALIGN_STATE 0x50u
#define RV_MONITOR_CIA402_ERROR_CODE 0x51u

#define RV_ACK_NONE                0u
#define RV_ACK_TYPE_1              1u
#define RV_ACK_TYPE_2              2u
#define RV_ACK_TYPE_3              3u

static uint16_t s_heartbeat_ms;
static uint16_t s_auto_feedback_ms;
static uint8_t s_control_active;

typedef union
{
    float f32;
    uint32_t u32;
    uint8_t byte[4];
} RV_FLOAT_U;

static uint16_t RV_ReadU16BE(const uint8_t *data)
{
    return (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
}

static int16_t RV_ReadI16BE(const uint8_t *data)
{
    return (int16_t)RV_ReadU16BE(data);
}

/** @brief 按 RC_Para 协议的小端顺序读取 16 位原始值。 */
static uint16_t RV_ReadU16LE(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
}

static uint32_t RV_ReadU32BE(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24) |
           ((uint32_t)data[1] << 16) |
           ((uint32_t)data[2] << 8) |
           (uint32_t)data[3];
}

static int32_t RV_ReadI32BE(const uint8_t *data)
{
    uint32_t value = RV_ReadU32BE(data);

    if (value <= 0x7FFFFFFFu)
    {
        return (int32_t)value;
    }
    return -1 - (int32_t)(0xFFFFFFFFu - value);
}

/** @brief 按 RC_Para 协议的小端顺序读取 32 位原始值。 */
static uint32_t RV_ReadU32LE(const uint8_t *data)
{
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) |
           ((uint32_t)data[3] << 24);
}

static void RV_WriteU16BE(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)(value >> 8);
    data[1] = (uint8_t)value;
}

/** @brief 按 FB_Para 协议的小端顺序写入 16 位原始值。 */
static void RV_WriteU16LE(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
}

static void RV_WriteU32BE(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)(value >> 24);
    data[1] = (uint8_t)(value >> 16);
    data[2] = (uint8_t)(value >> 8);
    data[3] = (uint8_t)value;
}

/** @brief 按 FB_Para 协议的小端顺序写入 32 位原始值。 */
static void RV_WriteU32LE(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
    data[2] = (uint8_t)(value >> 16);
    data[3] = (uint8_t)(value >> 24);
}

static float RV_ReadFloatBE(const uint8_t *data)
{
    RV_FLOAT_U value;

    value.byte[3] = data[0];
    value.byte[2] = data[1];
    value.byte[1] = data[2];
    value.byte[0] = data[3];
    return value.f32;
}

static void RV_WriteFloatBE(uint8_t *data, float input)
{
    RV_FLOAT_U value;

    value.f32 = input;
    data[0] = value.byte[3];
    data[1] = value.byte[2];
    data[2] = value.byte[1];
    data[3] = value.byte[0];
}

uint32_t RV_FloatToUint(float value, float min_value, float max_value, uint8_t bits);
float RV_UintToFloat(uint32_t value, float min_value, float max_value, uint8_t bits);
float RV_LimitFloat(float value, float min_value, float max_value);
int32_t RV_LimitInt32(int32_t value, int32_t min_value, int32_t max_value);


static uint8_t RV_EncodeTemperature(float temperature_c)
{
    int32_t raw = (int32_t)(temperature_c * 2.0f + 50.0f + 0.5f);
    return (uint8_t)RV_LimitInt32(raw, 0, 255);
}

static int16_t RV_ScaleToI16(float value, float scale)
{
    int32_t raw;

    if (value >= 0.0f)
    {
        raw = (int32_t)(value * scale + 0.5f);
    }
    else
    {
        raw = (int32_t)(value * scale - 0.5f);
    }

    return (int16_t)RV_LimitInt32(raw, -32768, 32767);
}

static void RV_ClearTx(RV_CAN_MSG_T *tx_message)
{
    tx_message->can_id = 0u;
    tx_message->can_data_length = 0u;
    memset(tx_message->data.can_data_byte, 0, sizeof(tx_message->data.can_data_byte));
}

/** @brief 将功能码内部类型换算为 RC_Para/FB_Para 类型编码。 */
static uint8_t RV_FuncCodeTypeToParaType(FC_DATA_TYPE type,
                                         uint8_t *para_type)
{
    if (para_type == NULL)
    {
        return 0u;
    }

    switch (type)
    {
        case FC_TYPE_U16:
            *para_type = (uint8_t)RV_CAN_PARA_TYPE_U16;
            break;
        case FC_TYPE_S16:
            *para_type = (uint8_t)RV_CAN_PARA_TYPE_S16;
            break;
        case FC_TYPE_U32:
            *para_type = (uint8_t)RV_CAN_PARA_TYPE_U32;
            break;
        case FC_TYPE_S32:
            *para_type = (uint8_t)RV_CAN_PARA_TYPE_S32;
            break;
        case FC_TYPE_F32:
            *para_type = (uint8_t)RV_CAN_PARA_TYPE_F32;
            break;
        default:
            return 0u;
    }

    return 1u;
}

/** @brief 把协议中的 32 位原始位模式转换为功能码值。 */
static uint8_t RV_ParaRawToFuncCodeValue(FC_DATA_TYPE type,
                                         uint32_t raw,
                                         FC_VALUE *value)
{
    RV_FLOAT_U float_value;
    uint16_t raw_u16;

    if (value == NULL)
    {
        return 0u;
    }

    switch (type)
    {
        case FC_TYPE_U16:
            value->u16 = (uint16_t)raw;
            break;

        case FC_TYPE_S16:
            raw_u16 = (uint16_t)raw;
            if (raw_u16 <= 0x7FFFu)
            {
                value->s16 = (int16_t)raw_u16;
            }
            else
            {
                value->s16 = (int16_t)(-1 - (int16_t)(0xFFFFu - raw_u16));
            }
            break;

        case FC_TYPE_U32:
            value->u32 = raw;
            break;

        case FC_TYPE_S32:
            if (raw <= 0x7FFFFFFFu)
            {
                value->s32 = (int32_t)raw;
            }
            else
            {
                value->s32 = -1 - (int32_t)(0xFFFFFFFFu - raw);
            }
            break;

        case FC_TYPE_F32:
            float_value.u32 = raw;
            value->f32 = float_value.f32;
            break;

        default:
            return 0u;
    }

    return 1u;
}

/** @brief 把功能码值转换为 FB_Para 的 32 位原始位模式。 */
static uint8_t RV_FuncCodeValueToParaRaw(FC_DATA_TYPE type,
                                         const FC_VALUE *value,
                                         uint32_t *raw)
{
    RV_FLOAT_U float_value;

    if ((value == NULL) || (raw == NULL))
    {
        return 0u;
    }

    switch (type)
    {
        case FC_TYPE_U16:
            *raw = (uint32_t)value->u16;
            break;
        case FC_TYPE_S16:
            *raw = (uint32_t)(uint16_t)value->s16;
            break;
        case FC_TYPE_U32:
            *raw = value->u32;
            break;
        case FC_TYPE_S32:
            *raw = (uint32_t)value->s32;
            break;
        case FC_TYPE_F32:
            float_value.f32 = value->f32;
            *raw = float_value.u32;
            break;
        default:
            return 0u;
    }

    return 1u;
}

/** @brief 将功能码 API 返回值映射为 FB_Para 状态码。 */
static uint8_t RV_FuncCodeResultToParaStatus(int16_t result)
{
    switch (result)
    {
        case FC_OK:
            return (uint8_t)RV_CAN_PARA_STATUS_OK;
        case FC_ERR_RANGE:
            return (uint8_t)RV_CAN_PARA_STATUS_INVALID_VALUE;
        case FC_ERR_READ_ONLY:
            return (uint8_t)RV_CAN_PARA_STATUS_READ_ONLY;
        case FC_ERR_STATE:
            return (uint8_t)RV_CAN_PARA_STATUS_STOP_REQUIRED;
        case FC_ERR_EFFECT_TIMING:
            return (uint8_t)RV_CAN_PARA_STATUS_NEED_REBOOT;
        case FC_ERR_ARGUMENT:
            return (uint8_t)RV_CAN_PARA_STATUS_INVALID_INDEX;
        case FC_ERR_TYPE:
        default:
            return (uint8_t)RV_CAN_PARA_STATUS_INTERNAL_ERROR;
    }
}

/** @brief 构造固定 8 字节的 FB_Para 扩展帧。 */
static void RV_BuildParaResponse(RV_CAN_MSG_T *tx_message,
                                 uint16_t index,
                                 uint8_t status,
                                 uint8_t para_type,
                                 uint32_t raw)
{
    uint8_t *data;

    RV_ClearTx(tx_message);
    tx_message->can_id = RV_CAN_ID_FB_PARA((uint8_t)g_rv_motor.motor_id);
    tx_message->can_data_length = 8u;
    data = tx_message->data.can_data_byte;

    RV_WriteU16LE(&data[0], index);
    data[2] = 0u;
    data[3] = (uint8_t)((status & 0x0Fu) | ((para_type & 0x0Fu) << 4));
    RV_WriteU32LE(&data[4], raw);
}

/**
 * @brief 处理 can-tools.sym 定义的 RC_Para 参数读写协议。
 *
 * 请求和应答均使用 29 位扩展帧及 8 字节小端数据。Index 高字节为 group，
 * 低字节为 grade；支持读取、写入和恢复默认值。当前未实现 EEPROM，因而
 * Save_to_EEPROM=1 时返回 RV_CAN_PARA_STATUS_UNSUPPORTED_OPERATION。
 */
static RV_CAN_RESULT_E RV_ProcessPara(const RV_CAN_MSG_T *rx_message,
                                      RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    const FC_ITEM *item;
    FC_VALUE value;
    FC_ID id;
    uint16_t index = 0u;
    uint32_t raw = 0u;
    uint8_t requested_type = 0u;
    uint8_t actual_type = 0u;
    uint8_t operation = 3u;
    uint8_t save_to_eeprom = 0u;
    uint8_t status = (uint8_t)RV_CAN_PARA_STATUS_UNSUPPORTED_OPERATION;
    int16_t result;

    if (rx_message->can_data_length >= 2u)
    {
        index = RV_ReadU16LE(&data[0]);
    }
    if (rx_message->can_data_length >= 4u)
    {
        requested_type = (uint8_t)(data[3] & 0x0Fu);
        operation = (uint8_t)((data[3] >> 5) & 0x03u);
        save_to_eeprom = (uint8_t)(data[3] >> 7);
    }

    if (rx_message->can_data_length != 8u)
    {
        RV_BuildParaResponse(tx_message, index, status, requested_type, raw);
        return RV_CAN_REPLY_READY;
    }

    if ((data[2] != 0u) || ((data[3] & 0x10u) != 0u) ||
        (operation > (uint8_t)RV_CAN_PARA_RESET))
    {
        RV_BuildParaResponse(tx_message, index, status, requested_type, raw);
        return RV_CAN_REPLY_READY;
    }

    if (Fc_FindId((uint16_t)(index >> 8),
                  (uint16_t)(index & 0x00FFu), &id) != FC_OK)
    {
        status = (uint8_t)RV_CAN_PARA_STATUS_INVALID_INDEX;
        RV_BuildParaResponse(tx_message, index, status, requested_type, raw);
        return RV_CAN_REPLY_READY;
    }

    item = Fc_GetItem(id);
    if ((item == NULL) ||
        (RV_FuncCodeTypeToParaType(item->type, &actual_type) == 0u))
    {
        status = (uint8_t)RV_CAN_PARA_STATUS_INTERNAL_ERROR;
        RV_BuildParaResponse(tx_message, index, status, requested_type, raw);
        return RV_CAN_REPLY_READY;
    }

    /* 已知参数的应答始终携带数据库中的真实类型和当前值。 */
    result = Fc_Read(id, &value);
    if ((result != FC_OK) ||
        (RV_FuncCodeValueToParaRaw(item->type, &value, &raw) == 0u))
    {
        status = (uint8_t)RV_CAN_PARA_STATUS_INTERNAL_ERROR;
        RV_BuildParaResponse(tx_message, index, status, actual_type, raw);
        return RV_CAN_REPLY_READY;
    }

    if (requested_type != actual_type)
    {
        status = (uint8_t)RV_CAN_PARA_STATUS_TYPE_MISMATCH;
    }
    else if (save_to_eeprom != 0u)
    {
        status = (uint8_t)RV_CAN_PARA_STATUS_UNSUPPORTED_OPERATION;
    }
    else if (operation == (uint8_t)RV_CAN_PARA_READ)
    {
        status = (uint8_t)RV_CAN_PARA_STATUS_OK;
    }
    else
    {
        result = Fc_CheckWriteAccess(
            id, (Motor0_stcRunPar.u8Status == MOTOR_STOP) ? 0u : 1u);
        status = RV_FuncCodeResultToParaStatus(result);

        if (result == FC_OK)
        {
            if (operation == (uint8_t)RV_CAN_PARA_WRITE)
            {
                if (RV_ParaRawToFuncCodeValue(item->type,
                                              RV_ReadU32LE(&data[4]),
                                              &value) == 0u)
                {
                    status = (uint8_t)RV_CAN_PARA_STATUS_INTERNAL_ERROR;
                }
                else
                {
                    status = RV_FuncCodeResultToParaStatus(Fc_Write(id, &value));
                }
            }
            else
            {
                status = RV_FuncCodeResultToParaStatus(Fc_Reset(id));
            }
        }
    }

    /* 写入或复位成功后回读；错误应答返回未被修改的当前值。 */
    if ((Fc_Read(id, &value) != FC_OK) ||
        (RV_FuncCodeValueToParaRaw(item->type, &value, &raw) == 0u))
    {
        status = (uint8_t)RV_CAN_PARA_STATUS_INTERNAL_ERROR;
        raw = 0u;
    }

    RV_BuildParaResponse(tx_message, index, status, actual_type, raw);
    return RV_CAN_REPLY_READY;
}

static uint8_t RV_TargetIdMatched(const uint8_t *data)
{
    return (RV_ReadU16BE(data) == g_rv_motor.motor_id) ? 1u : 0u;
}

static void RV_BuildSettingReply(RV_CAN_MSG_T *tx_message,
                                 uint16_t motor_id,
                                 uint8_t result)
{
    RV_ClearTx(tx_message);
    tx_message->can_id = RV_CAN_ID_SETTING;
    tx_message->can_data_length = 4u;
    RV_WriteU16BE(&tx_message->data.can_data_byte[0], motor_id);
    tx_message->data.can_data_byte[2] = RV_SETTING_SRC_MOTOR;
    tx_message->data.can_data_byte[3] = result;
}

/*
 * 0x07 is intentionally not encoded with RV_BuildSettingReply(): its protocol
 * defines a six-byte reply containing both the current brake command and the
 * execution result.
 */
static void RV_BuildBrakeSettingReply(RV_CAN_MSG_T *tx_message,
                                      uint16_t motor_id,
                                      uint8_t brake_state,
                                      uint8_t result)
{
    RV_ClearTx(tx_message);
    tx_message->can_id = RV_CAN_ID_SETTING;
    tx_message->can_data_length = 6u;
    RV_WriteU16BE(&tx_message->data.can_data_byte[0], motor_id);
    tx_message->data.can_data_byte[2] = RV_SETTING_SRC_MOTOR;
    tx_message->data.can_data_byte[3] = RV_SETTING_BRAKE_CONTROL;
    tx_message->data.can_data_byte[4] = brake_state;
    tx_message->data.can_data_byte[5] = result;
}

/* 0x84 query response: Byte3 is the brake output command state. */
static void RV_BuildBrakeQueryReply(RV_CAN_MSG_T *tx_message,
                                    uint16_t motor_id,
                                    uint8_t brake_state)
{
    RV_ClearTx(tx_message);
    tx_message->can_id = RV_CAN_ID_SETTING;
    tx_message->can_data_length = 4u;
    RV_WriteU16BE(&tx_message->data.can_data_byte[0], motor_id);
    tx_message->data.can_data_byte[2] = RV_SETTING_SRC_MOTOR;
    tx_message->data.can_data_byte[3] = brake_state;
}

/* 0x08 reply: current alignment state plus request acceptance result. */
static void RV_BuildPoleAlignmentReply(RV_CAN_MSG_T *tx_message,
                                       uint16_t motor_id,
                                       uint8_t align_state,
                                       uint8_t result)
{
    RV_ClearTx(tx_message);
    tx_message->can_id = RV_CAN_ID_SETTING;
    tx_message->can_data_length = 6u;
    RV_WriteU16BE(&tx_message->data.can_data_byte[0], motor_id);
    tx_message->data.can_data_byte[2] = RV_SETTING_SRC_MOTOR;
    tx_message->data.can_data_byte[3] = RV_SETTING_POLE_ALIGNMENT;
    tx_message->data.can_data_byte[4] = align_state;
    tx_message->data.can_data_byte[5] = result;
}

/* 0x09/0x85 reply: requested value, actual state and acceptance result. */
static void RV_BuildServoEnableReply(RV_CAN_MSG_T *tx_message,
                                     uint16_t motor_id,
                                     uint8_t request,
                                     uint8_t state,
                                     uint8_t result)
{
    RV_ClearTx(tx_message);
    tx_message->can_id = RV_CAN_ID_SETTING;
    tx_message->can_data_length = 7u;
    RV_WriteU16BE(&tx_message->data.can_data_byte[0], motor_id);
    tx_message->data.can_data_byte[2] = RV_SETTING_SRC_MOTOR;
    tx_message->data.can_data_byte[3] = RV_SETTING_SERVO_ENABLE;
    tx_message->data.can_data_byte[4] = request;
    tx_message->data.can_data_byte[5] = state;
    tx_message->data.can_data_byte[6] = result;
}

/*
 * The protocol layer uses the existing raw brake request (sBrakeCtrl).  The
 * future brake manager may replace this write with a queued request without
 * changing CAN frame semantics.
 */
static uint8_t RV_GetBrakeRejectReason(uint8_t requested_state)
{
    if (requested_state > RV_BRAKE_RELEASE)
    {
        return RV_BRAKE_RESULT_INVALID_PARAMETER;
    }

    if (g_rv_motor.control_authority ==
        (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT)
    {
        return RV_BRAKE_RESULT_ETHERCAT_OWNER;
    }

    /* Authority 0 is defined as no interface may control the motor. */
    if (g_rv_motor.control_authority !=
        (uint8_t)RV_CONTROL_AUTHORITY_CAN)
    {
        return RV_BRAKE_RESULT_SAFETY_REJECTED;
    }

    if (g_rv_motor_bridge_status.ethercat_operation_enabled != 0u)
    {
        return RV_BRAKE_RESULT_CIA402_ENABLED;
    }

    /* Lock requests are accepted while rotating; the brake manager performs
       stop -> low-speed engage -> hold-delay instead of applying it directly. */
    if (requested_state == RV_BRAKE_ENGAGE)
    {
        return RV_BRAKE_RESULT_OK;
    }

    if (Motor0_stcRunPar.u8Status != MOTOR_STOP)
    {
        return RV_BRAKE_RESULT_MOTOR_NOT_STOPPED;
    }

    if (Motor0_stcRunPar.u32ErrorType != ERROR_NONE)
    {
        return RV_BRAKE_RESULT_SAFETY_REJECTED;
    }

    return RV_BRAKE_RESULT_OK;
}

static uint8_t RV_GetPoleAlignmentRejectReason(uint8_t action)
{
    if (action != RV_ALIGN_ACTION_START)
    {
        return RV_ALIGN_RESULT_INVALID_PARAMETER;
    }
    if (g_rv_motor.control_authority ==
        (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT)
    {
        return RV_ALIGN_RESULT_ETHERCAT_OWNER;
    }
    if (g_rv_motor.control_authority !=
        (uint8_t)RV_CONTROL_AUTHORITY_CAN)
    {
        return RV_ALIGN_RESULT_SAFETY_REJECTED;
    }
    if (Motor0_stcRunPar.u8Status != MOTOR_STOP)
    {
        return RV_ALIGN_RESULT_MOTOR_NOT_STOPPED;
    }
    if (g_rv_motor_bridge_status.ethercat_operation_enabled != 0u)
    {
        return RV_ALIGN_RESULT_CIA402_ENABLED;
    }
    if (Motor0_stcRunPar.u32ErrorType != ERROR_NONE)
    {
        return RV_ALIGN_RESULT_SAFETY_REJECTED;
    }
    if (sBrakeCtrl == 0u)
    {
        return RV_ALIGN_RESULT_BRAKE_ENGAGED;
    }
    if ((Set_RunMode != RUN_MODE) ||
        (Motor0_u8ElecAlignState == MOTOR_ELEC_ALIGN_REQUESTED) ||
        (Motor0_u8ElecAlignState == MOTOR_ELEC_ALIGN_RUNNING))
    {
        return RV_ALIGN_RESULT_BUSY;
    }

    return RV_ALIGN_RESULT_OK;
}

static void RV_BuildResponseType1(RV_CAN_MSG_T *tx_message)
{
    uint32_t position;
    uint32_t speed;
    uint32_t current;
    uint8_t *data = tx_message->data.can_data_byte;

    position = RV_FloatToUint(g_rv_motor.feedback.position_rad,
                              RV_MIT_POS_MIN, RV_MIT_POS_MAX, 16u);
    speed = RV_FloatToUint(g_rv_motor.feedback.speed_rad_s,
                           RV_MIT_SPD_MIN, RV_MIT_SPD_MAX, 12u);
    current = RV_FloatToUint(g_rv_motor.feedback.phase_current_a,
                             RV_FBD_CURRENT_MIN, RV_FBD_CURRENT_MAX, 12u);

    RV_ClearTx(tx_message);
    tx_message->can_id = g_rv_motor.motor_id;
    tx_message->can_data_length = 8u;

    /*
     * Byte0: type[7:5] + error[4:0]
     * Byte1..2: output position uint16
     * Byte3 + Byte4[7:4]: output speed uint12
     * Byte4[3:0] + Byte5: phase current uint12
     * Byte6: motor temperature; Byte7: MOS temperature
     */
    data[0] = (uint8_t)((1u << 5) | (g_rv_motor.feedback.error_code & 0x1Fu));
    data[1] = (uint8_t)(position >> 8);
    data[2] = (uint8_t)position;
    data[3] = (uint8_t)(speed >> 4);
    data[4] = (uint8_t)(((speed & 0x0Fu) << 4) | (current >> 8));
    data[5] = (uint8_t)current;
    data[6] = RV_EncodeTemperature(g_rv_motor.feedback.motor_temperature_c);
    data[7] = RV_EncodeTemperature(g_rv_motor.feedback.mos_temperature_c);
}

static void RV_BuildResponseType2(RV_CAN_MSG_T *tx_message)
{
    int16_t current_raw = RV_ScaleToI16(g_rv_motor.feedback.phase_current_a, 100.0f);
    uint8_t *data = tx_message->data.can_data_byte;

    RV_ClearTx(tx_message);
    tx_message->can_id = g_rv_motor.motor_id;
    tx_message->can_data_length = 8u;

    data[0] = (uint8_t)((2u << 5) | (g_rv_motor.feedback.error_code & 0x1Fu));
    RV_WriteFloatBE(&data[1], g_rv_motor.feedback.position_deg);
    RV_WriteU16BE(&data[5], (uint16_t)current_raw);
    data[7] = RV_EncodeTemperature(g_rv_motor.feedback.motor_temperature_c);
}

static void RV_BuildResponseType3(RV_CAN_MSG_T *tx_message)
{
    int16_t current_raw = RV_ScaleToI16(g_rv_motor.feedback.phase_current_a, 100.0f);
    uint8_t *data = tx_message->data.can_data_byte;

    RV_ClearTx(tx_message);
    tx_message->can_id = g_rv_motor.motor_id;
    tx_message->can_data_length = 8u;

    data[0] = (uint8_t)((3u << 5) | (g_rv_motor.feedback.error_code & 0x1Fu));
    RV_WriteFloatBE(&data[1], g_rv_motor.feedback.speed_rpm);
    RV_WriteU16BE(&data[5], (uint16_t)current_raw);
    data[7] = RV_EncodeTemperature(g_rv_motor.feedback.motor_temperature_c);
}

static void RV_BuildResponseType4(RV_CAN_MSG_T *tx_message,
                                  uint8_t config_code,
                                  uint8_t status)
{
    uint8_t *data = tx_message->data.can_data_byte;

    RV_ClearTx(tx_message);
    tx_message->can_id = g_rv_motor.motor_id;
    tx_message->can_data_length = 3u;

    data[0] = (uint8_t)((4u << 5) | (g_rv_motor.feedback.error_code & 0x1Fu));
    data[1] = config_code;
    data[2] = status;
}

static uint8_t RV_BuildResponseType5(RV_CAN_MSG_T *tx_message, uint8_t query_code)
{
    uint8_t *data = tx_message->data.can_data_byte;
    uint16_t value_u16 = 0u;
    uint32_t value_u32 = 0u;
    float value_f32 = 0.0f;

    RV_ClearTx(tx_message);
    tx_message->can_id = g_rv_motor.motor_id;
    data[0] = (uint8_t)((5u << 5) | (g_rv_motor.feedback.error_code & 0x1Fu));
    data[1] = query_code;

    switch (query_code)
    {
        case RV_QUERY_POSITION:
            value_f32 = g_rv_motor.feedback.position_deg;
            break;

        case RV_QUERY_SPEED:
            value_f32 = g_rv_motor.feedback.speed_rpm;
            break;

        case RV_QUERY_CURRENT:
            value_f32 = g_rv_motor.feedback.phase_current_a;
            break;

        case RV_QUERY_POWER:
            value_f32 = g_rv_motor.feedback.power_w;
            break;

        case RV_QUERY_ACCELERATION:
            value_u16 = g_rv_motor.parameter.acceleration;
            break;

        case RV_QUERY_LINKAGE_KP:
            value_u16 = g_rv_motor.parameter.linkage_kp;
            break;

        case RV_QUERY_SPEED_KI:
            value_u16 = g_rv_motor.parameter.speed_ki;
            break;

        case RV_QUERY_FEEDBACK_KP:
            value_u16 = g_rv_motor.parameter.feedback_kp;
            break;

        case RV_QUERY_FEEDBACK_KD:
            value_u16 = g_rv_motor.parameter.feedback_kd;
            break;

        case RV_MONITOR_POSITION_ACTUAL:
            value_u32 = (uint32_t)g_rv_motor.parameter.monitor_position_actual_pos;
            break;

        case RV_MONITOR_SPEED_ACTUAL:
            value_u32 = (uint32_t)g_rv_motor.parameter.monitor_speed_actual_pos_s;
            break;

        case RV_MONITOR_DC_BUS_VOLTAGE:
            value_u32 = g_rv_motor.parameter.monitor_dc_bus_voltage_mv;
            break;

        case RV_MONITOR_PHASE_CURRENT:
            value_u32 = (uint32_t)g_rv_motor.parameter.monitor_phase_current_ma;
            break;

        case RV_MONITOR_TEMPERATURE:
            value_u32 = (uint32_t)g_rv_motor.parameter.monitor_temperature_c;
            break;

        case RV_MONITOR_SERVO_STATE:
            value_u32 = g_rv_motor.parameter.monitor_servo_enable_state;
            break;

        case RV_MONITOR_ECAT_STATE:
            value_u16 = g_rv_motor.parameter.monitor_ecat_al_state;
            break;

        case RV_PARAMETER_ACCELERATION:
            value_u32 = g_rv_motor.parameter.profile_acceleration_pos_s2;
            break;

        case RV_PARAMETER_DECELERATION:
            value_u32 = g_rv_motor.parameter.profile_deceleration_pos_s2;
            break;

        case RV_PARAMETER_TARGET_SPEED:
            value_u32 = g_rv_motor.parameter.target_speed_pos_s;
            break;

        case RV_PARAMETER_ACCEL_TIME:
            value_u16 = g_rv_motor.parameter.acceleration_time_ms;
            break;

        case RV_PARAMETER_DECEL_TIME:
            value_u16 = g_rv_motor.parameter.deceleration_time_ms;
            break;

        case RV_PARAMETER_STOP_TIME:
            value_u16 = g_rv_motor.parameter.stop_time_ms;
            uint32_t size;
            RV_MotorBridge_ODRead(0x2014, 0x00,
                      (uint16_t *)&value_u16,
                      sizeof(value_u16),
                      &size);
            break;

        case RV_PARAMETER_TARGET_POS1:
            value_u32 = (uint32_t)g_rv_motor.parameter.target_position1_pos;
            break;

        case RV_PARAMETER_TARGET_POS2:
            value_u32 = (uint32_t)g_rv_motor.parameter.target_position2_pos;
            break;

        case RV_PARAMETER_ELEC_OFFSET:
            value_u32 = (uint32_t)g_rv_motor.parameter.electrical_angle_offset_q22;
            break;

        case RV_MONITOR_ELEC_ALIGN_STATE:
            value_u16 = g_rv_motor.parameter.electrical_angle_alignment_state;
            break;

        case RV_MONITOR_CIA402_ERROR_CODE:
            value_u16 = g_rv_motor.parameter.monitor_cia402_error_code;
            break;

        default:
            return 0u;
    }

    if (query_code <= RV_QUERY_POWER)
    {
        tx_message->can_data_length = 6u;
        RV_WriteFloatBE(&data[2], value_f32);
    }
    else if ((query_code <= RV_QUERY_FEEDBACK_KD) ||
             (query_code == RV_MONITOR_ECAT_STATE) ||
             (query_code == RV_MONITOR_ELEC_ALIGN_STATE) ||
             (query_code == RV_MONITOR_CIA402_ERROR_CODE) ||
             ((query_code >= RV_PARAMETER_ACCEL_TIME) &&
              (query_code <= RV_PARAMETER_STOP_TIME)))
    {
        tx_message->can_data_length = 4u;
        RV_WriteU16BE(&data[2], value_u16);
    }
    else
    {
        tx_message->can_data_length = 6u;
        RV_WriteU32BE(&data[2], value_u32);
    }

    return 1u;
}

/**
 * @brief 构造功能码参数值查询应答。
 *
 * 应答 Byte0 为类型 5，Byte1 为 0x60，Byte2 为 group，Byte3 为 grade，
 * Byte4 开始为大端参数值。16 位值的 DLC 为 6，32 位值的 DLC 为 8。
 */
static uint8_t RV_BuildFuncCodeValueResponse(RV_CAN_MSG_T *tx_message,
                                              uint8_t group,
                                              uint8_t grade)
{
    uint8_t *data = tx_message->data.can_data_byte;
    const FC_ITEM *item;
    FC_VALUE value;
    FC_ID id;

    if ((Fc_FindId((uint16_t)group, (uint16_t)grade, &id) != FC_OK) ||
        (Fc_Read(id, &value) != FC_OK))
    {
        return 0u;
    }

    item = Fc_GetItem(id);
    if (item == NULL)
    {
        return 0u;
    }

    RV_ClearTx(tx_message);
    tx_message->can_id = g_rv_motor.motor_id;
    data[0] = (uint8_t)((5u << 5) |
                        (g_rv_motor.feedback.error_code & 0x1Fu));
    data[1] = RV_QUERY_FUNCCODE_VALUE;
    data[2] = group;
    data[3] = grade;

    switch (item->type)
    {
        case FC_TYPE_U16:
            RV_WriteU16BE(&data[4], value.u16);
            tx_message->can_data_length = 6u;
            break;

        case FC_TYPE_S16:
            RV_WriteU16BE(&data[4], (uint16_t)value.s16);
            tx_message->can_data_length = 6u;
            break;

        case FC_TYPE_U32:
            RV_WriteU32BE(&data[4], value.u32);
            tx_message->can_data_length = 8u;
            break;

        case FC_TYPE_S32:
            RV_WriteU32BE(&data[4], (uint32_t)value.s32);
            tx_message->can_data_length = 8u;
            break;

        case FC_TYPE_F32:
            RV_WriteFloatBE(&data[4], value.f32);
            tx_message->can_data_length = 8u;
            break;

        default:
            return 0u;
    }

    return 1u;
}

/**
 * @brief 构造功能码属性字查询应答。
 *
 * 应答 Byte0 为类型 5，Byte1 为 0x61，Byte2 为 group，Byte3 为 grade，
 * Byte4～Byte5 为大端格式的 16 位 attribute.all。
 */
static uint8_t RV_BuildFuncCodeAttributeResponse(RV_CAN_MSG_T *tx_message,
                                                  uint8_t group,
                                                  uint8_t grade)
{
    uint8_t *data = tx_message->data.can_data_byte;
    const FC_ITEM *item = Fc_Find((uint16_t)group, (uint16_t)grade);

    if (item == NULL)
    {
        return 0u;
    }

    RV_ClearTx(tx_message);
    tx_message->can_id = g_rv_motor.motor_id;
    tx_message->can_data_length = 6u;
    data[0] = (uint8_t)((5u << 5) |
                        (g_rv_motor.feedback.error_code & 0x1Fu));
    data[1] = RV_QUERY_FUNCCODE_ATTRIBUTE;
    data[2] = group;
    data[3] = grade;
    RV_WriteU16BE(&data[4], item->attribute.all);
    return 1u;
}

static RV_CAN_RESULT_E RV_ReturnAck(uint8_t ack_status, RV_CAN_MSG_T *tx_message)
{
    switch (ack_status)
    {
        case RV_ACK_NONE:
            return RV_CAN_ACCEPTED;

        case RV_ACK_TYPE_1:
            RV_BuildResponseType1(tx_message);
            return RV_CAN_REPLY_READY;

        case RV_ACK_TYPE_2:
            RV_BuildResponseType2(tx_message);
            return RV_CAN_REPLY_READY;

        case RV_ACK_TYPE_3:
            RV_BuildResponseType3(tx_message);
            return RV_CAN_REPLY_READY;

        default:
            return RV_CAN_ACCEPTED;
    }
}

static RV_CAN_RESULT_E RV_ProcessSetting(const RV_CAN_MSG_T *rx_message,
                                         RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    uint16_t old_id;
    uint16_t new_id;
    uint8_t command;
    uint8_t success;
    uint8_t brake_state;
    uint8_t brake_result;
    uint8_t align_result;
    uint8_t servo_result;

    if ((rx_message->can_data_length < 4u) ||
        (data[2] != RV_SETTING_SRC_CONTROLLER))
    {
        return RV_CAN_IGNORED;
    }

    command = data[3];

    if ((command == RV_SETTING_ID_RESET) &&
        (rx_message->can_data_length == 6u) &&
        (data[0] == 0x7Fu) && (data[1] == 0x7Fu) &&
        (data[4] == 0x7Fu) && (data[5] == 0x7Fu))
    {
        if (RV_Motor_SetId(1u) == 0u)
        {
            return RV_CAN_ACCEPTED; /* 协议约定失败无应答 */
        }

        RV_ClearTx(tx_message);
        tx_message->can_id = RV_CAN_ID_SETTING;
        tx_message->can_data_length = 6u;
        tx_message->data.can_data_byte[0] = 0x7Fu;
        tx_message->data.can_data_byte[1] = 0x7Fu;
        tx_message->data.can_data_byte[2] = RV_SETTING_SRC_MOTOR;
        tx_message->data.can_data_byte[3] = RV_SETTING_ID_RESET;
        tx_message->data.can_data_byte[4] = 0x7Fu;
        tx_message->data.can_data_byte[5] = 0x7Fu;
        return RV_CAN_REPLY_READY;
    }

    if ((command == RV_QUERY_MOTOR_ID) &&
        (data[0] == 0xFFu) && (data[1] == 0xFFu))
    {
        RV_ClearTx(tx_message);
        tx_message->can_id = RV_CAN_ID_SETTING;
        tx_message->can_data_length = 5u;
        tx_message->data.can_data_byte[0] = 0xFFu;
        tx_message->data.can_data_byte[1] = 0xFFu;
        tx_message->data.can_data_byte[2] = RV_SETTING_SRC_MOTOR;
        RV_WriteU16BE(&tx_message->data.can_data_byte[3], g_rv_motor.motor_id);
        return RV_CAN_REPLY_READY;
    }

    if (RV_TargetIdMatched(data) == 0u)
    {
        return RV_CAN_IGNORED;
    }

    old_id = g_rv_motor.motor_id;

    switch (command)
    {
        case RV_SETTING_AUTO_MODE:
        case RV_SETTING_RESPONSE_MODE:
            success = RV_Motor_SetCommunicationMode(command);
            RV_BuildSettingReply(tx_message, old_id, success ? command : 0u);
            return RV_CAN_REPLY_READY;

        case RV_SETTING_ZERO:
            success = RV_Motor_SetZero();
            RV_BuildSettingReply(tx_message, old_id, success ? RV_SETTING_ZERO : 0u);
            return RV_CAN_REPLY_READY;

        case RV_SETTING_ID:
            if (rx_message->can_data_length != 6u)
            {
                RV_BuildSettingReply(tx_message, old_id, 0u);
                return RV_CAN_REPLY_READY;
            }

            new_id = RV_ReadU16BE(&data[4]);
            success = RV_Motor_SetId(new_id);
            RV_BuildSettingReply(tx_message,
                                 success ? new_id : old_id,
                                 success ? RV_SETTING_ID : 0u);
            return RV_CAN_REPLY_READY;

        case RV_SETTING_CONTROL_AUTHORITY:
            if (rx_message->can_data_length == 5u)
            {
                (void)RV_Motor_SetControlAuthority(data[4]);
            }
            /* Byte3 always reports the authority that is currently configured. */
            RV_BuildSettingReply(tx_message, old_id,
                                 g_rv_motor.control_authority);
            return RV_CAN_REPLY_READY;

        case RV_SETTING_BRAKE_CONTROL:
            brake_state = (sBrakeCtrl != 0u) ? RV_BRAKE_RELEASE : RV_BRAKE_ENGAGE;
            brake_result = RV_BRAKE_RESULT_INVALID_PARAMETER;

            if (rx_message->can_data_length == 5u)
            {
                brake_result = RV_GetBrakeRejectReason(data[4]);
                if (brake_result == RV_BRAKE_RESULT_OK)
                {
                    sBrakeCtrl = data[4];
                    brake_state = data[4];
                }
            }

            RV_BuildBrakeSettingReply(tx_message, old_id,
                                      brake_state, brake_result);
            return RV_CAN_REPLY_READY;

        case RV_SETTING_POLE_ALIGNMENT:
            align_result = RV_ALIGN_RESULT_INVALID_PARAMETER;
            if (rx_message->can_data_length == 5u)
            {
                align_result = RV_GetPoleAlignmentRejectReason(data[4]);
                if (align_result == RV_ALIGN_RESULT_OK)
                {
                    (void)RV_Motor_RequestPoleAlignment();
                }
            }
            RV_BuildPoleAlignmentReply(tx_message, old_id,
                                       (align_result == RV_ALIGN_RESULT_OK) ?
                                           (uint8_t)MOTOR_ELEC_ALIGN_REQUESTED :
                                           Motor0_u8ElecAlignState,
                                       align_result);
            return RV_CAN_REPLY_READY;

        case RV_SETTING_SERVO_ENABLE:
            servo_result = (uint8_t)RV_SERVO_RESULT_INVALID_PARAMETER;
            if ((rx_message->can_data_length == 5u) &&
                ((data[4] & (uint8_t)(~RV_SERVO_CONTROL_VALID_MASK)) == 0u))
            {
                uint8_t enable_request =
                    ((data[4] & RV_SERVO_CONTROL_ENABLE_MASK) != 0u) ? 1u : 0u;
                uint8_t fault_reset_rising =
                    (((data[4] & RV_SERVO_CONTROL_FAULT_RESET_MASK) != 0u) &&
                     ((g_rv_motor.servo_control_flags &
                       RV_SERVO_CONTROL_FAULT_RESET_MASK) == 0u)) ? 1u : 0u;

                if ((enable_request != 0u) &&
                    (g_rv_motor.control_authority !=
                     (uint8_t)RV_CONTROL_AUTHORITY_CAN))
                {
                    servo_result = (uint8_t)RV_SERVO_RESULT_NOT_CAN_AUTHORITY;
                }
                else if ((enable_request != 0u) &&
                         (g_rv_motor_bridge_status.ethercat_operation_enabled != 0u))
                {
                    servo_result = (uint8_t)RV_SERVO_RESULT_CIA402_ENABLED;
                }
                else if ((enable_request != 0u) &&
                         (Motor0_stcRunPar.u32ErrorType != ERROR_NONE))
                {
                    servo_result = (uint8_t)RV_SERVO_RESULT_MOTOR_FAULT;
                }
                else if ((enable_request != 0u) &&
                         ((Set_RunMode != RUN_MODE) ||
                          (Motor0_stcRunPar.u8Status != MOTOR_STOP)))
                {
                    servo_result = (uint8_t)RV_SERVO_RESULT_BUSY;
                }
                else if ((enable_request != 0u) &&
                         (RV_MotorBridge_CanServoEnableState() !=
                          (uint8_t)RV_SERVO_STATE_DISABLED))
                {
                    servo_result = (uint8_t)RV_SERVO_RESULT_BUSY;
                }
                else
                {
                    if ((fault_reset_rising == 0u) ||
                        ((g_rv_motor.control_authority ==
                          (uint8_t)RV_CONTROL_AUTHORITY_CAN) &&
                         (g_rv_motor_bridge_status.ethercat_operation_enabled == 0u) &&
                         ((RV_MotorBridge_CanServoEnableState() ==
                           (uint8_t)RV_SERVO_STATE_DISABLED) ||
                          (RV_MotorBridge_CanServoEnableState() ==
                           (uint8_t)RV_SERVO_STATE_FAULT)) &&
                         (Motor0_stcRunPar.u8Status == MOTOR_STOP)))
                    {
                        (void)RV_Motor_SetServoControlFlags(data[4]);
                        servo_result = (uint8_t)RV_SERVO_RESULT_OK;
                    }
                    else
                    {
                        servo_result = (uint8_t)RV_SERVO_RESULT_BUSY;
                    }
                }
            }
            RV_BuildServoEnableReply(tx_message, old_id,
                                     g_rv_motor.servo_control_flags,
                                     g_rv_motor.servo_enable_state,
                                     servo_result);
            return RV_CAN_REPLY_READY;

        case RV_QUERY_COMM_MODE:
            RV_BuildSettingReply(tx_message, old_id, g_rv_motor.communication_mode);
            return RV_CAN_REPLY_READY;

        case RV_QUERY_CONTROL_AUTHORITY:
            RV_BuildSettingReply(tx_message, old_id,
                                 g_rv_motor.control_authority);
            return RV_CAN_REPLY_READY;

        case RV_QUERY_BRAKE_STATUS:
            brake_state = (Motor_BrakeIsReleased() != 0u) ? RV_BRAKE_RELEASE : RV_BRAKE_ENGAGE;
            RV_BuildBrakeQueryReply(tx_message, old_id, brake_state);
            return RV_CAN_REPLY_READY;

        case RV_QUERY_SERVO_ENABLE:
            RV_BuildServoEnableReply(tx_message, old_id,
                                     g_rv_motor.servo_control_flags,
                                     g_rv_motor.servo_enable_state,
                                     (uint8_t)RV_SERVO_RESULT_OK);
            return RV_CAN_REPLY_READY;

        default:
            return RV_CAN_IGNORED;
    }
}

static RV_CAN_RESULT_E RV_ProcessAutoCurrent(const RV_CAN_MSG_T *rx_message)
{
    uint8_t motor_index;
    uint8_t slot;
    int16_t raw_current;

    if ((g_rv_motor.communication_mode != RV_COMM_AUTO_MODE) ||
        (rx_message->can_data_length != 8u))
    {
        return RV_CAN_IGNORED;
    }

    if (rx_message->can_id == RV_CAN_ID_AUTO_CURRENT_1_4)
    {
        if ((g_rv_motor.motor_id < 1u) || (g_rv_motor.motor_id > 4u))
        {
            return RV_CAN_IGNORED;
        }
        motor_index = (uint8_t)(g_rv_motor.motor_id - 1u);
    }
    else if (rx_message->can_id == RV_CAN_ID_AUTO_CURRENT_5_8)
    {
        if ((g_rv_motor.motor_id < 5u) || (g_rv_motor.motor_id > 8u))
        {
            return RV_CAN_IGNORED;
        }
        motor_index = (uint8_t)(g_rv_motor.motor_id - 5u);
    }
    else
    {
        return RV_CAN_IGNORED;
    }

    slot = (uint8_t)(motor_index * 2u);
    raw_current = RV_ReadI16BE(&rx_message->data.can_data_byte[slot]);
    RV_Motor_SetCurrentTorque(RV_BRAKE_CURRENT, (float)raw_current / 100.0f);

    s_heartbeat_ms = 0u;
    s_control_active = 1u;
    return RV_CAN_ACCEPTED;
}

static RV_CAN_RESULT_E RV_ProcessMit(const RV_CAN_MSG_T *rx_message,
                                     RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    uint32_t kp_raw;
    uint32_t kd_raw;
    uint32_t position_raw;
    uint32_t speed_raw;
    uint32_t torque_raw;

    if (rx_message->can_data_length != 8u)
    {
        return RV_CAN_IGNORED;
    }

    kp_raw = ((uint32_t)(data[0] & 0x1Fu) << 7) | (data[1] >> 1);
    kd_raw = ((uint32_t)(data[1] & 0x01u) << 8) | data[2];
    position_raw = ((uint32_t)data[3] << 8) | data[4];
    speed_raw = ((uint32_t)data[5] << 4) | (data[6] >> 4);
    torque_raw = ((uint32_t)(data[6] & 0x0Fu) << 8) | data[7];

    RV_Motor_SetMit(
        RV_UintToFloat(kp_raw, RV_MIT_KP_MIN, RV_MIT_KP_MAX, 12u),
        RV_UintToFloat(kd_raw, RV_MIT_KD_MIN, RV_MIT_KD_MAX, 9u),
        RV_UintToFloat(position_raw, RV_MIT_POS_MIN, RV_MIT_POS_MAX, 16u),
        RV_UintToFloat(speed_raw, RV_MIT_SPD_MIN, RV_MIT_SPD_MAX, 12u),
        RV_UintToFloat(torque_raw, RV_MIT_TOR_MIN, RV_MIT_TOR_MAX, 12u));

    s_heartbeat_ms = 0u;
    s_control_active = 1u;

    /* 厂家协议规定力位混控固定返回类型 1。 */
    RV_BuildResponseType1(tx_message);
    return RV_CAN_REPLY_READY;
}

static RV_CAN_RESULT_E RV_ProcessPosition(const RV_CAN_MSG_T *rx_message,
                                          RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    uint32_t float_raw;
    uint16_t speed_raw;
    uint16_t current_raw;
    uint8_t ack_status;
    RV_FLOAT_U position;

    if (rx_message->can_data_length != 8u)
    {
        return RV_CAN_IGNORED;
    }

    float_raw = ((uint32_t)(data[0] & 0x1Fu) << 27) |
                ((uint32_t)data[1] << 19) |
                ((uint32_t)data[2] << 11) |
                ((uint32_t)data[3] << 3) |
                ((uint32_t)data[4] >> 5);

    speed_raw = (uint16_t)(((uint16_t)(data[4] & 0x1Fu) << 10) |
                           ((uint16_t)data[5] << 2) |
                           (data[6] >> 6));

    current_raw = (uint16_t)(((uint16_t)(data[6] & 0x3Fu) << 6) |
                             (data[7] >> 2));
    ack_status = data[7] & 0x03u;

    position.u32 = float_raw;
    RV_Motor_SetPosition(position.f32,
                         (float)speed_raw / 10.0f,
                         (float)current_raw / 10.0f);

    s_heartbeat_ms = 0u;
    s_control_active = 1u;
    return RV_ReturnAck(ack_status, tx_message);
}

static RV_CAN_RESULT_E RV_ProcessSpeed(const RV_CAN_MSG_T *rx_message,
                                       RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    uint8_t reserved_status;
    uint8_t ack_status;
    uint16_t current_raw;
    float speed_rpm;

    if (rx_message->can_data_length != 7u)
    {
        return RV_CAN_IGNORED;
    }

    reserved_status = (data[0] >> 2) & 0x07u;
    ack_status = data[0] & 0x03u;
    speed_rpm = RV_ReadFloatBE(&data[1]);
    current_raw = RV_ReadU16BE(&data[5]);

    RV_Motor_SetSpeed(speed_rpm, (float)current_raw / 10.0f);
    s_heartbeat_ms = 0u;
    s_control_active = 1u;

    /* 厂家文档说明 reserved!=0 时控制有效但不返回。 */
    if (reserved_status != 0u)
    {
        return RV_CAN_ACCEPTED;
    }

    return RV_ReturnAck(ack_status, tx_message);
}

static RV_CAN_RESULT_E RV_ProcessCurrentTorque(const RV_CAN_MSG_T *rx_message,
                                               RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    uint8_t control_status;
    uint8_t ack_status;
    int16_t raw_value;

    if (rx_message->can_data_length != 3u)
    {
        return RV_CAN_IGNORED;
    }

    control_status = (data[0] >> 2) & 0x07u;
    ack_status = data[0] & 0x03u;
    raw_value = RV_ReadI16BE(&data[1]);

    if (control_status > RV_BRAKE_REGENERATIVE)
    {
        return RV_CAN_IGNORED;
    }

    RV_Motor_SetCurrentTorque(control_status, (float)raw_value / 100.0f);
    s_heartbeat_ms = 0u;
    s_control_active = 1u;
    return RV_ReturnAck(ack_status, tx_message);
}

static RV_CAN_RESULT_E RV_ProcessTrialRun(const RV_CAN_MSG_T *rx_message,
                                          RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    uint8_t control_status;
    uint8_t ack_status;

    if (rx_message->can_data_length != 1u)
    {
        return RV_CAN_IGNORED;
    }

    control_status = (data[0] >> 2) & 0x07u;
    ack_status = data[0] & 0x03u;
    if ((control_status > (uint8_t)RV_TRIAL_JOG_REVERSE) ||
        (ack_status > 1u))
    {
        return RV_CAN_IGNORED;
    }

    (void)RV_Motor_SetTrialRun(control_status);
    s_heartbeat_ms = 0u;
    s_control_active =
        (control_status == (uint8_t)RV_TRIAL_STOP) ? 0u : 1u;

    /* This is a response-mode control command: ACK=1 returns type 1. */
    return RV_ReturnAck(ack_status, tx_message);
}

static RV_CAN_RESULT_E RV_ProcessPointToPoint(const RV_CAN_MSG_T *rx_message,
                                              RV_CAN_MSG_T *tx_message)
{
    uint8_t control_status;
    uint8_t ack_status;

    if (rx_message->can_data_length != 1u)
    {
        return RV_CAN_IGNORED;
    }

    control_status = (rx_message->data.can_data_byte[0] >> 2) & 0x07u;
    ack_status = rx_message->data.can_data_byte[0] & 0x03u;
    if ((control_status > (uint8_t)RV_PTP_CONTINUOUS) ||
        (ack_status > 1u))
    {
        return RV_CAN_IGNORED;
    }

    (void)RV_Motor_SetPointToPoint(control_status);
    s_heartbeat_ms = 0u;
    s_control_active =
        (control_status == (uint8_t)RV_PTP_STOP) ? 0u : 1u;
    return RV_ReturnAck(ack_status, tx_message);
}
uint8_t odresult = 0;

/**
 * @brief 将 CAN 配置帧携带的参数值写入功能码数据库。
 *
 * 帧格式：Byte2 为 group，Byte3 为 grade，Byte4 开始为大端参数值。
 * 16 位参数要求 DLC=6，32 位整数和 float32 参数要求 DLC=8。
 * 参数类型及上下限均由功能码描述表决定。
 *
 * @param[in] rx_message 接收到的 CAN 配置帧。
 * @return 写入成功返回 1，帧长度、参数地址、类型或数值无效时返回 0。
 */
static uint8_t RV_FuncCodeWrite(const RV_CAN_MSG_T *rx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    const FC_ITEM *item;
    FC_VALUE value;
    FC_ID id;

    if (Fc_FindId((uint16_t)data[2], (uint16_t)data[3], &id) != FC_OK)
    {
        return 0u;
    }

    item = Fc_GetItem(id);
    if (item == NULL)
    {
        return 0u;
    }

    if (Fc_CheckWriteAccess(id,
            (Motor0_stcRunPar.u8Status == MOTOR_STOP) ? 0u : 1u) != FC_OK)
    {
        return 0u;
    }

    switch (item->type)
    {
        case FC_TYPE_U16:
            if (rx_message->can_data_length != 6u)
            {
                return 0u;
            }
            value.u16 = RV_ReadU16BE(&data[4]);
            break;

        case FC_TYPE_S16:
            if (rx_message->can_data_length != 6u)
            {
                return 0u;
            }
            value.s16 = RV_ReadI16BE(&data[4]);
            break;

        case FC_TYPE_U32:
            if (rx_message->can_data_length != 8u)
            {
                return 0u;
            }
            value.u32 = RV_ReadU32BE(&data[4]);
            break;

        case FC_TYPE_S32:
            if (rx_message->can_data_length != 8u)
            {
                return 0u;
            }
            value.s32 = RV_ReadI32BE(&data[4]);
            break;

        case FC_TYPE_F32:
            if (rx_message->can_data_length != 8u)
            {
                return 0u;
            }
            value.f32 = RV_ReadFloatBE(&data[4]);
            break;

        default:
            return 0u;
    }

    return (Fc_Write(id, &value) == FC_OK) ? 1u : 0u;
}

static RV_CAN_RESULT_E RV_ProcessConfig(const RV_CAN_MSG_T *rx_message,
                                        RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    uint8_t reserved_status;
    uint8_t ack_status;
    uint8_t config_code;
    uint8_t success = 0u;

    if (rx_message->can_data_length < 2u)
    {
        return RV_CAN_IGNORED;
    }

    reserved_status = (data[0] >> 2) & 0x07u;
    ack_status = data[0] & 0x03u;
    config_code = data[1];

    if ((reserved_status != 0u) || (ack_status > 1u))
    {
        return RV_CAN_ACCEPTED;
    }

    switch (config_code)
    {
        case RV_CONFIG_ACCELERATION:
            if (rx_message->can_data_length == 4u)
            {
                success = RV_Motor_SetAcceleration(RV_ReadU16BE(&data[2]));
            }
            break;

        case RV_CONFIG_OBSERVER:
            if (rx_message->can_data_length == 6u)
            {
                success = RV_Motor_SetObserver(RV_ReadU16BE(&data[2]),
                                               RV_ReadU16BE(&data[4]));
            }
            break;

        case RV_CONFIG_FEEDBACK_GAIN:
            if (rx_message->can_data_length == 6u)
            {
                success = RV_Motor_SetFeedbackGain(RV_ReadU16BE(&data[2]),
                                                   RV_ReadU16BE(&data[4]));
            }
            break;

        case RV_CONFIG_FUNCCODE_WRITE:
            if (rx_message->can_data_length >= 6u)
            {
                success = RV_FuncCodeWrite(rx_message);
            }
            break;

        case RV_PARAMETER_ACCELERATION:
            if (rx_message->can_data_length == 6u)
            {
                g_rv_motor.parameter.profile_acceleration_pos_s2 =
                    RV_ReadU32BE(&data[2]);
                success = 1u;
            }
            break;

        case RV_PARAMETER_DECELERATION:
            if (rx_message->can_data_length == 6u)
            {
                g_rv_motor.parameter.profile_deceleration_pos_s2 =
                    RV_ReadU32BE(&data[2]);
                success = 1u;
            }
            break;

        case RV_PARAMETER_TARGET_SPEED:
            if (rx_message->can_data_length == 6u)
            {
                g_rv_motor.parameter.target_speed_pos_s =
                    RV_ReadU32BE(&data[2]);
                success = 1u;
            }
            break;

        case RV_PARAMETER_ACCEL_TIME:
            if (rx_message->can_data_length == 4u)
            {
                g_rv_motor.parameter.acceleration_time_ms =
                    RV_ReadU16BE(&data[2]);
                success = 1u;
            }
            break;

        case RV_PARAMETER_DECEL_TIME:
            if (rx_message->can_data_length == 4u)
            {
                g_rv_motor.parameter.deceleration_time_ms =
                    RV_ReadU16BE(&data[2]);
                success = 1u;
            }
            break;

        case RV_PARAMETER_STOP_TIME:
            if (rx_message->can_data_length == 4u)
            {
                g_rv_motor.parameter.stop_time_ms =
                    RV_ReadU16BE(&data[2]);
                odresult = RV_MotorBridge_ODWrite(0x2014, 0x00,
                       &g_rv_motor.parameter.stop_time_ms,
                       sizeof(g_rv_motor.parameter.stop_time_ms));  /* 实际对象长度为1字节 */    
                success = 1u;
            }
            break;

        case RV_PARAMETER_TARGET_POS1:
            if (rx_message->can_data_length == 6u)
            {
                g_rv_motor.parameter.target_position1_pos =
                    RV_ReadI32BE(&data[2]);
                success = 1u;
            }
            break;

        case RV_PARAMETER_TARGET_POS2:
            if (rx_message->can_data_length == 6u)
            {
                g_rv_motor.parameter.target_position2_pos =
                    RV_ReadI32BE(&data[2]);
                success = 1u;
            }
            break;

        default:
            success = 0u;
            break;
    }

    if (success != 0u)
    {
        g_rv_motor.parameter_dirty = 1u;
    }

    if (ack_status == 1u)
    {
        RV_BuildResponseType4(tx_message, config_code, success);
        return RV_CAN_REPLY_READY;
    }

    return RV_CAN_ACCEPTED;
}

static RV_CAN_RESULT_E RV_ProcessQuery(const RV_CAN_MSG_T *rx_message,
                                       RV_CAN_MSG_T *tx_message)
{
    const uint8_t *data = rx_message->data.can_data_byte;
    uint8_t query_code;

    if ((rx_message->can_data_length < 2u) ||
        (rx_message->can_data_length > 8u))
    {
        return RV_CAN_IGNORED;
    }

    query_code = data[1];

    if (query_code == RV_QUERY_FUNCCODE_VALUE)
    {
        if ((rx_message->can_data_length == 4u) &&
            (RV_BuildFuncCodeValueResponse(tx_message, data[2], data[3]) != 0u))
        {
            return RV_CAN_REPLY_READY;
        }
        return RV_CAN_ACCEPTED;
    }

    if (query_code == RV_QUERY_FUNCCODE_ATTRIBUTE)
    {
        if ((rx_message->can_data_length == 4u) &&
            (RV_BuildFuncCodeAttributeResponse(tx_message, data[2], data[3]) != 0u))
        {
            return RV_CAN_REPLY_READY;
        }
        return RV_CAN_ACCEPTED;
    }

    /* 其他查询命令的 Byte2～Byte7 仍作为保留字节。 */
    if (RV_BuildResponseType5(tx_message, query_code) == 0u)
    {
        return RV_CAN_ACCEPTED;
    }

    return RV_CAN_REPLY_READY;
}

static RV_CAN_RESULT_E RV_ProcessResponseMode(const RV_CAN_MSG_T *rx_message,
                                              RV_CAN_MSG_T *tx_message)
{
    uint8_t control_mode;

    if ((g_rv_motor.communication_mode != RV_COMM_RESPONSE_MODE) ||
        (rx_message->can_id != g_rv_motor.motor_id) ||
        (rx_message->can_data_length == 0u))
    {
        return RV_CAN_IGNORED;
    }

    control_mode = rx_message->data.can_data_byte[0] >> 5;

    switch (control_mode)
    {
        case RV_CTRL_MIT:
            return RV_ProcessMit(rx_message, tx_message);

        case RV_CTRL_POSITION:
            return RV_ProcessPosition(rx_message, tx_message);

        case RV_CTRL_SPEED:
            return RV_ProcessSpeed(rx_message, tx_message);

        case RV_CTRL_CURRENT_TORQUE:
            return RV_ProcessCurrentTorque(rx_message, tx_message);

        case RV_CTRL_TRIAL_RUN:
            return RV_ProcessTrialRun(rx_message, tx_message);

        case RV_CTRL_POINT_TO_POINT:
            return RV_ProcessPointToPoint(rx_message, tx_message);

        case RV_CTRL_CONFIG:
            return RV_ProcessConfig(rx_message, tx_message);

        case RV_CTRL_QUERY:
            return RV_ProcessQuery(rx_message, tx_message);

        default:
            return RV_CAN_IGNORED;
    }
}

void RV_CAN_Slave_Init(uint16_t motor_id)
{
    RV_Motor_Init(motor_id);
    s_heartbeat_ms = 0u;
    s_auto_feedback_ms = 0u;
    s_control_active = 0u;
}

RV_CAN_RESULT_E RV_CAN_Slave_Process(const RV_CAN_MSG_T *rx_message,
                                    RV_CAN_MSG_T *tx_message)
{
    if ((rx_message == 0) || (tx_message == 0) ||
        (rx_message->can_data_length > 8u))
    {
        return RV_CAN_IGNORED;
    }

    RV_ClearTx(tx_message);

    if (rx_message->can_id ==
        RV_CAN_ID_RC_PARA((uint8_t)g_rv_motor.motor_id))
    {
        return RV_ProcessPara(rx_message, tx_message);
    }

    if (rx_message->can_id == RV_CAN_ID_SETTING)
    {
        return RV_ProcessSetting(rx_message, tx_message);
    }

    if ((rx_message->can_id == RV_CAN_ID_AUTO_CURRENT_1_4) ||
        (rx_message->can_id == RV_CAN_ID_AUTO_CURRENT_5_8))
    {
        return RV_ProcessAutoCurrent(rx_message);
    }

    return RV_ProcessResponseMode(rx_message, tx_message);
}

void RV_CAN_Slave_BuildAutoFeedback(RV_CAN_MSG_T *tx_message)
{
    int16_t position_raw;
    int16_t speed_raw;
    int16_t current_raw;
    uint8_t *data;

    RV_ClearTx(tx_message);
    tx_message->can_id = (uint16_t)(RV_CAN_ID_AUTO_FEEDBACK_BASE + g_rv_motor.motor_id);
    tx_message->can_data_length = 8u;
    data = tx_message->data.can_data_byte;

    position_raw = RV_ScaleToI16(RV_LimitFloat(g_rv_motor.feedback.position_deg,
                                               -180.0f, 180.0f), 100.0f);
    speed_raw = RV_ScaleToI16(g_rv_motor.feedback.speed_rpm, 10.0f);
    current_raw = RV_ScaleToI16(g_rv_motor.feedback.torque_current_a, 100.0f);

    RV_WriteU16BE(&data[0], (uint16_t)position_raw);
    RV_WriteU16BE(&data[2], (uint16_t)speed_raw);
    RV_WriteU16BE(&data[4], (uint16_t)current_raw);
    data[6] = RV_EncodeTemperature(g_rv_motor.feedback.motor_temperature_c);
    data[7] = g_rv_motor.feedback.error_code;
}

uint8_t RV_CAN_Slave_1msTask(RV_CAN_MSG_T *auto_tx_message)
{
    if (s_control_active != 0u)
    {
        if (s_heartbeat_ms < RV_HEARTBEAT_TIMEOUT_MS)
        {
            s_heartbeat_ms++;
        }

        if (s_heartbeat_ms >= RV_HEARTBEAT_TIMEOUT_MS)
        {
            /* Motion watchdog: stop only.  Keep servo bit0 asserted so the
             * drive remains enabled and a later command can resume motion. */
            RV_Motor_Stop();
            s_control_active = 0u;
        }
    }

    if ((g_rv_motor.communication_mode == RV_COMM_AUTO_MODE) &&
        (auto_tx_message != 0))
    {
        s_auto_feedback_ms++;
        if (s_auto_feedback_ms >= RV_AUTO_FEEDBACK_PERIOD_MS)
        {
            s_auto_feedback_ms = 0u;
            RV_CAN_Slave_BuildAutoFeedback(auto_tx_message);
            return 1u;
        }
    }
    else
    {
        s_auto_feedback_ms = 0u;
    }

    return 0u;
}


float RV_LimitFloat(float value, float min_value, float max_value)
{
    if (value > max_value)
    {
        return max_value;
    }
    if (value < min_value)
    {
        return min_value;
    }
    return value;
}

int32_t RV_LimitInt32(int32_t value, int32_t min_value, int32_t max_value)
{
    if (value > max_value)
    {
        return max_value;
    }
    if (value < min_value)
    {
        return min_value;
    }
    return value;
}

uint32_t RV_FloatToUint(float value, float min_value, float max_value, uint8_t bits)
{
    uint32_t full_scale;
    float span;

    value = RV_LimitFloat(value, min_value, max_value);
    full_scale = ((uint32_t)1u << bits) - 1u;
    span = max_value - min_value;

    return (uint32_t)(((value - min_value) * (float)full_scale) / span + 0.5f);
}

float RV_UintToFloat(uint32_t value, float min_value, float max_value, uint8_t bits)
{
    uint32_t full_scale = ((uint32_t)1u << bits) - 1u;
    float span = max_value - min_value;

    if (value > full_scale)
    {
        value = full_scale;
    }

    return ((float)value * span / (float)full_scale) + min_value;
}


#define RV_DEG_TO_RAD 0.01745329251994329577f
#define RV_RAD_TO_DEG 57.295779513082320876f

RV_MOTOR_OBJECT_T g_rv_motor;

static void RV_Motor_ClearCommand(void)
{
    g_rv_motor.command.mode = RV_CTRL_STOP;
    g_rv_motor.command.sub_mode = 0u;
    g_rv_motor.command.kp = 0.0f;
    g_rv_motor.command.kd = 0.0f;
    g_rv_motor.command.target_position_rad = 0.0f;
    g_rv_motor.command.target_position_deg = 0.0f;
    g_rv_motor.command.target_speed_rad_s = 0.0f;
    g_rv_motor.command.target_speed_rpm = 0.0f;
    g_rv_motor.command.target_current_a = 0.0f;
    g_rv_motor.command.target_torque_nm = 0.0f;
}

void RV_Motor_Init(uint16_t motor_id)
{
    g_rv_motor.motor_id = motor_id;
    g_rv_motor.communication_mode = RV_COMM_RESPONSE_MODE;
    /* QXZ.030079: 上电默认仅EtherCAT控制权(2), 否则EtherCAT运动命令被
     * RV_MotorBridge_EthercatControlAllowed 拦截(控制权≠2直接return), 主站控制不了电机 */
    g_rv_motor.control_authority =
        (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT;
    g_rv_motor.servo_control_flags = 0u;
    g_rv_motor.servo_enable_request = (uint8_t)RV_SERVO_REQUEST_DISABLE;
    g_rv_motor.servo_enable_state = (uint8_t)RV_SERVO_STATE_DISABLED;

    RV_Motor_ClearCommand();

    g_rv_motor.feedback.position_rad = 0.0f;
    g_rv_motor.feedback.position_deg = 0.0f;
    g_rv_motor.feedback.speed_rad_s = 0.0f;
    g_rv_motor.feedback.speed_rpm = 0.0f;
    g_rv_motor.feedback.phase_current_a = 0.0f;
    g_rv_motor.feedback.torque_current_a = 0.0f;
    g_rv_motor.feedback.torque_nm = 0.0f;
    g_rv_motor.feedback.power_w = 0.0f;
    g_rv_motor.feedback.motor_temperature_c = 0.0f;
    g_rv_motor.feedback.mos_temperature_c = 25.0f;
    g_rv_motor.feedback.error_code = 0u;

    g_rv_motor.parameter.acceleration = 2000u;
    g_rv_motor.parameter.linkage_kp = 1200u;
    g_rv_motor.parameter.speed_ki = 80u;
    g_rv_motor.parameter.feedback_kp = 50u;
    g_rv_motor.parameter.feedback_kd = 0u;
    g_rv_motor.parameter.monitor_position_actual_pos = 0;
    g_rv_motor.parameter.monitor_speed_actual_pos_s = 0;
    g_rv_motor.parameter.monitor_dc_bus_voltage_mv = 0u;
    g_rv_motor.parameter.monitor_phase_current_ma = 0;
    g_rv_motor.parameter.monitor_temperature_c = 25;
    g_rv_motor.parameter.monitor_servo_enable_state =
        (uint32_t)RV_SERVO_STATE_DISABLED;
    g_rv_motor.parameter.monitor_ecat_al_state = 0u;
    g_rv_motor.parameter.profile_acceleration_pos_s2 = 0u;
    g_rv_motor.parameter.profile_deceleration_pos_s2 = 0u;
    g_rv_motor.parameter.target_speed_pos_s = 0u;
    g_rv_motor.parameter.acceleration_time_ms = 0u;
    g_rv_motor.parameter.deceleration_time_ms = 0u;
    g_rv_motor.parameter.stop_time_ms = 0u;
    g_rv_motor.parameter.target_position1_pos = 0;
    g_rv_motor.parameter.target_position2_pos = 0;
    g_rv_motor.parameter.electrical_angle_offset_q22 = 0;
    g_rv_motor.parameter.electrical_angle_alignment_state =
        (uint16_t)MOTOR_ELEC_ALIGN_UNCALIBRATED;
    g_rv_motor.parameter.monitor_cia402_error_code = 0u;

    g_rv_motor.command_count = 0u;
    g_rv_motor.stop_count = 0u;
    g_rv_motor.zero_count = 0u;
    g_rv_motor.pole_alignment_request_count = 0u;
    g_rv_motor.authority_change_count = 0u;
    g_rv_motor.servo_enable_request_count = 0u;
    g_rv_motor.fault_reset_request_count = 0u;
    g_rv_motor.parameter_dirty = 0u;
}

uint8_t RV_Motor_SetCommunicationMode(uint8_t communication_mode)
{
    if ((communication_mode != RV_COMM_AUTO_MODE) &&
        (communication_mode != RV_COMM_RESPONSE_MODE))
    {
        return 0u;
    }

    g_rv_motor.communication_mode = communication_mode;
    g_rv_motor.parameter_dirty = 1u;
    return 1u;
}

uint8_t RV_Motor_SetControlAuthority(uint8_t control_authority)
{
    if (control_authority > (uint8_t)RV_CONTROL_AUTHORITY_ETHERCAT)
    {
        return 0u;
    }

    if (g_rv_motor.control_authority != control_authority)
    {
        g_rv_motor.control_authority = control_authority;
        g_rv_motor.authority_change_count++;
        g_rv_motor.parameter_dirty = 1u;
    }
    return 1u;
}

uint8_t RV_Motor_SetServoControlFlags(uint8_t control_flags)
{
    uint8_t previous_flags;

    if ((control_flags & (uint8_t)(~RV_SERVO_CONTROL_VALID_MASK)) != 0u)
    {
        return 0u;
    }

    previous_flags = g_rv_motor.servo_control_flags;
    g_rv_motor.servo_control_flags = control_flags;
    g_rv_motor.servo_enable_request =
        ((control_flags & RV_SERVO_CONTROL_ENABLE_MASK) != 0u) ? 1u : 0u;

    if (((control_flags ^ previous_flags) &
         RV_SERVO_CONTROL_ENABLE_MASK) != 0u)
    {
        g_rv_motor.servo_enable_request_count++;
    }
    if (((control_flags & RV_SERVO_CONTROL_FAULT_RESET_MASK) != 0u) &&
        ((previous_flags & RV_SERVO_CONTROL_FAULT_RESET_MASK) == 0u))
    {
        g_rv_motor.fault_reset_request_count++;
    }
    return 1u;
}

uint8_t RV_Motor_SetId(uint16_t new_motor_id)
{
    if ((new_motor_id < RV_MOTOR_ID_MIN) || (new_motor_id > RV_MOTOR_ID_MAX))
    {
        return 0u;
    }

    g_rv_motor.motor_id = new_motor_id;
    g_rv_motor.parameter_dirty = 1u;
    return 1u;
}

uint8_t RV_Motor_SetZero(void)
{
    float speed = g_rv_motor.feedback.speed_rpm;

    if ((speed > 1.0f) || (speed < -1.0f))
    {
        return 0u;
    }
    if (g_rv_motor.feedback.error_code != 0u)
    {
        return 0u;
    }

    /* The motor bridge applies a coordinate offset in the 1 ms task. */
    g_rv_motor.zero_count++;
    g_rv_motor.parameter_dirty = 1u;
    return 1u;
}

uint8_t RV_Motor_RequestPoleAlignment(void)
{
    g_rv_motor.pole_alignment_request_count++;
    return 1u;
}

void RV_Motor_SetMit(float kp, float kd, float position_rad,
                     float speed_rad_s, float torque_nm)
{
    g_rv_motor.command.mode = RV_CTRL_MIT;
    g_rv_motor.command.sub_mode = 0u;
    g_rv_motor.command.kp = kp;
    g_rv_motor.command.kd = kd;
    g_rv_motor.command.target_position_rad = position_rad;
    g_rv_motor.command.target_position_deg = position_rad * RV_RAD_TO_DEG;
    g_rv_motor.command.target_speed_rad_s = speed_rad_s;
    g_rv_motor.command.target_speed_rpm = speed_rad_s * 60.0f / 6.2831853071795864769f;
    g_rv_motor.command.target_torque_nm = torque_nm;
    g_rv_motor.command_count++;
}

void RV_Motor_SetPosition(float position_deg, float speed_rpm, float current_a)
{
    g_rv_motor.command.mode = RV_CTRL_POSITION;
    g_rv_motor.command.sub_mode = 0u;
    g_rv_motor.command.target_position_deg = position_deg;
    g_rv_motor.command.target_position_rad = position_deg * RV_DEG_TO_RAD;
    g_rv_motor.command.target_speed_rpm = speed_rpm;
    g_rv_motor.command.target_speed_rad_s = speed_rpm * 6.2831853071795864769f / 60.0f;
    g_rv_motor.command.target_current_a = current_a;
    g_rv_motor.command_count++;
}

void RV_Motor_SetSpeed(float speed_rpm, float current_a)
{
    g_rv_motor.command.mode = RV_CTRL_SPEED;
    g_rv_motor.command.sub_mode = 0u;
    g_rv_motor.command.target_speed_rpm = speed_rpm;
    g_rv_motor.command.target_speed_rad_s = speed_rpm * 6.2831853071795864769f / 60.0f;
    g_rv_motor.command.target_current_a = current_a;
    g_rv_motor.command_count++;
}

void RV_Motor_SetCurrentTorque(uint8_t control_status, float value)
{
    g_rv_motor.command.mode = RV_CTRL_CURRENT_TORQUE;
    g_rv_motor.command.sub_mode = control_status;

    if (control_status == RV_BRAKE_TORQUE)
    {
        g_rv_motor.command.target_torque_nm = value;
    }
    else
    {
        g_rv_motor.command.target_current_a = value;
    }

    g_rv_motor.command_count++;
}

uint8_t RV_Motor_SetTrialRun(uint8_t control_status)
{
    if (control_status > (uint8_t)RV_TRIAL_JOG_REVERSE)
    {
        return 0u;
    }

    g_rv_motor.command.mode = RV_CTRL_TRIAL_RUN;
    g_rv_motor.command.sub_mode = control_status;
    g_rv_motor.command_count++;
    return 1u;
}

uint8_t RV_Motor_SetPointToPoint(uint8_t control_status)
{
    if (control_status > (uint8_t)RV_PTP_CONTINUOUS)
    {
        return 0u;
    }

    /* Repeated frames are heartbeat refreshes; do not restart continuous PTP. */
    if ((g_rv_motor.command.mode != RV_CTRL_POINT_TO_POINT) ||
        (g_rv_motor.command.sub_mode != control_status))
    {
        g_rv_motor.command.mode = RV_CTRL_POINT_TO_POINT;
        g_rv_motor.command.sub_mode = control_status;
        g_rv_motor.command_count++;
    }
    return 1u;
}

void RV_Motor_Stop(void)
{
    RV_Motor_ClearCommand();
    g_rv_motor.stop_count++;
}

uint8_t RV_Motor_SetAcceleration(uint16_t acceleration)
{
    if (acceleration > 2000u)
    {
        return 0u;
    }

    g_rv_motor.parameter.acceleration = acceleration;
    g_rv_motor.parameter_dirty = 1u;
    return 1u;
}

uint8_t RV_Motor_SetObserver(uint16_t linkage_kp, uint16_t speed_ki)
{
    if ((linkage_kp > 10000u) || (speed_ki > 10000u))
    {
        return 0u;
    }

    g_rv_motor.parameter.linkage_kp = linkage_kp;
    g_rv_motor.parameter.speed_ki = speed_ki;
    g_rv_motor.parameter_dirty = 1u;
    return 1u;
}

uint8_t RV_Motor_SetFeedbackGain(uint16_t feedback_kp, uint16_t feedback_kd)
{
    if ((feedback_kp > 10000u) || (feedback_kd > 10000u))
    {
        return 0u;
    }

    g_rv_motor.parameter.feedback_kp = feedback_kp;
    g_rv_motor.parameter.feedback_kd = feedback_kd;
    g_rv_motor.parameter_dirty = 1u;
    return 1u;
}

void RV_Motor_TestSetFeedback(float position_deg,
                              float speed_rpm,
                              float phase_current_a,
                              float torque_current_a,
                              float motor_temperature_c,
                              float mos_temperature_c,
                              uint8_t error_code)
{
    g_rv_motor.feedback.position_deg = position_deg;
    g_rv_motor.feedback.position_rad = position_deg * RV_DEG_TO_RAD;
    g_rv_motor.feedback.speed_rpm = speed_rpm;
    g_rv_motor.feedback.speed_rad_s = speed_rpm * 6.2831853071795864769f / 60.0f;
    g_rv_motor.feedback.phase_current_a = phase_current_a;
    g_rv_motor.feedback.torque_current_a = torque_current_a;
    g_rv_motor.feedback.motor_temperature_c = motor_temperature_c;
    g_rv_motor.feedback.mos_temperature_c = mos_temperature_c;
    g_rv_motor.feedback.error_code = error_code;
    g_rv_motor.feedback.power_w = 48.0f * torque_current_a;
}
