/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: angle_sensor.h
 ** Description: 
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __ANGLE_SENSOR_H__
#define __ANGLE_SENSOR_H__

#include "define.h"

#define ANGLE_RANGE 	32768//16384//angle sensor range
#define ANGLE_MECH_RANGE 	32768// a mech cycle's angle range


#define ANGLE_POS_CORRECT 1 //find the set angle
#define ANGLE_POS_WORRY   2 //find the set angle, but speed is too high
#define ANGLE_POS_ERROR   3 //haven't find the set angle


#define ANGLE_ABSOLUTE    0
#define ANGLE_RELATIVE    1
#define ANGLE_MODE 		  ANGLE_ABSOLUTE

#define ANGLE_PATH_S_CURVE     1
#define ANGLE_PATH_CONS_ACC    2


#define ANGLE_PATH		ANGLE_PATH_CONS_ACC

typedef struct
{
	//Angle 
	int32_t i32AngleSensorValue;// the MT6825 value, Q18 angle
	int32_t i32AngleSensorValuePre;//the previous MT6825 value, Q18 angle
	int32_t i32AngleValueInterval;//the interval value between AngleSensorValue and AngleSensorValuePre
	float   fAngleSensorValue;//the float MT6825 value, 0-360 degree
	int32_t i32Q22_ElecAngleCal;//the output motor electric angle

	int32_t i32AngleSensorValue1;// the MT6816 value, Q18 angle
	int32_t i32CycleCalValue;
	int32_t i32MechAngleValue;// the calculate mechanical angle, Q22 format, Q22(1)=360°
	int32_t i32AngleSensorValueQ14;// the MT6825 value, Q18 angle
	//Speed
	int32_t i32Q8_SpeedCalculateHz;//the calculated motor running speed, unit: Hz in Q8 format
	int32_t i32Q8_SpeedCalculateFactor;//factor used to calculate speed
	int32_t i32SpeedIntervalSum;//the i32AngleValueInterval to cal speed
	int32_t i32SpeedCnt;//count some period to calculate speed, read the i32AngleValueInterval in the period to cal speed
	int32_t i32SpeedShift;//use shift as division to cal speed
	//Position
	int32_t i32PosAngleValue;//the set angle value to stop the motor//Relative value
	//int32_t i32PosAngleValuePre;//the previous set angle value to stop the motor
	int32_t i32PosAngleCalValue;	
	int32_t i32Q12PosAngleAddValue;//add the value pre cycle
	int32_t i32PosAngleSumValue;//the sum of add value
	int32_t i32Q12PosAngleSumValue;//the sum of add value
	int32_t i32PosAngleStartValue;
	int32_t i32PosAngleTargetValue;
	uint8_t u8PosCtrlDirection;//the postion function running direction
	int32_t i32PosCtrlMaxSpeed;//postion function max speed
	int32_t i32PosCtrlMinSpeed;//postion function min speed
	int32_t i32PosCtrlSpeed;//postion function output speed
	int32_t i32PosInterval;//the interval between now angle and i32PosAngleValue
	int32_t i32PosAngleAccuracy;//the postion function accuracy, i32PosInterval<i32PosAngleAccuracy will stop motor
	int32_t i32PosCtrlEn;//the postion functionenable flag
	uint8_t u8PosDoingFlag;//1: the postion function is executing
	uint8_t u8PosRecordFlag;//recored the speed and direction when enter position loop
	int32_t i32PosRecordSpeed;//record the pos PID max output;
	int32_t i32PosBrakeDiff;// reverse distance for brake
	int32_t i32PosProtectCnt;//not used in the code
	int32_t i32PosProtectCntRef;//not used in the code
	int32_t i32Q8PosCtrlStopSpeedHz;//at the stop moment ,under the value will be judge as ANGLE_POS_CORRECT
	uint8_t u8PosStatus;//return status about AngleSensor_Position//ANGLE_POS_CORRECT/WORRY/ERROR
	uint8_t u8PosStopFlag;//flag used to set stop status
	int32_t i32Q10PosAngleSumValueForKp;//use for path plan
	//cycle cnt
	//int32_t i32CycleCnt;//the counted run cycle after motor running
	int32_t i32CycleSum;//the angle value execept complete circle
	int32_t i32CycleSumAdd;
	int32_t i32CycleRef;//the reference run cycle in absolute mode

	int32_t i32PosRound;//the round times when motor running, used for multi round position control
} stc_AngleSensor_t;


typedef struct
{
	int32_t i32_OneCycleAngle;
	int32_t i32_AngleToElecAngle;
	int32_t i32Q22_OffsetElecAngle;
	int32_t i32Q22_OffsetElecAngleCW;
	int32_t i32Q22_OffsetElecAngleCCW;

} stc_AngleSensor_Linear_t;

typedef struct
{
	int16_t i16Q8_AngleTestVqRef;
	int32_t  i32Q22_AngleTestDeltaThetaTs;
	int32_t i32Q8_SpeedCalculateFactor;
	//int32_t i32AngleOffsetValue;
	int32_t i32AngleOffsetValueCW;
	int32_t i32AngleOffsetValueCCW;
	int32_t i32_OneCycleAngle;
	int32_t i32_AngleToElecAngle;
	uint16_t i32SpeedShift;
	int32_t i32PosCtrlMaxSpeed;
	int32_t i32PosCtrlMinSpeed;
	int32_t i32PosAngleAccuracy;
	//int32_t i32PosAngleAccuracy2;
	uint8_t u8PosCtrlDirection;
	int32_t i32PosDtheta;
	int32_t i32PosOrientTime;
	int32_t i32PosBrakeDiff;	
	int32_t i32PosProtectCntRef;
	int32_t i32Q8PosCtrlStopSpeedHz;
	int32_t i32Q12PosAngleAddValue;//add the value pre cycle
	
} stc_AngleSensor_Cfig_t;

extern int32_t debug_Iout;
extern int32_t debug_Pout;
extern int32_t debug_Set0Flag;

extern void AngleSensor_SpeedCalculate(stc_AngleSensor_t* pstc);
extern void AngleSensor_ElecAngleLinear(stc_AngleSensor_Linear_t* pstc, stc_AngleSensor_t* pstcAngle);
extern uint8_t AngleSensor_Position(stc_AngleSensor_t* pstc,stc_AngleSensor_Linear_t* pstcFactor);
extern void AngleSensor_Init(stc_AngleSensor_Linear_t* pstc, stc_AngleSensor_t* pstcAngle, stc_AngleSensor_Cfig_t cfg);
typedef struct
{
    int16_t  i16RawAdc;        // ADC 原始值 (12-bit)
    int16_t  i16RawAdcCh1;     // 通道1原始值，便于诊断
    int16_t  i16RawAdcCh2;     // 通道2原始值，便于诊断
    float    fTorqueNm;        // 扭矩物理值 (Nm)
    float    fVoltage;         // 传感器电压 (V)

    /* 校准参数 */
    float    fZeroOffset;      // 零点偏置 (ADC 值对应 0 Nm)
    float    fScaleFactor;     // 比例因子 (ADC 值 → Nm)
    float    fLowpassCoeff;    // 低通滤波系数

    /* 状态 */
    uint8_t  u8Valid;          // 数据有效标志
    uint8_t  u8ChannelMismatch;// 两通道差值达到204码或ADC越界，力传失效
} stc_TorqueSensor_t;

/* ---- 公开变量 ---- */
extern stc_TorqueSensor_t TorqueSensor;
extern volatile uint8_t TorqueSensorZeroSaveCmd;
extern uint8_t TorqueSensorZeroWriteOk;

/* ---- 公开接口 ---- */
extern void TorqueSensor_Init(void);
extern void TorqueSensor_Read(void);
extern void TorqueSensor_FlashTask(void);


#endif 
