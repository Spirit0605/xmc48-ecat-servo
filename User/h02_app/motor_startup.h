/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: motor_startup.h
 ** Description:
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __MOTOR_STARTUP_H_
#define __MOTOR_STARTUP_H_ 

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
typedef struct
{
	uint32_t u32Q12MaxChargeDuty;
	uint32_t u32Q12MinChargeDuty;
	uint16_t u16SlopChargeTime;
	uint16_t u16ConstChargeTime;
	uint16_t u16PWM_Cycle;
	uint16_t u16TimerCnt;
	uint16_t u16ChareDutyMax;
	uint16_t u16ChargeDuty;
	uint8_t  u8ChargeStep;
	int32_t i32Q12ChargeDutyStep;
	int32_t i32Q12ChargeDuty;
	uint8_t  u8ChargeFinish;
} stc_BSC_Charging_t;

typedef struct {
	uint8_t  bStartFinish;
	uint8_t  u8DisablePwmFlag;
	uint8_t  u8ShortTestFlag;
	uint8_t  u8OrientStage;
	uint8_t  u8IpdDoingFlag;
	uint32_t u32Timer0;
	uint32_t u32Timer1;
	
	int32_t  i32Q12_Iq;
	int32_t  i32Q20_OrientIq;
	int32_t  i32Q20_OrientIncIqTs;
	int32_t  i32Q12_Orient1stIqRef;
	int32_t  i32Q12_Orient2ndIqRef;
	int32_t  i32Q12_Orient1stKeepTime;
	int32_t  i32Q12_Orient2ndKeepTime;

	int32_t  i32IuSum;
	int32_t  i32IvSum;
	int32_t  i32IwSum;
	int32_t  i32VqSum;
	uint16_t u16SumCnt;
	int32_t  i32Q8_Rs;
	int32_t  i32Q12_RsCalKts;  // 1/current

	int32_t  i32Q12_ForceIqRef;
	int32_t  i32Q22_ForceWmHz;
	int32_t  i32Q22_ForceWmHzRef;
	int32_t  i32Q8_ForceWmHzRef;
	int32_t  i32Q22_ForceIncWmTs;
	uint32_t u32CloseLoopStableTime;
	int32_t  i32Q8_CloseLoopTargetSpdHz;
	int32_t  i32Q20_CloseLoopIsMax;
	int32_t  i32Q20_CloseLoopIsTemp;

	stc_BSC_Charging_t stcBsc;
	uint16_t u16ShortTestPwmTon;
	uint16_t u16ShortTestCnt;

	/* special for fan application */
	uint8_t  u8InnerStep;
	uint8_t  u8BrakeMode;
	uint16_t u16DirDetectTime;
	uint32_t u32HeadwindBrakeTime;
	uint32_t u32InvDirBrakePeriod;

	uint16_t u16DirDtSpePiCycle;
	uint16_t u16DirDtSpePiCycleCnt;
	
	int32_t  i32Q12_DirDetectdqKp;
	int32_t  i32Q12_DirDetectdqKi;
	int32_t  i32Q12_NormaldKp;
	int32_t  i32Q12_NormaldKi;
	int32_t  i32Q12_NormalqKp;
	int32_t  i32Q12_NormalqKi;
	int16_t  i16Q12_DirDetectEdqLpf;
	int16_t  i16Q12_NormalEdqLpf;
	int16_t  i16Q12_NormalSpdHzLpfPar;
	
	int32_t  i32Q8_HeadwinRunMaxSpdHz;
	int32_t  i32Q8_HeadwinBrakeSpdHz;
	int32_t  i32Q8_TailwindSpdHz;
	
	uint32_t u32CloseLoopOvTime;
	uint32_t u32CloseLoopOvTimeCnt;
	uint32_t u32CloseLoopPosiSpdCnt;
	uint32_t u32CloseLoopPosiSpdCntMax;
	uint32_t u32CloseLoopPassTime;
} stc_Motor_Start_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern stc_Motor_Start_t  Motor0_stcStartup;

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Motor0_StartupInit(stc_Motor_Start_t* pstcStart, int32_t SampleCurrentFreq);
extern __RAM_FUNC uint8_t Motor0_Startup(stc_Motor_Start_t* pstcStart);

#endif 


