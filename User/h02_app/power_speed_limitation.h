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
	/* 控制参数 */
    uint8_t u8PowerSpdLimitEn;    // 功率-转速限制使能: 0 关闭, 1 开启
	uint8_t u8PowerSpdLimitMode;  // 功率限制模式: POWER_LIMIT_BY_CURRENT_DOWN 或 POWER_LIMIT_BY_SPEED_DOWN
	int32_t i32PowerRefMaxW;      // 目标最大功率 (瓦)
	uint8_t  u8PiRegulateCnt;     // PI 调节计数器 (ms)
	uint8_t  u8PiRegulateCycleMs; // PI 调节周期 (ms)
	uint8_t  u8Mode1TargetSpdLimitFlg;  // 模式1 (按速度下降) 限速标志: 0/1
	uint32_t u32PowerOverCnt;     // 过功率计数器 (ms)
	uint32_t u32PowerOverCntMaxMs; // 过功率保护阈值 (ms)
	uint32_t u32PowerFaultClearTime5Ms; // 功率故障清除延时 (ms), 电机停止后计数清错
	stc_pid_t stcPiPower;         // 功率 PI 控制器状态
	/* 输出限制量 */
	int32_t i32Q8_SpdPiCurrentMax;     // 模式 POWER_LIMIT_BY_CURRENT_DOWN 时，输出给速度 PI 的最大电流 (Q8)
	int32_t i32Q8_TargetSpdHz;  // 模式 POWER_LIMIT_BY_SPEED_DOWN 时，输出给速度 PI 的目标速度 (Hz, Q8)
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
