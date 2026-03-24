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
// 速度命令状态结构体：
//  i32CmdSpd               当前执行的速度命令 (RPM，带符号)，由 Motor0_SpdSetCmd 更新
//  i32CommandNotZeroSpdPre 上一次非零速度命令，用于反向检测（反风/随风）
//  cSpdStopBrakeFlag       停止时的制动模式：ui_M0_u8StopNormalMode / ui_M0_u8StopInvDir
//  cSpdStopInvDirFlag      是否已进入“反向制动”流程 (1: 是)，此时禁止普通运行命令直接开启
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
