/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: Timer0_Event.h
 ** Description: 
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __TIMEREVENT_H__
#define __TIMEREVENT_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct {
	char_t cT1ms;
	char_t cT5ms;
	char_t cT50ms;
	char_t cRelayOn;
	uint8_t u8T1ms;
	uint8_t u8T5ms;
	uint8_t u8T1msCnt;
	uint8_t u8T5msCnt;
	uint8_t u8T50msCnt;
} stc_TimerTrigger_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern stc_TimerTrigger_t Timer_stcTrigger;

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Timer_Init(void); //call in motor_startup function
extern void Timer_Trigger(void); //call in PWM interrupt
extern void Timer0_Event(void); //call in while loop

#endif
