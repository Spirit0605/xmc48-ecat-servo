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

/*******************************************************************************
 * motor basic parameters
 ******************************************************************************/
/*
 * motor base parameter
 */
#if 0 //Lab fan
int32_t  ui_M0_i32PolePairs = 5;        // the pole pairs of motor
float    ui_M0_f32Ld  	    = 230.0f/2; // (mh) d axis reductance
float    ui_M0_f32Lq  	    = 310.0f/2; // (mh) q axis reductance
float    ui_M0_f32Rs  	    = 78.0f;   // (ohm) 2 line phase resistance
float    ui_M0_f32Ke  	    = 105;	    // (Vrms/Krpm) inductive voltage between two phases
#endif
#if 0 //Yema fan
int32_t  ui_M0_i32PolePairs = 5;        // the pole pairs of motor
float    ui_M0_f32Ld  	    = 400.0f/2; // (mh) d axis reductance
float    ui_M0_f32Lq  	    = 550.0f/2; // (mh) q axis reductance
float    ui_M0_f32Rs  	    = 108.5f;   // (ohm) 2 line phase resistance
float    ui_M0_f32Ke  	    = 126;	    // (Vrms/Krpm) inductive voltage between two phases
#endif
#if 0 // Celfan
int32_t  ui_M0_i32PolePairs = 4;        // the pole pairs of motor
float    ui_M0_f32Ld          = 480.0f/2; // (mh) d axis reductance
float    ui_M0_f32Lq          = 650.0f/2; // (mh) q axis reductance
float    ui_M0_f32Rs          = 171.0f;   // (ohm) 2 line phase resistance
float    ui_M0_f32Ke          = 200;        // (Vrms/Krpm) inductive voltage between two phases
#endif
#if 0 //BLDC
int32_t  ui_M0_i32PolePairs   = 8;        // the pole pairs of motor
float    ui_M0_f32Ld          = 22; // (mh) d axis reductance
float    ui_M0_f32Lq          = 26; // (mh) q axis reductance
float    ui_M0_f32Rs          = 4.7*2;   // (ohm) 2 line phase resistance
float    ui_M0_f32Ke          = 150;        // (Vrms/Krpm) inductive voltage between two phases
#endif
#if 0 //Test CW & CCW
int32_t  ui_M0_i32PolePairs   = 5;        // the pole pairs of motor
float    ui_M0_f32Ld          = 420/2; // (mh) d axis reductance
float    ui_M0_f32Lq          = 520/2; // (mh) q axis reductance
float    ui_M0_f32Rs          = 107;   // (ohm) 2 line phase resistance
float    ui_M0_f32Ke          = 120;        // (Vrms/Krpm) inductive voltage between two phases
#endif

#if 0 //servo motor S30
int32_t  ui_M0_i32PolePairs   = 21;        // the pole pairs of motor
float    ui_M0_f32Ld          = 0.029; // (mh) d axis reductance
float    ui_M0_f32Lq          = 0.049; // (mh) q axis reductance
float    ui_M0_f32Rs          = 0.155;   // (ohm) 2 line phase resistance
float    ui_M0_f32Ke          = 54.5;        // (Vrms/Krpm) inductive voltage between two phases
#endif

#if 0 //servo motor S40(MG8016)
int32_t  ui_M0_i32PolePairs   = 20;        // the pole pairs of motor
float    ui_M0_f32Ld          = 0.029; // (mh) d axis reductance
float    ui_M0_f32Lq          = 0.049; // (mh) q axis reductance
float    ui_M0_f32Rs          = 0.155;   // (ohm) 2 line phase resistance
float    ui_M0_f32Ke          = 54.5;        // (Vrms/Krpm) inductive voltage between two phases
#endif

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
int32_t  ui_M0_i32SpdRpmMax = 4400;    // (rpm) motor max spd rpm
int32_t  ui_M0_i32SpdRpmMin = 0;     // (rpm) motor min spd rpm
/*
 * motor run max current
 */
float   ui_M0_f32CloseLoopIsMaxA  = 45.0f; //20.0 (A) motor close loop run max current
float   ui_M0_f32StartupIsMaxA    = 48.0f; //20.0 (A) motor startup run max current
/*
 * motor accelerate and dec speed
 */
float    ui_M0_f32SpdAccHz  = 200.0f;      // (hz) max acceleration hz spd. eg. 1.67hz/s = 1.67*60 = 100rpm/s
float    ui_M0_f32SpdDecHz  = 200.0f;//800.0f;      // (hz) min deceleration hz spd. eg. 1.67hz/s = 1.67*60 = 100rpm/s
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
int32_t ui_M0_i32PWMCarryFreq     = 20000; // (hz) carry wave frequency: 5K to 20K
int32_t ui_M0_i32CurrentCarryFreq = 20000; // (hz) FOC control algorithm frequency
float   ui_M0_f32DeadTimeUs       = 0.5f;//1.2f;  // (us) pwm dead time

float   ui_M0_f32AdcMultiShuntSampleWindowUs = 1.6f;  // (us) multi shunt sample window time set or SVPWM T0 min time
float   ui_M0_f32AdcMultiShuntTrigOffsetUs   = 0.1;     // (us) offset time to trigger ADC sample for 2 or 3 shunt application

float   ui_M0_f32AdcSingleShuntSampleWindowUs = 1.6f;//3.2f; // (us) single shunt sample window time set
float   ui_M0_f32AdcSingleShuntTrigOffsetUs   = 0.1f;//0.6f; // (us) offset time to trigger ADC sample for 1 shunt application

/*******************************************************************************
 * SVPWM basic parameters
 ******************************************************************************/
uint8_t  ui_M0_u8Svm5SegEn               = 0;     // en or dis 5 segment modulate
float    ui_M0_f32Svm5SegDuty            = 0.5f;  // 5 segment enable after pwm duty reach this setting
uint16_t ui_M0_u32Svm5SegSpdRpm          = 400;   // (rpm) > 400rpm en 5 segment svpwm
uint8_t  ui_M0_u8SvmOverModulateEn       = 0;     // 0: disable over modulation
float    ui_M0_u8SvmOverModulateMaxRatio = 0.95f; // over modulation ratio from 0.92 to 1.0.

/*******************************************************************************
 * Motor IPM/IGBT/MOS bsc charge parameter
 ******************************************************************************/
float ui_M0_f32MinBscChargeDuty 			= 0;      //IPM low arm on from 0.5 duty
float ui_M0_f32MaxBscChargeDuty 			= 1.0;    //IPM low arm on from 0.5 to 1.0 duty--> Vbs > 13V
uint16_t ui_M0_u16SlopChargeTimeMs 			= 10;  //duty from min to max rise time
uint16_t ui_M0_u16ConstChargeTimeMs 		= 10; //low arm on max duty keep time

/*******************************************************************************
 * Motor IPM/IGBT/MOS short test: if configured as 0: not enable short test
 ******************************************************************************/
float ui_M0_f32ShortTestTimeUs = 2.0;      // (us), > dead time; test motor u,v,w phase short 

/*******************************************************************************
 * PID parameters: current PI calculation: Kp = 2*PI*fc*L; Ki = 2*PI*fc*R*Ts;
 ******************************************************************************/
float ui_M0_f32dKi           = 0.05/4;//0.1/2;//0.05f;     // d PI Ki
float ui_M0_f32dKp           = 0.9/4;//0.9/2;//0.3f;    // d PI Kp
float ui_M0_f32qKi           = 0.05/4;//0.1/2;//0.05f;     // q PI Ki
float ui_M0_f32qKp           = 0.9/4;//0.9/2;//0.3f;    // q PI Kp

float ui_M0_f32spdKi         = 0.0004;//0.016;//0.00025f*8;  // spd PI ki
float ui_M0_f32spdKp         = 2.304/2;//0.72;//0.06f*4;    // spd PI Kp
float ui_M0_f32spdKi_start   = 0.0004*8;   // spd Ki when motor in startup process
float ui_M0_f32spdKp_start   = 2.304*2;     // spd Kp when motor in startup process
uint8_t ui_M0_u8SpdPiCycleMs = 1;        // (ms) spd PI regulate cycle

/* set position PI*/
int32_t ui_M0_i32PosPIStartPoint = 32768*4;//if current angle - set angle< the value, will start to control speed

int32_t ui_M0_i32PosPISwitchPoint  = 20000;//if current angle - set angle> the value will use ui_M1_f32PosKp, Ki=0
										//if current angle - set angle< the value and >ui_M1_i32PosPISwitchPoint2 will use ui_M1_f32PosKp2,Ki=0

int32_t ui_M0_i32PosPISwitchPoint2 = 1000;//if current angle - set angle< the value will use ui_M1_f32PosKi2,Kp=0

float ui_M0_f32PosKi         = 0.000015625;//0.00025f*8;  // position loop PI ki
float ui_M0_f32PosKp         = 0.000730365;//0.0007388884;//0.0007388884;//0.00075354;//0.06f*4;    // position loop PI Kp

float ui_M0_f32PosKi2         = 0.000031;//0.00025f*8;  // position loop PI ki
float ui_M0_f32PosKp2         = 0.0005;//0.002;;//0.001 0.06f*4;    // position loop PI Kp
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
float ui_M0_f32CloseStableTimeS       = 0.05f;   // (s) close loop run stable time last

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
float ui_M0_f32SpdHzFiterCutoffFreqRatio = 1.0f;   // N * actual motor speed hz
float ui_M0_f32SpdHzFiterCutoffFreqMin   = 20.0f;   // (hz) minimum cut-off frequency of speed LPF
float ui_M0_f32SpdHzFiterCutoffFreqMax   = 20.0f;  // (hz) maximum cut-off frequency of speed LPF

/*******************************************************************************
 * Angle sensor parameters set  
 ******************************************************************************/
int32_t ui_M0_i32AngleSenOffsetAngleCW  = 18199936;//angle sensor offset to elec angle at CW direction//Q22
int32_t ui_M0_i32AngleSenOffsetAngleCCW  = 1302400+127840;//angle sensor offset to elec angle at CCW direction//Q22
int32_t ui_M0_i32AngleSenPosCtrlMaxSpeed = 200; //position control Max speed//after set i32PosAngleValue, speed from max to min
int32_t ui_M0_i32AngleSenPosCtrlMinSpeed = 50;  //position control Min speed
int32_t ui_M0_i32AngleSenPosAccuracy = 50;//20; //Q18 format, 262143 = 360 degree//i32AngleSensorValue - i32PosAngleValue< ui_M0_i32AngleSenPosAccuracy will finish Postion function
int32_t ui_M0_i32AngleSenPosProtectCnt = 20000*5; //1000*1/ui_M0_i32CurrentCarryFreq//not used in the code
float   ui_M0_i32AngleSenPosStopSpeed = 0.1;//0.005;//uint:Hz, speed under the value judge to ANGLE_POS_CORRECT
//use for S curve
int32_t ui_M0_i32AngleCurveSinMinValue = 2;//Q10(0.002) input value of Math_Sin, min value
int32_t ui_M0_i32AngleCurveSinMaxValue = 495;//Q10(0.49) input value of Math_Sin, max value
int32_t ui_M0_i32AngleCurveSinMathKp = Q8(0.8);//proportionality factor for s curve
/*******************************************************************************
 * Dead time compensation parameters  
 ******************************************************************************/
uint8_t ui_M0_u8DtCompEn             = 0;     // enable or disable dead time compensation
float   ui_M0_f32DtCompMaxCurrentA   = 0.1f;  // (A) compensate max dead time when current reach this value
float   ui_M0_f32DtMaxRatio          = 0.75f;  // compensate max dead time = pwm dead time * ui_M0_f32DtMaxRatio
float   ui_M0_f32DtMinRatio          = 0.0f;  // compensate min dead time = pwm dead time * ui_M0_f32DtMinRatio
float   ui_M0_f32DtTonoffDelayUs     = 0.0f;  // (us) the sum of IGBT or Mos turn on/off delay time 
float   ui_M0_f32DtFiterCutFreqRatio = 1.0f;  // input reference current low pass filter ratio: Cuf-off freq = ui_M0_f32DtFiterCutFreqRatio * MechFreq  
float   ui_M0_f32DtFiterCutFreqMin   = 10.0f;  // input reference current minmum cut-off frequency
float   ui_M0_f32DtFiterCutFreqMax   = 10.0f; // input reference current maxmum cut-off frequency


/*******************************************************************************
 * Motor power limitation parameters 
 ******************************************************************************/
uint8_t ui_M0_u8PowerLimitEn          = 0;   // enable or disable power protection
uint8_t ui_M0_u8PowerLimitMode        = POWER_LIMIT_BY_CURRENT_DOWN;   // 0: output power is limited by speed down
									       // 1: output power limited by reference current down
uint16_t ui_M0_u16PowerMaxW           = 200; // (watt) the limited max power
uint16_t ui_M0_u16PowerLimitMinSpd    = 400; // (watt) the limited min speed >= ui_M0_i32SpdRpmMin

uint16_t ui_M0_u16PowerOverMaxWt      = 50;  //20;  // (watt) if motor power > ui_M0_u16PowerMaxW + this setting then check ui_M0_u16PowerOverTimeS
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
uint16_t  ui_M0_u16VbusEmgMaxV           = 55;       // (v) DC > 420V: direct report over error without time delay check
uint16_t  ui_M0_u16VbusEmgMinV           = 18;       // (v) DC < 100V: direct report under error without time delay check
uint16_t  ui_M0_u16VbusMaxV              = 50;       // (v) DC > 400V: report error after a time delay check
uint16_t  ui_M0_u16VbusMinV              = 18;       // (v) DC < 140V: report error after a time delay check
uint16_t  ui_M0_u16VbusExitHighV         = 50;       // (v) DC < 380V: clear over voltage error after atime delay check
uint16_t  ui_M0_u16VbusExitLowV          = 20;       // (v) DC > 160V: clear under voltage error after atime delay check
uint16_t  ui_M0_u16VbusOverTimeMs        = 50;        // (ms) over voltage detect time delay
uint16_t  ui_M0_u16VbusUnderTimeMs       = 200;       // (ms) under voltage detect time delay
uint16_t  ui_M0_u16VbusErrorClearTimeMs  = 2000;      // (ms) time delay to clear dc error

/* SW/HW over current error */
uint8_t   ui_M0_u8SwOcProtectEn          = 1;         // enable or disable software over current protect
float     ui_M0_f32CurrentMaxA           = 43.0;       // (A) software over current peak value
uint8_t   ui_M0_u8SwOcPwmCycle           = 2;         // (v) software over current detect pwm cycle
uint8_t   ui_M0_u8SWHwRetryTimes         = 5;         // (number of times) software and hardware over current retry times
uint16_t  ui_M0_u16OcRestartTime5Ms      = 5*1000/5;  // (5ms) time delay to clear over current if oc happened
uint16_t  ui_M0_u16OcClearRetryTime5Ms   = 30*1000/5; // (5ms) time delay to clear over current after retry counter reach max 
float     ui_M0_f32CurrentAverMaxA	 = 58;		  // (A) software over average current value,keep >200ms will protect
uint8_t   ui_M0_f32CurrentAverTimeAcc	 = 50;		  // (ms)software over average current time accuracy, 50ms record once
/* lock rotor error */
uint8_t   ui_M0_u8LockProtectEn           = 0;        // enable or disable lock rotor protect
uint16_t  ui_M0_u16LockRotorRpm           = 200;      // (rpm) min speed to identify lock-rotor condition
uint16_t  ui_M0_u16LockRotorTimeMs        = 1000;     // (ms), lock rotor response time
uint16_t  ui_M0_u16StepOutTimeMs          = 400; 
float     ui_M0_f32StepOutEmfRatio        = 0.8f;     // rotor step-out threshold: tan(theta_err)
uint8_t   ui_M0_u8LockRetryTimes          = 5;        // (number of times) lock rotor retry times when lock happened
uint16_t  ui_M0_u16LockRestartTime5Ms     = 600/5;        // time delay to restart motor if lock-rotor has been detected
uint16_t  ui_M0_u16LockClearRetryTime5Ms  = 30000/5;  // (ms) time delay to clear fault after retry counter reach max 

/* lose phase error */
uint8_t   ui_M0_u8LoseProtectEn           = 1;         // enable or disable lose phase protect
uint8_t   ui_M0_LoseShiftBit              = 13;        // 2^13 detecting cycle
uint16_t  ui_M0_LoseDetectDelayMs         = 1000;      // (ms) delay 1000ms after motor in close loop control
uint16_t  ui_M0_LoseDetectLowLimtA        = Q8(0.05);  // (A) detect lower current thold
uint16_t  ui_M0_LoseDetectUpLimtA         = Q8(0.3);   // (A) detect up current thold
uint8_t   ui_M0_u8LoseRetryTimes          = 5;         // (number of times) lose phase retry times when lose happened
uint16_t  ui_M0_u16LoseRestartTime5Ms     = 0;         // time delay to restart motor if lose phase has been detected
uint16_t  ui_M0_u16LoseClearRetryTime5Ms  = 30000/5;   // (ms) time delay to clear fault after retry counter reach max 

/* IPM temperature error */
uint8_t  ui_M0_u8IpmTempProtectEn         = 0;    // enable or disable IPM temperature protect
uint8_t  ui_M0_u8IpmTempMax               = 100;  // (celsius degree) max protect temperature 
uint8_t  ui_M0_u8IpmTempExtHigh           = 90;   // (celsius degree) max protect temperature 
