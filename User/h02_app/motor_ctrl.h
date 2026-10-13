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


/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Motor0_SpeedRpmLpf(void);
extern void Motor0_CtrlProcess(void); 
extern void Motor0_TimerEvent(void); 
extern void Motor0_SpdReg(void);
extern void Motor0_SpeedTask1ms(void);
extern void Motor0_SetCstSpeedIqLimit(uint8_t active, int32_t iq_limit_q8);
/* PP加速进度：0为启动增益，1为位置模式运行增益。 */
extern void Motor0_SetPositionSpeedPiProgress(float progress);
/* PP2规划速度前馈，单位为Q8电机rpm；取消规划时写0。 */
extern void Motor0_SetPositionSpeedFeedforward(int32_t speed_rpm_q8);
extern void Motor0_ResetSpeedPidState(void);

#endif

