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
// 位置命令状态结构体：我没定义，直接拿工程里已经有的来搞了（tmd控制相关的两个不太行，他这个库里面有调用）
//	Motor0_stcAngleSensor.i32PosCtrlEn		位置控制使能标志，1使能位置控制，0关闭位置控制（保持当前转速）
//  Motor0_stcAngleSensor.i32PosAngleTargetValue	目标位置命令 (带符号)，由 Motor0_PosSetSet 更新
//上面两个换Motor0_stcPosSet.i32PosCtrlEn和Motor0_stcPosSet.i32PosAngleTargetValue，避免和位置传感器
//  Motor0_stcAngleSensor.i32PosAngleValue	单圈实际位置 
//  Motor0_stcAngleSensor.i32MechAngleValue	多圈实际位置 = 单圈实际位置 + 累积的圈数 * 每圈bit数 
//  Motor0_stcAngleSensor.i32PosRound      	多圈位置的圈数，正负表示旋转方向'
typedef struct  {
	int32_t	 i32PosCtrlEn;
	int32_t  i32PosAngleTargetValue;
} stc_posSet_t;
/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern stc_posSet_t Motor0_stcPosSet;
/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern int32_t Read_MultiRound_Angle(int32_t value,int32_t *pos_round);
extern void Read_MultiRound_Angle_Reset(void);

extern void Motor0_PosSetCmd(void);

#endif 
/* [] END OF FILE */
