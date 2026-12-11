/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: protect.h
 ** Description: motor protect function decleration and structure define
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef _PROTECT_H__
#define _PROTECT_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"
#include "h01_module\filter.h"
#include "h01_module\coordinate_transform.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/
#define ARRAY_NUM 		4//10//200ms, 50ms record a value, 
/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/

/** voltage protect structure define */
typedef struct {
	uint8_t u8DcEnFlg;          // enable or disable dc protect
	char_t cDCOver; 			// (flag) when dc over, this flag will be set as true
	char_t cDCUnder;			// (flag) when dc under, this flag will be set as true
	char_t cDCError;			// (flag) when dc over or under, this flag will be set as true
	uint16_t u16PowerOnDelayMs; // (ms) when board poewr on, delay a time to enable dc bus check
	uint16_t u16MaxEmgV;        // (v) when dc over this voltage, report error without time delay checking
	uint16_t u16MinEmgV;        // (v) when dc under this voltage, report error without time delay checking
	uint16_t u16MaxV;	   		// (v) when dc over this voltage, check a time and report error
	uint16_t u16MinV;	   		// (v) when dc under this voltage, check a time and report error
	uint16_t u16Cnt; 			// (1ms per-counter) dc error check counter
	uint16_t u16OverCnt;
	uint16_t u16UnderCnt;
	uint16_t u16OverMaxTimeMs; 	// (1ms unit) dc over check time
	uint16_t u16UnderMaxTimeMs;	// (1ms unit) dc under check time
	/* clear error */
	uint16_t u16MaxClearV;      // (v) clear dc over error when dc voltage under this voltage
	uint16_t u16MinClearV;      // (v) clear dc under error when dc voltage over this voltage
	uint16_t u16ClearErrorTimeMs; // (1ms unit) clear dc error after this setting time when motor in stop status
	/* 反复故障锁存 */
	uint8_t  u8OverRetryCnt;    // 过压自动恢复次数
	uint8_t  u8UnderRetryCnt;   // 欠压自动恢复次数
	uint8_t  u8RetryTimes;      // 允许自动恢复次数, 超次后锁存
	uint8_t  u8DcLatched;       // 反复DC故障锁存标志
} stc_ProtectDcVoltage_t;

/** software and Hardware over current protection structure */
typedef struct  {
    uint8_t u8SwOcEnFlg;       // (flag) enable or disable sofware over current protect
	char_t  cHwOver;  		   // (flag) when hardware over current interrupt, this flag will be set as true
	char_t  cSwOver;  		   // (flag) when software over current, this flag will be set as true
	int32_t i32Q8_CurrentMaxA; // (A) software over current protect max point
	uint8_t u8OverPwmCycle;    // (numbe of PWM cycle) sw over check time period
	uint8_t u8Cnt;             // (every PWM cycle) sw over check counter

	/** clear error */
	uint16_t u16ClearErrorTime5Ms; // (5ms) clear over error after this setting time when motor in stop status
	uint16_t u16ClearRetryTime5Ms; // (5ms) clear u8RetryTimes after this setting time
	uint8_t  u8RetryTimes;         // (number of times) error retry times after SW or HW happen
	uint8_t  u8RetryCnt;           // software or hardware over continous happen times record
	uint16_t u8ClearErrorCnt5ms;   // (5ms) clear error timer counter
    uint16_t u8ClearRetycnt5ms;

	/** aver current protect  **/
	int32_t i32AverCurrentSum;
	int32_t i32AverCurrentSumRef;
	int32_t i32AverCurrentSum2;
	int32_t i32AverCurrentSumRef2;
	uint16_t u16AverCurrentCnt1;
	uint16_t u16AverCurrentCntRef1;
	int32_t  i32AverCurrentArray[ARRAY_NUM];
	uint16_t u16AverCurrentCnt2;
	uint16_t u16AverCurrentCntRef2;

	
} stc_ProtectOC_t;

/** Lock rotor protect structure define */
typedef struct {
    uint8_t  u8LockEnFlg;              // (flag) enable or disable lock rotor flag
	uint8_t  u8ErrorFlg;               // (flag) Lock rotor error flag
	
	uint16_t u16SpdErrorInterCnt;      // speed error integration counter
	uint16_t u16SpdErrorInterCntCycle; // speed error integration max counter
	uint16_t u16SpdLockCnt;            // speed error sum detect cycle cnt: from 0 to 10ms cycle
	uint16_t u16SpdLockCntMax;         // speed error sum detect cycle max: N*10ms
	int16_t  i16SpdMin;                // speed minimum reference 
	int32_t  i32SpdErrorInter;         // speed error ingetration

	uint16_t u16EmfErrorInterCnt;      // emf integration counter 
	uint16_t u16EmfErrorInterCntCycle; // emf error integration max counter
	uint16_t u16EmfLockCnt;            // emf error sum detect cycle cnt: from 0 to 10ms cycle
	uint16_t u16EmfLockCntMax;         // speed error sum detect cycle max: N*10ms
	int16_t  i32Q8_EmfRatioMax;        // emf minimum reference 
	int32_t  i32EmfErrorInter;         // emf error ingetration
	int32_t  i32EmfErrorEqNegInter;		   // emf error ingetration

	/* clear error */
	uint16_t u16ClearErrorTime5Ms;     // (5ms) clear over error after this setting time when motor in stop status
	uint16_t u16ClearRetryTime5Ms;     // (5ms) clear u8RetryTimes after this setting time
	uint8_t  u8RetryTimes;             // (number of times) error retry times after every error happen
	uint8_t  u8RetryCnt;               //  continous error happen times record
	uint16_t u8ClearErrorCnt5ms;       // (5ms) clear error timer counter
    uint16_t u8ClearRetycnt5ms;
} stc_ProtectLock_t;

/** lose phase protect structure define */
typedef struct  {
    uint8_t  u8LoseEnFlg;       // (flag) enable or disable lose phase protect
	uint8_t  u8ErrorFlg;        // (flag) lose phase error flag
	uint8_t  u8ShiftBit;        // (bit number) check 2^u8ShiftBit times
	uint8_t  u8StartFlg;        // (flag) enable or disable lose phase check flag
	uint8_t  u8LoseFlgRe;       // (flag) used for record the error lose stage
	uint16_t u16DelayCnt;       // (1/4 pwm cycle per unit) function delay counter
	uint16_t u16DelayTimeMs;    // (ms) function delay time
	uint16_t u16DetectCnt;      // lose phase detect counter
	uint16_t u16DetectTime;     // lose phase detect counter max cycle
	uint16_t u16DetectLowLimit; // (A) current low limit value for lose phase 
	uint16_t u16DetectUpLimit;  // (A) current upper limit value for lose phase 
	uint16_t u16StartupCheckCnt;// 启动窗口快检计数器(5kHz递减), 发波后2s内不受速度限制
	int32_t  i32IqRefAve;       // (A) reference torque current
	int32_t  i32IqRefSum;       // (A) the integration of reference current
	int32_t  i32AccUVEr;        // (A) U-V current error
	int32_t  i32AccVWEr;        // (A) V-W current error
	int32_t  i32AccUWEr;        // (A) U-W current error
	int32_t  i32AccUAbs;        // (A) accumulated |Iu| for zero-phase verification
	int32_t  i32AccVAbs;        // (A) accumulated |Iv|
	int32_t  i32AccWAbs;        // (A) accumulated |Iw| (KCL计算值)

	/* clear error */
	uint16_t u16ClearErrorTime5Ms; // (5ms) clear error after this setting time when motor in stop status
	uint16_t u16ClearRetryTime5Ms; // (5ms) clear u8RetryTimes after this setting time
	uint8_t  u8RetryTimes;         // (number of times) error retry times after error happen
	uint8_t  u8RetryCnt;           // continous happen error times record
	uint16_t u8ClearErrorCnt5ms;   // (5ms) clear error timer counter
    uint16_t u8ClearRetycnt5ms;
} stc_ProtectLosePhase_t;

/** IPM temperature protect structure define */
typedef struct {
	uint8_t u8En;                      // enable or disable IPM temperature protect
	stc_oneOrderLpf_t stcTempAdLpfPar; // IPM NTC AD low pass filter parameter
	int32_t i32TempAdLpf;              // filtered NTC AD
	int16_t i16Temperature;            // the calculated IPM temperature
	int16_t i16MaxTemperature;         // reference maximum temperature
	int16_t i16RecoverTemperature;     // error clear when temperature smaller than this value
	char_t  cTempOver;                 // (flag) temperature over flag
	int16_t i16WarnTemperature;        // 过温警告阈值
	char_t  cTempWarn;                 // (flag) 过温警告标志

	/* ---- 温度降额 (Temperature Derating) ---- */
	int16_t i16DerateStartTemp;        // (℃) 降额起始温度, 低于此温度不降额
	int16_t i16DerateEndTemp;          // (℃) 降额终止温度, 等于 MaxTemperature
	uint8_t u8DerateMinPercent;        // (%)   最低电流百分比 (0~100)
	int16_t i16DerateFactorQ8;         // (Q8)  当前降额系数, 256=100% 不降额, 0=0%
} stc_ProtectIpm_t;

/** alarm led flick structure define */
typedef struct {
	uint8_t  u8LedState;       // Alarm led GPIO output status
	uint16_t u16BaseCnt;       // led control counter
	uint16_t u16BaseCycleTime; // 500ms cycle time in 5ms event = 500/5
	uint16_t u16TwinkleCnt;    // led flick counter
	uint16_t u16TwinkleTimes;  // led flick times
} stc_ledstate_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern __RAM_FUNC void Protect_DcVoltage(uint16_t u16DCVoltageV, stc_ProtectDcVoltage_t* pstc);
extern __RAM_FUNC void Protect_SwOverCurrent(stc_uvw_t stcIuvw, stc_ProtectOC_t* pstc);
extern void Protect_OverCurrentErrorClear(stc_ProtectOC_t* pstc);
extern __RAM_FUNC void Protect_LockRotor(int32_t i32SpdInput, int32_t i32Edf, int32_t i32Eqf, stc_ProtectLock_t* pstc);
extern void Protect_LockRotorErrorClear(stc_ProtectLock_t * pstc);
extern __RAM_FUNC void Protect_LosePhase(stc_uvw_t stcIuvw, int32_t i32Q8_IqRef, stc_ProtectLosePhase_t* pstc);
extern void Protect_LosePhaseErrorClear(stc_ProtectLosePhase_t* pstc);
extern void Protect_IpmTemperature(int16_t i32IpmTempAd, stc_ProtectIpm_t* pstcIpm);
extern void LedAlarmFlickControl(stc_ledstate_t* pstc);
extern void LedAlarmFlickControl0(stc_ledstate_t* pstc);
extern __RAM_FUNC void Protect_SwOverAverCurrent(stc_dq_t stc_Idq, stc_ProtectOC_t* pstc);
extern __RAM_FUNC void Protect_SwOverAverCurrent0(stc_dq_t stc_Idq, stc_ProtectOC_t* pstc);

extern stc_ProtectIpm_t Motor0_stcProtectMotorTemp;
extern void Protect_MotorTemperature0(int16_t i32MotorTempAd, stc_ProtectIpm_t* pstc);


extern __RAM_FUNC void Protect_DcVoltage0(uint16_t u16DCVoltageV, stc_ProtectDcVoltage_t* pstc);
extern __RAM_FUNC void Protect_SwOverCurrent0(stc_uvw_t stcIuvw, stc_ProtectOC_t* pstc);
extern void Protect_OverCurrentErrorClear0(stc_ProtectOC_t* pstc);
extern __RAM_FUNC void Protect_SwOverAverCurrent0(stc_dq_t stc_Idq, stc_ProtectOC_t* pstc);
extern void Protect_IpmTemperature0(int16_t i32IpmTempAd, stc_ProtectIpm_t* pstcIpm);
extern __RAM_FUNC void Protect_LockRotor0(int32_t i32SpdInput, int32_t i32Edf, int32_t i32Eqf, stc_ProtectLock_t* pstc);
extern void Protect_LockRotorErrorClear0(stc_ProtectLock_t * pstc);
extern __RAM_FUNC void Protect_LosePhase0(stc_uvw_t stcIuvw, int32_t i32Q8_IqRef, stc_ProtectLosePhase_t* pstc);
extern void Protect_LosePhaseErrorClear0(stc_ProtectLosePhase_t* pstc);

/** I²t overload protect structure */
typedef struct {
    uint8_t  u8EnFlg;           // enable flag
    uint8_t  u8ErrorFlg;        // error flag
    int32_t  i32Accum;          // I²t accumulator (Q8)
    int32_t  i32TripThreshold;  // trip threshold (Q8)
    int32_t  i32CoolDownRate;   // cool-down rate per call (Q8)
    int32_t  i32RatedIqQ8;      // rated Iq current (Q8 A)
} stc_ProtectOverload_t;

extern void Protect_Overload0(int32_t i32Q8_Iq, stc_ProtectOverload_t* pstc);

#endif 

