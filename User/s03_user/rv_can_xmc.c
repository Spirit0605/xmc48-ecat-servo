#include "DAVE.h"
#include "h03_user\rv_can_slave.h"
#include "h03_user\rv_can_xmc.h"
#include "h03_user\rv_motor_bridge.h"

#include <string.h>

#define RV_CAN_STANDARD_ID_MAX  0x7FFu
#define RV_CAN_EXTENDED_ID_MAX  0x1FFFFFFFUL

volatile RV_CAN_STATUS_T g_rv_can_status = {0u, 0u, 0u, 0u, 0u, 0u};

static RV_CAN_MSG_T s_pending_tx;
static uint8_t s_pending_tx_valid;

static uint8_t RV_CAN_XMC_TransmitNow(const RV_CAN_MSG_T *message)
{
    uint32_t status;
    uint32_t data_words[2] = {0u, 0u};
    XMC_CAN_MO_t *tx_mo = CAN_NODE_0_LMO_02_Config.mo_ptr;

    if ((message == 0) ||
        (message->can_id > RV_CAN_EXTENDED_ID_MAX) ||
        (message->can_data_length > 8u))
    {
        g_rv_can_status.error_count++;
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

    if (message->can_id <= RV_CAN_STANDARD_ID_MAX)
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
        g_rv_can_status.error_count++;
        return 0u;
    }

    if (CAN_NODE_MO_Transmit(&CAN_NODE_0_LMO_02_Config) !=
        CAN_NODE_STATUS_SUCCESS)
    {
        return 0u;
    }

    g_rv_can_status.tx_count++;
    return 1u;
}

static void RV_CAN_XMC_SendOrQueue(const RV_CAN_MSG_T *message,
                                   uint8_t reply_priority)
{
    if (RV_CAN_XMC_TransmitNow(message) != 0u)
    {
        return;
    }

    g_rv_can_status.tx_busy_count++;

    /* A command response may replace a queued periodic feedback frame. */
    if ((s_pending_tx_valid == 0u) || (reply_priority != 0u))
    {
        s_pending_tx = *message;
        s_pending_tx_valid = 1u;
    }
}

static void RV_CAN_XMC_SendPending(void)
{
    if ((s_pending_tx_valid != 0u) &&
        (RV_CAN_XMC_TransmitNow(&s_pending_tx) != 0u))
    {
        s_pending_tx_valid = 0u;
    }
}

void RV_CAN_XMC_Init(uint16_t motor_id)
{
    XMC_CAN_MO_t *rx_mo = CAN_NODE_0_LMO_04_Config.mo_ptr;

    RV_CAN_Slave_Init(motor_id);
    RV_MotorBridge_Init();
    memset(&s_pending_tx, 0, sizeof(s_pending_tx));
    s_pending_tx_valid = 0u;

    g_rv_can_status.rx_count = 0u;
    g_rv_can_status.tx_count = 0u;
    g_rv_can_status.tx_busy_count = 0u;
    g_rv_can_status.rx_lost_count = 0u;
    g_rv_can_status.error_count = 0u;
    g_rv_can_status.alert_count = 0u;

    /* LMO_04 接收标准帧和扩展帧，具体 ID 由协议层过滤。 */
    XMC_CAN_MO_ResetStatus(rx_mo, XMC_CAN_MO_RESET_STATUS_MESSAGE_VALID);
    XMC_CAN_MO_SetStandardID(rx_mo);
    XMC_CAN_MO_SetIdentifier(rx_mo, 0u);
    XMC_CAN_MO_SetAcceptanceMask(rx_mo, 0u);
    XMC_CAN_MO_AcceptStandardAndExtendedID(rx_mo);
    XMC_CAN_MO_ResetStatus(rx_mo,
                           XMC_CAN_MO_RESET_STATUS_RX_PENDING |
                           XMC_CAN_MO_RESET_STATUS_NEW_DATA |
                           XMC_CAN_MO_RESET_STATUS_MESSAGE_LOST);
    XMC_CAN_MO_SetStatus(rx_mo, XMC_CAN_MO_SET_STATUS_MESSAGE_VALID);

    CAN_NODE_MO_ClearStatus(&CAN_NODE_0_LMO_02_Config,
                            XMC_CAN_MO_RESET_STATUS_TX_PENDING);
}

void RV_CAN_XMC_IRQHandler(void)
{
    uint32_t status;
    uint32_t node_status;
    RV_CAN_MSG_T rx_message;
    RV_CAN_MSG_T tx_message;
    RV_CAN_RESULT_E result;
    XMC_CAN_MO_t *rx_mo = CAN_NODE_0_LMO_04_Config.mo_ptr;

    status = CAN_NODE_MO_GetStatus(&CAN_NODE_0_LMO_04_Config);
    if ((status & XMC_CAN_MO_STATUS_MESSAGE_LOST) != 0u)
    {
        g_rv_can_status.rx_lost_count++;
        CAN_NODE_MO_ClearStatus(&CAN_NODE_0_LMO_04_Config,
                                XMC_CAN_MO_RESET_STATUS_MESSAGE_LOST);
    }

    if ((status & XMC_CAN_MO_STATUS_RX_PENDING) != 0u)
    {
        CAN_NODE_MO_ClearStatus(&CAN_NODE_0_LMO_04_Config,
                                XMC_CAN_MO_RESET_STATUS_RX_PENDING);

        if (XMC_CAN_MO_Receive(rx_mo) == XMC_CAN_STATUS_SUCCESS)
        {
            rx_message.can_id = rx_mo->can_identifier;
            rx_message.can_data_length = rx_mo->can_data_length;
            memcpy(rx_message.data.can_data,
                   rx_mo->can_data,
                   sizeof(rx_message.data.can_data));

            g_rv_can_status.rx_count++;
            result = RV_CAN_Slave_Process(&rx_message, &tx_message);
            if (result == RV_CAN_REPLY_READY)
            {
                RV_CAN_XMC_SendOrQueue(&tx_message, 1u);
            }
        }
        else
        {
            g_rv_can_status.error_count++;
        }
    }

    status = CAN_NODE_MO_GetStatus(&CAN_NODE_0_LMO_02_Config);
    if ((status & XMC_CAN_MO_STATUS_TX_PENDING) != 0u)
    {
        CAN_NODE_MO_ClearStatus(&CAN_NODE_0_LMO_02_Config,
                                XMC_CAN_MO_RESET_STATUS_TX_PENDING);
        RV_CAN_XMC_SendPending();
    }

    node_status = CAN_NODE_GetStatus(&CAN_NODE_0);
    if ((node_status & XMC_CAN_NODE_STATUS_ALERT_WARNING) != 0u)
    {
        g_rv_can_status.alert_count++;
        CAN_NODE_ClearStatus(&CAN_NODE_0,
                              XMC_CAN_NODE_STATUS_ALERT_WARNING);
    }
}

void RV_CAN_XMC_1msTask(void)
{
    RV_CAN_MSG_T auto_message;
    uint8_t auto_feedback_ready;

    RV_CAN_XMC_SendPending();
    auto_feedback_ready = RV_CAN_Slave_1msTask(&auto_message);

    /* Timeout/stop events are generated above and applied here immediately. */
    RV_MotorBridge_1msTask();

    if (auto_feedback_ready != 0u)
    {
        /* Rebuild after publishing the latest real motor feedback. */
        RV_CAN_Slave_BuildAutoFeedback(&auto_message);
        RV_CAN_XMC_SendOrQueue(&auto_message, 0u);
    }
}
