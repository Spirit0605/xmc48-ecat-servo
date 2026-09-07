#include "h03_user\rc_can_protocol.h"
#include "h02_app\f_funcCode.h"

#include <string.h>

volatile uint16_t g_rc_can_node_address = RC_CAN_NODE_ADDRESS_MIN;

volatile uint16_t g_rc_can_live_watch_command = 0u;
volatile uint16_t g_rc_can_live_watch_active = 0u;
volatile uint16_t g_rc_can_live_watch_timeout_ms = 0u;
volatile uint32_t g_rc_can_live_watch_request_count = 0UL;

static uint8_t s_live_watch_cursor;
static uint8_t s_live_watch_sequence;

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

/** @brief 处理上位机通过参数写入（数据库 M0-05）提交的启动/续租请求。 */
static void RC_CAN_LiveWatchServiceRequest(void)
{
    if (g_rc_can_live_watch_command == 0u)
    {
        return;
    }

    g_rc_can_live_watch_command = 0u;
    if (g_rc_can_live_watch_active == 0u)
    {
        s_live_watch_cursor = 0u;
        s_live_watch_sequence = 0u;
    }

    g_rc_can_live_watch_timeout_ms = RC_CAN_LIVE_WATCH_TIMEOUT_MS;
    g_rc_can_live_watch_active = 1u;
    if (g_rc_can_live_watch_request_count < 0xFFFFFFFFUL)
    {
        g_rc_can_live_watch_request_count++;
    }
}

static RC_CAN_RESULT_E RC_CAN_ProcessParameter(const RC_CAN_MSG_T *request,
                                                RC_CAN_MSG_T *response)
{
    const uint8_t *data = request->data.can_data_byte;
    RC_CAN_REQUEST_CONTROL_U control;
    FC_ACCESS_RESULT value;
    uint8_t is_live_watch_request;
    int16_t parameter_result;
    uint8_t status;

    control.all = data[3];
    value.datatype = FC_TYPE_NONE;
    value.rawData = 0u;
    is_live_watch_request =
        (uint8_t)((control.bit.RW == RC_CAN_PARA_WRITE) &&
                  (data[0] == (uint8_t)RC_CAN_LIVE_WATCH_REQUEST_GROUP) &&
                  (data[1] == RC_CAN_LIVE_WATCH_REQUEST_GRADE));

    if ((data[2] != 0u) || (control.bit.reserved != 0u) ||
        (control.bit.RW > RC_CAN_PARA_RESET))
    {
        RC_CAN_BuildParameterResponse(response, data[0], data[1],
            RC_CAN_PARA_STATUS_INVALID_OPERATION, 0);
        return RC_CAN_REPLY_READY;
    }

    if (control.bit.saveToEeprom != 0u)
    {
        RC_CAN_BuildParameterResponse(response, data[0], data[1],
            RC_CAN_PARA_STATUS_INVALID_OPERATION, 0);
        return RC_CAN_REPLY_READY;
    }

    parameter_result = Fc_Access(data[0], data[1],
        control.bit.datatype, control.bit.RW,
        RC_CAN_ReadU32LE(&data[4]), &value);

    if ((parameter_result == FC_OK) && (is_live_watch_request != 0u))
    {
        RC_CAN_LiveWatchServiceRequest();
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
    RC_CAN_BuildParameterResponse(response, 2u, 1u,
                                  RC_CAN_PARA_STATUS_OK, &value);
    return RC_CAN_REPLY_READY;
}

void RC_CAN_ProtocolInit(uint16_t node_address)
{
    g_rc_can_live_watch_command = 0u;
    g_rc_can_live_watch_active = 0u;
    g_rc_can_live_watch_timeout_ms = 0u;
    g_rc_can_live_watch_request_count = 0UL;
    s_live_watch_cursor = 0u;
    s_live_watch_sequence = 0u;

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

RC_CAN_RESULT_E RC_CAN_LiveWatch1ms(RC_CAN_MSG_T *response)
{
#if FC_LIVE_WATCH_COUNT > 0U
    const FC_PARAMETER_ADDRESS *parameter;
    FC_ACCESS_RESULT value;
    int16_t result;

    if ((response == 0) || (g_rc_can_live_watch_active == 0u))
    {
        return RC_CAN_IGNORED;
    }

    parameter = &g_fcLiveWatchParameters[s_live_watch_cursor];

    value.datatype = FC_TYPE_NONE;
    value.rawData = 0u;
    result = Fc_Access(parameter->group, parameter->grade, FC_TYPE_NONE,
                       FC_ACCESS_READ, 0u, &value);
    RC_CAN_BuildParameterResponse(response, (uint8_t)parameter->group,
                                  (uint8_t)parameter->grade,
                                  (uint8_t)result, &value);
    response->can_id =
        RC_CAN_ID_FB_LIVE_WATCH((uint8_t)g_rc_can_node_address);
    response->data.can_data_byte[2] = s_live_watch_sequence++;

    s_live_watch_cursor++;
    if (s_live_watch_cursor >= FC_LIVE_WATCH_COUNT)
    {
        s_live_watch_cursor = 0u;
    }

    if (g_rc_can_live_watch_timeout_ms > 0u)
    {
        g_rc_can_live_watch_timeout_ms--;
    }
    if (g_rc_can_live_watch_timeout_ms == 0u)
    {
        g_rc_can_live_watch_active = 0u;
    }
    return RC_CAN_REPLY_READY;
#else
    (void)response;
    return RC_CAN_IGNORED;
#endif
}
