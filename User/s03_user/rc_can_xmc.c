#include "DAVE.h"
#include "h03_user\rc_can_protocol.h"
#include "h03_user\rc_can_xmc.h"
#include "h02_app\Motor_ctrlInit.h"
#include "h02_app\f_funcCode_generated.h"
#include "h02_app\limitation.h"
#include "h02_app\motor_Ecat2Ctrl.h"
#include "h02_app\motor_SetRunMode.h"
#include "SSC\Src\ecatslv.h"
#include "SSC\Src\cia402appl.h"

#include <string.h>

#define RC_CAN_STANDARD_ID_MAX  0x7FFu
#define RC_CAN_EXTENDED_ID_MAX  0x1FFFFFFFUL
#define RC_CAN_SAVE_REPLY_PRIORITY 2u

volatile RC_CAN_STATUS_T g_rc_can_status = {0u, 0u, 0u, 0u, 0u, 0u};

static RC_CAN_MSG_T s_pending_tx;
static uint8_t s_pending_tx_valid;
static uint8_t s_pending_tx_priority;
static RC_CAN_MSG_T s_pending_save_rx;
static volatile uint8_t s_pending_save_valid;
static uint8_t s_local_node_address;
static uint16_t s_feedback_elapsed_ms;
static volatile uint16_t s_feedback_lease_remaining_ms;

/* DAVE 中新增的两个 TX MO 分别承载状态反馈和运动反馈。 */
#define RC_CAN_FB_STATUS_LMO             CAN_NODE_0_LMO_05_Config
#define RC_CAN_FB_POSITION_VELOCITY_LMO  CAN_NODE_0_LMO_06_Config

static uint32_t RC_CAN_XMC_ClampU32(int32_t value, uint32_t maximum)
{
    if (value <= 0)
    {
        return 0u;
    }
    return ((uint32_t)value > maximum) ? maximum : (uint32_t)value;
}

static int32_t RC_CAN_XMC_ClampS32(int32_t value,
                                   int32_t minimum,
                                   int32_t maximum)
{
    if (value < minimum)
    {
        return minimum;
    }
    return (value > maximum) ? maximum : value;
}

static uint8_t RC_CAN_XMC_GetDriveState(void)
{
    if (Motor0_stcRunPar.u32ErrorType != 0u)
    {
        return 2u;
    }
    return (Motor0_stcRunPar.u8Status == MOTOR_RUNNING) ? 0u : 1u;
}

void RC_CAN_XMC_BuildFeedback(uint8_t status[8], uint8_t motion[8])
{
    uint64_t payload = 0u;
    int32_t current_deciamp;
    int32_t torque_deci_nm;
    uint8_t i;
    uint32_t position = (uint32_t)LocalAxes[0].Objects.objPositionActualValue;
    uint32_t velocity = (uint32_t)LocalAxes[0].Objects.objVelocityActualValue;

    current_deciamp = RC_CAN_XMC_ClampS32(
        (CV0_stcLimit.i32Q8_IsUse * 10 + 128) >> 8, -32768, 32767);
#if (TorqueSensorEnable == 1U)
    torque_deci_nm = (TorqueSensor.u8Valid != 0U) ?
        (int32_t)(TorqueSensor.fTorqueNm * 10.0f) :
        (int32_t)(Motor_GetTorque() * 10.0f / 256.0f);
#else
    torque_deci_nm = (int32_t)(Motor_GetTorque() * 10.0f / 256.0f);
#endif
    torque_deci_nm = RC_CAN_XMC_ClampS32(torque_deci_nm, -32768, 32767);

    payload |= (uint64_t)(nAlStatus & STATE_MASK);
    payload |= (uint64_t)(RC_CAN_XMC_GetDriveState() & 0x03u) << 4;
    /* 协议信号名沿用 sBrakeCtrl，发送值取实际完成状态而非控制请求。 */
    payload |= (uint64_t)(Motor_BrakeIsReleased() & 0x03u) << 6;
    payload |= (uint64_t)((uint16_t)LocalAxes[0].Objects.objModesOfOperationDisplay &
                          0x0Fu) << 8;
    payload |= (uint64_t)((uint8_t)Set_RunMode & 0x03u) << 12;
    payload |= (uint64_t)(fc_controlAuthority & 0x03u) << 14;
    payload |= (uint64_t)RC_CAN_XMC_ClampU32(
        Motor0_stcRunPar.i32Q0_Vbus, 0xFFu) << 16;
    payload |= (uint64_t)RC_CAN_XMC_ClampU32(
        (int32_t)Motor0_stcProtectIpmTemp.i16Temperature + 50, 0xFFu) << 24;
    payload |= (uint64_t)(uint16_t)current_deciamp << 32;
    payload |= (uint64_t)(uint16_t)torque_deci_nm << 48;

    for (i = 0U; i < 8U; ++i) status[i] = (uint8_t)(payload >> (i * 8U));
    for (i = 0U; i < 4U; ++i)
    {
        motion[i] = (uint8_t)(position >> (i * 8U));
        motion[i + 4U] = (uint8_t)(velocity >> (i * 8U));
    }
}

static void RC_CAN_XMC_SendFbStatus(void)
{
    uint32_t data_words[2];
    uint8_t motion[8];
    if ((CAN_NODE_MO_GetStatus(&RC_CAN_FB_STATUS_LMO) &
         XMC_CAN_MO_STATUS_TX_REQUEST) != 0u)
    {
        g_rc_can_status.tx_busy_count++;
        return;
    }
    RC_CAN_XMC_BuildFeedback((uint8_t *)data_words, motion);
    if ((CAN_NODE_MO_UpdateData(&RC_CAN_FB_STATUS_LMO,
                                (uint8_t *)data_words) != CAN_NODE_STATUS_SUCCESS) ||
        (CAN_NODE_MO_Transmit(&RC_CAN_FB_STATUS_LMO) != CAN_NODE_STATUS_SUCCESS))
    {
        g_rc_can_status.error_count++;
        return;
    }
    g_rc_can_status.tx_count++;
}

static void RC_CAN_XMC_SendPositionVelocity(void)
{
    uint32_t data_words[2];

    if ((CAN_NODE_MO_GetStatus(&RC_CAN_FB_POSITION_VELOCITY_LMO) &
         XMC_CAN_MO_STATUS_TX_REQUEST) != 0u)
    {
        g_rc_can_status.tx_busy_count++;
        return;
    }

    data_words[0] = (uint32_t)LocalAxes[0].Objects.objPositionActualValue;
    data_words[1] = (uint32_t)LocalAxes[0].Objects.objVelocityActualValue;
    if ((CAN_NODE_MO_UpdateData(&RC_CAN_FB_POSITION_VELOCITY_LMO,
                                (uint8_t *)data_words) != CAN_NODE_STATUS_SUCCESS) ||
        (CAN_NODE_MO_Transmit(&RC_CAN_FB_POSITION_VELOCITY_LMO) !=
         CAN_NODE_STATUS_SUCCESS))
    {
        g_rc_can_status.error_count++;
        return;
    }
    g_rc_can_status.tx_count++;
}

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
    if ((s_pending_tx_valid == 0u) ||
        ((reply_priority != 0u) &&
         (s_pending_tx_priority != RC_CAN_SAVE_REPLY_PRIORITY)))
    {
        s_pending_tx = *message;
        s_pending_tx_priority = reply_priority;
        s_pending_tx_valid = 1u;
    }
}

static void RC_CAN_XMC_SendPending(void)
{
    if ((s_pending_tx_valid != 0u) &&
        (RC_CAN_XMC_TransmitNow(&s_pending_tx) != 0u))
    {
        s_pending_tx_valid = 0u;
        s_pending_tx_priority = 0u;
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
    s_pending_tx_priority = 0u;
    s_pending_save_valid = 0u;
    s_local_node_address = (uint8_t)g_rc_can_node_address;
    s_feedback_elapsed_ms = 0u;
    s_feedback_lease_remaining_ms = 0u;

    g_rc_can_status.rx_count = 0u;
    g_rc_can_status.tx_count = 0u;
    g_rc_can_status.tx_busy_count = 0u;
    g_rc_can_status.rx_lost_count = 0u;
    g_rc_can_status.error_count = 0u;
    g_rc_can_status.alert_count = 0u;

    /* LMO_04 精确接收本机参数请求。 */
    RC_CAN_XMC_ConfigRx(&CAN_NODE_0_LMO_04_Config,
        RC_CAN_ID_RC_PARA(s_local_node_address),
        RC_CAN_EXTENDED_ID_MAX);
    /* LMO_03 只精确接收广播参数扫描请求。 */
    RC_CAN_XMC_ConfigRx(&CAN_NODE_0_LMO_03_Config,
        RC_CAN_ID_RC_PARA(RC_CAN_BROADCAST_ADDRESS),
        RC_CAN_EXTENDED_ID_MAX);

    /* MO 的资源分配和初始化已由 DAVE 完成，这里只绑定协议属性。 */
    XMC_CAN_MO_SetExtendedID(RC_CAN_FB_STATUS_LMO.mo_ptr);
    XMC_CAN_MO_SetIdentifier(RC_CAN_FB_STATUS_LMO.mo_ptr,
                             RC_CAN_ID_FB_STATUS);
    XMC_CAN_MO_SetDataLengthCode(RC_CAN_FB_STATUS_LMO.mo_ptr, RC_CAN_DLC);
    XMC_CAN_MO_SetExtendedID(RC_CAN_FB_POSITION_VELOCITY_LMO.mo_ptr);
    XMC_CAN_MO_SetIdentifier(RC_CAN_FB_POSITION_VELOCITY_LMO.mo_ptr,
                             RC_CAN_ID_FB_POSITION_VELOCITY);
    XMC_CAN_MO_SetDataLengthCode(RC_CAN_FB_POSITION_VELOCITY_LMO.mo_ptr,
                                 RC_CAN_DLC);

    CAN_NODE_MO_ClearStatus(&CAN_NODE_0_LMO_02_Config,
                            XMC_CAN_MO_RESET_STATUS_TX_PENDING);
}

void RC_CAN_XMC_RenewFeedbackLease(void)
{
    s_feedback_lease_remaining_ms = RC_CAN_FEEDBACK_LEASE_MS;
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
            if (rx_message.can_id ==
                RC_CAN_ID_RC_PARA(s_local_node_address))
            {
                if ((s_pending_save_valid != 0u) ||
                    ((s_pending_tx_valid != 0u) &&
                     (s_pending_tx_priority == RC_CAN_SAVE_REPLY_PRIORITY)))
                {
                    RC_CAN_BuildBusyResponse(&rx_message, &tx_message);
                    RC_CAN_XMC_SendOrQueue(&tx_message, 1u);
                    return;
                }
                if ((rx_message.can_data_length == RC_CAN_DLC) &&
                    ((rx_message.data.can_data_byte[3] & 0x40u) != 0u))
                {
                    s_pending_save_rx = rx_message;
                    s_pending_save_valid = 1u;
                    return; /* Flash commit belongs to the main loop, not the CAN ISR. */
                }
            }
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
    uint8_t current_address;
    uint16_t feedback_period_ms;
    RC_CAN_MSG_T response;

    RC_CAN_XMC_SendPending();
    if (s_pending_save_valid != 0u)
    {
        if (RC_CAN_Process(&s_pending_save_rx, &response) == RC_CAN_REPLY_READY)
        {
            RC_CAN_XMC_SendOrQueue(&response, RC_CAN_SAVE_REPLY_PRIORITY);
        }
        s_pending_save_valid = 0u;
    }

    current_address = (uint8_t)g_rc_can_node_address;
    feedback_period_ms = fc_canStatusFeedbackPeriodMs;

    if ((s_feedback_lease_remaining_ms == 0u) ||
        (feedback_period_ms == 0u))
    {
        s_feedback_elapsed_ms = 0u;
    }
    else
    {
        s_feedback_lease_remaining_ms--;
        s_feedback_elapsed_ms++;
        if (s_feedback_elapsed_ms >= feedback_period_ms)
        {
            s_feedback_elapsed_ms = 0u;
            RC_CAN_XMC_SendFbStatus();
            RC_CAN_XMC_SendPositionVelocity();
        }
    }

    if ((current_address != s_local_node_address) &&
        (current_address >= RC_CAN_NODE_ADDRESS_MIN) &&
        (current_address <= RC_CAN_NODE_ADDRESS_MAX))
    {
        RC_CAN_XMC_ConfigRx(&CAN_NODE_0_LMO_04_Config,
                            RC_CAN_ID_RC_PARA(current_address),
                            RC_CAN_EXTENDED_ID_MAX);
        s_local_node_address = current_address;
    }
}
