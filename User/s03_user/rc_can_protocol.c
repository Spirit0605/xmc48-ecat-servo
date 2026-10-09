#include "h03_user\rc_can_protocol.h"
#include "h03_user\rc_can_ctrl.h"
#include "h03_user\rc_can_xmc.h"
#include "h02_app\f_funcCode.h"
#include "h02_app\motor_SetRunMode.h"

#include <string.h>

volatile uint16_t g_rc_can_node_address = RC_CAN_NODE_ADDRESS_MIN;

static uint32_t RC_CAN_ReadU32LE(const uint8_t *data)
{
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) |
           ((uint32_t)data[3] << 24);
}

static void RC_CAN_WriteU32LE(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
    data[2] = (uint8_t)(value >> 16);
    data[3] = (uint8_t)(value >> 24);
}

static void RC_CAN_ClearMessage(RC_CAN_MSG_T *message)
{
    message->can_id = 0u;
    message->can_data_length = 0u;
    memset(message->data.can_data_byte, 0, sizeof(message->data.can_data_byte));
}

static void RC_CAN_BuildParameterResponse(RC_CAN_MSG_T *message,
                                          uint8_t group,
                                          uint8_t grade,
                                          uint8_t status,
                                          const FC_ACCESS_RESULT *value)
{
    RC_CAN_RESPONSE_RESULT_U result;
    uint8_t *data;

    RC_CAN_ClearMessage(message);
    message->can_id = RC_CAN_ID_FB_PARA((uint8_t)g_rc_can_node_address);
    message->can_data_length = RC_CAN_DLC;
    data = message->data.can_data_byte;

    result.all = 0u;
    result.bit.status = status;
    if (value != 0)
    {
        result.bit.datatype = value->datatype;
    }

    data[0] = group;
    data[1] = grade;
    data[2] = 0u;
    data[3] = result.all;
    RC_CAN_WriteU32LE(&data[4], (value != 0) ? value->rawData : 0u);
}

void RC_CAN_BuildBusyResponse(const RC_CAN_MSG_T *request,
                              RC_CAN_MSG_T *response)
{
    RC_CAN_BuildParameterResponse(response,
        request->data.can_data_byte[0], request->data.can_data_byte[1],
        RC_CAN_PARA_STATUS_BUSY, 0);
}

/**
 * @brief 处理一帧参数读写请求并生成应答。
 *
 * 对成功的 T0-03 写入额外发送心跳事件通知，使相同数值的重复写入也能
 * 刷新试运行通信租期；通用功能码读写模块不承担此协议事件语义。
 */
static RC_CAN_RESULT_E RC_CAN_ProcessParameter(const RC_CAN_MSG_T *request,
                                                RC_CAN_MSG_T *response)
{
    const uint8_t *data = request->data.can_data_byte;
    RC_CAN_REQUEST_CONTROL_U control;
    FC_ACCESS_RESULT value;
    FC_ID parameter_id;
    int16_t parameter_result;
    uint8_t status;
    uint8_t is_calibration_parameter;
    uint8_t is_encoder_calibration_parameter;

    control.all = data[3];
    value.datatype = FC_TYPE_NONE;
    value.rawData = 0u;
    is_calibration_parameter =
        (((data[0] == (uint8_t)FC_GROUP_M0) && (data[1] == 2U)) ||
         ((data[0] == (uint8_t)FC_GROUP_E2) && (data[1] == 18U))) ? 1U : 0U;
    is_encoder_calibration_parameter =
        ((data[0] == (uint8_t)FC_GROUP_T0) &&
         ((data[1] == 25U) || (data[1] == 26U))) ? 1U : 0U;

    if ((data[2] != 0u) || (control.bit.reserved != 0u) ||
        (control.bit.RW > RC_CAN_PARA_RESET))
    {
        RC_CAN_BuildParameterResponse(response, data[0], data[1],
            RC_CAN_PARA_STATUS_INVALID_OPERATION, 0);
        return RC_CAN_REPLY_READY;
    }

    if ((control.bit.saveToEeprom != 0u) &&
        (control.bit.RW != RC_CAN_PARA_WRITE))
    {
        RC_CAN_BuildParameterResponse(response, data[0], data[1],
            RC_CAN_PARA_STATUS_INVALID_OPERATION, 0);
        return RC_CAN_REPLY_READY;
    }

    /* 单参数持久化必须在修改 RAM 前确认目标参数支持保存。 */
    if (control.bit.saveToEeprom != 0u)
    {
        parameter_result = Fc_FindId(data[0], data[1], &parameter_id);
        if (parameter_result == FC_OK)
            parameter_result = Fc_CheckStoreAccess(parameter_id);
        if (parameter_result != FC_OK)
        {
            (void)Fc_Access(data[0], data[1], FC_TYPE_NONE,
                            FC_ACCESS_READ, 0U, &value);
            RC_CAN_BuildParameterResponse(response, data[0], data[1],
                (uint8_t)parameter_result, &value);
            return RC_CAN_REPLY_READY;
        }
    }

    if ((control.bit.RW == RC_CAN_PARA_WRITE) &&
        (is_calibration_parameter != 0U))
    {
        uint32_t request_value = RC_CAN_ReadU32LE(&data[4]);
        if (control.bit.datatype != FC_TYPE_U8)
            parameter_result = FC_ERR_TYPE;
        else if (request_value > 1U)
            parameter_result = FC_ERR_RANGE;
        else if (fc_controlAuthority != MOTOR_CONTROL_AUTHORITY_CAN)
            parameter_result = FC_ERR_STATE;
        else if (request_value == 1U)
        {
            parameter_result = Motor_RequestElecAngleCalibration() ? FC_OK : FC_ERR_STATE;
            if (parameter_result == FC_OK)
            {
                value.datatype = FC_TYPE_U8;
                value.rawData = 1U;
            }
        }
        else
            parameter_result = Fc_Access(data[0], data[1],
                control.bit.datatype, control.bit.RW, request_value, &value);
    }
    else if ((control.bit.RW == RC_CAN_PARA_RESET) &&
             (is_calibration_parameter != 0U) &&
             (fc_controlAuthority != MOTOR_CONTROL_AUTHORITY_CAN))
        parameter_result = FC_ERR_STATE;
    else if (((control.bit.RW == RC_CAN_PARA_WRITE) ||
              (control.bit.RW == RC_CAN_PARA_RESET)) &&
             (is_encoder_calibration_parameter != 0U) &&
             (fc_controlAuthority != MOTOR_CONTROL_AUTHORITY_CAN))
        parameter_result = FC_ERR_STATE;
    else if (((control.bit.RW == RC_CAN_PARA_WRITE) ||
              (control.bit.RW == RC_CAN_PARA_RESET)) &&
             (data[0] == (uint8_t)FC_GROUP_T0) &&
             (data[1] == 26U) &&
             (rcCanT0EncoderCalibrationMode == 0U))
        parameter_result = FC_ERR_STATE;
    else
        parameter_result = Fc_Access(data[0], data[1],
            control.bit.datatype, control.bit.RW,
            RC_CAN_ReadU32LE(&data[4]), &value);

    /* saveToEeprom 只保存本次写入的参数，不调用“保存全部”接口。 */
    if ((parameter_result == FC_OK) &&
        (control.bit.saveToEeprom != 0u))
    {
        parameter_result = Fc_StoreItemToEeprom(parameter_id);
        fc_eepromStatus = (parameter_result == FC_OK) ?
            FC_EEPROM_STATUS_SUCCESS : FC_EEPROM_STATUS_SAVE_FAILED;
    }

    /*
     * T0-03 是写入事件心跳。通知放在 CAN 协议层，不侵入通用功能码模块；
     * 即使上位机重复写入相同数值，也会刷新试运行通信租期。
     */
    if ((parameter_result == FC_OK) &&
        (control.bit.RW == RC_CAN_PARA_WRITE) &&
        (data[0] == (uint8_t)FC_GROUP_T0) &&
        (data[1] == 3U))
    {
        RC_CAN_NotifyHeartbeatWrite();
    }

    /* A2-04 是事件型续租参数；重复写入相同数值同样刷新反馈租期。 */
    if ((parameter_result == FC_OK) &&
        (control.bit.RW == RC_CAN_PARA_WRITE) &&
        (data[0] == (uint8_t)FC_GROUP_A2) &&
        (data[1] == 4U))
    {
        RC_CAN_XMC_RenewFeedbackLease();
    }

    status = (uint8_t)parameter_result;
    if (parameter_result != FC_OK)
    {
        (void)Fc_Access(data[0], data[1], FC_TYPE_NONE,
                        FC_ACCESS_READ, 0U, &value);
    }
    RC_CAN_BuildParameterResponse(response, data[0], data[1], status, &value);
    return RC_CAN_REPLY_READY;
}

static RC_CAN_RESULT_E RC_CAN_ProcessScan(RC_CAN_MSG_T *response)
{
    FC_ACCESS_RESULT value;
    int16_t result;

    result = Fc_Access(2U, 1U, FC_TYPE_NONE,
                       FC_ACCESS_READ, 0U, &value);
    if (result != FC_OK)
    {
        return RC_CAN_IGNORED;
    }
    RC_CAN_XMC_RenewFeedbackLease();
    RC_CAN_BuildParameterResponse(response, 2u, 1u,
                                  RC_CAN_PARA_STATUS_OK, &value);
    return RC_CAN_REPLY_READY;
}

void RC_CAN_ProtocolInit(uint16_t node_address)
{
    if ((node_address >= RC_CAN_NODE_ADDRESS_MIN) &&
        (node_address <= RC_CAN_NODE_ADDRESS_MAX))
    {
        g_rc_can_node_address = node_address;
    }
}

RC_CAN_RESULT_E RC_CAN_Process(const RC_CAN_MSG_T *request,
                               RC_CAN_MSG_T *response)
{
    if ((request == 0) || (response == 0))
    {
        return RC_CAN_IGNORED;
    }

    if (request->can_data_length != RC_CAN_DLC)
    {
        return RC_CAN_IGNORED;
    }

    if (request->can_id ==
        RC_CAN_ID_RC_PARA((uint8_t)g_rc_can_node_address))
    {
        return RC_CAN_ProcessParameter(request, response);
    }

    if (request->can_id ==
        RC_CAN_ID_RC_PARA(RC_CAN_BROADCAST_ADDRESS))
    {
        return RC_CAN_ProcessScan(response);
    }

    return RC_CAN_IGNORED;
}
