/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: ISR.h
 ** Description: head file for isr.c
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

#ifndef __ISR_H__
#define __ISR_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"
#include "h02_app\motor_ctrl.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/
#define MT_MULTI_RW_BUF_LEN 4
#define MT6816_MULTI_RW_BUF_LEN 2//3

#define MU150_MULTI_RW_BUF_LEN 4//3
/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern uint8_t UartReceiveFlag;

//extern int32_t AngleValue;
//extern float FAngle;
extern uint8_t MT_tx_buffer[MT_MULTI_RW_BUF_LEN];
extern uint8_t MT_rx_buffer[MT_MULTI_RW_BUF_LEN];

extern uint8_t MU150_tx_buffer[MU150_MULTI_RW_BUF_LEN];
extern uint8_t MU150_rx_buffer[MU150_MULTI_RW_BUF_LEN];

extern uint8_t MT6816_tx_buffer1[MT6816_MULTI_RW_BUF_LEN];
extern uint8_t MT6816_rx_buffer1[MT6816_MULTI_RW_BUF_LEN];
extern uint8_t MT6816_tx_buffer2[MT6816_MULTI_RW_BUF_LEN];
extern uint8_t MT6816_rx_buffer2[MT6816_MULTI_RW_BUF_LEN];

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/

#endif /* __ISR_H__ */

