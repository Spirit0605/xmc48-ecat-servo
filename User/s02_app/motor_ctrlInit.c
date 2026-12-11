/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: motor_ctrlInit.c
 ** Description: 1. init motor control main parameters 
 **              2. motor start/stop control
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h03_user\chip_init.h"
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"
#include "h02_app\motor_ctrlInit.h"
#include "h02_app\motor_ctrl.h"
#include "h02_app\adc_sample.h"
#include "h02_app\limitation.h"
#include "h02_app\Motor_startup.h"
#include "h02_app\protect.h"
#include "h02_app\angle_sensor.h"
#include "h02_app\position_set.h"
#include "h02_app\motor_SetRunMode.h"
#include "h02_app\BrakeControl.h"
#include "E_EEPROM_XMC4/e_eeprom_xmc4.h"

#define MOTOR_MECH_ZERO_EEPROM_OFFSET  0x804U
#define MOTOR_MECH_ZERO_MAGIC          0x4D5A3031UL

typedef struct
{
	uint32_t u32Magic;
	int32_t i32OffsetQ19;
	uint32_t u32OffsetInverse;
} stc_MotorMechZeroRecord_t;

extern uint8_t g_u8LoseConfirmCnt; // 定义在protect.c, 发波时清零


/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/
//coordinate transform
stc_uvw_t          Motor0_stcIuvw;    // sampled u-v-w current
stc_uvw_t          Motor0_stcIuvwAbs; // sampled abs u-v-w current
stc_ab_t           Motor0_stcIab;     // sampled alpha-beta current
stc_dq_t           Motor0_stcIdq;     // sampled d-q current
stc_dq_t           Motor0_stcIdqRef;  // reference d-q current

stc_dq_t           Motor0_stcVdqRef;  // reference d-q voltage
stc_ab_t           Motor0_stcVabRef;  // reference alpha-beta voltage
stc_ab_t           Motor0_stcVabReal; // actual alpha-beta voltage

// PWM
stc_svm_gen_t      Motor0_stcSvmGen;  // svpwm result
stc_svm_calc_t     Motor0_stcSvmCalc; // calculate svpwm

//dead time
stc_DtComp_t       Motor0_stcDeadTimeComp;



//PID
stc_pid_t          Motor0_stcPidQ12_IdReg;  //Q12 format q axis current PI
stc_pid_t          Motor0_stcPidQ12_IqReg;  //Q12 format d axis current PI
stc_pid_t          Motor0_stcPidQ15_SpdReg; //速度PI：Kp Q15，Ki及积分余数Q24，输出Q8电流
stc_pid_t		   Motor0_stcPidQ15_PosReg; //Q12 format position Loop PI

//motor control
stc_motor_Run_t    Motor0_stcRunPar;
stc_soft_timers_t  Motor0_stcSoftTimer;

//speed loop PI cycle
stc_ctrlLoopDivider_t Motor0_SpdLoopCtrl;
stc_SpdFedBack_t   Motor0_stcSpdFedBack;

stc_ctrlLoopDivider_t Motor0_PosLoopCtrl;

//speed hz/rpm filter 
stc_SpdHzRpmLpfPar_t Motor0_stcSpdLpfPar;

//power calculation
stc_PowerCal_t  Motor0_stcPowerPar;

//protect
stc_ProtectDcVoltage_t Motor0_stcProtectDc;      // dc voltage protect 
stc_ProtectOC_t        Motor0_stcProtectOc;      // over current protect 
stc_ProtectLock_t      Motor0_stcProtectLock;    // lock rotor or stall or lose step protect 
stc_ProtectLosePhase_t Motor0_stcProtectLose;    // lose phase protect 
stc_ProtectIpm_t       Motor0_stcProtectIpmTemp;   // IPM temperature protect
stc_ProtectIpm_t       Motor0_stcProtectMotorTemp; // Motor temperature protect 
stc_ProtectOverload_t  Motor0_stcProtectOverload;   // I²t overload protect
stc_ledstate_t         Motor0_stcLedCtrl;        // Led flick control 

//power speed limitation
stc_powerSpdLimit_t   Motor0_stcPowerSpdLimit;

//angle sensor
stc_AngleSensor_t     Motor0_stcAngleSensor;
stc_AngleSensor_Linear_t Motor0_stcAngleFactor;
int32_t Motor0_i32MechZeroOffsetQ19 = 0;
uint8_t Motor0_u8MechZeroValid = 0;
uint8_t Motor0_u8MechZeroWriteOk = 0;
volatile uint8_t Motor0_u8MechZeroSaveCmd = 0;


/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/

/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/

static uint8_t Motor0_MechZeroRecordValid(const stc_MotorMechZeroRecord_t *record)
{
	return (uint8_t)((record->u32Magic == MOTOR_MECH_ZERO_MAGIC) &&
		(record->u32OffsetInverse == ~((uint32_t)record->i32OffsetQ19)));
}

static uint8_t Motor0_MechZeroWrite(int32_t offset_q19, uint8_t valid)
{
	stc_MotorMechZeroRecord_t record;
	stc_MotorMechZeroRecord_t previous_record;
	stc_MotorMechZeroRecord_t verify_record;

	record.u32Magic = (valid != 0U) ? MOTOR_MECH_ZERO_MAGIC : 0U;
	record.i32OffsetQ19 = offset_q19;
	record.u32OffsetInverse = ~((uint32_t)offset_q19);

	E_EEPROM_XMC4_ReadArray(MOTOR_MECH_ZERO_EEPROM_OFFSET,
		(uint8_t *)&previous_record, (uint16_t)sizeof(previous_record));
	if (E_EEPROM_XMC4_WriteArray(MOTOR_MECH_ZERO_EEPROM_OFFSET,
		(const uint8_t *)&record, (uint16_t)sizeof(record)) &&
		(E_EEPROM_XMC4_UpdateFlashContents() != E_EEPROM_XMC4_STATUS_OK))
	{
		/* 提交失败还原缓存，避免重试相同值时误判已保存。 */
		(void)E_EEPROM_XMC4_WriteArray(MOTOR_MECH_ZERO_EEPROM_OFFSET,
			(const uint8_t *)&previous_record, (uint16_t)sizeof(previous_record));
		return 0U;
	}

	E_EEPROM_XMC4_ReadArray(MOTOR_MECH_ZERO_EEPROM_OFFSET,
		(uint8_t *)&verify_record, (uint16_t)sizeof(verify_record));
	return (uint8_t)((verify_record.u32Magic == record.u32Magic) &&
		(verify_record.i32OffsetQ19 == record.i32OffsetQ19) &&
		(verify_record.u32OffsetInverse == record.u32OffsetInverse));
}

void Motor0_MechZeroInit(void)
{
	stc_MotorMechZeroRecord_t record;

	E_EEPROM_XMC4_ReadArray(MOTOR_MECH_ZERO_EEPROM_OFFSET,
		(uint8_t *)&record, (uint16_t)sizeof(record));
	if (Motor0_MechZeroRecordValid(&record) != 0U)
	{
		Motor0_i32MechZeroOffsetQ19 = record.i32OffsetQ19;
		Motor0_u8MechZeroValid = 1U;
	}
	else
	{
		Motor0_i32MechZeroOffsetQ19 = 0;
		Motor0_u8MechZeroValid = 0U;
	}
	Motor0_u8MechZeroWriteOk = 0U;
}

uint8_t Motor0_MechZeroCanSet(void)
{
	int32_t speed_q8_hz = Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz;

	return ((Motor0_stcRunPar.u8Status == MOTOR_STOP) &&
		(Motor0_stcRunPar.u8ControlDoingFlag == 0U) &&
		(Motor0_stcRunPar.u32ErrorType == ERROR_NONE) &&
		(Set_RunMode == RUN_MODE) && (Set_CtrlMode == NONE_MODE) &&
		(Motor0_u8ElecAlignState != MOTOR_ELEC_ALIGN_REQUESTED) &&
		(Motor0_u8ElecAlignState != MOTOR_ELEC_ALIGN_RUNNING) &&
		(Motor_BrakeIsEngaged() != 0U) &&
		(speed_q8_hz >= -5) && (speed_q8_hz <= 5)) ? 1U : 0U;
}

uint8_t Motor0_MechZeroSet(int32_t offset_q19)
{
	Motor0_u8MechZeroWriteOk = 0U;
	if (Motor0_MechZeroCanSet() == 0U)
		return 0U;

	Motor0_u8MechZeroWriteOk = Motor0_MechZeroWrite(offset_q19, 1U);
	if (Motor0_u8MechZeroWriteOk != 0U)
	{
		Motor0_i32MechZeroOffsetQ19 = offset_q19;
		Motor0_u8MechZeroValid = 1U;
	}
	return Motor0_u8MechZeroWriteOk;
}

uint8_t Motor0_MechZeroSaveCurrent(void)
{
	return Motor0_MechZeroSet(Motor0_stcAngleSensor.i32MechAngleValue);
}

void Motor0_MechZeroDebugTask(void)
{
	if (Motor0_u8MechZeroSaveCmd == 1U)
	{
		Motor0_u8MechZeroSaveCmd = 0U;
		Motor0_MechZeroSaveCurrent();
	}
}

uint8_t Motor0_MechZeroClear(void)
{
	Motor0_u8MechZeroWriteOk = 0U;
	if (Motor0_MechZeroCanSet() == 0U)
		return 0U;

	Motor0_u8MechZeroWriteOk = Motor0_MechZeroWrite(0, 0U);
	if (Motor0_u8MechZeroWriteOk != 0U)
	{
		Motor0_i32MechZeroOffsetQ19 = 0;
		Motor0_u8MechZeroValid = 0U;
	}
	return Motor0_u8MechZeroWriteOk;
}

static int32_t Motor0_MechZeroClampI64(int64_t value)
{
	if (value > 2147483647LL)
		return 2147483647;
	if (value < (-2147483647LL - 1LL))
		return (-2147483647 - 1);
	return (int32_t)value;
}

int32_t Motor0_MechZeroRawToUser(int32_t raw_position_q19)
{
	return (Motor0_u8MechZeroValid != 0U) ?
		Motor0_MechZeroClampI64((int64_t)raw_position_q19 -
			(int64_t)Motor0_i32MechZeroOffsetQ19) : raw_position_q19;
}

int32_t Motor0_MechZeroUserToRaw(int32_t user_position_q19)
{
	return (Motor0_u8MechZeroValid != 0U) ?
		Motor0_MechZeroClampI64((int64_t)user_position_q19 +
			(int64_t)Motor0_i32MechZeroOffsetQ19) : user_position_q19;
}

/**
 * 该文件主要实现电机控制初始化与启停流程：
 * 1. Motor0_ProtectInit    : 各类保护参数（直流母线、过流、过温、锁转、欠相）初始化
 * 2. Motor0_PidInit        : 三环 PI 控制参数（Id/Iq/速度/位置）初始化
 * 3. Motor0_PowerSpdLimitInit : 功率/转速限制模式参数初始化
 * 4. Motor0_SVMInit        : SVPWM、PWM触发、采样窗口初始化
 * 5. Motor0_DeadTimeCompensateInit : 死区补偿参数初始化
 * 6. Motor0_SpdLpfParInit  : 速度滤波器初始化
 * 7. Motor0_PowerCalInit   : 实时功率计算参数初始化
 * 8. Motor0_FocBasicParInit: FOC运行变量初始化
 * 9. Motor0_AngleSensorInit: 角度传感器参数初始化
 * 10.Motor0_InitPar        : 统一入口调用以上初始化函数
 * 11.Motor0_Start/Stop     : 启动/停止状态机控制
 */

/**
********************************************************************************
** \brief motor protect parameter inital, executed in function Motor0_InitPar()
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_ProtectInit(int32_t sample_freq)
{
	// 该函数可重复调用，但电源上电保护参数仅一次初始化
	static uint8_t cInitPowerOn = 0;
	if (cInitPowerOn == 0) 
	{
		cInitPowerOn = 1;
		/* 直流母线电压保护参数 */
		Motor0_stcProtectDc.u8DcEnFlg = ui_M0_u8VbusProtectEn;
		Motor0_stcProtectDc.u16PowerOnDelayMs = 2000;  // 2 seconds
		Motor0_stcProtectDc.cDCOver = 0; 
		Motor0_stcProtectDc.cDCUnder = 0;	
		Motor0_stcProtectDc.cDCError = 0;
		Motor0_stcProtectDc.u16MaxEmgV = ui_M0_u16VbusEmgMaxV;
		Motor0_stcProtectDc.u16MinEmgV = ui_M0_u16VbusEmgMinV;
		Motor0_stcProtectDc.u16MaxV = ui_M0_u16VbusMaxV;
		Motor0_stcProtectDc.u16MinV = ui_M0_u16VbusMinV;
		Motor0_stcProtectDc.u16Cnt = 0;
		Motor0_stcProtectDc.u16OverMaxTimeMs = ui_M0_u16VbusOverTimeMs;
		Motor0_stcProtectDc.u16UnderMaxTimeMs = ui_M0_u16VbusUnderTimeMs;
		Motor0_stcProtectDc.u16ClearErrorTimeMs = ui_M0_u16VbusErrorClearTimeMs; 
		Motor0_stcProtectDc.u16MaxClearV = ui_M0_u16VbusExitHighV;		
		Motor0_stcProtectDc.u16MinClearV = ui_M0_u16VbusExitLowV;
	Motor0_stcProtectDc.u8OverRetryCnt   = 0;
	Motor0_stcProtectDc.u8UnderRetryCnt  = 0;
	Motor0_stcProtectDc.u8RetryTimes     = 4;  // DC故障自动恢复4次, 超次后锁存
	Motor0_stcProtectDc.u8DcLatched      = 0;
		Motor0_stcProtectIpmTemp.i16Temperature = 25;
		Motor0_stcProtectIpmTemp.cTempOver = 0;
		Motor0_stcProtectIpmTemp.cTempWarn = 0;
		Motor0_stcProtectIpmTemp.u8En = ui_M0_u8IpmTempProtectEn;  /* 8.13: 补上漏掉的使能赋值, 否则整个IPM温度保护失效 */
		Motor0_stcProtectIpmTemp.i16WarnTemperature = ui_M0_u8IpmTempWarn;
		Motor0_stcProtectIpmTemp.stcTempAdLpfPar.i32Q12_LPFK = Q12(2*PI*1/(1000/20));
		Motor0_stcProtectIpmTemp.stcTempAdLpfPar.i32Q20_LowBits = 0;
		Motor0_stcProtectIpmTemp.i16MaxTemperature = ui_M0_u8IpmTempMax;
		Motor0_stcProtectIpmTemp.i16RecoverTemperature = ui_M0_u8IpmTempExtHigh;

		/* 温度降额初始化 */
		Motor0_stcProtectIpmTemp.i16DerateStartTemp  = ui_M0_i16TempDerateStart;
		Motor0_stcProtectIpmTemp.i16DerateEndTemp    = ui_M0_u8IpmTempMax;  // 降额终止温度 = 过温保护阈值
		Motor0_stcProtectIpmTemp.u8DerateMinPercent  = ui_M0_u8TempDerateMinPct;
		Motor0_stcProtectIpmTemp.i16DerateFactorQ8   = Q8(1.0f);  // 初始不降额

		/* 电机温度保护初始化 */
		Motor0_stcProtectMotorTemp.i16Temperature = 25;
		Motor0_stcProtectMotorTemp.cTempOver = 0;
		Motor0_stcProtectMotorTemp.i16MaxTemperature = ui_M0_u8MotorTempMax;
		Motor0_stcProtectMotorTemp.i16RecoverTemperature = ui_M0_u8MotorTempExtHigh;
		Motor0_stcProtectMotorTemp.stcTempAdLpfPar.i32Q12_LPFK = Q12(2*PI*1/(1000/20));
		Motor0_stcProtectMotorTemp.stcTempAdLpfPar.i32Q20_LowBits = 0;
		Motor0_stcProtectMotorTemp.u8En = ui_M0_u8MotorTempProtectEn;

		/* I²t 过载保护初始化 */
		Motor0_stcProtectOverload.u8EnFlg = ui_M0_u8OverloadProtectEn;
		Motor0_stcProtectOverload.u8ErrorFlg = 0;
		Motor0_stcProtectOverload.i32Accum = 0;
		Motor0_stcProtectOverload.i32RatedIqQ8 = Q8(ui_M0_f32OverloadRatedIqA);
		/* 累积阈值=Q8(基准秒数×1000)，具体触发时间由电机曲线权重决定。 */
		Motor0_stcProtectOverload.i32TripThreshold = (int32_t)(ui_M0_f32OverloadTripS * 1000.0f * 256.0f);
		/* 冷却: 从满累积回到0约 CoolDownS 秒, Q8单位 */
		Motor0_stcProtectOverload.i32CoolDownRate = Motor0_stcProtectOverload.i32TripThreshold
			/ (int32_t)(ui_M0_f32OverloadCoolDownS * 1000.0f);
		if (Motor0_stcProtectOverload.i32CoolDownRate < 20)
			Motor0_stcProtectOverload.i32CoolDownRate = 20;

		/* 从 Flash EEPROM 恢复零位偏移（偏移 0x800，避开 EtherCAT SII 区域） */
		{
			int32_t saved_offset = 0;
			E_EEPROM_XMC4_ReadArray(0x800, (uint8_t*)&saved_offset, 4);
			/* 校验: 偏移 0=从未标定(无效,必须校准), 有效范围 0<偏移≤Q22(1) */
			if (saved_offset > 0 && saved_offset <= Q22(1))
			{
				ui_M0_i32AngleSenOffsetAngleCW = saved_offset;
				/* AngleSensor_Init() has already run: apply the Flash value now. */
				Motor0_stcAngleFactor.i32Q22_OffsetElecAngleCW = saved_offset;
				Motor0_stcAngleFactor.i32Q22_OffsetElecAngle = saved_offset;
				Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_VALID;
				/* 8.13A: 偏移有效 → 跳过上电强拖校准(带抱闸安全, 上电不转) */
				Set_RunMode = 0;
			}
		}
		/* 加载机械零点；坐标转换统一放在外部接口边界。 */
		Motor0_MechZeroInit();
	}
	
	/* over current  */
	Motor0_stcProtectOc.u8SwOcEnFlg = ui_M0_u8SwOcProtectEn;
	Motor0_stcProtectOc.i32Q8_CurrentMaxA = Q8(ui_M0_f32CurrentMaxA);
	Motor0_stcProtectOc.u8OverPwmCycle = ui_M0_u8SwOcPwmCycle;
	Motor0_stcProtectOc.u16ClearErrorTime5Ms = ui_M0_u16OcRestartTime5Ms;
	Motor0_stcProtectOc.u16ClearRetryTime5Ms = ui_M0_u16OcClearRetryTime5Ms;
	if(ui_M0_u8SWHwRetryTimes < 1) ui_M0_u8SWHwRetryTimes = 1;
	Motor0_stcProtectOc.u8RetryTimes = ui_M0_u8SWHwRetryTimes-1;
	/* over aver current*/
	Motor0_stcProtectOc.u16AverCurrentCnt1 = 0;//record value ervery 50ms
	Motor0_stcProtectOc.u16AverCurrentCnt2 = 0;//read 4 times 50ms value, calculate aver value in 4*50ms 
	Motor0_stcProtectOc.u16AverCurrentCntRef1 = (uint16_t)(ui_M0_f32CurrentAverTimeAcc/(1000.0/sample_freq)/4);//the cnt points in 50ms, exe it ever 4 ISR
	Motor0_stcProtectOc.u16AverCurrentCntRef2 = ARRAY_NUM;//total sample time is ARRAY_NUM*ui_M0_f32CurrentAverTimeAcc
	Motor0_stcProtectOc.i32AverCurrentSum = 0;
	Motor0_stcProtectOc.i32AverCurrentSumRef = Q8(ui_M0_f32CurrentAverMaxA)*Motor0_stcProtectOc.u16AverCurrentCntRef1;//50ms sum value
	Motor0_stcProtectOc.i32AverCurrentSum2 = 0;
	Motor0_stcProtectOc.i32AverCurrentSumRef2 = Motor0_stcProtectOc.i32AverCurrentSumRef*ARRAY_NUM;

	for(uint8_t i=0;i<Motor0_stcProtectOc.u16AverCurrentCntRef2;i++)
	{
		Motor0_stcProtectOc.i32AverCurrentArray[i] = 0;
	}
	
	/* lock rotor  */
	Motor0_stcProtectLock.u8LockEnFlg = ui_M0_u8LockProtectEn;
	Motor0_stcProtectLock.u16SpdErrorInterCnt = 0;
	Motor0_stcProtectLock.u16SpdErrorInterCntCycle = 10*sample_freq/1000/4;  //10ms
	Motor0_stcProtectLock.u16SpdLockCnt = 0;
	Motor0_stcProtectLock.u16SpdLockCntMax = ui_M0_u16LockRotorTimeMs/10;
	Motor0_stcProtectLock.i16SpdMin = ui_M0_u16LockRotorRpm;
	Motor0_stcProtectLock.i32SpdErrorInter = 0;

	Motor0_stcProtectLock.u16EmfErrorInterCnt = 0;
	Motor0_stcProtectLock.u16EmfErrorInterCntCycle = ui_M0_u16StepOutTimeMs*sample_freq/1000/4;
	Motor0_stcProtectLock.u16EmfLockCnt = 0;
	Motor0_stcProtectLock.u16EmfLockCntMax = Q0(sample_freq/1000*ui_M0_u16StepOutTimeMs*0.35)/4;//0.35
	Motor0_stcProtectLock.i32Q8_EmfRatioMax = Q8(ui_M0_f32StepOutEmfRatio);
	Motor0_stcProtectLock.i32EmfErrorInter  = 0;
	Motor0_stcProtectLock.i32EmfErrorEqNegInter = 0;
	/* clear error */
	Motor0_stcProtectLock.u16ClearErrorTime5Ms = ui_M0_u16LockRestartTime5Ms;
	Motor0_stcProtectLock.u16ClearRetryTime5Ms = ui_M0_u16LockClearRetryTime5Ms;
	Motor0_stcProtectLock.u8RetryTimes = ui_M0_u8LockRetryTimes;

	/* lose phase  */
	Motor0_stcProtectLose.u8LoseEnFlg = ui_M0_u8LoseProtectEn;
	Motor0_stcProtectLose.u8ShiftBit = ui_M0_LoseShiftBit;
	Motor0_stcProtectLose.u8StartFlg = 0;
	Motor0_stcProtectLose.u16StartupCheckCnt = 0;
	Motor0_stcProtectLose.u16DelayCnt = 0;
	Motor0_stcProtectLose.u16DelayTimeMs = ui_M0_LoseDetectDelayMs*sample_freq/1000/4;
	Motor0_stcProtectLose.u16DetectCnt = 0;
	Motor0_stcProtectLose.u16DetectTime = 1 << ui_M0_LoseShiftBit;
	Motor0_stcProtectLose.u16DetectLowLimit = ui_M0_LoseDetectLowLimtA;
	Motor0_stcProtectLose.u16DetectUpLimit = ui_M0_LoseDetectUpLimtA;
	Motor0_stcProtectLose.i32IqRefAve = 0;
	Motor0_stcProtectLose.i32IqRefSum = 0;
	Motor0_stcProtectLose.i32AccUVEr = 0;
	Motor0_stcProtectLose.i32AccVWEr = 0;
	Motor0_stcProtectLose.i32AccUWEr = 0;
	/* clear error */
	Motor0_stcProtectLose.u16ClearErrorTime5Ms = ui_M0_u16LoseRestartTime5Ms;
	Motor0_stcProtectLose.u16ClearRetryTime5Ms = ui_M0_u16LoseClearRetryTime5Ms;
	Motor0_stcProtectLose.u8RetryTimes = ui_M0_u8LoseRetryTimes;
	
	Motor0_stcLedCtrl.u16BaseCycleTime = 300/5; //500ms
}
/**
********************************************************************************
** \brief motor pid parameter inital, executed in function Motor0_InitPar()
** \param [in] none
** \retval	none
*******************************************************************************/

void Motor0_PidInit(void)
{
<<<<<<< Updated upstream
    /* ID、IQ、电机速度、位置环 PI 控制器初始化
     * Q12/Q15 表示定点缩放格式以适应定点算术运算。
     */
    Motor0_stcPidQ12_IdReg.i32QN_Kp = Q12(ui_M0_f32dKp);
    Motor0_stcPidQ12_IdReg.i32QN_Ki = Q12(ui_M0_f32dKi);
    Motor0_stcPidQ12_IdReg.i32_Pout = 0;
    Motor0_stcPidQ12_IdReg.i32_Iout = 0;
    Motor0_stcPidQ12_IdReg.i32_Out = 0;
    Motor0_stcPidQ12_IdReg.i32_OutPre = 0;
    Motor0_stcPidQ12_IdReg.i32QN_Iout = 0;
    Motor0_stcPidQ12_IdReg.i32_OutMax = Q8(50);
    Motor0_stcPidQ12_IdReg.i32_OutMin = Q8(-50);
    Motor0_stcPidQ12_IdReg.i32_E0 = 0;
    Motor0_stcPidQ12_IdReg.i32_E1 = 0;
    Motor0_stcPidQ12_IdReg.i32_E0Max = Q8(20.0); //2A
    Motor0_stcPidQ12_IdReg.i32_E0Min = Q8(-20.0); //-2A

    Motor0_stcPidQ12_IqReg.i32QN_Kp = Q12(ui_M0_f32qKp);
    Motor0_stcPidQ12_IqReg.i32QN_Ki = Q12(ui_M0_f32qKi);
    Motor0_stcPidQ12_IqReg.i32_Pout = 0;
    Motor0_stcPidQ12_IqReg.i32_Iout = 0;
    Motor0_stcPidQ12_IqReg.i32_Out = 0;
    Motor0_stcPidQ12_IqReg.i32_OutPre = 0;
    Motor0_stcPidQ12_IqReg.i32QN_Iout = 0;
    Motor0_stcPidQ12_IqReg.i32_OutMax = Q8(50);
    Motor0_stcPidQ12_IqReg.i32_OutMin = Q8(-50);//Q8(-24);//-24
    Motor0_stcPidQ12_IqReg.i32_E0 = 0;
    Motor0_stcPidQ12_IqReg.i32_E1 = 0;
    Motor0_stcPidQ12_IqReg.i32_E0Max = Q8(20); //2A
    Motor0_stcPidQ12_IqReg.i32_E0Min = Q8(-20);//-2A
=======
	/* ID、IQ、电机速度、位置环 PI 控制器初始化
	 * Q12/Q15 表示定点缩放格式以适应定点算术运算。
	 */
	Motor0_stcPidQ12_IdReg.i32QN_Kp = Q12(ui_M0_f32dKp);
	Motor0_stcPidQ12_IdReg.i32QN_Ki = Q12(ui_M0_f32dKi);
	Motor0_stcPidQ12_IdReg.i32_Pout = 0;
	Motor0_stcPidQ12_IdReg.i32_Iout = 0;
	Motor0_stcPidQ12_IdReg.i32_Out = 0;
	Motor0_stcPidQ12_IdReg.i32_OutPre = 0;
	Motor0_stcPidQ12_IdReg.i32QN_Iout = 0;
	Motor0_stcPidQ12_IdReg.i32_OutMax = Q8(50);
	Motor0_stcPidQ12_IdReg.i32_OutMin = Q8(-50);
	Motor0_stcPidQ12_IdReg.i32_E0 = 0;
	Motor0_stcPidQ12_IdReg.i32_E1 = 0;
	Motor0_stcPidQ12_IdReg.i32_E0Max = Q8(20.0);  // 20A
	Motor0_stcPidQ12_IdReg.i32_E0Min = Q8(-20.0); //-20A

	Motor0_stcPidQ12_IqReg.i32QN_Kp = Q12(ui_M0_f32qKp);
	Motor0_stcPidQ12_IqReg.i32QN_Ki = Q12(ui_M0_f32qKi);
	Motor0_stcPidQ12_IqReg.i32_Pout = 0;
	Motor0_stcPidQ12_IqReg.i32_Iout = 0;
	Motor0_stcPidQ12_IqReg.i32_Out = 0;
	Motor0_stcPidQ12_IqReg.i32_OutPre = 0;
	Motor0_stcPidQ12_IqReg.i32QN_Iout = 0;
	Motor0_stcPidQ12_IqReg.i32_OutMax = Q8(50);
	Motor0_stcPidQ12_IqReg.i32_OutMin = Q8(-50); // Q8(-24);//-24
	Motor0_stcPidQ12_IqReg.i32_E0 = 0;
	Motor0_stcPidQ12_IqReg.i32_E1 = 0;
	Motor0_stcPidQ12_IqReg.i32_E0Max = Q8(20);	// 20A
	Motor0_stcPidQ12_IqReg.i32_E0Min = Q8(-20); //-20A
>>>>>>> Stashed changes

    Motor0_stcPidQ15_SpdReg.i32QN_Kp = Q15(ui_M0_f32spdKp_start);
    Motor0_stcPidQ15_SpdReg.i32QN_Ki = Q24(ui_M0_f32spdKi_start);
    Motor0_stcPidQ15_SpdReg.i32_Pout = 0;
    Motor0_stcPidQ15_SpdReg.i32_Iout = 0;
    Motor0_stcPidQ15_SpdReg.i32_Out = 0;
    Motor0_stcPidQ15_SpdReg.i32_OutPre = 0;
    Motor0_stcPidQ15_SpdReg.i32QN_Iout = 0;
    Motor0_stcPidQ15_SpdReg.i32_OutMax = Q8(ui_M0_f32StartupIsMaxA);
    Motor0_stcPidQ15_SpdReg.i32_OutMin =  -Q8(ui_M0_f32StartupIsMaxA);
	Motor0_stcPidQ15_SpdReg.i32_IOutMax = Q8(ui_M0_f32StartupIsMaxA);
    Motor0_stcPidQ15_SpdReg.i32_IOutMin =  -Q8(ui_M0_f32StartupIsMaxA);
    Motor0_stcPidQ15_SpdReg.i32_E0 = 0;
    Motor0_stcPidQ15_SpdReg.i32_E1 = 0;
    Motor0_stcPidQ15_SpdReg.i32_E0Max = Q8(200); //10hz
    Motor0_stcPidQ15_SpdReg.i32_E0Min = Q8(-200); //-10hz

	Motor0_SpdLoopCtrl.u8IsrCnt = 0;
	Motor0_SpdLoopCtrl.u8IsrDiv = ui_M0_u8SpdPiIsrDiv;//1
	
	Motor0_PosLoopCtrl.u8IsrCnt = 0;
	Motor0_PosLoopCtrl.u8IsrDiv = ui_M0_u8PosPiIsrDiv;//20

	Motor0_stcPidQ15_PosReg.i32QN_Kp = Q15(ui_M0_f32PosKp);
    Motor0_stcPidQ15_PosReg.i32QN_Ki = Q15(ui_M0_f32PosKi);
    Motor0_stcPidQ15_PosReg.i32_Pout = 0;
    Motor0_stcPidQ15_PosReg.i32_Iout = 0;
    Motor0_stcPidQ15_PosReg.i32_Out = 0;
    Motor0_stcPidQ15_PosReg.i32_OutPre = Motor0_stcRunPar.i32CmdSpdRpm >> 8; // Q8→Q0 for PID
    Motor0_stcPidQ15_PosReg.i32QN_Iout = 0;
    Motor0_stcPidQ15_PosReg.i32_OutMax = ui_M0_i32SpdRpmMax >> 8;   // Q8→Q0
    Motor0_stcPidQ15_PosReg.i32_OutMin = -(ui_M0_i32SpdRpmMax >> 8);
    Motor0_stcPidQ15_PosReg.i32_IOutMax = ui_M0_i32SpdRpmMax >> 8;
    Motor0_stcPidQ15_PosReg.i32_IOutMin = -(ui_M0_i32SpdRpmMax >> 8);
    Motor0_stcPidQ15_PosReg.i32_E0 = 0;
    Motor0_stcPidQ15_PosReg.i32_E1 = 0;
    Motor0_stcPidQ15_PosReg.i32_E0Max = 209716;////Q19(0.4) = 209716
    Motor0_stcPidQ15_PosReg.i32_E0Min = -209716;//0;
}

/**
********************************************************************************
** \brief motor power speed limitation parameter inital, executed in function Motor0_InitPar()
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_PowerSpdLimitInit(void)
{
    /* 功率 / 转速限制参数初始化
     * POWER_LIMIT_BY_CURRENT_DOWN：按电流降速模式
     * POWER_LIMIT_BY_SPEED_DOWN ：按速度降速模式
     */
    Motor0_stcPowerSpdLimit.u8PowerSpdLimitEn = ui_M0_u8PowerLimitEn;
	Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode = ui_M0_u8PowerLimitMode;
	Motor0_stcPowerSpdLimit.i32PowerRefMaxW  = ui_M0_u16PowerMaxW;
	Motor0_stcPowerSpdLimit.u32PowerOverCnt = 0;
	Motor0_stcPowerSpdLimit.u32PowerOverCntMaxMs = 1000*ui_M0_u16PowerOverTimeS;
	Motor0_stcPowerSpdLimit.u8PiRegulateCycleMs = 10;  //10ms
	Motor0_stcPowerSpdLimit.u8PiRegulateCnt = 0;
	Motor0_stcPowerSpdLimit.u32PowerOverCnt = 0;
	Motor0_stcPowerSpdLimit.u32PowerFaultClearTime5Ms = 1000/5*ui_M0_u16PowerFultClearTimeS;
	Motor0_stcPowerSpdLimit.i32Q8_SpdPiCurrentMax = Q8(ui_M0_f32CloseLoopIsMaxA);  // 初始化为最大电流，避免前10ms速度PI输出被钳位为0导致PP模式无法运行
	Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg = 0;

	/* POWER_LIMIT_BY_CURRENT_DOWN : for fan application */
	if(Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode == POWER_LIMIT_BY_CURRENT_DOWN)
	{
		Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Kp = 0;
		Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Iout = 0;
		Motor0_stcPowerSpdLimit.stcPiPower.i32_Out = Q8(ui_M0_f32CloseLoopIsMaxA);
		Motor0_stcPowerSpdLimit.stcPiPower.i32_OutPre = Q8(ui_M0_f32CloseLoopIsMaxA);
		Motor0_stcPowerSpdLimit.stcPiPower.i32_OutMax = Q8(ui_M0_f32CloseLoopIsMaxA);
		Motor0_stcPowerSpdLimit.stcPiPower.i32_OutMin = 0;
		Motor0_stcPowerSpdLimit.stcPiPower.i32_E0 = 0;
		Motor0_stcPowerSpdLimit.stcPiPower.i32_E1 = 0;
		
		int16_t ErrorMax1 = 20; // 20 watt
		Motor0_stcPowerSpdLimit.stcPiPower.i32_E0Max = ErrorMax1;
		Motor0_stcPowerSpdLimit.stcPiPower.i32_E0Min = -ErrorMax1;
		/* 功率误差为Q0 W，输出为Q8 A，Ki必须按Q8电流量程计算。
		 * 误差达到20 W时，200次×10 ms约2秒走完全量程；不清速度环保持电流。 */
		Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Ki =
			Q15((float)Motor0_stcPowerSpdLimit.stcPiPower.i32_OutMax / 200.0f / (float)ErrorMax1);
		if(Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Ki < 1) Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Ki = 1;
	}
	else if(Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode == POWER_LIMIT_BY_SPEED_DOWN)
	{
		Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Kp = 0;
		Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Iout = 0;
		Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Iout = 0;
		Motor0_stcPowerSpdLimit.stcPiPower.i32_OutPre = Q0(ui_M0_f32CloseLoopTargetSpdHz*60);
		Motor0_stcPowerSpdLimit.stcPiPower.i32_OutMax = Q0(ui_M0_f32CloseLoopTargetSpdHz*60);
		Motor0_stcPowerSpdLimit.stcPiPower.i32_OutMin = ui_M0_u16PowerLimitMinSpd;
		Motor0_stcPowerSpdLimit.stcPiPower.i32_E0 = 0;
		Motor0_stcPowerSpdLimit.stcPiPower.i32_E1 = 0;
		int16_t ErrorMax = 30; // 30 watt
		Motor0_stcPowerSpdLimit.stcPiPower.i32_E0Max = ErrorMax;   // power error max
		Motor0_stcPowerSpdLimit.stcPiPower.i32_E0Min = -ErrorMax>>1;  // power error min
		Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Ki = Q15(2.0f*2/100.0);
		if(Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Ki < 1) Motor0_stcPowerSpdLimit.stcPiPower.i32QN_Ki = 1;
	}
	else // other power limitation is not implemented in this project
	{
		
	}
}


/**
********************************************************************************
** \brief motor svpwm parameter inital, executed in function Motor0_InitPar()
**        Note 1: 5 segment pwm is not enabled at inital stage.
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_SVMInit(void)
{
    /* SVPWM 参数初始化，包含 PWM 周期、死区、采样时刻及 5 段 PWM 选项 */
    Motor0_stcSvmGen.i8ShuntNum = SHUNT_M0_NUM;
	Motor0_stcSvmGen.i16Cycle = PWM_M0_ReadPwmTimerCycle();
	Motor0_stcSvmGen.i16PWMTriggerCycle = PWM_M0_ReadAlgoTimerCycle();
    Motor0_stcSvmGen.i16DeadTime = Q0(ui_M0_f32DeadTimeUs * PWM_FREQUENCY_Mhz);
	Motor0_stcSvmGen.i8DualShuntEn = 0;
	#if (SHUNT_M0_NUM == 1)
		Motor0_stcSvmGen.i16pwmCCMin = 0;
		Motor0_stcSvmGen.i16DutyMax = Motor0_stcSvmGen.i16Cycle;
		Motor0_stcSvmGen.i16AdcTrigT2 = Motor0_stcSvmGen.i16Cycle*Q8(3)>>9;
		Motor0_stcSvmGen.i16AdcTrigT1 = Motor0_stcSvmGen.i16Cycle>>1;
		Motor0_stcSvmGen.i16AdcTrigCCT2 = (Motor0_stcSvmGen.i16PWMTriggerCycle) - Motor0_stcSvmGen.i16AdcTrigT2;
		Motor0_stcSvmGen.i16AdcTrigCCT1 = (Motor0_stcSvmGen.i16PWMTriggerCycle) - Motor0_stcSvmGen.i16AdcTrigT1;
		Motor0_stcSvmGen.i16SampleWind = Q0(ui_M0_f32AdcSingleShuntSampleWindowUs * PWM_FREQUENCY_Mhz);
		Motor0_stcSvmGen.i16SampleOffeset = Q0(ui_M0_f32AdcSingleShuntTrigOffsetUs * PWM_FREQUENCY_Mhz);
		Motor0_stcSvmGen.i16AdcTrigIndex = 0;
	#else
		Motor0_stcSvmGen.i16pwmCCMin = Q0(ui_M0_f32AdcMultiShuntSampleWindowUs * PWM_FREQUENCY_Mhz)>>1;
		if(ui_M0_u8Svm5SegEn == 1)
		{
			Motor0_stcSvmGen.i16DutyMax = Motor0_stcSvmGen.i16Cycle - Motor0_stcSvmGen.i16pwmCCMin;
		}
		else
		{
			Motor0_stcSvmGen.i16DutyMax = Motor0_stcSvmGen.i16Cycle - (Motor0_stcSvmGen.i16pwmCCMin*2);
		}
	#endif
	stc_svm_cfg_t stc_SvmGenCfg;
	stc_SvmGenCfg.u16Cycle   = Motor0_stcSvmGen.i16Cycle;
	stc_SvmGenCfg.u16DutyMax = Motor0_stcSvmGen.i16DutyMax;
	stc_SvmGenCfg.u16DpwmEn  = 0;
	stc_SvmGenCfg.u16Q8_DpwmRatio = Q8(ui_M0_f32Svm5SegDuty);

	#if(MOTOR0_MATH_EN == TRUE)
	  Svm_InitCalc_hwDiv(&stc_SvmGenCfg, &Motor0_stcSvmCalc);
	#else
	  Svm_InitCalc(&stc_SvmGenCfg, &Motor0_stcSvmCalc);
	#endif
}

/**
********************************************************************************
** \brief motor dead time compensation parameter inital, executed in function Motor0_InitPar()
**        Note 1: dead time include 2 part: the pwm configure dead time and IGBT or MOS turn of/off dealy time
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_DeadTimeCompensateInit(int32_t sample_freq)
{
	stc_DtComp_cfg_t stc_DtCfg;

	/* 中心对齐计数器往返一次才是完整PWM周期，避免补偿幅值放大两倍。 */
	stc_DtCfg.u32PwmPeriodTicks = (Motor0_stcSvmGen.i16Cycle > 0) ?
		(uint32_t)Motor0_stcSvmGen.i16Cycle * 2U : 0U;
	stc_DtCfg.u32UpdateFreqHz = (sample_freq > 0) ? (uint32_t)sample_freq : 0U;
	stc_DtCfg.f32EffectiveDeadTimeTicks = (float)Motor0_stcSvmGen.i16DeadTime +
		ui_M0_f32DtTonoffDelayUs * PWM_FREQUENCY_Mhz;
	stc_DtCfg.f32CompRatio = ui_M0_f32DtMaxRatio;
	stc_DtCfg.f32CurrentWindowA = ui_M0_f32DtCompMaxCurrentA;
	DeadtimeComp_Init(&stc_DtCfg, &Motor0_stcDeadTimeComp);
}


/**
********************************************************************************
** \brief motor speed low pass inital, executed in function Motor0_InitPar()
**        Note 1: motor speed rpm lpf parameter is set as experience, use can modify it:
**        Motor0_stcSpdLpfPar.stcSpdRpmLpfPar.i32Q12_LPFK = 2*Pi*fc/Ts (change fc)
**        Note 2: Motor0_stcSpdLpfPar.stcSpdHzLpfPar.i32Q12_LPFK is the main filter for speed PI control
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_SpdLpfParInit(int32_t sample_freq)
<<<<<<< Updated upstream
{	/* 速度 LPF 参数初始化：
	 * - SpdHzLpfPar 作为速度环主滤波
	 * - SpdRpmLpfPar 作为额外 Rpm 滤波
	 * - 限制最小/最大值，避免滤波系数跑飞
	 */	
	Motor0_stcSpdLpfPar.i32Q15_SpdLpfKts = Q15((2.0f*PI*ui_M0_f32SpdHzFiterCutoffFreqRatio/sample_freq)/ \
									(1.0f+2.0f*PI*ui_M0_f32SpdHzFiterCutoffFreqRatio/sample_freq));
	Motor0_stcSpdLpfPar.i32Q12_SpdLpfMin = (Motor0_stcSpdLpfPar.i32Q15_SpdLpfKts*Q8(ui_M0_f32SpdHzFiterCutoffFreqMin))>>11;
	Motor0_stcSpdLpfPar.i32Q12_SpdLpfMax = (Motor0_stcSpdLpfPar.i32Q15_SpdLpfKts*Q8(ui_M0_f32SpdHzFiterCutoffFreqMax))>>11;
	if(Motor0_stcSpdLpfPar.i32Q12_SpdLpfMin < 1) Motor0_stcSpdLpfPar.i32Q12_SpdLpfMin = 1;
	if(Motor0_stcSpdLpfPar.i32Q12_SpdLpfMax < 5) Motor0_stcSpdLpfPar.i32Q12_SpdLpfMax = 5;
=======
{ /* 速度 LPF 参数初始化：
   * - SpdHzLpfPar 作为速度环主滤波
   * - SpdRpmLpfPar 作为额外 Rpm 滤波
   * - 限制最小/最大值，避免滤波系数跑飞 
   */
	Motor0_stcSpdLpfPar.i32Q15_SpdLpfKts = Q15((2.0f * PI * ui_M0_f32SpdHzFiterCutoffFreqRatio / sample_freq) /
											   (1.0f + 2.0f * PI * ui_M0_f32SpdHzFiterCutoffFreqRatio / sample_freq));
	Motor0_stcSpdLpfPar.i32Q12_SpdLpfMin = (Motor0_stcSpdLpfPar.i32Q15_SpdLpfKts * Q8(ui_M0_f32SpdHzFiterCutoffFreqMin)) >> 11;
	Motor0_stcSpdLpfPar.i32Q12_SpdLpfMax = (Motor0_stcSpdLpfPar.i32Q15_SpdLpfKts * Q8(ui_M0_f32SpdHzFiterCutoffFreqMax)) >> 11;
	if (Motor0_stcSpdLpfPar.i32Q12_SpdLpfMin < 1)
		Motor0_stcSpdLpfPar.i32Q12_SpdLpfMin = 1;
	if (Motor0_stcSpdLpfPar.i32Q12_SpdLpfMax < 5)
		Motor0_stcSpdLpfPar.i32Q12_SpdLpfMax = 5;
>>>>>>> Stashed changes

	Motor0_stcSpdLpfPar.stcSpdHzLpfPar.i32Q20_LowBits = 0;
	Motor0_stcSpdLpfPar.stcSpdHzLpfPar.i32Q12_LPFK = Motor0_stcSpdLpfPar.i32Q12_SpdLpfMin;
	Motor0_stcSpdLpfPar.stcSpdRpmLpfPar.i32Q20_LowBits = 0;
	Motor0_stcSpdLpfPar.stcSpdRpmLpfPar.i32Q12_LPFK = Q12(2*PI*5/(1000));
	if(Motor0_stcSpdLpfPar.stcSpdRpmLpfPar.i32Q12_LPFK < 1) Motor0_stcSpdLpfPar.stcSpdRpmLpfPar.i32Q12_LPFK = 1;
}

/**
********************************************************************************
** \brief motor power calculation inital, executed in function Motor0_InitPar()
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_PowerCalInit(void)
{
	/* 实时功率计算初始化：
	 * 1. PowerK = 3/2 (d/q轴功率关系转换)
	 * 2. 功率低通滤波器初始值置零
	 */
	Motor0_stcPowerPar.i32Q8_PowerK = Q8(3.0f/2);
	Motor0_stcPowerPar.i32PowerLpf = 0;
	Motor0_stcPowerPar.i32PowerRt = 0;
	Motor0_stcPowerPar.stcPowerLpfPar.i32Q12_LPFK = Q12(2*PI*2/(1000));
	Motor0_stcPowerPar.stcPowerLpfPar.i32Q20_LowBits = 0;
}

/**
********************************************************************************
** \brief basic foc control parameters initial, executed in function Motor0_InitPar()
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_FocBasicParInit(void)
{
	/* FOC 基础运行参数初始化：
	 * - 电流与电压变量清零
	 * - 运行参数和限幅值根据配置初始化
	 */
	Motor0_stcIuvw.i32Q8_Xu = 0;
	Motor0_stcIuvw.i32Q8_Xv = 0;
	Motor0_stcIuvw.i32Q8_Xw = 0;
	Motor0_stcIab.i32Q8_Xa = 0;
	Motor0_stcIab.i32Q8_Xb = 0;
	Motor0_stcIdq.i32Q8_Xd = 0;
	Motor0_stcIdq.i32Q8_Xq = 0;
	Motor0_stcIdq.i32Q12_Cos = 0;
	Motor0_stcIdq.i32Q12_Sin = 0;
	Motor0_stcIdqRef.i32Q8_Xd = 0;
	Motor0_stcIdqRef.i32Q8_Xq = 0;
	Motor0_stcIdqRef.i32Q12_Cos = 0;
	Motor0_stcIdqRef.i32Q12_Sin = 0;
	Motor0_stcVdqRef.i32Q8_Xd = 0;
	Motor0_stcVdqRef.i32Q8_Xq = 0;
	Motor0_stcVdqRef.i32Q12_Cos = 0;
	Motor0_stcVdqRef.i32Q12_Sin = 0;
	Motor0_stcVabRef.i32Q8_Xa = 0;
	Motor0_stcVabRef.i32Q8_Xb = 0;
	Motor0_stcVabReal.i32Q8_Xa = 0;
	Motor0_stcVabReal.i32Q8_Xb = 0;

	Motor0_stcRunPar.i32TargetSpdRpm = Q0(0);
	Motor0_stcRunPar.i32Q8_EstimWmHzf = 0;
	Motor0_stcRunPar.i32SpdRpmLpf = 0;
	Motor0_stcRunPar.i32CmdSpdRpmMax = ui_M0_i32SpdRpmMax;
    Motor0_stcRunPar.i32CmdSpdRpmMin = ui_M0_i32SpdRpmMin;
	Motor0_stcRunPar.i32Q8_EstimWmHz = 0;
	Motor0_stcRunPar.i32Q22_DeltaThetaTs = 0; 
	Motor0_stcRunPar.i32Q22_DeltaThetaKTs = Q22(1.0f*ui_M0_i32PolePairs/ui_M0_i32CurrentCarryFreq);
	Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Q8(ui_M0_f32CloseLoopTargetSpdHz);
	Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Q22(ui_M0_f32CloseLoopTargetSpdHz);
	Motor0_stcRunPar.i32Q22_TargetWmIncTs = Q22(ui_M0_f32SpdAccHz/1000); // 1ms timer change
	Motor0_stcRunPar.i32Q22_TargetWmDecTs = Q22(ui_M0_f32SpdDecHz/1000); // 1ms timer change

	Motor0_stcRunPar.i32Q22_ElecAngle = Q22(ui_M0_f32StartupAngle);
	Motor0_stcRunPar.u8SpeedPiEn = 0;
	Motor0_stcRunPar.u8StartupCompleteFlag = 0;
	Motor0_stcRunPar.u8RunningStage = MOTOR_START_BSCCharge;
	Motor0_stcRunPar.u8RunningLevel = ui_M0_u8RunLevel;
	Motor0_stcRunPar.u8CloseLoopFlag = 0;
	Motor0_stcRunPar.u8ChangeSpeedEn = 0;		//斜坡使能
	Motor0_stcRunPar.u8ChangePiParEn = 0;
	/* Electrical-angle conversion selects its formula from u8RunDir. */
	Motor0_stcRunPar.u8RunDir = ui_M0_u8RunDir;
	Motor0_stcRunPar.u8RunMode = 0;
	Motor0_stcRunPar.u8PosCompleteFlag = 0;
	Motor0_stcRunPar.i32Q8CmdIqRefMax = Q8(ui_M0_f32CloseLoopIsMaxA);

	Motor0_stcSoftTimer.u32Timer0 = 0;
	Motor0_stcSoftTimer.u32Timer1 = 0;
}
/**
********************************************************************************
** \brief basic foc control parameters initial, executed in function Motor0_InitPar()
** \param [in] none
** \retval	none
*******************************************************************************/
uint16_t debugShiftValue = 1;
int32_t i32AngleAddValue = 1;
void Motor0_AngleSensorInit(void)
{
	/* 角度传感器初始化：
	 * 主要配置：采样速率、角度偏差、位置控制限速、位置控制方向等。
	 */
	stc_AngleSensor_Cfig_t Angle_stcCfg;
	Angle_stcCfg.i16Q8_AngleTestVqRef = Q8(1);
	Angle_stcCfg.i32Q22_AngleTestDeltaThetaTs = Motor0_stcRunPar.i32Q22_DeltaThetaKTs>>6;
	Angle_stcCfg.i32Q8_SpeedCalculateFactor = Q16(ui_M0_i32CurrentCarryFreq)/ANGLE_RANGE;//carryFre<33K//Q8(ui_M0_i32CurrentCarryFreq);//60*ui_M0_i32CurrentCarryFreq;
	Angle_stcCfg.i32AngleOffsetValueCW = ui_M0_i32AngleSenOffsetAngleCW;
	Angle_stcCfg.i32AngleOffsetValueCCW = ui_M0_i32AngleSenOffsetAngleCCW;
	Angle_stcCfg.i32_OneCycleAngle = ANGLE_RANGE/ui_M0_i32PolePairs;
	Angle_stcCfg.i32_AngleToElecAngle = Q22(1)/Angle_stcCfg.i32_OneCycleAngle;//Q22*Q8/i32Q8_OneCycleAngle
	Angle_stcCfg.i32SpeedShift = 1<<debugShiftValue;
	Angle_stcCfg.i32PosCtrlMaxSpeed = ui_M0_i32AngleSenPosCtrlMaxSpeed;
	Angle_stcCfg.i32PosCtrlMinSpeed = ui_M0_i32AngleSenPosCtrlMinSpeed;
	Angle_stcCfg.i32PosAngleAccuracy = ui_M0_i32AngleSenPosAccuracy;
	Angle_stcCfg.u8PosCtrlDirection = Motor0_stcRunPar.u8RunDir;//ui_M0_u8RunDir;//影响电角度偏置计算
	//Angle_stcCfg.i32PosBrakeDiff = ui_M1_i32AngleSenPosBrakeDiff;
	Angle_stcCfg.i32Q8PosCtrlStopSpeedHz = Q8(ui_M0_i32AngleSenPosStopSpeed);
	Angle_stcCfg.i32Q12PosAngleAddValue = Q12(i32AngleAddValue);
	/* 启停只重置角度算法参数，保留位置坐标；避免已锁存目标与反馈错圈。
	 * 保护保存/恢复过程，防止编码器中断在其间更新多圈位置。 */
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	int32_t position = Motor0_stcAngleSensor.i32MechAngleValue;
	int32_t rounds = Motor0_stcAngleSensor.i32PosRound;
	int32_t single_turn = Motor0_stcAngleSensor.i32PosAngleValue;
	AngleSensor_Init(&Motor0_stcAngleFactor,&Motor0_stcAngleSensor, Angle_stcCfg);
	Motor0_SpeedEstimateInit();
	Motor0_stcAngleSensor.i32MechAngleValue = position;
	Motor0_stcAngleSensor.i32PosRound = rounds;
	Motor0_stcAngleSensor.i32PosAngleValue = single_turn;
	__set_PRIMASK(primask);
}

/**
********************************************************************************
** \brief inital all necessary motor control variable and function
**         1. function is executed in Motor0_Start() and before while loop
**         2. Motor0_StartupInit() should be execute at the end of this function
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_InitPar(void)
{
	/* 电机控制初始化入口：
	 * 启动时调用该函数完成整机各部分参数初始化并进入运行状态
	 */
	/* foc basic process variable init */
	Motor0_FocBasicParInit();
	/* angle sensor*/
	Motor0_AngleSensorInit();

	/* svpwm init */
	Motor0_SVMInit();

	
	/* dead time compensation init */
	Motor0_DeadTimeCompensateInit(ui_M0_i32CurrentCarryFreq);

	/* pid init */
	Motor0_PidInit();
	Motor_ResetPositionModeState();
	/* 多圈跟踪在上电时由静态零初始化，重新使能不能清除圈数或上一采样。 */

	
	/* FOC dq voltage and current limit control init */
	CV0_LimitInit();
	
	/* estimate speed lpf parameter init*/
	Motor0_SpdLpfParInit(ui_M0_i32CurrentCarryFreq);

	/* Power calculate init*/
	Motor0_PowerCalInit();
	
	/* systic timer */
	Timer_Init();
	
	/* protect inital */
	Motor0_ProtectInit(ui_M0_i32CurrentCarryFreq);

	/* power-speed limitation */
	Motor0_PowerSpdLimitInit();
	
	/* startup init*/
	Motor0_StartupInit(&Motor0_stcStartup, ui_M0_i32CurrentCarryFreq);

	/* adc sample init*/
	Adc_M0_InitPar(ui_M0_i32CurrentCarryFreq);

	/* button init*/
	//ButtonsInit(&Button_Set);
}

/**
********************************************************************************
** \brief motor start control: function is executed in while loop
**         1. when Motor0_stcRunPar.u8Status = MOTOR_INIT, this function will execute
**         2. when completed the motor stopping process, u8Status = MOTOR_RUNNING
**         3. during motor start process, all necessary function and variable will be re-initialed
**         4. AD middel offset check will be re-deteced after inital all parameters
** \param [in] none
** \retval	 Motor0_stcRunPar.u8Status
*******************************************************************************/
void Motor0_Start(void) 
{
    static uint8_t FalutIO_HighLevelCount = 0;
    static uint8_t FalutIO_LowLevelCount = 0;
    if(Motor0_stcRunPar.u8InitStage == 0) 
    {
    	#if(MOTOR0_TRAP_EN == TRUE)
        if(true ==PWM_M0_TrapClear())
		#else
		if(MCU_FO_InputRead() == TRUE)  // here add code for extern GPIO interrupt
		#endif
        {
            if(++FalutIO_HighLevelCount > 5)
            {
                FalutIO_HighLevelCount = 0;
				FalutIO_LowLevelCount = 0;
                Motor0_stcRunPar.u8InitStage = 1;
            }
        }
        else
        {
            if(FalutIO_LowLevelCount++ > 2) 
            {
                FalutIO_LowLevelCount = 0;
				FalutIO_HighLevelCount = 0;
				PWM_M0_OutputDisable();
                Motor0_stcRunPar.u32ErrorType |= ERROR_HWOC;
            }
        }
    }
	else if(Motor0_stcRunPar.u8InitStage == 1) 
	{
		Motor0_InitPar();
		Motor0_stcRunPar.u8InitStage = 2;
	} 
	else if(Motor0_stcRunPar.u8InitStage == 2) 
	{
		if(Adc_M0_u8Status == SENSOR_RUNNING)
		{
			if(true == PWM_M0_OutputEnable())
			{
				Motor0_stcRunPar.u8InitStage = 0;
				Motor0_stcRunPar.u8Status = MOTOR_RUNNING;
				Motor0_stcRunPar.u8ControlDoingFlag = TRUE;
			Motor0_stcProtectLose.u8StartFlg = 1;  		// 发波时使能缺相检测
			g_u8LoseConfirmCnt = 0; 					// 复位确认计数器(定义在protect.c)
			Motor0_stcProtectLose.u16DetectCnt = 0;	//保证每次启动都从新窗口开始
			}
			else
			{
				 Motor0_stcRunPar.u32ErrorType |= ERROR_HWOC;
			}
		}
	}
}

/**
********************************************************************************
** \brief decrease stop timer in 1ms timer event
**     
** \param [in] none
** \retval	 Motor0_stcRunPar.u32BrakeTime
*******************************************************************************/
uint8_t Flag1ms_ForMotorStop; // for special Iqref = 0 control
void Motor0_StopTimerDec(void)
{
	if(Motor0_stcRunPar.u32BrakeTime != 0 ) Motor0_stcRunPar.u32BrakeTime--;
	Flag1ms_ForMotorStop = 1;
}

/**
********************************************************************************
** \brief motor stop control: function is executed in while loop
**         1. when Motor0_stcRunPar.u8Status = MOTOR_STOPPING, this function will execute
**         2. when completed the motor stopping process, u8Status = MOTOR_STOP
**         3. motor stop has different mode: speed down and stop, direct brake stop, direct pwm off stop
**         4. speed down stop process has over timer check protect
**         5. when motor need catch spin or revise direction, Motor0_SpdSetCmd will hand this logical control
** \param [in] none
** \retval	 Motor0_stcRunPar.u32BrakeTime
*******************************************************************************/
void Motor0_Stop(void)
{
	int32_t i32SpdRpmAbs = Motor0_stcRunPar.i32SpdRpmLpf;
	if (i32SpdRpmAbs < 0)
		i32SpdRpmAbs = -i32SpdRpmAbs;

	/** u8StopStage = 0: select stop mode **/
	if(Motor0_stcRunPar.u8StopStage == 0)
	{
		#if (HARDWARE_BOARD_TEST == FALSE)
		if(i32SpdRpmAbs < ui_M0_u16StopNormalDownSpdRpm || (Motor0_stcRunPar.u32ErrorType != ERROR_NONE) || \
			(Motor0_stcSpdSet.cSpdStopBrakeFlag == MOTOR_STOP_BRAKE))
		{
			if(ui_M0_u8PwmStopIqZero != 0)
			{
				Motor0_stcRunPar.u8StopStage = 2;
			}
			else
			{
				Motor0_stcRunPar.u8StopStage = 3;
			}
			if(Motor0_stcRunPar.u32ErrorType != ERROR_NONE)
			{
				Motor0_stcRunPar.i32CmdSpdRpm = 0;
			}
		}
		else
		{
			Motor0_stcRunPar.u32BrakeTime = ui_M0_u32StopNormalDownOTimeMs;
			Motor0_stcRunPar.u8StopStage = 1;
		}
		#else
		Motor0_stcRunPar.u32BrakeTime = 0;
		Motor0_stcRunPar.u8StopStage = 4;
		Motor0_stcRunPar.u8ControlDoingFlag = 0;
		#endif
	}
	/** u8StopStage = 1: motor speed down to ui_M0_u16StopNormalDownSpdRpm **/
	if(Motor0_stcRunPar.u8StopStage == 1) 
	{
		uint16_t StopMaxSpd;
		if(Motor0_stcSpdSet.cSpdStopInvDirFlag == 0)
		{
			StopMaxSpd = ui_M0_u16StopNormalDownSpdRpm;
		}
		else // InvDir stop speed down max speed
		{
			StopMaxSpd = ui_M0_u16StopInvDirDownSpdRpm;
		}
		if(i32SpdRpmAbs < StopMaxSpd)
		{
			if(ui_M0_u8PwmStopIqZero == 0)
			{
				Motor0_stcRunPar.u8StopStage = 3;
			}
			else
			{
				Motor0_stcRunPar.u8StopStage = 2;
			}
		}
		if((Motor0_stcRunPar.u32BrakeTime == 0) || (Motor0_stcRunPar.u32ErrorType != 0))
		{
			Motor0_stcRunPar.u8StopStage = 3;
		}
	}
    
    if(Motor0_stcRunPar.u8StopStage == 2)
    {
        if((Motor0_stcRunPar.u32ErrorType  == ERROR_LOCK) || (Motor0_stcRunPar.u32ErrorType  == ERROR_NONE))
        {
           Motor0_stcRunPar.u8SpeedPiEn = 0;
           //Motor0_stcFieldWeaken.u8En = 0;
          // Motor0_stcFieldWeaken.u8Exe = 0;
           if(Flag1ms_ForMotorStop == 1)
           {
               Flag1ms_ForMotorStop = 0;
               if(Motor0_stcIdqRef.i32Q8_Xq > 0)
               {
                 Motor0_stcIdqRef.i32Q8_Xq --;
               }
           }
		   Motor0_stcIdqRef.i32Q8_Xq = 0;
           if((Motor0_stcIdqRef.i32Q8_Xq == 0) && (Motor0_stcIdqRef.i32Q8_Xd == 0))
           {
              Motor0_stcRunPar.u8StopStage = 3;
           } 
        }
        else
        {
            Motor0_stcRunPar.u8StopStage = 3;
        }
    }
	
	/** u8StopStage = 3: pwm off and pwm brake and delay time check **/
	if(Motor0_stcRunPar.u8StopStage == 3)
	{
		Motor0_stcRunPar.u8ControlDoingFlag = 0;

		/* 停波时清零电流PI内部状态，避免残留Vq冻结在PDO读数中 */
		Motor0_stcPidQ12_IqReg.i32_Out    = 0;
		Motor0_stcPidQ12_IqReg.i32_OutPre = 0;
		Motor0_stcPidQ12_IqReg.i32QN_Iout = 0;
		Motor0_stcPidQ12_IdReg.i32_Out    = 0;
		Motor0_stcPidQ12_IdReg.i32_OutPre = 0;
		Motor0_stcPidQ12_IdReg.i32QN_Iout = 0;

		/* 清零Idq反馈和RMS电流，PDO 0x6078归零 */
		Motor0_stcIdq.i32Q8_Xd = 0;
		Motor0_stcIdq.i32Q8_Xq = 0;
		CV0_stcLimit.i32Q8_Idf  = 0;
		CV0_stcLimit.i32Q8_Iqf  = 0;
		CV0_stcLimit.i32Q8_IsUse = 0;

		if(Motor0_stcRunPar.u32ErrorType != 0)
		{
			if(ui_M0_u8StopFaultMode == MOTOR_STOP_BRAKE) 
			{
				PWM_M0_OutputBrake();
			} 
			else
			{
				PWM_M0_OutputDisable();
			}
		}
		else
		{
			if(Motor0_stcSpdSet.cSpdStopBrakeFlag == MOTOR_STOP_BRAKE)
			{
				PWM_M0_OutputBrake();
			} 
			else
			{
				PWM_M0_OutputDisable();
			}
		}
		if(Motor0_stcSpdSet.cSpdStopInvDirFlag == 0)
		{
			Motor0_stcRunPar.u32BrakeTime = ui_M0_u8StopEndDelayTimeMs;
		}
		else
		{
			Motor0_stcRunPar.u32BrakeTime = ui_M0_u16StopInvDirEndDelayTimeMs;
		}
		Motor0_stcRunPar.i32Q8_EstimWmHzf = 0;
		Motor0_stcRunPar.i32Q8_EstimWmHz = 0;
		Motor0_stcRunPar.i32TargetSpdRpm  = 0;
		Motor0_stcRunPar.i32SpdRpmLpf = 0;
		Motor0_stcRunPar.u8StopStage = 4;
	}
	
	/** u8StopStage = 4: delay a time to set motor stop status and exit stop process **/
	if(Motor0_stcRunPar.u8StopStage == 4)
	{
		if(Motor0_stcRunPar.u32BrakeTime == 0)
		{
			PWM_M0_OutputDisable();
			Motor0_stcRunPar.u8Status = MOTOR_STOP;		Motor0_stcProtectLose.u8StartFlg = 0;  g_u8LoseConfirmCnt = 0; // 停机关闭缺相检测			Motor0_stcRunPar.i32Q8_EstimWmHzf = 0;
			Motor0_stcRunPar.i32Q8_EstimWmHz = 0;
			Motor0_stcRunPar.i32TargetSpdRpm  = 0;
			Motor0_stcRunPar.i32SpdRpmLpf = 0;
			Motor0_stcRunPar.u8StopStage = 0;
			Motor0_stcSpdSet.cSpdStopInvDirFlag = 0;
			Motor0_stcSpdSet.cSpdStopBrakeFlag = 0;
			Motor0_stcSpdSet.i32CmdSpd = 0;
			Motor0_stcPowerPar.i32PowerLpf = 0;
			//Motor0_stcRunPar.i32CmdSpdRpm = 0; //for compressor 
		}
	}
}
