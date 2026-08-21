/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: customer_interface.ch
 ** Description: all project parameters declration
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __CUSTOMER_INTERFACE_H__
#define __CUSTOMER_INTERFACE_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"

/*
 * MU200/MU128 encoder SPI enable.
 * 0: no encoder SPI access; only open-loop VF/VPos modes are permitted.
 * 1: initialize/read both encoder SPI channels and permit closed-loop modes.
 * Keep this equal to 0 while the SPI_MASTER initializers in DAVE.c are disabled.
 */
#ifndef MOTOR_ENCODER_SPI_ENABLE
#define MOTOR_ENCODER_SPI_ENABLE  (1U) // 置为 1 后，还需恢复 DAVE.c 中两路 SPI_MASTER_Init()
#endif

/*******************************************************************************
 * motor basic parameters
 ******************************************************************************/
extern int32_t  ui_M0_i32PolePairs;
extern float    ui_M0_f32Ld;
extern float    ui_M0_f32Lq;
extern float    ui_M0_f32Rs;
extern float    ui_M0_f32Ke;

extern int32_t ui_M0_i32SpdRpmMax;
extern int32_t ui_M0_i32SpdRpmMin; 
extern float    ui_M0_f32SpdAccHz;
extern float    ui_M0_f32SpdDecHz;
extern uint8_t  ui_M0_u8RunDir;

/*******************************************************************************
 * Motor power limitation parameters 
 ******************************************************************************/
extern uint8_t ui_M0_u8PowerLimitEn;
extern uint8_t ui_M0_u8PowerLimitMode;
extern uint16_t ui_M0_u16PowerMaxW;
extern uint16_t ui_M0_u16PowerOverMaxWt;
extern uint16_t ui_M0_u16PowerOverProtectW;
extern uint16_t ui_M0_u16PowerOverTimeS;
extern uint16_t ui_M0_u16PowerLimitMinSpd;
extern uint16_t ui_M0_u16PowerFultClearTimeS;

/*******************************************************************************
 * PWM drive basic parameters
 ******************************************************************************/
extern int32_t ui_M0_i32PWMCarryFreq;
extern int32_t ui_M0_i32CurrentCarryFreq;
extern float   ui_M0_f32DeadTimeUs;

extern float   ui_M0_f32AdcMultiShuntSampleWindowUs;
extern float   ui_M0_f32AdcMultiShuntTrigOffsetUs;
extern float   ui_M0_f32AdcSingleShuntSampleWindowUs;
extern float   ui_M0_f32AdcSingleShuntTrigOffsetUs;

/*******************************************************************************
 * current limitation
 ******************************************************************************/
extern float ui_M0_f32CloseLoopIpeakMaxA;
extern float ui_M0_f32CloseLoopIsMaxA;
extern float ui_M0_f32StartupIsMaxA;
extern float ui_M0_f32RatedTorqueNm;

/*******************************************************************************
 * PID parameters
 ******************************************************************************/
extern float ui_M0_f32dqKi_Dynamic; 
extern float ui_M0_f32dqKp_Dynamic;
extern float ui_M0_f32dKi;
extern float ui_M0_f32dKp;
extern float ui_M0_f32qKi;
extern float ui_M0_f32qKp;
extern float ui_M0_f32spdKi;
extern float ui_M0_f32spdKp;
extern float ui_M0_f32spdKi_start;
extern float ui_M0_f32spdKp_start;
extern float ui_M0_f32spdKp_pos;
extern float ui_M0_f32spdKi_pos;
extern int32_t ui_M0_i32Q8SpdLow;
extern int32_t ui_M0_i32Q8SpdHigh;

extern uint8_t ui_M0_u8SpdPiCycleMs;
extern float ui_M0_f32SpdFfK;

extern int32_t ui_M0_i32PosPIStartPoint;
extern int32_t ui_M0_i32PosPISwitchPoint;
extern int32_t ui_M0_i32PosPISwitchPoint2;
extern uint8_t ui_M0_u8PosPiCycleMs;

extern float ui_M0_f32PosKi;
extern float ui_M0_f32PosKp;

extern float ui_M0_f32PosKi2;
extern float ui_M0_f32PosKp2;

/*******************************************************************************
 * motor startup parameters
 ******************************************************************************/
extern float ui_M0_f32DirDetectTimeS;   
extern float ui_M0_f32DirDetectCurrentPiKp; 
extern float ui_M0_f32DirDetectCurrentPiKi; 

extern float ui_M0_f32HeadWindThresholdSpdHz; 
extern float ui_M0_f32TailWindThresholdSpdHz; 
extern float ui_M0_f32HeadWindRunMaxSpdHz; 

extern int16_t ui_M0_i16Q8_HeadwindCloseSpdHz;
extern int16_t ui_M0_i16Q8_HeadWindHwBrakeSpdHz;
extern uint8_t ui_M0_u8HeadWinBrakeMode;  
extern float   ui_M0_f32HeadWindBrakeMaxTimeS;
extern int16_t ui_M0_i16Q8_HeadWinBrakeSoftCurrent;
extern int16_t ui_M0_i16Q8_HeadWindBrakeEndSpdHz;
extern float   ui_M0_f32CloseLoopOvTimeS;
extern float   ui_M0_f32ObserverInWindMaxTimeS;
extern float   ui_M0_f32HeadwindCloseTimeS;

extern float   ui_M0_f32StartupAngle;;
extern uint8_t ui_M0_u8RunLevel; 

extern uint8_t ui_M0_u8EnOrientProcess;

extern float ui_M0_f32OrientCurrentSlopAps;
extern float ui_M0_f32Orient1stCurrentA;
extern float ui_M0_f32Orient1stKeepTimeS;
extern float ui_M0_f32Orient2ndCurrentA;
extern float ui_M0_f32Orient2ndKeepTimeS;
extern uint8_t ui_M0_u8EnOrientLosePhaseDetect;
extern uint8_t ui_M0_u8EnOrientRsDetect;

extern uint8_t ui_M0_u8EnOpenLoopProcess;
extern float ui_M0_f32OpenLoopCurrent;
extern float ui_M0_f32OpenLoopInitSpdHz;
extern float ui_M0_f32OpenLoopEndSpdHz;
extern float ui_M0_f32OpenLoopSlopSpdHz;

extern float ui_M0_f32CloseLoopTargetSpdHz;
extern float ui_M0_f32CloseStableTimeS;
extern float ui_M0_f32StartSpdKi;
extern float ui_M0_f32StartSpdKp;

#if 0
extern uint8_t ui_M0_u8IPDEn;
extern int16_t ui_M0_i16Q8_IPDVolt;
extern uint8_t ui_M0_u8IPDDetectCnt;
extern uint8_t ui_M0_u8IPDOffCnt;
#endif
/*******************************************************************************
 * SVPWM
 ******************************************************************************/
extern uint8_t  ui_M0_u8Svm5SegEn;
extern float    ui_M0_f32Svm5SegDuty;
extern uint16_t ui_M0_u32Svm5SegSpdRpm;
extern uint8_t  ui_M0_u8SvmOverModulateEn;;
extern float    ui_M0_u8SvmOverModulateMaxRatio;
extern float    ui_M0_f32VsUseBoost;

#if 0
/*******************************************************************************
 * Fieldweaken parameters
 ******************************************************************************/
extern uint8_t ui_M0_u8FwEnable;
extern float   ui_M0_f32FwVoltageUsage;
extern float   ui_M0_f32FwIdMaxA;
extern float   ui_M0_f32FwKi;
extern float   ui_M0_f32FwFilter;
extern uint8_t ui_M0_u8FWPiCycleMs;
extern float   ui_M0_f32qPiOutRatio;
extern uint16_t ui_M0_u16FwMinSpdRpm;

/*******************************************************************************
 * Observer back-emf filter parameters
 ******************************************************************************/
extern float ui_M0_f32BemfFiterCutFreqRatio; 
extern float ui_M0_f32BemfFiterCutFreqMin;
extern float ui_M0_f32BemfFiterCutFreqMax;
extern float ui_M0_f32BemfFitlerStartup;

extern float ui_M0_f32BemfMinRatio;
extern float ui_M0_f32BemfMaxRatio;
extern float ui_M0_f32BemfBrakeRatio;
extern float ui_M0_f32BemfMinSpdHz;

extern uint8_t ui_M0_u8BemfChangeCycleStartup;
extern uint8_t ui_M0_u8BemfCorrectCntStartup;
extern uint8_t ui_M0_u8BemfChangeCycleStarted;
extern uint8_t ui_M0_u8BemfCorrectCntStarted;
#endif
/*******************************************************************************
 * Angle sensor parameters 
 ******************************************************************************/
extern int32_t ui_M0_i32AngleSenOffsetAngleCW;
extern int32_t ui_M0_i32AngleSenOffsetAngleCCW;
extern int32_t ui_M0_i32AngleSenPosCtrlMaxSpeed;
extern int32_t ui_M0_i32AngleSenPosCtrlMinSpeed;
extern int32_t ui_M0_i32AngleSenPosAccuracy;
extern int32_t ui_M0_i32AngleSenPosProtectCnt;
extern float   ui_M0_i32AngleSenPosStopSpeed;
//extern uint8_t ui_M0_u8AngleSenPosDirection;
//use for S curve
extern int32_t ui_M0_i32AngleCurveSinMinValue;
extern int32_t ui_M0_i32AngleCurveSinMaxValue;
extern int32_t ui_M0_i32AngleCurveSinMathKp;

/*******************************************************************************
 * Dead time compensation parameters  
 ******************************************************************************/
extern uint8_t ui_M0_u8DtCompEn;
extern float   ui_M0_f32DtCompMaxCurrentA;
extern float   ui_M0_f32DtMaxRatio;
extern float   ui_M0_f32DtMinRatio;
extern float   ui_M0_f32DtTonoffDelayUs;
extern float   ui_M0_f32DtFiterCutFreqRatio;
extern float   ui_M0_f32DtFiterCutFreqMin;
extern float   ui_M0_f32DtFiterCutFreqMax;

/*******************************************************************************
 * Motor Stop process parameters 
 ******************************************************************************/
extern uint8_t ui_M0_u8StopFaultMode; 
extern uint8_t ui_M0_u8StopNormalMode; 
extern uint8_t ui_M0_u8StopInvDir;
extern uint8_t ui_M0_u8PwmStopIqZero; 

extern uint16_t ui_M0_u16StopNormalDownSpdRpm;  
extern uint32_t ui_M0_u32StopNormalDownOTimeMs;  
extern uint32_t ui_M0_u8StopEndDelayTimeMs;
extern uint16_t ui_M0_u16StopInvDirDownSpdRpm;
extern uint16_t ui_M0_u16StopInvDirEndDelayTimeMs;

/*******************************************************************************
 * motor estimate speed hz low pass filter parameters set
 ******************************************************************************/
extern float   ui_M0_f32SpdHzFiterCutoffFreqRatio;
extern float   ui_M0_f32SpdHzFiterCutoffFreqMin;  
extern float   ui_M0_f32SpdHzFiterCutoffFreqMax;

/*******************************************************************************
 * Motor IPM/IGBT/MOS bsc charge parameter
 ******************************************************************************/
extern float ui_M0_f32MinBscChargeDuty;
extern float ui_M0_f32MaxBscChargeDuty;
extern uint16_t ui_M0_u16SlopChargeTimeMs;
extern uint16_t ui_M0_u16ConstChargeTimeMs;

/*******************************************************************************
 * Motor IPM/IGBT/MOS short test 
 ******************************************************************************/
extern float ui_M0_f32ShortTestTimeUs;

/*******************************************************************************
 * Protect basic parameters
 ******************************************************************************/
extern uint8_t ui_M0_u8FaultClearEn;
extern uint8_t ui_M0_u8UartProtectEn;
extern uint8_t ui_M0_u8UartLoseTimeS;

extern uint8_t  ui_M0_u8VbusProtectEn;
extern uint16_t ui_M0_u16VbusEmgMaxV;
extern uint16_t ui_M0_u16VbusEmgMinV;
extern uint16_t ui_M0_u16VbusMaxV;
extern uint16_t ui_M0_u16VbusMinV;
extern uint16_t ui_M0_u16VbusExitHighV;
extern uint16_t ui_M0_u16VbusExitLowV;
extern uint16_t ui_M0_u16VbusOverTimeMs;
extern uint16_t ui_M0_u16VbusUnderTimeMs;
extern uint16_t ui_M0_u16VbusErrorClearTimeMs;

extern uint8_t  ui_M0_u8SwOcProtectEn;
extern float    ui_M0_f32CurrentMaxA; 
extern uint8_t  ui_M0_u8SwOcPwmCycle;
extern uint8_t  ui_M0_u8SWHwRetryTimes;
extern uint16_t ui_M0_u16OcRestartTime5Ms;
extern uint16_t ui_M0_u16OcClearRetryTime5Ms;
extern float    ui_M0_f32CurrentAverMaxA;
extern uint8_t  ui_M0_f32CurrentAverTimeAcc;

extern uint8_t    ui_M0_u8LockProtectEn;
extern uint16_t   ui_M0_u16LockRotorRpm;
extern uint16_t   ui_M0_u16LockRotorTimeMs;
extern float      ui_M0_f32LockRotorMinCurrentA;
extern uint16_t   ui_M0_u16StepOutTimeMs;
extern float      ui_M0_f32StepOutEmfRatio;
extern uint8_t    ui_M0_u8LockRetryTimes;
extern uint16_t   ui_M0_u16LockRestartTime5Ms;
extern uint16_t   ui_M0_u16LockClearRetryTime5Ms;

extern uint8_t   ui_M0_u8LoseProtectEn;
extern uint8_t   ui_M0_LoseShiftBit;
extern uint16_t  ui_M0_LoseDetectDelayMs;
extern uint16_t  ui_M0_LoseDetectLowLimtA;
extern uint16_t  ui_M0_LoseDetectUpLimtA;
extern uint8_t   ui_M0_u8LoseRetryTimes;
extern uint16_t  ui_M0_u16LoseRestartTime5Ms;
extern uint16_t  ui_M0_u16LoseClearRetryTime5Ms;

extern uint8_t  ui_M0_u8IpmTempProtectEn;
extern uint8_t  ui_M0_u8IpmTempMax;
extern uint8_t  ui_M0_u8IpmTempExtHigh;
extern uint8_t  ui_M0_u8IpmTempWarn;

/* motor temperature */
extern uint8_t  ui_M0_u8MotorTempProtectEn;
extern uint8_t  ui_M0_u8MotorTempMax;
extern uint8_t  ui_M0_u8MotorTempExtHigh;

/* I²t overload protection */
extern uint8_t  ui_M0_u8OverloadProtectEn;
extern float    ui_M0_f32OverloadRatedIqA;
extern float    ui_M0_f32OverloadTripS;     // 1.0x额定时的trip时间(s)
extern float    ui_M0_f32OverloadCoolDownS; // 冷却时间常数(s)

/* 温度降额 (Temperature Derating) */
extern int16_t  ui_M0_i16TempDerateStart;    // (℃) 降额起始温度
extern uint8_t  ui_M0_u8TempDerateMinPct;    // (%)  最低电流百分比

#endif /* __CUSTOMER_INTERFACE_H__ */
