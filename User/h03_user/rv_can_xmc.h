#ifndef RV_CAN_XMC_H
#define RV_CAN_XMC_H

#include <stdint.h>

/* XMC4800/DAVE MultiCAN hardware adapter for rv_can_slave. */
void RV_CAN_XMC_Init(uint16_t motor_id);
void RV_CAN_XMC_IRQHandler(void);
void RV_CAN_XMC_1msTask(void);

typedef struct
{
    uint32_t rx_count;
    uint32_t tx_count;
    uint32_t tx_busy_count;
    uint32_t rx_lost_count;
    uint32_t error_count;
    uint32_t alert_count;
} RV_CAN_STATUS_T;

extern volatile RV_CAN_STATUS_T g_rv_can_status;

#endif
