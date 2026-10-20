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
#include "h01_module\speed_estimator.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
/* 1使用新M/T测速，0使用旧测速；停机修改，下次启动生效。 */
extern volatile uint8_t Motor0_u8SpeedEstimateUseNew;
extern uint8_t Motor0_u8SpeedEstimateActive; /* 当前实际使用新反馈时为1。 */
/* 使用旧测速时，置0可关闭并行计算；使用新测速时必须继续计算。 */
extern volatile uint8_t Motor0_u8SpeedEstimateCompareEn;
extern stc_SpeedEstimator_t Motor0_stcSpeedEstimator;
extern volatile int32_t Motor0_i32SpeedEstimateDiffQ8Hz; /* 新减旧，Q8机械Hz。 */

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
extern void Motor0_SpeedEstimateInit(void);

#endif

