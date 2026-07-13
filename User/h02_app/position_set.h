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
//	Motor0_stcAngleSensor.i32PosCtrlEn		位置控制使能标志，1使能位置控制，0关闭位置控制（保持当前转速）
//  Motor0_stcAngleSensor.i32PosAngleTargetValue	目标位置命令 (带符号)，由 Motor0_PosSetCmd 更新
//上面两个换Motor0_stcPosSet.i32PosCtrlEn和Motor0_stcPosSet.i32PosAngleTargetValue，避免和位置传感器
//  Motor0_stcAngleSensor.i32PosAngleValue	单圈实际位置
//  Motor0_stcAngleSensor.i32MechAngleValue	多圈实际位置 = 单圈实际位置 + 累积的圈数 * 每圈bit数
//  Motor0_stcAngleSensor.i32PosRound      	多圈位置的圈数，正负表示旋转方向
//  i32PosRef                                  轨迹规划器输出的当前参考位置 (Q19)，供位置环PID使用

/** 梯形轨迹规划状态机 */
typedef enum {
    TRAJ_IDLE = 0,      /**< 空闲，无轨迹 */
    TRAJ_ACCEL,         /**< 加速段 */
    TRAJ_CONST,         /**< 匀速段 */
    TRAJ_DECEL,         /**< 减速段 */
    TRAJ_DONE           /**< 轨迹完成，保持目标位置 */
} traj_state_t;

typedef struct  {
	int32_t	 i32PosCtrlEn;              /**< 位置控制使能 */
	int32_t  i32PosAngleTargetValue;    /**< 最终目标位置 (Q19)，由EtherCAT/用户写入 */
	int32_t  i32PosRef;                 /**< 轨迹规划输出的当前参考位置 (Q19)，供PID */
	/* ---- 梯形轨迹规划器状态 ---- */
	traj_state_t eTrajState;            /**< 当前轨迹状态 */
	int32_t  i32TrajStart;              /**< 轨迹起始位置 (Q19) */
	int32_t  i32TrajTargetPrev;         /**< 上一周期目标，用于检测目标变化 */
	int32_t  i32TrajVel;                /**< 当前规划速度 (Q19/ms) */
	int32_t  i32TrajVelMax;             /**< 最大规划速度 (Q19/ms) */
	int32_t  i32TrajAcc;                /**< 加速度 (Q19/ms²) */
	int32_t  i32TrajDec;                /**< 减速度 (Q19/ms²) */
	int32_t  i32TrajSign;               /**< 方向: +1 或 -1 */
	uint8_t  u8TrajEn;                  /**< 轨迹规划使能: 1=PP模式启用, 0=CSP直接到位 */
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

extern __RAM_FUNC void Motor0_PosSetCmd(void);
extern void Motor0_PosTrajInit(void);

#endif 
/* [] END OF FILE */
