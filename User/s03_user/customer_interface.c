/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: customer_interface.c
 ** Description: configure all project parameters in this file
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"

/* Debug brake control: set to 1/0 in IAR watch window, BK_CTRL() applies it */
uint8_t g_u8BkCtrl = 0;

/*******************************************************************************
 * motor basic parameters
 ******************************************************************************/
/*
 * motor base parameter
 */
#if 1 //servo motor MG10015
int32_t  ui_M0_i32PolePairs   = 10;        // the pole pairs of motor
float    ui_M0_f32Ld          = 0.029; // (mh) d axis reductance
float    ui_M0_f32Lq          = 0.049; // (mh) q axis reductance
float    ui_M0_f32Rs          = 0.155;   // (ohm) 2 line phase resistance
float    ui_M0_f32Ke          = 54.5;        // (Vrms/Krpm) inductive voltage between two phases
#endif

/*
 * motor max and min speed
 */
int32_t  ui_M0_i32SpdRpmMax = 4400*256;    // (rpm Q8) motor max spd rpm
int32_t  ui_M0_i32SpdRpmMin = 0;     // (rpm Q8) motor min spd rpm
/*
 * motor run max current
 */
 
#if (MOTOR_TYPE == MOTOR_TYPE_75NM) /* 75 Nm */
float   ui_M0_f32CloseLoopIpeakMaxA = 40.0f;
float   ui_M0_f32CloseLoopIsMaxA    = 40.0f;
float   ui_M0_f32StartupIsMaxA      = 40.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) /* 30 Nm */
float   ui_M0_f32CloseLoopIpeakMaxA = 27.0f;
float   ui_M0_f32CloseLoopIsMaxA    = 27.0f;
float   ui_M0_f32StartupIsMaxA      = 27.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM) /* 28 Nm：暂用30 Nm电流上限。 */
float   ui_M0_f32CloseLoopIpeakMaxA = 27.0f;
float   ui_M0_f32CloseLoopIsMaxA    = 27.0f;
float   ui_M0_f32StartupIsMaxA      = 27.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM) /* 45 Nm：暂用30 Nm电流上限。 */
float   ui_M0_f32CloseLoopIpeakMaxA = 27.0f;
float   ui_M0_f32CloseLoopIsMaxA    = 27.0f;
float   ui_M0_f32StartupIsMaxA      = 27.0f;
#endif
/*
 * motor accelerate and dec speed
 */
// float    ui_M0_f32SpdAccHz  = 50.0f;      // (hz/s) 降加速度，减小启动电流爬升 约33.3Hz  2000rpm
// float    ui_M0_f32SpdDecHz  = 50.0f;      // (hz/s)
float    ui_M0_f32SpdAccHz  = 16000.70f*2;      // (hz/s) 降加速度，减小启动电流爬升
float    ui_M0_f32SpdDecHz  = 16000.70f*2;      // (hz/s)
/*
 * motor default run direction 
 */
uint8_t  ui_M0_u8RunDir     = CW;        // motor default run direction: CW or CCW

/*******************************************************************************
 * PWM drive and ADC trigger basic parameters
 * (1) ui_M0_i32PWMCarryFreq = N * ui_M0_i32CurrentCarryFreq.
 *     Note: for xmc1302, ui_M0_i32CurrentCarryFreq <= 20000
 * (2) ui_M0_f32AdcMultiShuntSampleWindowUs: reserve this pwm window time for current sample
 *     in 7 segment PWM T000 and T111 time is the setting value
 * (3) ui_M0_f32AdcMultiShuntTrigOffsetUs: AD trigger time offset time
 *     the offset of zero point time us. > 0 delay zero point; < 0 forward zero point
 * (4) ui_M0_f32AdcSingleShuntSampleWindowUs: sngle shunt ADC sample PWM window time
 *     set this according actual PWM dead time, power turn on/off time and noise time. Suggest > 3.0f
 * (5) ui_M0_f32AdcSingleShuntSampleWindowUs: sngle shunt ADC sample trigger offset time
 *     the offset of middle ui_M0_f32AdcSingleShuntSampleWindowUs 
 *     > 0: delay the middle point window; < 0: forward the middle point window
 ******************************************************************************/
int32_t ui_M0_i32PWMCarryFreq     = 20000; // (hz) carry wave frequency载波频率: 5K to 20K
int32_t ui_M0_i32CurrentCarryFreq = 20000; // (hz) FOC control algorithm frequency控制算法频率
float   ui_M0_f32DeadTimeUs       = 0.07f; //1.2f;  // (us) pwm dead time

float   ui_M0_f32AdcMultiShuntSampleWindowUs = 0.0f;  // 0us: 2-Shunt相采样, T0不预留, 占空比100%
float   ui_M0_f32AdcMultiShuntTrigOffsetUs   = 0.1;     // (us) offset time to trigger ADC sample for 2 or 3 shunt application

float   ui_M0_f32AdcSingleShuntSampleWindowUs = 1.6f; //3.2f; // (us) single shunt sample window time set
float   ui_M0_f32AdcSingleShuntTrigOffsetUs   = 0.1f; //0.6f; // (us) offset time to trigger ADC sample for 1 shunt application

/*******************************************************************************
 * SVPWM basic parameters
 ******************************************************************************/
uint8_t  ui_M0_u8Svm5SegEn               = 0;     // en or dis 5 segment modulate
float    ui_M0_f32Svm5SegDuty            = 0.5f;  // 5 segment enable after pwm duty reach this setting
uint16_t ui_M0_u32Svm5SegSpdRpm          = 400;   // (rpm) > 400rpm en 5 segment svpwm
uint8_t  ui_M0_u8SvmOverModulateEn       = 2;     // 0：线性预算，1：原调制，2：新削顶过调制（台架验证）
float    ui_M0_u8SvmOverModulateMaxRatio = 1.0f;  // 0.95→1.0 榨满电压

/*******************************************************************************
 * Motor IPM/IGBT/MOS bsc charge parameter
 ******************************************************************************/
float ui_M0_f32MinBscChargeDuty 			= 0;      //IPM low arm on from 0.5 duty
float ui_M0_f32MaxBscChargeDuty 			= 1.0;    //IPM low arm on from 0.5 to 1.0 duty--> Vbs > 13V
uint16_t ui_M0_u16SlopChargeTimeMs 			= 2;  //duty from min to max rise time (有感快速启动: 10→2)
uint16_t ui_M0_u16ConstChargeTimeMs 		= 2;  //low arm on max duty keep time (有感快速启动: 10→2)

/*******************************************************************************
 * Motor IPM/IGBT/MOS short test: if configured as 0: not enable short test
 ******************************************************************************/
float ui_M0_f32ShortTestTimeUs = 2.0;      // (us), > dead time; test motor u,v,w phase short 

/*******************************************************************************
 * PID parameters: current PI calculation: Kp = 2*PI*fc*L; Ki = 2*PI*fc*R*Ts;
 ******************************************************************************/
#if (MOTOR_TYPE == MOTOR_TYPE_75NM) /* 75 Nm: Rphase=0.1527 ohm, Ld/Lq about 155 uH, fc=1.1 kHz */
#define M0_CURRENT_PI_KP  1.07128f
#define M0_CURRENT_PI_KI  0.05277f
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) /* 30 Nm: Rphase=0.3798 ohm, Ld/Lq about 261.11 uH, fc=1.1 kHz */
#define M0_CURRENT_PI_KP  1.80466f
#define M0_CURRENT_PI_KI  0.13125f
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM) /* 28 Nm：Rphase=0.2025 ohm, Ld/Lq(phase) about 180 uH, fc=1.1 kHz */	//12.11 实测Rs：0.206 ohm， L：136uH
#define M0_CURRENT_PI_KP  0.9401f	//采用实测后的电感电阻计算结果
#define M0_CURRENT_PI_KI  0.0712f
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM) /* 45 Nm：暂用30 Nm电流PI，非本型号带宽标定值。 */
#define M0_CURRENT_PI_KP  1.80466f
#define M0_CURRENT_PI_KI  0.13125f
#else
#error Unsupported MOTOR_TYPE for current PI gains
#endif
float ui_M0_f32dKi           = M0_CURRENT_PI_KI;
float ui_M0_f32dKp           = M0_CURRENT_PI_KP;
float ui_M0_f32qKi           = M0_CURRENT_PI_KI;
float ui_M0_f32qKp           = M0_CURRENT_PI_KP;

/* 保留Q24精度，初值按旧Q15实际生效值设置。 */
#if (MOTOR_TYPE == MOTOR_TYPE_75NM) /* 75 Nm */
float ui_M0_f32spdKi         = 13.0f / 32768.0f;
float ui_M0_f32spdKp         = 0.8f;
float ui_M0_f32spdKi_start   = 3.0f / 32768.0f;
float ui_M0_f32spdKp_start   = 0.05f;
float ui_M0_f32spdKp_pos     = 0.8f;
float ui_M0_f32spdKi_pos     = 13.0f / 32768.0f;
float ui_M0_f32RatedTorqueNm = 75.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) /* 30 Nm */
float ui_M0_f32spdKi         = 6.0f / 32768.0f;
float ui_M0_f32spdKp         = 0.4f;
float ui_M0_f32spdKi_start   = 1.0f / 32768.0f;
float ui_M0_f32spdKp_start   = 0.05f;
float ui_M0_f32spdKp_pos     = 0.8f;
float ui_M0_f32spdKi_pos     = 13.0f / 32768.0f;
float ui_M0_f32RatedTorqueNm = 30.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM) /* 28 Nm */
float ui_M0_f32spdKi         = 15.0f / 32768.0f;
float ui_M0_f32spdKp         = 0.35f;
float ui_M0_f32spdKi_start   = 2.0f / 32768.0f;
float ui_M0_f32spdKp_start   = 0.05f;
float ui_M0_f32spdKp_pos     = 0.35f;
float ui_M0_f32spdKi_pos     = 15.0f / 32768.0f;
float ui_M0_f32RatedTorqueNm = 28.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM) /* 45 Nm：暂用30 Nm速度PI，后续独立调参。 */
float ui_M0_f32spdKi         = 6.0f / 32768.0f;
float ui_M0_f32spdKp         = 0.4f;
float ui_M0_f32spdKi_start   = 1.0f / 32768.0f;
float ui_M0_f32spdKp_start   = 0.05f;
float ui_M0_f32spdKp_pos     = 0.8f;
float ui_M0_f32spdKi_pos     = 13.0f / 32768.0f;
float ui_M0_f32RatedTorqueNm = 45.0f;
#endif

int32_t ui_M0_i32Q8SpdLow    = Q8(0.5f);    // speed threshold 1, 低速段起点 0.5Hz(30rpm)
int32_t ui_M0_i32Q8SpdHigh   = Q8(6.74f);   // speed threshold 2, 6.74Hz(404rpm)满增益: 恢复低速段Kp斜率(=0.4时代), 高速封顶0.28
uint8_t ui_M0_u8SpdPiIsrDiv = 10;        // FOC中断分频：20 kHz / 10 = 2 kHz速度PI
/* 速度前馈系数(A/Hz)。Q8量纲修正后保持原有实际前馈强度。 */
float   ui_M0_f32SpdFfK      = 0.0f / 256.0f;

/* set position PI*/
int32_t ui_M0_i32PosPIStartPoint = 32768*4;//if current angle - set angle< the value, will start to control speed

int32_t ui_M0_i32PosPISwitchPoint  = 20000;//if current angle - set angle> the value will use ui_M1_f32PosKp, Ki=0
										//if current angle - set angle< the value and >ui_M1_i32PosPISwitchPoint2 will use ui_M1_f32PosKp2,Ki=0

int32_t ui_M0_i32PosPISwitchPoint2 = 1000;//if current angle - set angle< the value will use ui_M1_f32PosKi2,Kp=0

#if (MOTOR_TYPE == MOTOR_TYPE_75NM) /* 75 Nm */
float ui_M0_f32PosKi         = 0.001f;
float ui_M0_f32PosKp         = 0.2f;
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) /* 30 Nm */
float ui_M0_f32PosKi         = 0.001f;
float ui_M0_f32PosKp         = 0.4f;
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM) /* 28 Nm：暂用30 Nm位置PI。 */
float ui_M0_f32PosKi         = 0.001f;
float ui_M0_f32PosKp         = 0.5f;
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM) /* 45 Nm：暂用30 Nm位置PI。 */
float ui_M0_f32PosKi         = 0.001f;
float ui_M0_f32PosKp         = 0.4f;
#endif

float ui_M0_f32PosKi2         = 0.000031;//0.00025f*8;  // position loop PI ki
float ui_M0_f32PosKp2         = 0.05;//0.002;;//0.001 0.06f*4;    // position loop PI Kp
uint8_t ui_M0_u8PosPiIsrDiv = 20;        // FOC中断分频：20 kHz / 20 = 1 kHz位置PI
/*******************************************************************************
 * motor startup parameters
 ******************************************************************************/
/*
 * fan startup parameter configure: only used for fan
 */
/* fan: inital run speed check: static, headwind, tailwind */
float ui_M0_f32DirDetectTimeS         = 0.0f;    // (s) headwind or tailwind inital speed check time
float ui_M0_f32DirDetectCurrentPiKp   = 0.3f;  // follow/head wind current PI initial Kp
float ui_M0_f32DirDetectCurrentPiKi   = 0.05f;    // follow/head wind current PI initial Ki

float ui_M0_f32TailWindThresholdSpdHz = 0.3f;    // (hz) when checked initial speed > configure: tailwind
float ui_M0_f32HeadWindThresholdSpdHz = -0.5f;   // (hz) (< 0) when checked initial speed < configure: headwind
float ui_M0_f32HeadWindRunMaxSpdHz    = -15.0f;   // (hz) ( < 0) when estimated initial speed < 0  and speed < configure, motor only in idle status

/* fan: headwind startup configure */
int16_t ui_M0_i16Q8_HeadWindHwBrakeSpdHz     = Q8(-8);     // (HZ) (< 0) when checked inital speed < configure, then need HW brake
uint8_t ui_M0_u8HeadWinBrakeMode             = BRAKE_MODE_Observer;  // (flag) BRAKE_MODE_SOFT: soft brake; BRAKE_MODE_HW: low arm turn on
float   ui_M0_f32HeadWindBrakeMaxTimeS       = 2.0f;    // (s)  headwind brake max time set 
int16_t ui_M0_i16Q8_HeadWinBrakeSoftCurrent  = Q8(0.5); // (A)  headwind soft current brake speed hz
int16_t ui_M0_i16Q8_HeadWindBrakeEndSpdHz    = Q8(-0.5); // (hz) (< 0) headwind softbrake exit speed hz

/* fan: headwin pass close loop check speed hz */
int16_t ui_M0_i16Q8_HeadwindCloseSpdHz       = Q8(0); // (Hz) static startup speed pass close loop speeed

/* fan: headwin pass close loop speed continus maintain time */
float   ui_M0_f32HeadwindCloseTimeS          = 0.2f;    // (s) when speed > half of ui_M0_i16Q8_HeadwindCloseSpdHz and maintain more than this time, complete startup process

/* fan: headwind startup configure */
float   ui_M0_f32ObserverInWindMaxTimeS      = 1.0f;   // (s) when speed > half of ui_M0_i16Q8_HeadWindBrakeEndSpdHz and maintain more than this time, force observer work in positive direction

/* fan: headwind/satic startup observer  */
float   ui_M0_f32CloseLoopOvTimeS            = 5.0;    // (s) direct observer close loop or brake to close loop process, motor run in negative direction fault status max time


/*
 * orient rotor configure: only when ui_M0_f32DirDetectTimeS = 0, this step can be used
 */
/* Orient angle and motor run level set. Only used for orient and open loop process */
float   ui_M0_f32StartupAngle        = 0.0f;//0.75f;    // (0~1.0). 1.0 = 360 degree
uint8_t ui_M0_u8RunLevel             = MOTOR_START_CHANGESPEED; // run level: MOTOR_START_ORIENT, MOTOR_START_FORCE, MOTOR_START_CLOSELOOP, MOTOR_START_CHANGESPEED

/* Orient angle and motor run level set. Only used for orient and open loop process */
/* when ui_M0_u8EnOrientProcess = FALSE: direct step to open loop stage*/
uint8_t ui_M0_u8EnOrientProcess       = FALSE; // en or disable orient process

/* orient process: 1st and 2nd parameters set */
/* ui_M0_f32Orient2ndCurrentA >= ui_M0_f32Orient1stCurrentA */
/* ui_M0_f32Orient1stKeepTimeS can be set 0 */
float ui_M0_f32OrientCurrentSlopAps   = 2.00f;   // (A/s) orient rotor current increase slop
float ui_M0_f32Orient1stCurrentA      = 0.25f;   // (A) first orient current
float ui_M0_f32Orient1stKeepTimeS     = 0.50f;   // (s) first current orient keep time
float ui_M0_f32Orient2ndCurrentA      = 0.50f;   // (A) first orient current
float ui_M0_f32Orient2ndKeepTimeS     = 0.50f;   // (s) second current orient keep time
uint8_t ui_M0_u8EnOrientLosePhaseDetect = 1;     // enable or disable lose phase check in orient process
uint8_t ui_M0_u8EnOrientRsDetect        = 1;     // enable or disable motor stator resistor check in orient process
//Note: when ui_M0_u8EnOrientRsDetect or ui_M0_u8EnOrientLosePhaseDetect set as 1, ui_M0_f32Orient2ndKeepTimeS must > 0.5

/*
 * open loop configure: only when ui_M0_f32DirDetectTimeS = 0, this step can be used
 */
/* open loop parameters setting */
uint8_t ui_M0_u8EnOpenLoopProcess     = FALSE;    // Enable or disable Openloop process
float ui_M0_f32OpenLoopCurrent        = 0.0f;//0.3;//1.0f;//0.50f;   // (A) max opend loop current
float ui_M0_f32OpenLoopInitSpdHz      = 0.00f;   // (hz) intial open loop force spdhz; when init spd is the same with close loop spd, get in close loop directly
float ui_M0_f32OpenLoopEndSpdHz       = 0.5f;//2.00f;   // (hz) open loop force run end spdhz
float ui_M0_f32OpenLoopSlopSpdHz      = 1.00f;  // (hz) inc spdhz per-seconds from initial spdhz to close loop spd hz
/*
 * close loop configure
 */
/* close loop parameters setting */
float ui_M0_f32CloseLoopTargetSpdHz   = 0.5f;//4.00f;   // (hz) motor close loop speed PI target speed. >= 2
float ui_M0_f32CloseStableTimeS       = 0.01f;   // (s) 闭环稳定时间缩短(0.05→0.01)，有感无需长稳定期

/*******************************************************************************
 * Motor Stop process parameters 
 ******************************************************************************/
uint8_t ui_M0_u8StopFaultMode               = MOTOR_STOP_FreeDown;     // Configure motor stop PWM mode when fault happen
uint8_t ui_M0_u8StopNormalMode              = MOTOR_STOP_FreeDown;  // Configure motor stop PWM mode when no fault happens
uint8_t ui_M0_u8StopInvDir                  = MOTOR_STOP_FreeDown;  // Configure motor PWM stop mode when motor need unstop revise direction running
uint8_t ui_M0_u8PwmStopIqZero               = 1;   // Configure does need reference current set to zero before PWM stop off. This parameter Only effective when ui_M0_u8StopNormalMode = MOTOR_STOP_FreeDown

uint16_t ui_M0_u16StopNormalDownSpdRpm      = 30000; // (rpm) Configure motor down speed point before PWM Stop or PWM brake. This parameter Only effective when inverter board no fault happens.
uint16_t ui_M0_u16StopInvDirDownSpdRpm      = 2000; // (rpm) Configure motor down speed point before PWM Stop or PWM brake when receive anti-dir speed during motor running. This parameter Only effective when inverter board no fault happens
uint32_t ui_M0_u32StopNormalDownOTimeMs     = 4000; // (ms) Configure motor down speed over time priod. When motor down speed time greater than this setting, then motor will go to PWM off or PWM brake stage
uint32_t ui_M0_u8StopEndDelayTimeMs         = 1000;  // (ms) Configure motor exit PWM stop or PWM brake time. When 2 startup time need long time inerval, user can set this value base on actual requirement

uint16_t ui_M0_u16StopInvDirEndDelayTimeMs  = 35;//1000;//35;//2000;  // (ms) Configure motor exit PWM stop or PWM brake time when motor need revise direction running

/*******************************************************************************
 * motor estimate speed hz low pass filter parameters set
 ******************************************************************************/
float ui_M0_f32SpdHzFiterCutoffFreqRatio = 0.5f;   // 1.0→0.5: 加重滤波, 压制电周期纹波(10对极=10次/圈)
float ui_M0_f32SpdHzFiterCutoffFreqMin   = 15.0f;    // 低速保持足够相位裕量，避免过度滤波引起闭环波动
float ui_M0_f32SpdHzFiterCutoffFreqMax   = 150.0f;  // (hz) 高速上限, 适配4400rpm(73Hz)

/*******************************************************************************
 * Angle sensor parameters set  
 ******************************************************************************/
int32_t ui_M0_i32AngleSenOffsetAngleCW  = 0;//angle sensor offset to elec angle at CW direction//Q22
int32_t ui_M0_i32AngleSenOffsetAngleCCW  = 0;//angle sensor offset to elec angle at CCW direction//Q22
int32_t ui_M0_i32AngleSenPosCtrlMaxSpeed = 200; //position control Max speed//after set i32PosAngleValue, speed from max to min
int32_t ui_M0_i32AngleSenPosCtrlMinSpeed = 50;  //position control Min speed
int32_t ui_M0_i32AngleSenPosAccuracy = 50;//20; //Q18 format, 262143 = 360 degree//i32AngleSensorValue - i32PosAngleValue< ui_M0_i32AngleSenPosAccuracy will finish Postion function
float   ui_M0_i32AngleSenPosStopSpeed = 0.1;//0.005;//uint:Hz, speed under the value judge to ANGLE_POS_CORRECT
//use for S curve
int32_t ui_M0_i32AngleCurveSinMinValue = 2;//Q10(0.002) input value of Math_Sin, min value
int32_t ui_M0_i32AngleCurveSinMaxValue = 495;//Q10(0.49) input value of Math_Sin, max value
int32_t ui_M0_i32AngleCurveSinMathKp = Q8(0.8);//proportionality factor for s curve
/*******************************************************************************
 * Dead time compensation parameters  
 ******************************************************************************/
uint8_t ui_M0_u8DtCompEn             = 1;     // 源码补偿总开关，写1启用；正常运行时5ms渐入渐出
float   ui_M0_f32DtCompMaxCurrentA   = 0.5f;  // (A) 每相过零软符号窗口，达到此电流后充分补偿
float   ui_M0_f32DtMaxRatio          = 0.75f; // (0,1] 有效死区补偿比例
float   ui_M0_f32DtTonoffDelayUs     = 0.0f;  // (us) 器件等效开关延迟修正，需实机标定


/*******************************************************************************
 * Motor power limitation parameters 
 ******************************************************************************/
uint8_t ui_M0_u8PowerLimitEn          = 1;   // enable or disable power protection
uint8_t ui_M0_u8PowerLimitMode        = POWER_LIMIT_BY_CURRENT_DOWN;   // 0: output power is limited by speed down
									       // 1: output power limited by reference current down
#if (MOTOR_TYPE == MOTOR_TYPE_75NM) /* 75 Nm */
uint16_t ui_M0_u16PowerMaxW           = 900;
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) /* 30 Nm */
uint16_t ui_M0_u16PowerMaxW           = 400;
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM) /* 28 Nm：暂用30 Nm功率限制。 */
uint16_t ui_M0_u16PowerMaxW           = 400;
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM) /* 45 Nm：暂用30 Nm功率限制。 */
uint16_t ui_M0_u16PowerMaxW           = 400;
#endif
uint16_t ui_M0_u16PowerLimitMinSpd    = 400; // (watt) the limited min speed >= ui_M0_i32SpdRpmMin

uint16_t ui_M0_u16PowerOverMaxWt      = 50;  // fault threshold: 75Nm=950W, 30Nm=450W
uint16_t ui_M0_u16PowerOverTimeS      = 60;  // (s) when power over more than this setting time, motor stoped for safety protection 
uint16_t ui_M0_u16PowerFultClearTimeS = 60;  // (s) when power over fault happen and motor stoped, hold 60s and clear fault code

/*******************************************************************************
 * Protect basic parameters
 ******************************************************************************/
/* en fault code clear */
uint8_t   ui_M0_u8FaultClearEn           = 1;        // (flag) auto clear fault code enable or disable

/* communication lose error */
uint8_t   ui_M0_u8UartProtectEn          = 0;        // enable or disable communication lost protect
uint8_t   ui_M0_u8UartLoseTimeS          = 10;       // uart lost detect time 

/* dc bus voltage error */
uint8_t   ui_M0_u8VbusProtectEn          = 1;         // enable or disable DC voltage protect
uint16_t  ui_M0_u16VbusEmgMaxV           = 65;       // (v) DC > 420V: direct report over error without time delay check
uint16_t  ui_M0_u16VbusEmgMinV           = 18;       // (v) DC < 100V: direct report under error without time delay check
uint16_t  ui_M0_u16VbusMaxV              = 80;       // (v) 过压阈值: 上电默认80V, 运行时可经SDO(0x2014)修改
uint16_t  ui_M0_u16VbusMinV              = 30;       // (v) 欠压阈值: 上电默认30V, 运行时可经SDO(0x2015)修改
uint16_t  ui_M0_u16VbusExitHighV         = 60;       // (v) DC < 380V: clear over voltage error after atime delay check
uint16_t  ui_M0_u16VbusExitLowV          = 20;       // (v) DC > 160V: clear under voltage error after atime delay check
uint16_t  ui_M0_u16VbusOverTimeMs        = 50;        // (ms) over voltage detect time delay
uint16_t  ui_M0_u16VbusUnderTimeMs       = 200;       // (ms) under voltage detect time delay
uint16_t  ui_M0_u16VbusErrorClearTimeMs  = 2000;      // (ms) time delay to clear dc error

/* SW/HW over current error */
uint8_t   ui_M0_u8SwOcProtectEn          = 1;         // enable or disable software over current protect
#if (MOTOR_TYPE == MOTOR_TYPE_75NM) /* 75 Nm */
float     ui_M0_f32CurrentMaxA           = 55.0f; // 临时测试：75 Nm瞬时软件过流，正常值55 A
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) /* 30 Nm */
float     ui_M0_f32CurrentMaxA           = 30.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM) /* 28 Nm：暂用30 Nm瞬时过流阈值。 */
float     ui_M0_f32CurrentMaxA           = 30.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM) /* 45 Nm：暂用30 Nm瞬时过流阈值。 */
float     ui_M0_f32CurrentMaxA           = 30.0f;
#endif
uint8_t   ui_M0_u8SwOcPwmCycle           = 3;         // 连续3次才报(600μs), 过滤ADC毛刺
uint8_t   ui_M0_u8SWHwRetryTimes         = 5;         // (number of times) software and hardware over current retry times
uint16_t  ui_M0_u16OcRestartTime5Ms      = 5*1000/5;  // (5ms) time delay to clear over current if oc happened
uint16_t  ui_M0_u16OcClearRetryTime5Ms   = 30*1000/5; // (5ms) time delay to clear over current after retry counter reach max 
#if (MOTOR_TYPE == MOTOR_TYPE_75NM)
float     ui_M0_f32CurrentAverMaxA	 = 45.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM)
float     ui_M0_f32CurrentAverMaxA	 = 25.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM) /* 28 Nm：暂用30 Nm平均过流阈值。 */
float     ui_M0_f32CurrentAverMaxA	 = 25.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM) /* 45 Nm：暂用30 Nm平均过流阈值。 */
float     ui_M0_f32CurrentAverMaxA	 = 25.0f;
#endif
uint8_t   ui_M0_f32CurrentAverTimeAcc	 = 50;		  // (ms)software over average current time accuracy, 50ms record once
/* lock rotor error */
uint8_t   ui_M0_u8LockProtectEn           = 1;        // enable or disable lock rotor protect
uint16_t  ui_M0_u16LockRotorRpm           = 30;
uint16_t  ui_M0_u16LockRotorTimeMs        = 500;
float     ui_M0_f32LockRotorMinCurrentA   = 4.0f;
uint16_t  ui_M0_u16StepOutTimeMs          = 400; 
float     ui_M0_f32StepOutEmfRatio        = 0.8f;     // rotor step-out threshold: tan(theta_err)
uint8_t   ui_M0_u8LockRetryTimes          = 5;        // (number of times) lock rotor retry times when lock happened
uint16_t  ui_M0_u16LockRestartTime5Ms     = 600/5;        // time delay to restart motor if lock-rotor has been detected
uint16_t  ui_M0_u16LockClearRetryTime5Ms  = 30000/5;  // (ms) time delay to clear fault after retry counter reach max 

/* lose phase error */
uint8_t   ui_M0_u8LoseProtectEn           = 1;         // enable or disable lose phase protect
uint8_t   ui_M0_LoseShiftBit              = 11;        // 2^11=2048次 ≈0.41s，抢在堵转(500ms)前报缺相
uint16_t  ui_M0_LoseDetectDelayMs         = 0;         // (ms) delay 0ms 缺相检测立即启动，抢在堵转前报
uint16_t  ui_M0_LoseDetectLowLimtA        = Q8(0.3);  // (A) 缺相检测电流下限: 0.3A以下跳过, 防空载低速误报
uint16_t  ui_M0_LoseDetectUpLimtA         = Q8(0.3);   // (A) detect up current thold
uint8_t   ui_M0_u8LoseRetryTimes          = 5;         // (number of times) lose phase retry times when lose happened
uint16_t  ui_M0_u16LoseRestartTime5Ms     = 0;         // time delay to restart motor if lose phase has been detected
uint16_t  ui_M0_u16LoseClearRetryTime5Ms  = 30000/5;   // (ms) time delay to clear fault after retry counter reach max 

/* IPM temperature error */
uint8_t  ui_M0_u8IpmTempProtectEn         = 1;    // enable or disable IPM temperature protect
uint8_t  ui_M0_u8IpmTempMax               = 100;  // (celsius degree) max protect temperature 
uint8_t  ui_M0_u8IpmTempExtHigh           = 90;   // (celsius degree) recover temperature
uint8_t  ui_M0_u8IpmTempWarn              = 90;   // (celsius degree) 

/* motor temperature error */
uint8_t  ui_M0_u8MotorTempProtectEn       = 0;    // 关闭电机过温保护(NTC未标定)
uint8_t  ui_M0_u8MotorTempMax             = 120;  // (celsius degree) max protect temperature
uint8_t  ui_M0_u8MotorTempExtHigh         = 110;  // (celsius degree) recover temperature

/* 热累积保护：按电机类型选择实测曲线和额定Iq。 */

uint8_t ui_M0_u8OverloadProtectEn = 1; /* 总开关：0关闭，1开启 */

#if (MOTOR_TYPE == MOTOR_TYPE_75NM) /* 75 Nm */
float ui_M0_f32OverloadRatedIqA = 24.3f;
float ui_M0_f32OverloadTripS    = 1200.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) /* 30 Nm */
float ui_M0_f32OverloadRatedIqA = 10.25f;
float ui_M0_f32OverloadTripS    = 208.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM) /* 28 Nm：暂用30 Nm热模型基准，待实测标定。 */
float ui_M0_f32OverloadRatedIqA = 10.25f;
float ui_M0_f32OverloadTripS    = 208.0f;
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM) /* 45 Nm：暂用30 Nm热模型基准，待实测标定。 */
float ui_M0_f32OverloadRatedIqA = 10.25f;
float ui_M0_f32OverloadTripS    = 208.0f;
#endif
float    ui_M0_f32OverloadCoolDownS  = 300.0f;
int16_t  ui_M0_i16TempDerateStart         = 90;   // (℃) 降额起始温度, ≤此温度不降额
uint8_t  ui_M0_u8TempDerateMinPct         = 50;   // (%)  最低电流百分比, 温度≥MaxTemp 时降至该比例
