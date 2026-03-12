/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: speed_set.h
 ** Description: 
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __SPEED_SET_H__
#define __SPEED_SET_H__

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
typedef struct  {
	int32_t	 i32CmdSpd;
	int32_t  i32CommandNotZeroSpdPre;
	uint8_t   cSpdStopBrakeFlag;
	uint8_t   cSpdStopInvDirFlag;
} stc_spdSet_t;
/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern stc_spdSet_t Motor0_stcSpdSet;
extern uint8_t Demo_start_M2; //only for do test
/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Motor0_SpdSetCmd(void);
extern void DemoRun(void);

#endif 
/* [] END OF FILE */
