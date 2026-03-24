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
#ifndef __POSITION_SET_H__
#define __POSITION_SET_H__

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
// 位置命令状态结构体：
//  i32CmdPosTarget         目标位置命令 (脉冲，带符号)，由 Motor0_PosSetCmd 更新
//  i32CommandNotZeroPosPre 上一次非零位置命令，用于反向检测（反风/随风）
//  cPosStopBrakeFlag       停止时的制动模式：ui_M0_u8StopNormalMode / ui_M0_u8StopInvDir
//  cPosStopInvDirFlag      是否已进入“反向制动”流程 (1: 是)，此时禁止普通运行命令直接开启
typedef struct  {
	int32_t	 i32CmdPosTarget;
	int32_t  i32CommandNotZeroPosPre;
	uint8_t   cPosStopBrakeFlag;
	uint8_t   cPosStopInvDirFlag;
} stc_posSet_t;
/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern stc_posSet_t Motor0_stcPosSet;
/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Motor0_PosSetCmd(void);

#endif 
/* [] END OF FILE */
