#include "DAVE.h"
#include "h03_user/usb_debug.h"
#include "h03_user/usb_debug_protocol.h"
#include "h03_user/rc_can_protocol.h"
#include "h03_user/rc_can_xmc.h"
#include <string.h>

#define USB_DEBUG_TX_DEPTH 8U
#define USB_DEBUG_RX_BUDGET 64U

static volatile uint32_t s_milliseconds;
static USB_DEBUG_PARSER_T s_parser;
static USB_DEBUG_FRAME_T s_request;
static USB_DEBUG_FRAME_T s_last_request;
static USB_DEBUG_FRAME_T s_last_reply;
static uint8_t s_have_last;
static uint8_t s_tx[USB_DEBUG_TX_DEPTH][USB_DEBUG_MAX_FRAME];
static uint16_t s_tx_length[USB_DEBUG_TX_DEPTH];
static uint8_t s_tx_read, s_tx_write, s_tx_count;

static uint16_t ReadU16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void WriteU32(uint8_t *p, uint32_t value)
{
    uint8_t i;
    for (i = 0U; i < 4U; ++i) p[i] = (uint8_t)(value >> (i * 8U));
}

static void Dispatch(const USB_DEBUG_FRAME_T *request, USB_DEBUG_FRAME_T *reply)
{
    RC_CAN_MSG_T rx = {0};
    RC_CAN_MSG_T tx = {0};
    uint16_t group, grade;
    uint8_t operation;
    const FC_DATABASE_INFO *info;

    reply->command = (uint8_t)(request->command | 0x80U);
    reply->sequence = request->sequence;
    reply->length = 1U;
    reply->payload[0] = (uint8_t)FC_ERR_OPERATION;
    if ((request->command == 0x01U) && (request->length == 0U))
    {
        info = Fc_GetDatabaseInfo();
        reply->payload[0] = 0U;
        reply->payload[1] = (uint8_t)g_rc_can_node_address;
        reply->payload[2] = (uint8_t)info->productCode;
        reply->payload[3] = (uint8_t)(info->productCode >> 8);
        WriteU32(&reply->payload[4], fc_firmwareVersion);
        WriteU32(&reply->payload[8], ((uint32_t)info->versionMajor << 16) |
            ((uint32_t)info->versionMinor << 8) | info->versionPatch);
        reply->length = 12U;
    }
    else if ((request->command == 0x20U) && (request->length == 0U))
    {
        reply->payload[0] = 0U;
        RC_CAN_XMC_BuildFeedback(&reply->payload[1], &reply->payload[9]);
        reply->length = 17U;
    }
    else if ((request->command >= 0x10U) && (request->command <= 0x13U))
    {
        operation = ((request->command == 0x10U) ? FC_ACCESS_READ :
                    ((request->command == 0x12U) ? FC_ACCESS_RESET : FC_ACCESS_WRITE));
        if (request->length != ((operation == FC_ACCESS_WRITE) ? 9U : 4U)) return;
        group = ReadU16(&request->payload[0]);
        grade = ReadU16(&request->payload[2]);
        if ((group > 255U) || (grade > 255U))
        {
            reply->payload[0] = (uint8_t)FC_ERR_ARGUMENT;
            return;
        }
        rx.can_id = RC_CAN_ID_RC_PARA(g_rc_can_node_address);
        rx.can_data_length = RC_CAN_DLC;
        rx.data.can_data_byte[0] = (uint8_t)group;
        rx.data.can_data_byte[1] = (uint8_t)grade;
        rx.data.can_data_byte[3] = (uint8_t)(operation << 4);
        if (operation == FC_ACCESS_WRITE)
        {
            if ((request->payload[4] == FC_TYPE_NONE) ||
                (request->payload[4] >= FC_TYPE_MAX))
            {
                reply->payload[0] = (uint8_t)FC_ERR_TYPE;
                return;
            }
            rx.data.can_data_byte[3] |= request->payload[4];
            if (request->command == 0x13U) rx.data.can_data_byte[3] |= 0x40U;
            memcpy(&rx.data.can_data_byte[4], &request->payload[5], 4U);
        }
        /* Reuse the complete service, including calibration and heartbeat events. */
        if (RC_CAN_Process(&rx, &tx) != RC_CAN_REPLY_READY) return;
        reply->payload[0] = (uint8_t)(tx.data.can_data_byte[3] >> 4);
        memcpy(&reply->payload[1], request->payload, 4U);
        reply->payload[5] = (uint8_t)(tx.data.can_data_byte[3] & 0x0FU);
        memcpy(&reply->payload[6], &tx.data.can_data_byte[4], 4U);
        reply->payload[10] = (uint8_t)(tx.can_id & 0xFFU);
        reply->length = 11U;
    }
}

void USB_Debug_Tick1ms(void)
{
    ++s_milliseconds;
}

void USB_Debug_Task(void)
{
    uint16_t budget = USB_DEBUG_RX_BUDGET;
    int8_t byte;
    if (!USBD_VCOM_IsEnumDone() ||
        (USBD_VCOM_cdc_interface.State.LineEncoding.BaudRateBPS == 0U))
    {
        USB_Debug_ParserReset(&s_parser);
        s_tx_read = s_tx_write = s_tx_count = s_have_last = 0U;
        return;
    }

    /* Each reply fits in a single packet; never enter a stream wait loop. */
    Endpoint_SelectEndpoint(USBD_VCOM_cdc_interface.Config.DataINEndpoint.Address);
    if ((s_tx_count != 0U) && Endpoint_IsINReady() &&
        (Endpoint_BytesInEndpoint() == 0U) && Endpoint_IsReadWriteAllowed())
    {
        if (USBD_VCOM_SendData((const int8_t *)s_tx[s_tx_read],
                              s_tx_length[s_tx_read]) == USBD_VCOM_STATUS_SUCCESS)
        {
            s_tx_read = (uint8_t)((s_tx_read + 1U) % USB_DEBUG_TX_DEPTH);
            --s_tx_count;
        }
    }
    /* TX congestion applies bounded backpressure before any command executes. */
    while ((budget-- != 0U) && (s_tx_count < USB_DEBUG_TX_DEPTH) &&
           (USBD_VCOM_BytesReceived() != 0U))
    {
        if (USBD_VCOM_ReceiveByte(&byte) != USBD_VCOM_STATUS_SUCCESS) break;
        if (USB_Debug_Feed(&s_parser, (uint8_t)byte, s_milliseconds, &s_request))
        {
            if (!s_have_last || (s_request.sequence != s_last_request.sequence) ||
                (s_request.command != s_last_request.command) ||
                (s_request.length != s_last_request.length) ||
                (memcmp(s_request.payload, s_last_request.payload, s_request.length) != 0))
            {
                Dispatch(&s_request, &s_last_reply);
                s_last_request = s_request;
                s_have_last = 1U;
            }
            s_tx_length[s_tx_write] = USB_Debug_Encode(&s_last_reply, s_tx[s_tx_write]);
            s_tx_write = (uint8_t)((s_tx_write + 1U) % USB_DEBUG_TX_DEPTH);
            ++s_tx_count;
        }
    }
}
