#ifndef RC_CAN_XMC_H
#define RC_CAN_XMC_H

#include <stdint.h>

/* XMC4800/DAVE MultiCAN hardware adapter for RC_CAN protocol. */
void RC_CAN_XMC_Init(uint16_t node_address);
void RC_CAN_XMC_IRQHandler(void);
void RC_CAN_XMC_1msTask(void);
void RC_CAN_XMC_RenewFeedbackLease(void);
/* Shared status serialization; does not transmit or access CAN message objects. */
void RC_CAN_XMC_BuildFeedback(uint8_t status[8], uint8_t motion[8]);

typedef struct
{
    uint32_t rx_count;
    uint32_t tx_count;
    uint32_t tx_busy_count;
    uint32_t rx_lost_count;
    uint32_t error_count;
    uint32_t alert_count;
} RC_CAN_STATUS_T;

extern volatile RC_CAN_STATUS_T g_rc_can_status;

#endif
