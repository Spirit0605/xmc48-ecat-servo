#include "DAVE.h"
#include "h03_user\rc_can_protocol.h"
#include "h03_user\rc_can_xmc.h"

#include <string.h>

#define RC_CAN_STANDARD_ID_MAX  0x7FFu
#define RC_CAN_EXTENDED_ID_MAX  0x1FFFFFFFUL

volatile RC_CAN_STATUS_T g_rc_can_status = {0u, 0u, 0u, 0u, 0u, 0u};

static RC_CAN_MSG_T s_pending_tx;
static uint8_t s_pending_tx_valid;
static uint8_t s_local_node_address;

static uint8_t RC_CAN_XMC_TransmitNow(const RC_CAN_MSG_T *message)
{
    uint32_t status;
    uint32_t data_words[2] = {0u, 0u};
    XMC_CAN_MO_t *tx_mo = CAN_NODE_0_LMO_02_Config.mo_ptr;

    if ((message == 0) ||
        (message->can_id > RC_CAN_EXTENDED_ID_MAX) ||
        (message->can_data_length > 8u))
    {
        g_rc_can_status.error_count++;
        return 0u;
    }

    status = CAN_NODE_MO_GetStatus(&CAN_NODE_0_LMO_02_Config);
    if ((status & XMC_CAN_MO_STATUS_TX_REQUEST) != 0u)
    {
        return 0u;
    }

    memcpy(data_words,
           message->data.can_data_byte,
           message->can_data_length);

    if (message->can_id <= RC_CAN_STANDARD_ID_MAX)
    {
        XMC_CAN_MO_SetStandardID(tx_mo);
    }
    else
    {
        XMC_CAN_MO_SetExtendedID(tx_mo);
    }
    XMC_CAN_MO_SetIdentifier(tx_mo, message->can_id);
    XMC_CAN_MO_SetDataLengthCode(tx_mo, message->can_data_length);

    if (CAN_NODE_MO_UpdateData(&CAN_NODE_0_LMO_02_Config,
                               (uint8_t *)data_words) !=
        CAN_NODE_STATUS_SUCCESS)
    {
        g_rc_can_status.error_count++;
        return 0u;
    }

    if (CAN_NODE_MO_Transmit(&CAN_NODE_0_LMO_02_Config) !=
        CAN_NODE_STATUS_SUCCESS)
    {
        return 0u;
    }

    g_rc_can_status.tx_count++;
    return 1u;
}

static void RC_CAN_XMC_SendOrQueue(const RC_CAN_MSG_T *message,
                                   uint8_t reply_priority)
{
    if (RC_CAN_XMC_TransmitNow(message) != 0u)
    {
        return;
    }

    g_rc_can_status.tx_busy_count++;

    /* A command response may replace a queued periodic feedback frame. */
    if ((s_pending_tx_valid == 0u) || (reply_priority != 0u))
    {
        s_pending_tx = *message;
        s_pending_tx_valid = 1u;
    }
}

static void RC_CAN_XMC_SendPending(void)
{
    if ((s_pending_tx_valid != 0u) &&
        (RC_CAN_XMC_TransmitNow(&s_pending_tx) != 0u))
    {
        s_pending_tx_valid = 0u;
    }
}

/** @brief 将已有 DAVE LMO 重配为 29 位扩展帧接收 MO。 */
static void RC_CAN_XMC_ConfigRx(const CAN_NODE_LMO_t *lmo,
                                uint32_t identifier,
                                uint32_t identifier_mask)
{
    XMC_CAN_MO_t *mo = lmo->mo_ptr;

    mo->can_mo_type = XMC_CAN_MO_TYPE_RECMSGOBJ;
    mo->can_id_mode = XMC_CAN_FRAME_TYPE_EXTENDED_29BITS;
    mo->can_identifier = identifier;
    mo->can_id_mask = identifier_mask;
    mo->can_ide_mask = 1u;
    mo->can_data_length = RC_CAN_DLC;

    XMC_CAN_MO_Config(mo);
    XMC_CAN_MO_SetEventNodePointer(mo,
                                   XMC_CAN_MO_POINTER_EVENT_RECEIVE,
                                   CAN_NODE_0_LMO_04_Config.rx_sr);
    XMC_CAN_MO_EnableEvent(mo, XMC_CAN_MO_EVENT_RECEIVE);
}

void RC_CAN_XMC_Init(uint16_t node_address)
{
    RC_CAN_ProtocolInit(node_address);
    memset(&s_pending_tx, 0, sizeof(s_pending_tx));
    s_pending_tx_valid = 0u;
    s_local_node_address = (uint8_t)g_rc_can_node_address;

    g_rc_can_status.rx_count = 0u;
    g_rc_can_status.tx_count = 0u;
    g_rc_can_status.tx_busy_count = 0u;
    g_rc_can_status.rx_lost_count = 0u;
    g_rc_can_status.error_count = 0u;
    g_rc_can_status.alert_count = 0u;

    /* LMO_04 同时接收本机参数请求和 Live Watch 请求（忽略 ID Bit17）。 */
    RC_CAN_XMC_ConfigRx(&CAN_NODE_0_LMO_04_Config,
        RC_CAN_ID_RC_PARA(s_local_node_address), 0x1FFDFFFFUL);
    /* LMO_03 只精确接收广播参数扫描请求。 */
    RC_CAN_XMC_ConfigRx(&CAN_NODE_0_LMO_03_Config,
        RC_CAN_ID_RC_PARA(RC_CAN_BROADCAST_ADDRESS),
        RC_CAN_EXTENDED_ID_MAX);

    CAN_NODE_MO_ClearStatus(&CAN_NODE_0_LMO_02_Config,
                            XMC_CAN_MO_RESET_STATUS_TX_PENDING);
}

/** @brief 处理一个接收 MO，并把协议响应送入发送队列。 */
static void RC_CAN_XMC_ProcessRxMo(const CAN_NODE_LMO_t *lmo)
{
    uint32_t status;
    RC_CAN_MSG_T rx_message;
    RC_CAN_MSG_T tx_message;
    RC_CAN_RESULT_E result;
    XMC_CAN_MO_t *rx_mo = lmo->mo_ptr;

    status = CAN_NODE_MO_GetStatus(lmo);
    if ((status & XMC_CAN_MO_STATUS_MESSAGE_LOST) != 0u)
    {
        g_rc_can_status.rx_lost_count++;
        CAN_NODE_MO_ClearStatus(lmo,
                                XMC_CAN_MO_RESET_STATUS_MESSAGE_LOST);
    }

    if ((status & XMC_CAN_MO_STATUS_RX_PENDING) != 0u)
    {
        CAN_NODE_MO_ClearStatus(lmo,
                                XMC_CAN_MO_RESET_STATUS_RX_PENDING);

        if (XMC_CAN_MO_Receive(rx_mo) == XMC_CAN_STATUS_SUCCESS)
        {
            rx_message.can_id = rx_mo->can_identifier;
            rx_message.can_data_length = rx_mo->can_data_length;
            memcpy(rx_message.data.can_data,
                   rx_mo->can_data,
                   sizeof(rx_message.data.can_data));

            g_rc_can_status.rx_count++;
            result = RC_CAN_Process(&rx_message, &tx_message);
            if (result == RC_CAN_REPLY_READY)
            {
                RC_CAN_XMC_SendOrQueue(&tx_message, 1u);
            }
        }
        else
        {
            g_rc_can_status.error_count++;
        }
    }

}

void RC_CAN_XMC_IRQHandler(void)
{
    uint32_t status;
    uint32_t node_status;

    RC_CAN_XMC_ProcessRxMo(&CAN_NODE_0_LMO_04_Config);
    RC_CAN_XMC_ProcessRxMo(&CAN_NODE_0_LMO_03_Config);

    status = CAN_NODE_MO_GetStatus(&CAN_NODE_0_LMO_02_Config);
    if ((status & XMC_CAN_MO_STATUS_TX_PENDING) != 0u)
    {
        CAN_NODE_MO_ClearStatus(&CAN_NODE_0_LMO_02_Config,
                                XMC_CAN_MO_RESET_STATUS_TX_PENDING);
        RC_CAN_XMC_SendPending();
    }

    node_status = CAN_NODE_GetStatus(&CAN_NODE_0);
    if ((node_status & XMC_CAN_NODE_STATUS_ALERT_WARNING) != 0u)
    {
        g_rc_can_status.alert_count++;
        CAN_NODE_ClearStatus(&CAN_NODE_0,
                              XMC_CAN_NODE_STATUS_ALERT_WARNING);
    }
}

void RC_CAN_XMC_1msTask(void)
{
    uint8_t current_address = (uint8_t)g_rc_can_node_address;
    RC_CAN_MSG_T live_watch_message;

    RC_CAN_XMC_SendPending();

    if (RC_CAN_LiveWatch1ms(&live_watch_message) == RC_CAN_REPLY_READY)
    {
        RC_CAN_XMC_SendOrQueue(&live_watch_message, 0u);
    }

    if ((current_address != s_local_node_address) &&
        (current_address >= RC_CAN_NODE_ADDRESS_MIN) &&
        (current_address <= RC_CAN_NODE_ADDRESS_MAX))
    {
        RC_CAN_XMC_ConfigRx(&CAN_NODE_0_LMO_04_Config,
                            RC_CAN_ID_RC_PARA(current_address),
                            0x1FFDFFFFUL);
        s_local_node_address = current_address;
    }
}
