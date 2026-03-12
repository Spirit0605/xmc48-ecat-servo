/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: power_speed_limitation.h
 ** Description: 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __POWERLIMIT_H__
#define __POWERLIMIT_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"
#include "h01_module\filter.h"
#include "h01_module\pid.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct {
	/* control parameters*/
    uint8_t u8PowerSpdLimitEn;    // en or dis power speed limit
	uint8_t u8PowerSpdLimitMode;  // power limit mode
	int32_t i32PowerRefMaxW;      // max reference power
	uint8_t  u8PiRegulateCnt;     // (ms) PI regulate counter
	uint8_t  u8PiRegulateCycleMs; // (ms) PI regulate cycle
	uint8_t  u8Mode1TargetSpdLimitFlg;  // (flag) limit target speed in POWER_LIMIT_BY_SPEED_DOWN
	uint32_t u32PowerOverCnt;     // (ms) over power protect counter 
	uint32_t u32PowerOverCntMaxMs; // (ms) over power protect cycle 
	uint32_t u32PowerFaultClearTime5Ms; // (ms) clear fault code after power fault happen
	stc_pid_t stcPiPower;
	/* output current or speed limit */
	int32_t i32Q8_SpdPiCurrentMax;     // output the max current to speed PI regulator in the mode of POWER_LIMIT_BY_CURRENT_DOWN
	int32_t i32Q8_TargetSpdHz;  // output the reference speed to speed pi regulator in the mode of POWER_LIMIT_BY_SPEED_DOWN
} stc_powerSpdLimit_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Motor_PowerSpdLimt(int32_t MotorPower, int32_t MotorSpdRpm, int32_t MotorCmdSpdRpm, int32_t IqRefMax, stc_powerSpdLimit_t* pstc);
extern void Motor_PowerFaultClear(stc_powerSpdLimit_t* pstc);
#endif
