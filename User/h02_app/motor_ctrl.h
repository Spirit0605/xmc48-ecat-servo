/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: motor_ctrl.h
 ** Description: motor control main function extern 
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

#ifndef __MOTOR_CTRL_H__
#define __MOTOR_CTRL_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"
#include "h02_app\Motor_ctrlInit.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern int32_t MT6816Value;

/* PP排查用单次快照：state写1请求，2表示完成；完成后数据不再刷新。
 * 3为本周期采集中，不要手动写3。全程不暂停电机控制。 */
typedef struct
{
  uint8_t state;
  int32_t demand;
  int32_t actual;
  int32_t out_before;
  stc_pid_t pid_after;
  int32_t cmd_after_pos_q8;
  int32_t out_after_speed;
  int32_t cmd_after_speed_q8;
  int32_t iq_ref_q8;
} stc_PositionTrace_t;
extern volatile stc_PositionTrace_t Motor0_stcPositionTrace;

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Motor0_SpeedRpmLpf(void);
extern void Motor0_CtrlProcess(void); 
extern void Motor0_TimerEvent(void); 
extern void Motor0_SpdReg(void);
extern void Motor0_SpdReg1ms(void);
extern void Motor0_SetCstSpeedIqLimit(uint8_t active, int32_t iq_limit_q8);
extern void Motor0_ResetSpeedPidState(void);

#endif


