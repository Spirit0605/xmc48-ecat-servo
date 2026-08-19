/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: motor_ctrlInit.h
 ** Description: motor control main variable define
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

#ifndef __MOTOR_CTRLINIT_H__
#define __MOTOR_CTRLINIT_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"
#include "h01_module\math.h"
#include "h01_module\filter.h" 
#include "h01_module\svpwm.h"
#include "h01_module\coordinate_transform.h"
#include "h01_module\pid.h"
#include "h01_module\single_shunt.h"
#include "h01_module\deadTimeCompensation.h"

#include "h02_app\motor_startup.h"
#include "h02_app\speed_set.h"
#include "h02_app\power_speed_limitation.h"
#include "h02_app\protect.h"
#include "h02_app\Timer_Event.h"
#include "h02_app\angle_sensor.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/


/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct
{
	int32_t  i32CmdSpdRpm;     // (rpm Q8) user set motor command speed. > 0: CW, < 0: CCW; 0: stop
	int32_t  u32CmdSpdRpm;     // (rpm Q8) the absolute of i32CmdSpdRpm
	int32_t  i32TargetSpdRpm;  // (rpm Q8) speed PI reference speed 用于显示值和判断转速指令下发
	int32_t  i32Q8_EstimWmHzf; // (hz) estimated motor run speed Q8 hz
	int32_t  i32SpdRpmLpf;     // (rpm) motor rpm speed lpf for user
	uint8_t  u8Status;         // motor run status: MOTOR_STOP, MOTOR_RUNNING, MOTOR_INIT, MOTOR_STOPPING
	uint8_t  u8StopFlag;	   // motor stop flag, set 1 to make PWM shutdown
	uint32_t u32ErrorType;      // system error type
	uint32_t u32ErrorTypeBack; // system error type backup
	int32_t  i32Q8_CmdSpdHz;   // (hz) motor Q8 command speed
	int32_t  i32CmdSpdRpmMax;  // (rpm Q8) motor max cmd speed
    int32_t  i32CmdSpdRpmMin;  // (rpm Q8) motor min cmd speed
	int32_t  i32Q8_EstimWmHz;  // (hz) estimated motor real time speed 
	int32_t  i32Q8_Vbus;        // (v) motor dc link bus, Q8 
	int32_t  i32Q0_Vbus;        // (v) motor dc link bus, Q0
	int32_t  i32Q22_DeltaThetaTs; 
	int32_t  i32Q22_DeltaThetaKTs;
	
	int32_t  i32Q8_TargetSpeedWmHz;	//实际用于计算转速环的目标转速
	int32_t	 i32Q22_TargetSpeedWmHz;//用于限速斜坡计算的目标转速，单位Q22Hz，提供更高的精度以实现平滑的加减速斜坡
	int32_t	 i32Q22_TargetWmIncTs;	//加速斜坡增量，单位Q22Hz每控制周期，提供更高的精度以实现平滑的加速斜坡
	int32_t	 i32Q22_TargetWmDecTs;	//减速斜坡增量，单位Q22Hz每控制周期，提供更高的精度以实现平滑的减速斜坡

	int32_t  i32Q22_ElecAngle;
	uint8_t  u8SpeedPiEn;
	uint8_t  u8StartupCompleteFlag;
	uint8_t  u8RunningStage;
	uint8_t  u8RunningLevel;
	uint8_t  u8CloseLoopFlag;
	uint8_t  u8ChangeSpeedEn;
	uint8_t  u8ChangePiParEn;
	uint8_t  u8RunDir;
	uint8_t  u8InitStage;
	uint8_t  u8StopStage;
	uint32_t u32BrakeTime;
	uint8_t  u8ControlDoingFlag;
	uint8_t  u8RunMode;
	uint8_t  u8PosCompleteFlag;
	int32_t  i32Q8CmdIqRefMax;
} stc_motor_Run_t;

typedef struct
{
     uint32_t u32Timer0;
     uint32_t u32Timer1;
} stc_soft_timers_t;

typedef struct {
	uint8_t LoopCnt;
	uint8_t LoopCyl;
} stc_spdLoop_t;

typedef struct
{	
	int32_t PulseEleAngle;
	int32_t PulseTotalEleAngle;
	int32_t PulseHighEleAngle;
	int32_t PulseEnableDelayCnt;
}stc_SpdFedBack_t;

typedef struct
{
	uint8_t u8Step;
	uint8_t u8PwmCycle;
	uint8_t u8FaultFlag;
	uint8_t u8CheckCompleteFlag;
	uint16_t Ton;
} IpmShort_stcTest_t;

typedef struct
{	
	stc_oneOrderLpf_t  stcSpdHzLpfPar;
	stc_oneOrderLpf_t  stcSpdRpmLpfPar;
	int32_t i32Q15_SpdLpfKts;
	int32_t i32Q12_SpdLpfMin;
	int32_t i32Q12_SpdLpfMax;
}stc_SpdHzRpmLpfPar_t;

typedef struct
{	
	int32_t i32Q8_PowerK;
	int32_t i32PowerRt;
	int32_t i32PowerLpf;
	stc_oneOrderLpf_t  stcPowerLpfPar;
}stc_PowerCal_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
//coordinate transform
extern stc_uvw_t          Motor0_stcIuvw;
extern stc_uvw_t          Motor0_stcIuvwAbs;
extern stc_ab_t           Motor0_stcIab;
extern stc_dq_t           Motor0_stcIdq;
extern stc_dq_t           Motor0_stcIdqRef;

extern stc_dq_t           Motor0_stcVdqRef;
extern stc_ab_t           Motor0_stcVabRef;
extern stc_ab_t           Motor0_stcVabReal;

// PWM
extern stc_svm_gen_t      Motor0_stcSvmGen; 
extern stc_svm_calc_t     Motor0_stcSvmCalc;

//dead time
extern stc_DtComp_t       Motor0_stcDeadTimeComp;

//PLL ovserver
//extern stc_Observer_Pll_t Motor0_stcPll;

//field weaken
//extern stc_FieldWeaken_t  Motor0_stcFieldWeaken;

//average speed
//extern stc_avergae_speed_t Motor0_stcAverSpd;

//PID
extern stc_pid_t          Motor0_stcPidQ12_IdReg;
extern stc_pid_t          Motor0_stcPidQ12_IqReg;
extern stc_pid_t          Motor0_stcPidQ15_SpdReg;
extern stc_pid_t		  Motor0_stcPidQ15_PosReg;

//motor control
extern stc_motor_Run_t    Motor0_stcRunPar;
extern stc_soft_timers_t  Motor0_stcSoftTimer;

//speed loop PI cycle
extern stc_spdLoop_t      Motor0_SpdLoopCtrl;
extern stc_SpdFedBack_t   Motor0_stcSpdFedBack;

//position loop PI cycle
extern stc_spdLoop_t      Motor0_PosLoopCtrl;

//speed hz filter
extern stc_SpdHzRpmLpfPar_t  Motor0_stcSpdLpfPar;

//power calculation
extern stc_PowerCal_t  Motor0_stcPowerPar;

//protect
extern stc_ProtectDcVoltage_t Motor0_stcProtectDc;
extern stc_ProtectOC_t        Motor0_stcProtectOc;
extern stc_ProtectLock_t      Motor0_stcProtectLock; 
extern stc_ProtectLosePhase_t Motor0_stcProtectLose;
extern stc_ProtectIpm_t       Motor0_stcProtectIpmTemp;
extern stc_ProtectOverload_t  Motor0_stcProtectOverload;
extern stc_ledstate_t         Motor0_stcLedCtrl;


//power speed limitation
extern stc_powerSpdLimit_t   Motor0_stcPowerSpdLimit;
//angle sensor
extern stc_AngleSensor_t     Motor0_stcAngleSensor;
extern stc_AngleSensor_Linear_t Motor0_stcAngleFactor;
extern int32_t Motor0_i32MechZeroOffsetQ19;
extern uint8_t Motor0_u8MechZeroValid;
extern uint8_t Motor0_u8MechZeroWriteOk;
extern volatile uint8_t Motor0_u8MechZeroSaveCmd;

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Motor0_Stop(void); //call in while loop
extern void Motor0_Start(void); //call in while loop
extern void Motor0_InitPar(void);  //call in motor_startup
extern void Motor0_StopTimerDec(void); //call in 1ms timver
extern void Motor0_MechZeroInit(void);
extern void Motor0_MechZeroDebugTask(void);
extern uint8_t Motor0_MechZeroSaveCurrent(void);
extern uint8_t Motor0_MechZeroClear(void);
extern int32_t Motor0_MechZeroRawToUser(int32_t raw_position_q19);
extern int32_t Motor0_MechZeroUserToRaw(int32_t user_position_q19);

#endif


