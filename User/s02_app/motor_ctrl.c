/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
** file: motor_ctrl.c
** Description: motor FOC control main function implementation

** History:
** - 2016-05-25  1.0.0   First Version
******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h03_user\hardware_config.h"
#include "h03_user\customer_interface.h"
#include "h03_user\chip_init.h"
#include "h02_app\adc_sample.h"
#include "h02_app\Motor_ctrl.h"
#include "h02_app\limitation.h"
#include "h02_app\Motor_startup.h"
#include "h02_app\speed_set.h"
#include "h02_app\protect.h"
#include "h02_app\Timer_Event.h"
#include "h03_user\isr.h"
#include "h02_app\angle_sensor.h"
#include "h01_module\math.h"
#include "E_EEPROM_XMC4/e_eeprom_xmc4.h"

#include "h02_app\position_set.h"

#if(MOTOR0_MATH_EN == TRUE)
#include "h01_module\xmc_math_app.h"
#endif

#if(uCPROBE_GUI_OSCILLOSCOPE == TRUE)
#include "ProbeScope\probe_scope.h"
#endif

/*****************************************************************************/
/* 力矩宏定义                                                           */
/*****************************************************************************/
#define TORQUE_ADC_GROUP       (3U)
#define TORQUE_ADC_CHANNEL_1   (4U)
#define TORQUE_ADC_CHANNEL_2   (5U)
#define TORQUE_FILTER_ALPHA    (0.05f)
#define TORQUE_ADC_REF_VOLTAGE (3.3f)
#define TORQUE_ADC_FULL_SCALE  (4095.0f)
#define TORQUE_SENSOR_RATED_NM (60.0f)
#define TORQUE_SENSOR_ZERO_V   (1.65f)
#define TORQUE_SENSOR_DIRECTION (-1.0f)
#define TORQUE_SENSOR_ZERO_ADC (TORQUE_SENSOR_ZERO_V * TORQUE_ADC_FULL_SCALE / TORQUE_ADC_REF_VOLTAGE)
#define TORQUE_SENSOR_NM_PER_ADC (TORQUE_SENSOR_RATED_NM / (TORQUE_ADC_FULL_SCALE - TORQUE_SENSOR_ZERO_ADC))
#define TORQUE_SENSOR_EEPROM_ADDR (0x0810U)
#define TORQUE_SENSOR_ZERO_DEADBAND_ADC (3.0f)
#define TORQUE_SENSOR_CHANNEL_DIFF_ADC (204)
#define TORQUE_SENSOR_CHANNEL_CONFIRM_COUNT (10U)
#define TORQUE_SENSOR_ADC_VALID_MIN (8)
#define TORQUE_SENSOR_ADC_VALID_MAX (4087)

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/
static uint8_t s_u8CstSpeedIqLimitActive = 0;
static int32_t s_i32CstSpeedIqLimitQ8 = 0;
static int8_t s_i8VqLimitedDirection = 0;
static volatile float s_f32PositionSpeedPiProgress = 1.0f;
static volatile int32_t s_i32PositionSpeedFfQ8 = 0;
/* 启动时锁存反馈源；旧测速保留位置累计及对比功能。 */
volatile uint8_t Motor0_u8SpeedEstimateUseNew = 1U;
uint8_t Motor0_u8SpeedEstimateActive = 0U;
static uint8_t s_u8SpeedEstimateUseNew = 1U;
volatile uint8_t Motor0_u8SpeedEstimateCompareEn = 1U;
stc_SpeedEstimator_t Motor0_stcSpeedEstimator;
volatile int32_t Motor0_i32SpeedEstimateDiffQ8Hz = 0;

/* Declared below with the other speed-loop state. */
extern uint8_t Motor0_u8SpdPiPrevEn;

void Motor0_SetCstSpeedIqLimit(uint8_t active, int32_t iq_limit_q8)
{
	if (iq_limit_q8 < 0)
		iq_limit_q8 = (int32_t)(-(int64_t)iq_limit_q8);

	s_u8CstSpeedIqLimitActive = active ? 1U : 0U;
	s_i32CstSpeedIqLimitQ8 = active ? iq_limit_q8 : 0;
}

void Motor0_SetPositionSpeedPiProgress(float progress)
{
	/* 由规划器写入，FOC读取；无效进度回到运行增益，不改PI状态。 */
	s_f32PositionSpeedPiProgress =
		(progress >= 0.0f && progress < 1.0f) ? progress : 1.0f;
}

void Motor0_SetPositionSpeedFeedforward(int32_t speed_rpm_q8)
{
	s_i32PositionSpeedFfQ8 = speed_rpm_q8;
}

void Motor0_ResetSpeedPidState(void)
{
	s_f32PositionSpeedPiProgress = 1.0f;
	Motor0_stcPidQ15_SpdReg.i32_Pout = 0;
	Motor0_stcPidQ15_SpdReg.i32_Iout = 0;
	Motor0_stcPidQ15_SpdReg.i32_Out = 0;
	Motor0_stcPidQ15_SpdReg.i32_OutPre = 0;
	Motor0_stcPidQ15_SpdReg.i32QN_Iout = 0;
	Motor0_stcPidQ15_SpdReg.i32_E0 = 0;
	Motor0_stcPidQ15_SpdReg.i32_E1 = 0;
	Motor0_u8SpdPiPrevEn = 0;
}

/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/
uint8_t Motor0_u8SpdPiPrevEn = 0;  // 速度环使能边沿检测
static uint8_t u8StartupDonePrev = 0;  // 启动完成边沿: 接管瞬间预置E1

/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/

/**
********************************************************************************
** \brief initialize speed estimation and latch the requested feedback source
**        Called together with angle sensor initialization before startup.
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_SpeedEstimateInit(void)
{
	s_u8SpeedEstimateUseNew = (Motor0_u8SpeedEstimateUseNew != 0U) ? 1U : 0U;
	Motor0_u8SpeedEstimateActive = 0U;
	/* 不清零共享周期计数器，只初始化独立测速状态。 */
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
	SpeedEstimator_Init(&Motor0_stcSpeedEstimator, SystemCoreClock);
	Motor0_i32SpeedEstimateDiffQ8Hz = 0;
}

/* FOC速度反馈入口：选定测速值后，仍使用原一阶滤波器。 */
__RAM_FUNC void Motor0_SpeedHzLpf(void)
{
	/* 新值未形成完整窗口或检测异常时回退旧值，沿用同一滤波器。 */
	Motor0_u8SpeedEstimateActive = (s_u8SpeedEstimateUseNew != 0U &&
		Motor0_stcSpeedEstimator.u8Initialized != 0U &&
		(Motor0_stcSpeedEstimator.u8Status == SPEED_EST_VALID ||
		 Motor0_stcSpeedEstimator.u8Status == SPEED_EST_STOPPED)) ? 1U : 0U;
	Motor0_stcRunPar.i32Q8_EstimWmHz = (Motor0_u8SpeedEstimateActive != 0U) ?
		Motor0_stcSpeedEstimator.i32Q8_Speed : Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz;
	Filter_OneOderLpf(Motor0_stcRunPar.i32Q8_EstimWmHz, &Motor0_stcRunPar.i32Q8_EstimWmHzf, &Motor0_stcSpdLpfPar.stcSpdHzLpfPar);
}

/**
********************************************************************************
** \brief motor speed rpm low order filer, execute in 1ms timer event
**         Note: this speed used for host wath or low response time application
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_SpeedRpmLpf(void)
{
	// 该函数在1ms定时事件中调用，将已低通处理的Hz速度转换为RPM并再做一次低通滤波
	// 用于主机监控和低响应实时应用
	Filter_OneOderLpf(Motor0_stcRunPar.i32Q8_EstimWmHzf * 60 >> 8, &Motor0_stcRunPar.i32SpdRpmLpf, &Motor0_stcSpdLpfPar.stcSpdRpmLpfPar);
}

/**
********************************************************************************
** \brief motor speed low pass filter parameter set: 2*pi*fc*K/Ts (K = 0~5). execute in 1ms timer cycle
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_SpeedHzFilterSet(void) //call in 1ms timer
{
	// 根据目标速度动态调整速度低通滤波系数
	// 公式来源：2*pi*fc*K/Ts，Sltemp 经过上下限约束，避免滤波太慢或太快
	int32_t Sltemp;
	/* 滤波带宽只与转速大小有关，正反转使用相同参数。 */
	Sltemp = Motor0_stcSpdLpfPar.i32Q15_SpdLpfKts * ABS(Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) >> 11;
	LIMIT_VAL_TO_SCOPE(Sltemp, Motor0_stcSpdLpfPar.i32Q12_SpdLpfMax, Motor0_stcSpdLpfPar.i32Q12_SpdLpfMin);
	Motor0_stcSpdLpfPar.stcSpdHzLpfPar.i32Q12_LPFK = Sltemp;
}
/**
********************************************************************************
** \brief motor power calculate, executed in foc interrupt
** \param [in] none
** \retval	none
*******************************************************************************/
__RAM_FUNC void Motor0_PowerRtCal(void)
{
#if 1
	/* 电机电功率: P = 1.5*(Ia*Va + Ib*Vb), 幅值不变Clarke需×1.5 */
	{
		int64_t i64P = (int64_t)Motor0_stcIab.i32Q8_Xa * Motor0_stcVabReal.i32Q8_Xa
		             + (int64_t)Motor0_stcIab.i32Q8_Xb * Motor0_stcVabReal.i32Q8_Xb;
		i64P = i64P * 3 / 2;                   // *1.5
		Motor0_stcPowerPar.i32PowerRt = (int32_t)(i64P >> 16);  // Q16→Q0 Watts
	}
#endif
#if 0
	//use Idc to calculate power可选择使用IDC方式计算功率：I*Vbus
	Motor0_stcPowerPar.i32Q8ISum = ((Adc_i16RsltOfAdc[ADC_GRP_IDC_NUM][ADC_CH_IDC] - Motor0_stcPowerPar.AD_Offset)* Adc_M0_stcSample.i32Q14_CurrentFactorIdc) >> 6;	
	Motor0_stcPowerPar.i32PowerRt = (Motor0_stcPowerPar.i32Q8ISum * Motor0_stcRunPar.i32Q8_Vbus) >> 16;
#endif
}

/**
********************************************************************************
** \brief motor power low order filer, execute in 1ms timer event
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_PowerLpf(void) 
{
	// 功率低通滤波，避免大幅度功率变化引起控制震荡
	if(Motor0_stcPowerPar.i32PowerRt < 0) Motor0_stcPowerPar.i32PowerRt = 0;
	Filter_OneOderLpf(Motor0_stcPowerPar.i32PowerRt, &Motor0_stcPowerPar.i32PowerLpf, &Motor0_stcPowerPar.stcPowerLpfPar);
}



/**
********************************************************************************
** \brief motor 5 segment svpwm enable detect. execute in 1ms timer cycle
** \param [in] none
** \retval	none
*******************************************************************************/
void Motor0_SvpwmDualEnSet(void)
{
	// 5段 SVPWM (DPWM) 使能检测，基于当前已完成启动且转速超过阈值，开启高清功率输出模式
	if(ui_M0_u8Svm5SegEn != 0)
	{
		if(Motor0_stcRunPar.u8StartupCompleteFlag && Motor0_stcRunPar.i32SpdRpmLpf > ui_M0_u32Svm5SegSpdRpm) 
		{
			Motor0_stcSvmCalc.u16DpwmEn = 1;
		}
		else
		{
			Motor0_stcSvmCalc.u16DpwmEn = 0;
		}
	}
	else
	{
		Motor0_stcSvmCalc.u16DpwmEn = 0;
	}
}

/**
********************************************************************************
** \brief FOC angle generate. Q22 format. Q22(0.5) = 180 degree. execute in foc interrupt
** \param [in] none
** \retval	none
*******************************************************************************/
__RAM_FUNC void Motor0_ThetaGen(void)
{
	// 角度递增与执行角度计算函数
	// close-loop: 直接取角度传感器输出；open-loop: 增量叠加形成估算电角度
	int32_t i32_tempAngle;
	if(Motor0_stcRunPar.u8CloseLoopFlag == 1) 
	{
		Motor0_stcRunPar.i32Q22_ElecAngle = Motor0_stcAngleSensor.i32Q22_ElecAngleCal;//Motor0_stcPll.i32Q22_Theta;

	} 
	else
	{
		Motor0_stcRunPar.i32Q22_ElecAngle += Motor0_stcRunPar.i32Q22_DeltaThetaTs;
		Motor0_stcRunPar.i32Q22_ElecAngle += 0x400000; // 角度累加偏移
	}

	/* Q22环位规：环绕到[0,2*pi) */
	Motor0_stcRunPar.i32Q22_ElecAngle &= 0x3FFFFF;

	#if(MOTOR0_MATH_EN == TRUE)
		XMC_MATH_CORDIC_SinCosNB(Motor0_stcRunPar.i32Q22_ElecAngle); // CORDIC硬件近似
	#else
		i32_tempAngle = Motor0_stcRunPar.i32Q22_ElecAngle >> 12; // Q22 -> Q12索引
		Motor0_stcVdqRef.i32Q12_Sin = Math_Sin(i32_tempAngle);
		Motor0_stcVdqRef.i32Q12_Cos = Math_Cos(i32_tempAngle);
		Motor0_stcIdq.i32Q12_Sin = Motor0_stcVdqRef.i32Q12_Sin;
		Motor0_stcIdq.i32Q12_Cos = Motor0_stcVdqRef.i32Q12_Cos;
		//Motor0_stcPll.i32Q12_Sin = Motor0_stcIdq.i32Q12_Sin;
		//Motor0_stcPll.i32Q12_Cos = Motor0_stcIdq.i32Q12_Cos;
	#endif
}

/**
********************************************************************************
** \brief FOC speed PI regulator and some foc key function execute. execute in 1ms timer
** \param [in] none
** \retval	none
*******************************************************************************/
/* Q22速度斜坡：按转速绝对值选择加减速，换向先减到零再反向加速。 */
static int32_t Motor_SpeedRampStep(int32_t current, int32_t target,
                                  int32_t acceleration, int32_t deceleration)
{
    int64_t delta;
    int32_t step;
    if ((current > 0 && target < 0) || (current < 0 && target > 0))
        target = 0;
    step = (((int64_t)target * target) > ((int64_t)current * current)) ?
           acceleration : deceleration;
    delta = (int64_t)target - current;
    if (step <= 0) return target; /* 保留零斜坡直接跟随的约定。 */
    if (delta > step) return (int32_t)((int64_t)current + step);
    if (delta < -(int64_t)step) return (int32_t)((int64_t)current - step);
    return target;
}

void Motor0_SpeedTask1ms(void)
{
	// 1ms速度目标与运行参数任务，速度PI另在FOC中断中执行：
	// 1) 速度目标按照加减速斜坡过滤
	// 2) 功率/转速限制逻辑对限速候选值做整合
	// 3) 启动完成后，更新速度滤波、5段SVPWM和功率滤波

	/* CSV关闭斜坡时仍须更新功率限流/过载保护；位置模式保持原行为。 */
	if((Motor0_stcRunPar.u8ChangeSpeedEn == 1) ||
	   ((Motor0_stcRunPar.u8SpeedPiEn == 1) && (Motor0_stcPosSet.i32PosCtrlEn == 0)))
	{
		/* 1）调用功率/速度限制模块，输出组织目标限速结构 */
		Motor_PowerSpdLimt(Motor0_stcPowerPar.i32PowerLpf,
				 Motor0_stcRunPar.i32SpdRpmLpf,
				 Motor0_stcRunPar.i32CmdSpdRpm >> 8, // Q8→Q0 for power limit
				 CV0_stcLimit.i32Q8_IqMax,
				 &Motor0_stcPowerSpdLimit);
	}

	/*Targe Speed Regulate*/
	if(Motor0_stcRunPar.u8ChangeSpeedEn == 1)
	{
		/* 2）判断限速模块是否生效：
		   - 0: 不限速或仅电流下降模式（可按命令斜坡跟随）
		   - 其他: 功率速度限制模式（目标速度来自限速器） */
		if((Motor0_stcPowerSpdLimit.u8PowerSpdLimitEn == 0) ||
		   (Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode == POWER_LIMIT_BY_CURRENT_DOWN))
		{
			/* 2.1）命令速度+加减速限幅更新
			   i32Q8_CmdSpdHz: 主机给定目标速度HZ（Q8Hz）
			   i32Q8_TargetSpeedWmHz: 当前目标速度HZ（Q8Hz，闭环参考）
			   i32Q22_TargetWmIncTs / DecTs: 斜坡1ms步进值（Q22(1)对应加速度为1000hz/s对应1000*60=6000rpm/s）
			*/
			Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Motor_SpeedRampStep(
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz,
				Motor0_stcRunPar.i32Q8_CmdSpdHz * 16384,
				Motor0_stcRunPar.i32Q22_TargetWmIncTs,
				Motor0_stcRunPar.i32Q22_TargetWmDecTs);
			Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;

			/* 统一保持转速RPM参数 */
			Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz * 60 >> 8;
		}
		else // Target speed comes from the power speed limitation function
		{
			/* 2.2）功率限速模式：目标速度优先使用限速计算值 */
			int32_t Q8_TargetSpeed_Hz_temp = Motor0_stcPowerSpdLimit.i32Q8_TargetSpdHz;
			int32_t cmd_spd_rpm = ABS(Motor0_stcRunPar.i32CmdSpdRpm >> 8);
			int32_t target_spd_rpm = ABS(Motor0_stcRunPar.i32TargetSpdRpm);
			
			/* 2.2.1）未被限速 或 命令目标低于当前目标速度时，仍按功率限速目标斜坡调整 */
			if(Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg == 0 
				|| cmd_spd_rpm < target_spd_rpm)
			{
				Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg = 0;
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Motor_SpeedRampStep(
					Motor0_stcRunPar.i32Q22_TargetSpeedWmHz,
					Q8_TargetSpeed_Hz_temp * 16384,
					Motor0_stcRunPar.i32Q22_TargetWmIncTs,
					Motor0_stcRunPar.i32Q22_TargetWmDecTs);
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;

				Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz * 60 >> 8;
			}
			else
			{
				/* 2.2.2）已进入限速保持状态：保持限速目标
				   仅在首次进入limited mode时做保护：如果主机降速命令已低于限速输出则用当前目标（防止突降） */
				if(Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg == 0)
				{
					Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg = 1;
					if(cmd_spd_rpm < Motor0_stcPowerSpdLimit.stcPiPower.i32_OutPre)
					{
						Motor0_stcPowerSpdLimit.stcPiPower.i32_OutPre = cmd_spd_rpm;
						Motor0_stcPowerSpdLimit.stcPiPower.i32_Out = cmd_spd_rpm;
						Q8_TargetSpeed_Hz_temp = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz;
					}
				}

				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp;
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp << 14;
			}
			Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz * 60 >> 8;
		}
	}
	else // 未使能速度变化，直接跟随命令速度
	{
		int32_t target_hz_q8 = Motor0_stcRunPar.i32Q8_CmdSpdHz;
		/* CSV直接跟随仍服从功率限速，不能越过原有保护。 */
		if((Motor0_stcRunPar.u8SpeedPiEn == 1) && (Motor0_stcPosSet.i32PosCtrlEn == 0) &&
		   (Motor0_stcPowerSpdLimit.u8PowerSpdLimitEn != 0) &&
		   (Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode == POWER_LIMIT_BY_SPEED_DOWN) &&
		   (ABS(Motor0_stcPowerSpdLimit.i32Q8_TargetSpdHz) < ABS(target_hz_q8)))
			target_hz_q8 = Motor0_stcPowerSpdLimit.i32Q8_TargetSpdHz;
		Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = target_hz_q8;
		Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = target_hz_q8 * 16384;
		Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz * 60 >> 8;
	}

	if(Motor0_stcRunPar.u8StartupCompleteFlag == 1)
	{
		/* speed filter set */
		Motor0_SpeedHzFilterSet();

		/* dual svpwm enable set */
		Motor0_SvpwmDualEnSet();

		/* motor power lpf */
		Motor0_PowerLpf();

	}
	
}

static float Spd_PID_para_Linear(float run_para, float start_para)
{
	int32_t cmd_hz_q8 = ABS(Motor0_stcRunPar.i32Q8_CmdSpdHz);
	int32_t target_hz_q8 = ABS(Motor0_stcRunPar.i32Q8_TargetSpeedWmHz);

	/* 位置模式取PP规划进度；减速、到位及其他位置指令的进度为1。 */
	if (Motor0_stcPosSet.i32PosCtrlEn == 1)
	{
		float progress = s_f32PositionSpeedPiProgress;
		if (Motor0_stcRunPar.u8StartupCompleteFlag != 1 || progress >= 1.0f)
			return run_para;
		return start_para + (run_para - start_para) * progress;
	}

	/*
	 * Gain scheduling follows command-ramp progress instead of measured speed.
	 * Therefore a low-speed command also reaches the full running gains once
	 * its ramp is complete, and speed ripple cannot modulate the PI gains.
	 * During deceleration or direction reversal keep full gains for braking.
	 */
	if ((cmd_hz_q8 == 0) ||
		(target_hz_q8 >= cmd_hz_q8) ||
		((Motor0_stcRunPar.i32Q8_TargetSpeedWmHz < 0) !=
		 (Motor0_stcRunPar.i32Q8_CmdSpdHz < 0)))
	{
		return run_para;
	}

	return start_para + (run_para - start_para) *
		   (float)target_hz_q8 / (float)cmd_hz_q8;
}

//转速环
__RAM_FUNC void Motor0_SpdReg(void) 
{
	/* 速度 PI 控制器函数
	   - 在FOC中断中按SpdLoopCtrl.u8IsrDiv分频执行。
	   - 仅当 u8SpeedPiEn 开启时执行 PI 计算，提高系统灵活性
	*/
	if(Motor0_stcRunPar.u8SpeedPiEn == 1)
	{ 
		Motor0_SpdLoopCtrl.u8IsrCnt++;
		if(Motor0_SpdLoopCtrl.u8IsrCnt >= Motor0_SpdLoopCtrl.u8IsrDiv)
		{
			Motor0_SpdLoopCtrl.u8IsrCnt = 0;
			int32_t i32IqRefMax;
			int32_t i32IqRefMin;
			int32_t i32SpdFf;

			/* 启动完成后生效：根据限流/功率限速更新 PI 输出范围，防止超载 */
			if(Motor0_stcRunPar.u8StartupCompleteFlag == 1)
			{
				// 根据功率限制更新速度PI输出上下限
				// 位置环模式(PP/CSP)下跳过功率限流，避免限流导致位置积分饱和、到位抽动
				if((Motor0_stcPowerSpdLimit.u8PowerSpdLimitEn == 0) 
					|| (Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode == POWER_LIMIT_BY_SPEED_DOWN)
					|| (Motor0_stcPosSet.i32PosCtrlEn == 1))
				{
					/* 非强制速度下降限幅时，输出限幅取系统最大电流 */
					Motor0_stcPidQ15_SpdReg.i32_OutMax = CV0_stcLimit.i32Q8_IqMax;
				}
				else
				{
					/* 功率限速模式时，输出限幅取限速模块计算值（慢速和高负载保护） */
					Motor0_stcPidQ15_SpdReg.i32_OutMax = Motor0_stcPowerSpdLimit.i32Q8_SpdPiCurrentMax;
				}

				/* 进一步对输出限幅做全局最大电流饱和 */
				Motor0_stcPidQ15_SpdReg.i32_OutMax = Motor0_stcPidQ15_SpdReg.i32_OutMax > Motor0_stcRunPar.i32Q8CmdIqRefMax ?
					Motor0_stcRunPar.i32Q8CmdIqRefMax :
					Motor0_stcPidQ15_SpdReg.i32_OutMax;

				/* CST speed-hold may use the normal PV loop, but 0x6071 remains
				   the torque authority: never let the speed PI request more Iq. */
				if (s_u8CstSpeedIqLimitActive &&
					Motor0_stcPidQ15_SpdReg.i32_OutMax > s_i32CstSpeedIqLimitQ8)
				{
					Motor0_stcPidQ15_SpdReg.i32_OutMax = s_i32CstSpeedIqLimitQ8;
				}
				Motor0_stcPidQ15_SpdReg.i32_OutMin = -Motor0_stcPidQ15_SpdReg.i32_OutMax;

				/* 位置模式增益由Motor0_PosReg设置，这里保留原纯速度逻辑。 */
				if (Motor0_stcPosSet.i32PosCtrlEn != 1)
				{
					Motor0_stcPidQ15_SpdReg.i32QN_Kp = Q15(Spd_PID_para_Linear(ui_M0_f32spdKp,ui_M0_f32spdKp_start));
					Motor0_stcPidQ15_SpdReg.i32QN_Ki = Q24(Spd_PID_para_Linear(ui_M0_f32spdKi,ui_M0_f32spdKi_start));
				}
			}

			int32_t TempSpeedError = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz - Motor0_stcRunPar.i32Q8_EstimWmHzf;

			/* 速度环使能时预置E1（首次上电/模式切换） */
			if ((Motor0_stcRunPar.u8SpeedPiEn == 1) && (Motor0_u8SpdPiPrevEn == 0))
			{
				Motor0_stcPidQ15_SpdReg.i32_E1 = TempSpeedError;
			}
			Motor0_u8SpdPiPrevEn = Motor0_stcRunPar.u8SpeedPiEn;

			/* 启动完成瞬间重新预置E1 */
			if (u8StartupDonePrev == 0 && Motor0_stcRunPar.u8StartupCompleteFlag == 1)
			{
				Motor0_stcPidQ15_SpdReg.i32_E1 = TempSpeedError;
			}
			u8StartupDonePrev = Motor0_stcRunPar.u8StartupCompleteFlag;

			/* 斜坡期间仅预置E1抑制P项尖峰；保留PI的小数余量，保证重载时积分正常建立。 */
			if (Motor0_stcRunPar.u8StartupCompleteFlag == 1)
			{
				/* CmdSpdHz≠TargetSpeedWmHz表示正在加减速，仅抑制误差突变产生的P项尖峰。 */
				if (Motor0_stcRunPar.i32Q8_CmdSpdHz != Motor0_stcRunPar.i32Q8_TargetSpeedWmHz)
				{
					int32_t delta = TempSpeedError - Motor0_stcPidQ15_SpdReg.i32_E1;
					if (delta > Q8(0.5f) || delta < -Q8(0.5f))
					{
						Motor0_stcPidQ15_SpdReg.i32_E1 = TempSpeedError;
					}
				}
			}

			/* 75 Nm位置模式复用下方抗饱和处理；30 Nm保持原位置模式算法。 */
			if ((Motor0_stcPosSet.i32PosCtrlEn == 1) && (MOTOR_TYPE != MOTOR_TYPE_75NM))
			{
				Pid_IncKiQ24(TempSpeedError, &Motor0_stcPidQ15_SpdReg);
				i32SpdFf = (int32_t)(ui_M0_f32SpdFfK *
					(float)Motor0_stcRunPar.i32Q8_TargetSpeedWmHz);
				Motor0_stcIdqRef.i32Q8_Xq = Motor0_stcPidQ15_SpdReg.i32_Out + i32SpdFf;
				if (Motor0_stcIdqRef.i32Q8_Xq > Motor0_stcPidQ15_SpdReg.i32_OutMax)
					Motor0_stcIdqRef.i32Q8_Xq = Motor0_stcPidQ15_SpdReg.i32_OutMax;
				if (Motor0_stcIdqRef.i32Q8_Xq < Motor0_stcPidQ15_SpdReg.i32_OutMin)
					Motor0_stcIdqRef.i32Q8_Xq = Motor0_stcPidQ15_SpdReg.i32_OutMin;
			}
			else
			{
				/* 前馈计入最终Iq预算，PI限幅扣除前馈，避免下游钳位时继续积累。 */
				i32SpdFf = (int32_t)(ui_M0_f32SpdFfK *
					(float)Motor0_stcRunPar.i32Q8_TargetSpeedWmHz);
				i32IqRefMax = Motor0_stcPidQ15_SpdReg.i32_OutMax;
				i32IqRefMin = Motor0_stcPidQ15_SpdReg.i32_OutMin;

				/* 仅控制Vq附加降流；总电流、功率限流和电压限幅仍保留。 */
				Motor0_stcPidQ15_SpdReg.i32_OutMax = i32IqRefMax - i32SpdFf;
				Motor0_stcPidQ15_SpdReg.i32_OutMin = i32IqRefMin - i32SpdFf;
				if (Motor0_stcPidQ15_SpdReg.i32_OutMax < Motor0_stcPidQ15_SpdReg.i32_OutMin)
					Motor0_stcPidQ15_SpdReg.i32_OutMax = Motor0_stcPidQ15_SpdReg.i32_OutMin;

				/* 下游电压到限且Iq未跟上时，禁止速度积分继续向饱和方向增长。
				 * 使用上一电流周期的给定/反馈；误差反向时立即允许积分退出。
				 * 只暂停Ki，不清OutPre或保持电流，也不禁止P项制动。 */
				int32_t speed_ki = Motor0_stcPidQ15_SpdReg.i32QN_Ki;
				int64_t iq_error = (int64_t)Motor0_stcIdqRef.i32Q8_Xq -
				                   (int64_t)Motor0_stcIdq.i32Q8_Xq;
				if (Motor0_stcRunPar.u8StartupCompleteFlag == 1U &&
				    ((TempSpeedError > 0 && iq_error > 0 && s_i8VqLimitedDirection > 0) ||
				     (TempSpeedError < 0 && iq_error < 0 && s_i8VqLimitedDirection < 0)))
				{
					Motor0_stcPidQ15_SpdReg.i32QN_Ki = 0;
				}
				Pid_IncKiQ24(TempSpeedError, &Motor0_stcPidQ15_SpdReg);
				Motor0_stcPidQ15_SpdReg.i32QN_Ki = speed_ki;
				Motor0_stcIdqRef.i32Q8_Xq = Motor0_stcPidQ15_SpdReg.i32_Out + i32SpdFf;
				if (Motor0_stcIdqRef.i32Q8_Xq > i32IqRefMax)
					Motor0_stcIdqRef.i32Q8_Xq = i32IqRefMax;
				if (Motor0_stcIdqRef.i32Q8_Xq < i32IqRefMin)
					Motor0_stcIdqRef.i32Q8_Xq = i32IqRefMin;
				/* 75 Nm位置模式还原总电流边界，避免启动未完成时反复扣除前馈。 */
				if ((MOTOR_TYPE == MOTOR_TYPE_75NM) && (Motor0_stcPosSet.i32PosCtrlEn == 1))
				{
					Motor0_stcPidQ15_SpdReg.i32_OutMax = i32IqRefMax;
					Motor0_stcPidQ15_SpdReg.i32_OutMin = i32IqRefMin;
				}
			}


		}
	}
}

//位置环

/* PP2先叠加规划速度，再统一限速；饱和时撤回本周期同向积分。 */
static __RAM_FUNC int32_t Motor0_PositionSpeedCommand(int32_t error)
{
	stc_pid_t *pid = &Motor0_stcPidQ15_PosReg;
	int32_t feedforward_q8 = s_i32PositionSpeedFfQ8;
	int32_t integral = pid->i32_Iout;
	int32_t remainder = pid->i32QN_Iout;
	int64_t command_q8;
	int64_t max_q8 = (int64_t)pid->i32_OutMax * 256;
	int64_t min_q8 = (int64_t)pid->i32_OutMin * 256;

	Pid_Pos(error, pid, 15);
	if (feedforward_q8 == 0)
		return pid->i32_Out * 256;

	/* P+I与前馈共同使用速度预算，允许位置PI反向纠偏。 */
	command_q8 = ((int64_t)pid->i32_Pout + pid->i32_Iout) * 256 + feedforward_q8;
	if ((command_q8 > max_q8 && error > 0) ||
	    (command_q8 < min_q8 && error < 0))
	{
		LIMIT_VAL_TO_SCOPE(integral, pid->i32_IOutMax, pid->i32_IOutMin);
		pid->i32_Iout = integral;
		pid->i32QN_Iout = remainder;
		command_q8 = ((int64_t)pid->i32_Pout + integral) * 256 + feedforward_q8;
	}
	LIMIT_VAL_TO_SCOPE(command_q8, max_q8, min_q8);
	pid->i32_Out = (int32_t)((command_q8 - feedforward_q8) / 256);
	return (int32_t)command_q8;
}

__RAM_FUNC void Motor0_PosReg(void)
{
	/* 位置 PI 控制器函数
	   - 在FOC中断中分频执行；20 kHz下u8IsrDiv=20对应1 ms。
	   - 仅当 u8PosPiEn 开启时执行 PI 计算，提高系统灵活性
	*/
	if(Motor0_stcPosSet.i32PosCtrlEn == 1)
	{ 
		Motor0_stcRunPar.u8SpeedPiEn = 1;  // 确保速度环在跑
		Motor0_stcPidQ15_SpdReg.i32QN_Kp = Q15(Spd_PID_para_Linear(ui_M0_f32spdKp_pos, ui_M0_f32spdKp_start));
		Motor0_stcPidQ15_SpdReg.i32QN_Ki = Q24(Spd_PID_para_Linear(ui_M0_f32spdKi_pos, ui_M0_f32spdKi_start));
		Motor0_PosLoopCtrl.u8IsrCnt++;
		if(Motor0_PosLoopCtrl.u8IsrCnt >= Motor0_PosLoopCtrl.u8IsrDiv)
		{
			Motor0_PosLoopCtrl.u8IsrCnt = 0;

			int32_t TempPosError = 
			(int32_t)(((int64_t)Motor0_stcPosSet.i32PosAngleTargetValue -
			Motor0_stcAngleSensor.i32MechAngleValue) / 4); // Q19位置差缩小4倍后送位置PI

			/* 只在请求时记录同一周期数据，避免Watch跨周期读数误导诊断。 */

			Motor0_stcRunPar.i32CmdSpdRpm = Motor0_PositionSpeedCommand(TempPosError);
			Motor0_stcRunPar.i32Q8_CmdSpdHz = Motor0_stcRunPar.i32CmdSpdRpm / 60;
			Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q8_CmdSpdHz;


		}
	}
}


/**
********************************************************************************
** \brief FOC control process. execute in FOC interrupt. XMC1302 < 50us
** \param [in] none
** \retval	none
*******************************************************************************/
int32_t MU200 = 0,MU128 = 0,BIT_MOVE = 0;        
__RAM_FUNC void Motor0_CtrlProcess(void)
{
	if (Motor0_stcRunPar.u8ControlDoingFlag == FALSE)
		Motor0_u8SpeedEstimateActive = 0U;
	Adc_M0_CurrentCalculate(Motor0_stcSvmGen.i8SectorPre);
	Clark(&Motor0_stcIuvw, &Motor0_stcIab);
		
#if (MOTOR_ENCODER_SPI_ENABLE != 0U)
	if(Motor0_u8EncoderSpiActive != 0U)
	{
		//get angle from MU200&MU128
		if((Motor0_stcRunPar.i32Q0_Vbus > 20) ||
		   (Motor0_u8EncoderSpiSyncPending != 0U)){     //重新接管SPI时即使母线未上电，也必须读取新位置建立基准
			MU200 = 524287-/*524287-*/ AngleSensorMU200_Read();    //yqy 编码器方向与电机方向对齐，此乃权宜之计
			MU128 = AngleSensorMU128_Read();
		}

		Motor0_stcAngleSensor.i32AngleSensorValue = MU200>>4; //原19BIT转15BIT
		Motor0_stcAngleSensor.i32PosAngleValue = MU128 ;

		if(Motor0_u8EncoderSpiSyncPending != 0U)
		{
			/* SPI 关闭期间丢失的圈数不可恢复；重新接管后以当前单圈位置重建基准。 */
			Read_MultiRound_Angle_Reset();
			Motor0_stcAngleSensor.i32PosRound = 0;
			Motor0_stcAngleSensor.i32MechAngleValue =
				Read_MultiRound_Angle(Motor0_stcAngleSensor.i32PosAngleValue,
					&Motor0_stcAngleSensor.i32PosRound);
			Motor0_stcAngleSensor.i32AngleSensorValuePre =
				Motor0_stcAngleSensor.i32AngleSensorValue;
			Motor0_stcAngleSensor.i32AngleValueInterval = 0;
			Motor0_stcAngleSensor.i32SpeedIntervalSum = 0;
			Motor0_stcAngleSensor.i32SpeedCnt = 0;
			Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz = 0;
			Motor0_stcRunPar.i32Q8_EstimWmHz = 0;
			Motor0_stcRunPar.i32Q8_EstimWmHzf = 0;
			Motor0_stcRunPar.i32SpdRpmLpf = 0;
			Motor0_u8EncoderSpiSyncPending = 0U;
			SpeedEstimator_Reset(&Motor0_stcSpeedEstimator);
			Motor0_i32SpeedEstimateDiffQ8Hz = 0;
		}
		else
		{
			Motor0_stcAngleSensor.i32MechAngleValue =
			Read_MultiRound_Angle(Motor0_stcAngleSensor.i32PosAngleValue, &Motor0_stcAngleSensor.i32PosRound);
			AngleSensor_SpeedCalculate(&Motor0_stcAngleSensor);
			if ((Motor0_u8SpeedEstimateCompareEn != 0U || s_u8SpeedEstimateUseNew != 0U) &&
			    Motor0_stcRunPar.i32Q0_Vbus > 20)
			{
				int64_t difference;
				SpeedEstimator_Update(&Motor0_stcSpeedEstimator, MU200, DWT->CYCCNT);
				difference = (int64_t)Motor0_stcSpeedEstimator.i32Q8_Speed -
					Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz;
				if (difference > INT32_MAX) difference = INT32_MAX;
				if (difference < INT32_MIN) difference = INT32_MIN;
				Motor0_i32SpeedEstimateDiffQ8Hz = (int32_t)difference;
			}
			else
			{
				if (Motor0_stcSpeedEstimator.u8Initialized != 0U)
					SpeedEstimator_Reset(&Motor0_stcSpeedEstimator);
				Motor0_i32SpeedEstimateDiffQ8Hz = 0;
			}
		}

		AngleSensor_ElecAngleLinear(&Motor0_stcAngleFactor,&Motor0_stcAngleSensor);
		Motor0_stcRunPar.u8PosCompleteFlag = AngleSensor_Position(&Motor0_stcAngleSensor,&Motor0_stcAngleFactor);
	}
	else
	{
		/* 总线已释放给外部主机，禁止使用最后一次编码器反馈。 */
		Motor0_stcAngleSensor.i32AngleValueInterval = 0;
		Motor0_stcAngleSensor.i32SpeedIntervalSum = 0;
		Motor0_stcAngleSensor.i32SpeedCnt = 0;
		Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz = 0;
		Motor0_stcRunPar.i32Q8_EstimWmHz = 0;
		Motor0_stcRunPar.i32Q8_EstimWmHzf = 0;
		Motor0_stcRunPar.i32SpdRpmLpf = 0;
		Motor0_stcRunPar.u8PosCompleteFlag = ANGLE_POS_ERROR;
		if (Motor0_stcSpeedEstimator.u8Initialized != 0U)
			SpeedEstimator_Reset(&Motor0_stcSpeedEstimator);
		Motor0_i32SpeedEstimateDiffQ8Hz = 0;
	}
#else
	/* VF/VPos must not touch an uninitialized encoder SPI peripheral. */
	Motor0_stcRunPar.u8PosCompleteFlag = ANGLE_POS_ERROR;
#endif

	if(Motor0_stcRunPar.u8ControlDoingFlag == TRUE) 
	{
		Motor0_ThetaGen();
		Park(&Motor0_stcIab, &Motor0_stcIdq);

		Motor0_SpeedHzLpf();

		Motor0_PosReg();
		Motor0_SpdReg();//move the function from 1ms ISR to main loop

		
		#if(MOTOR0_TYPE == MOTOR_COMPRESSOR) // suggest drive compressor on XMC14
			AverSpd_Calc(&Motor0_stcAverSpd, Motor0_stcPll.i32Q22_Theta);
		#endif
		Motor0_stcSoftTimer.u32Timer0++;
		Motor0_stcSoftTimer.u32Timer0 &= 0x03;
		if(0 == Motor0_stcSoftTimer.u32Timer0) 
		{
		/* 堵转保护：启动完成后，速度跟随误差和电流同时超过门槛才开始累计。 */
			uint8_t lock_detect_active = 0U;

			if (Motor0_stcRunPar.u8StartupCompleteFlag == 1)
			{
				int32_t pos_err = Motor0_stcPosSet.i32PosAngleTargetValue - Motor0_stcAngleSensor.i32MechAngleValue;
				int32_t spd_err_rpm = (Motor0_stcRunPar.i32CmdSpdRpm >> 8)
					- Motor0_stcRunPar.i32SpdRpmLpf;

				if (spd_err_rpm < 0)
					spd_err_rpm = -spd_err_rpm;

				if ((spd_err_rpm >= 50)
					&& (abs(CV0_stcLimit.i32Q8_Iqf) > Q8(ui_M0_f32LockRotorMinCurrentA))
					&& ((Motor0_stcPosSet.i32PosCtrlEn == 0)
						|| (abs(pos_err) > Q19(0.5f))))
				{
					lock_detect_active = 1U;
				}
			}

			if (lock_detect_active != 0U)
			{
				Protect_LockRotor0(Motor0_stcRunPar.i32SpdRpmLpf, 0, 0, &Motor0_stcProtectLock);
			}
			else
			{
				/* 任一堵转条件不成立就清零，防止间断异常跨时间累计。 */
				Motor0_stcProtectLock.u16SpdErrorInterCnt = 0;
				Motor0_stcProtectLock.u16SpdLockCnt = 0;
				Motor0_stcProtectLock.i32SpdErrorInter = 0;
			}
			// Protect_SwOverAverCurrent(Motor0_stcIdq, &Motor0_stcProtectOc);
			Protect_SwOverAverCurrent0(Motor0_stcIdq, &Motor0_stcProtectOc);
		} 
		else if(1 == Motor0_stcSoftTimer.u32Timer0) 
		{
			Protect_LosePhase0(Motor0_stcIuvw, Motor0_stcIdqRef.i32Q8_Xq, &Motor0_stcProtectLose); 
		} 
		else if(2 == Motor0_stcSoftTimer.u32Timer0) 
		{
			if(Motor0_stcStartup.u8DisablePwmFlag == 0) 
			{
				// Protect_SwOverCurrent(Motor0_stcIuvwAbs, &Motor0_stcProtectOc);
				Protect_SwOverCurrent0(Motor0_stcIuvwAbs, &Motor0_stcProtectOc);
			}
		} 
		else if(3 == Motor0_stcSoftTimer.u32Timer0) 
		{
			Motor0_PowerRtCal();
		}
		
		#if MOTOR0_MATH_EN
			XMC_MATH_CORDIC_SinCosNB_GetResult(&Motor0_stcIdq.i32Q12_Sin, &Motor0_stcIdq.i32Q12_Cos);
			Motor0_stcVdqRef.i32Q12_Sin = Motor0_stcIdq.i32Q12_Sin;
			Motor0_stcVdqRef.i32Q12_Cos = Motor0_stcIdq.i32Q12_Cos;
			//Motor0_stcPll.i32Q12_Sin = Motor0_stcIdq.i32Q12_Sin;
			//Motor0_stcPll.i32Q12_Cos = Motor0_stcIdq.i32Q12_Cos;
		#endif
		s_i8VqLimitedDirection = 0;
		if(Motor0_stcStartup.u8IpdDoingFlag == 0)
		{
			Pid_Inc(Motor0_stcIdqRef.i32Q8_Xd - Motor0_stcIdq.i32Q8_Xd, &Motor0_stcPidQ12_IdReg, 12);
			Pid_Inc(Motor0_stcIdqRef.i32Q8_Xq - Motor0_stcIdq.i32Q8_Xq, &Motor0_stcPidQ12_IqReg, 12);
			/* 统一dq电压矢量限幅 + 电流环抗积分饱和：
			 * - 电流PI输出 Vd、Vq 共用同一母线矢量预算 Vs(由1ms的CV0_LimitCtrl
			 *   按配置的调制预算算出并存入 CV0_stcLimit.i32Q8_VsUse)。
			 * - 优先保留Vd纠正Id，Vq只使用剩余电压，避免q轴饱和反复削弱d轴。
			 * - 把限幅后送入SVPWM的电压指令回写 IdReg/IqReg 的 Out/OutPre，
			 *   增量式PI从限幅指令继续积分，避免软件限幅之外的积分累积。
			 * - 仅IpdDoingFlag=1时跳过；其余启动闭环阶段同样受本限幅约束。
			 * - 每周期计算模长平方，仅饱和时开方，执行时间需台架验证。 */
			{
				int32_t i32VsQ8 = CV0_stcLimit.i32Q8_VsUse;
				int32_t i32VdQ8 = Motor0_stcPidQ12_IdReg.i32_Out;
				int32_t i32VqQ8 = Motor0_stcPidQ12_IqReg.i32_Out;
				int64_t i64Vs2 = (int64_t)i32VsQ8 * i32VsQ8;
				if (i32VsQ8 <= 0 || i64Vs2 > 0x7FFFFFFFLL)
				{
					/* 无预算或超出整型开方范围时不输出未受限电压。 */
					i32VdQ8 = 0;
					i32VqQ8 = 0;
				}
				else
				{
					int64_t remaining;
					if (i32VdQ8 > i32VsQ8) i32VdQ8 = i32VsQ8;
					if (i32VdQ8 < -i32VsQ8) i32VdQ8 = -i32VsQ8;
					remaining = i64Vs2 - (int64_t)i32VdQ8 * i32VdQ8;
					if ((int64_t)i32VqQ8 * i32VqQ8 > remaining)
					{
						/* 向下取整，正反转均不超出电压圆。 */
						int32_t q_limit = Math_Sqrt((int32_t)remaining);
						i32VqQ8 = (i32VqQ8 < 0) ? -q_limit : q_limit;
					}
				}
				Motor0_stcVdqRef.i32Q8_Xd = i32VdQ8;
				Motor0_stcVdqRef.i32Q8_Xq = i32VqQ8;
				s_i8VqLimitedDirection = (Motor0_stcPidQ12_IqReg.i32_Out > i32VqQ8) ? 1 :
				                          ((Motor0_stcPidQ12_IqReg.i32_Out < i32VqQ8) ? -1 : 0);
				/* q轴独自用满预算时也已饱和，不一定触发矢量缩放。 */
				if (i32VsQ8 > 0 && i32VqQ8 >= i32VsQ8) s_i8VqLimitedDirection = 1;
				if (i32VsQ8 > 0 && i32VqQ8 <= -i32VsQ8) s_i8VqLimitedDirection = -1;
				if (Motor0_stcPidQ12_IdReg.i32_Out != i32VdQ8)
				{
					Motor0_stcPidQ12_IdReg.i32QN_Iout = 0;
				}
				if (Motor0_stcPidQ12_IqReg.i32_Out != i32VqQ8)
				{
					Motor0_stcPidQ12_IqReg.i32QN_Iout = 0;
				}
				Motor0_stcPidQ12_IdReg.i32_Out = i32VdQ8;
				Motor0_stcPidQ12_IdReg.i32_OutPre = i32VdQ8;
				Motor0_stcPidQ12_IqReg.i32_Out = i32VqQ8;
				Motor0_stcPidQ12_IqReg.i32_OutPre = i32VqQ8;
			}
		}
		#if (HARDWARE_BOARD_TEST == FALSE)
			if(FALSE == Motor0_stcRunPar.u8StartupCompleteFlag) 
			{ 
				Motor0_stcRunPar.u8StartupCompleteFlag = Motor0_Startup(&Motor0_stcStartup);
			}

		#else
			HW_Test();
		#endif
		//Motor0_stcVdqRef.i32Q8_Xd = 0;
		//Motor0_stcVdqRef.i32Q8_Xq = testVq;
		InvPark(&Motor0_stcVdqRef, &Motor0_stcVabRef);
		/* 正常FOC用源码补偿；校准、故障和未建立电流反馈时立即清零。 */
		if (Motor0_stcRunPar.u8StartupCompleteFlag == 1U &&
		    Motor0_stcRunPar.u8CloseLoopFlag == 1U &&
		    Motor0_stcStartup.u8IpdDoingFlag == 0U &&
		    Motor0_stcStartup.u8DisablePwmFlag == 0U &&
		    Motor0_stcRunPar.u32ErrorType == ERROR_NONE &&
		    Adc_M0_u8Status == SENSOR_RUNNING)
		{
			DeadtimeComp_Apply(&Motor0_stcVabRef, &Motor0_stcIuvw,
				Motor0_stcRunPar.i32Q8_Vbus, CV0_stcLimit.i32Q8_VsUse,
				ui_M0_u8DtCompEn, &Motor0_stcDeadTimeComp);
		}
		else
			DeadtimeComp_Reset(&Motor0_stcDeadTimeComp);
		
		if(Motor0_stcStartup.u8DisablePwmFlag == 0)
		{ 
			Motor0_stcSvmCalc.i32QN_VaIn = Motor0_stcVabRef.i32Q8_Xa;
			Motor0_stcSvmCalc.i32QN_VbIn = Motor0_stcVabRef.i32Q8_Xb;
			Motor0_stcSvmCalc.i32QN_VdcIn = Motor0_stcRunPar.i32Q8_Vbus;
			/* 新削顶算法仅在启动完成后使用，寻相仍走原调制。 */
			if (ui_M0_u8SvmOverModulateEn == 2U &&
			    Motor0_stcRunPar.u8StartupCompleteFlag == 1U)
				Svm_Overmodulate(&Motor0_stcSvmCalc);
			#if(MOTOR0_MATH_EN == TRUE)
			  Svm_Calc_hwDiv(&Motor0_stcSvmCalc);
			#else
			  Svm_Calc(&Motor0_stcSvmCalc);
//			   SVPWM(&Motor0_stcSvmCalc);
			#endif
			Motor0_stcSvmGen.i16Aon = Motor0_stcSvmCalc.u16Uon;
			Motor0_stcSvmGen.i16Bon = Motor0_stcSvmCalc.u16Von;
			Motor0_stcSvmGen.i16Con = Motor0_stcSvmCalc.u16Won;
			Motor0_stcVabReal.i32Q8_Xa = Motor0_stcSvmCalc.i32QN_VaReal;
			Motor0_stcVabReal.i32Q8_Xb = Motor0_stcSvmCalc.i32QN_VbReal;
		    Motor0_stcSvmGen.i8DualShuntEn = Motor0_stcSvmCalc.i8DualShuntEn;
			Motor0_stcSvmGen.i8SectorPre = Motor0_stcSvmGen.i8Sector;
			Motor0_stcSvmGen.i8Sector = Motor0_stcSvmCalc.u16Sector;

		#if(SHUNT_M0_NUM == 3)
			ADC_M0_Trigger(Motor0_stcSvmGen.i8DualShuntEn, Motor0_stcSvmGen.i8SectorPre);
			#endif
			#if(SHUNT_M0_NUM == 1)
				Motor0_stcSvmGen.i16T1 = Motor0_stcSvmCalc.u16T1;
				Motor0_stcSvmGen.i16T2 = Motor0_stcSvmCalc.u16T2;
				SingleShunt(&Motor0_stcSvmGen);
			#endif
		}
		
		PWM_M0_UpdateCCBuff(&Motor0_stcSvmGen);

	}
	else
		DeadtimeComp_Reset(&Motor0_stcDeadTimeComp);

	/* 75 Nm停机也更新热模型；30 Nm保留启动完成后的原调用条件。 */
	if ((MOTOR_TYPE == MOTOR_TYPE_75NM) || Motor0_stcRunPar.u8StartupCompleteFlag == 1)
	{
		static uint8_t s8OverloadCnt = 0;
		if (++s8OverloadCnt >= 20)
		{
			s8OverloadCnt = 0;
			int32_t iq = CV0_stcLimit.i32Q8_Iqf;
			/* 75 Nm封波后按零电流冷却，不能用停机前的旧滤波值继续加热。 */
			if ((MOTOR_TYPE == MOTOR_TYPE_75NM) && (Motor0_stcRunPar.u8ControlDoingFlag == 0U ||
			                        Motor0_stcStartup.u8DisablePwmFlag != 0U))
				iq = 0;
			Protect_Overload0(iq, &Motor0_stcProtectOverload);
		}
	}
}
stc_TorqueSensor_t TorqueSensor;

volatile uint8_t TorqueSensorZeroSaveCmd = 0U;
uint8_t TorqueSensorZeroWriteOk = 0U;
#if (TorqueSensorEnable == 1U)
static uint8_t s_u8TorqueChannelConfirmCnt = 0U;
#endif

void TorqueSensor_Init(void)
{
#if (TorqueSensorEnable == 1U)
	int16_t saved_zero_adc = -1;

	E_EEPROM_XMC4_ReadArray(TORQUE_SENSOR_EEPROM_ADDR,
		(uint8_t *)&saved_zero_adc, (uint16_t)sizeof(saved_zero_adc));
	TorqueSensor.i16RawAdc    = 2048;    // 初始值 = 中点
	TorqueSensor.i16RawAdcCh1 = 2048;
	TorqueSensor.i16RawAdcCh2 = 2048;
	TorqueSensor.fTorqueNm    = 0.0f;
	TorqueSensor.fVoltage     = TORQUE_SENSOR_ZERO_V;
	TorqueSensor.fZeroOffset  = ((saved_zero_adc >= 0) && (saved_zero_adc <= 4095)) ?
		(float)saved_zero_adc : TORQUE_SENSOR_ZERO_ADC;
	TorqueSensor.fScaleFactor = TORQUE_SENSOR_NM_PER_ADC;
	TorqueSensor.fLowpassCoeff = TORQUE_FILTER_ALPHA;
	TorqueSensor.u8Valid      = 0;
	TorqueSensor.u8ChannelMismatch = 0;
	s_u8TorqueChannelConfirmCnt = 0U;
#else
	/* 未安装力矩传感器时，对外保持无效零值。 */
	TorqueSensor.i16RawAdc    = 0;
	TorqueSensor.i16RawAdcCh1 = 0;
	TorqueSensor.i16RawAdcCh2 = 0;
	TorqueSensor.fTorqueNm    = 0.0f;
	TorqueSensor.fVoltage     = 0.0f;
	TorqueSensor.fZeroOffset  = 0.0f;
	TorqueSensor.fScaleFactor = 0.0f;
	TorqueSensor.fLowpassCoeff = 0.0f;
	TorqueSensor.u8Valid      = 0;
	TorqueSensor.u8ChannelMismatch = 0;
#endif
}

void TorqueSensor_FlashTask(void)
{
#if (TorqueSensorEnable == 1U)
	int16_t saved_zero_adc;
	int16_t verify_zero_adc = -1;

	if(TorqueSensorZeroSaveCmd == 0U)
		return;

	TorqueSensorZeroSaveCmd = 0U;
	TorqueSensorZeroWriteOk = 0U;
	if((Motor0_stcRunPar.u8Status != MOTOR_STOP) ||
		(Motor0_stcRunPar.u32ErrorType != ERROR_NONE) ||
		(TorqueSensor.u8Valid == 0U) ||
		(TorqueSensor.i16RawAdc < 0) || (TorqueSensor.i16RawAdc > 4095))
		return;

	saved_zero_adc = TorqueSensor.i16RawAdc;
	(void)E_EEPROM_XMC4_WriteArray(TORQUE_SENSOR_EEPROM_ADDR,
		(const uint8_t *)&saved_zero_adc, (uint16_t)sizeof(saved_zero_adc));
	if(E_EEPROM_XMC4_UpdateFlashContents() != E_EEPROM_XMC4_STATUS_OK)
		return;

	E_EEPROM_XMC4_ReadArray(TORQUE_SENSOR_EEPROM_ADDR,
		(uint8_t *)&verify_zero_adc, (uint16_t)sizeof(verify_zero_adc));
	if(verify_zero_adc == saved_zero_adc)
	{
		TorqueSensor.fZeroOffset = (float)saved_zero_adc;
		TorqueSensor.fTorqueNm = 0.0f;
		TorqueSensorZeroWriteOk = 1U;
	}
#endif
}

/*
* 读取 ADC 并转换为扭矩值
* 应在 PWM ISR 或低速任务中周期调用
* 调用频率：建议 1kHz（可低于 PWM 频率 20kHz）
*/
void TorqueSensor_Read(void)
{
#if (TorqueSensorEnable == 1U)
	int16_t raw_ch4;
	int16_t raw_ch5;
	int16_t raw_average;
	float adc_error;
	int32_t channel_diff;
	uint8_t sensor_invalid;
	float torque_raw;

	/* 两个 ADC 通道来自同一个力矩传感器，取平均值作为有效采样。 */
	raw_ch4 = (int16_t)XMC_VADC_GROUP_GetResult(VADC3_GROUP_PTR, TORQUE_ADC_CHANNEL_1);
	raw_ch5 = (int16_t)XMC_VADC_GROUP_GetResult(VADC3_GROUP_PTR, TORQUE_ADC_CHANNEL_2);
	Adc_i16RsltOfAdc[TORQUE_ADC_GROUP][TORQUE_ADC_CHANNEL_1] = raw_ch4;
	Adc_i16RsltOfAdc[TORQUE_ADC_GROUP][TORQUE_ADC_CHANNEL_2] = raw_ch5;
	TorqueSensor.i16RawAdcCh1 = raw_ch4;
	TorqueSensor.i16RawAdcCh2 = raw_ch5;

	/* 两通道相差达到满量程单边信号的10%（204码）时判为失准。 */
	channel_diff = raw_ch4 - raw_ch5;
	if(channel_diff < 0) channel_diff = -channel_diff;

	/* 两路同时接近ADC上下限时也视为无效，可覆盖常见断线和饱和状态。 */
	sensor_invalid = ((channel_diff >= TORQUE_SENSOR_CHANNEL_DIFF_ADC) ||
		(raw_ch4 <= TORQUE_SENSOR_ADC_VALID_MIN) ||
		(raw_ch4 >= TORQUE_SENSOR_ADC_VALID_MAX) ||
		(raw_ch5 <= TORQUE_SENSOR_ADC_VALID_MIN) ||
		(raw_ch5 >= TORQUE_SENSOR_ADC_VALID_MAX)) ? 1U : 0U;
	if(sensor_invalid != TorqueSensor.u8ChannelMismatch)
	{
		if(++s_u8TorqueChannelConfirmCnt >= TORQUE_SENSOR_CHANNEL_CONFIRM_COUNT)
		{
			TorqueSensor.u8ChannelMismatch = sensor_invalid;
			s_u8TorqueChannelConfirmCnt = 0U;
		}
	}
	else
		s_u8TorqueChannelConfirmCnt = 0U;

	if(TorqueSensor.u8ChannelMismatch != 0U)
	{
		TorqueSensor.u8Valid = 0U;
		return;
	}

	raw_average = (int16_t)(((int32_t)raw_ch4 + (int32_t)raw_ch5) / 2);
	TorqueSensor.i16RawAdc = raw_average;

	/* ADC → 电压 */
	TorqueSensor.fVoltage = (float)raw_average * TORQUE_ADC_REF_VOLTAGE / TORQUE_ADC_FULL_SCALE;

	adc_error = (float)raw_average - TorqueSensor.fZeroOffset;
	if((adc_error >= -TORQUE_SENSOR_ZERO_DEADBAND_ADC) &&
		(adc_error <= TORQUE_SENSOR_ZERO_DEADBAND_ADC))
	{
		/* 零点附近3码噪声直接归零，避免低通残值长期显示非零。 */
		TorqueSensor.fTorqueNm = 0.0f;
	}
	else
	{
		/* 本机力传ADC方向与电机正转矩方向相反，统一到电机转矩坐标系。 */
		torque_raw = adc_error * TorqueSensor.fScaleFactor * TORQUE_SENSOR_DIRECTION;
		TorqueSensor.fTorqueNm = TorqueSensor.fTorqueNm * (1.0f - TorqueSensor.fLowpassCoeff)
							 + torque_raw * TorqueSensor.fLowpassCoeff;
	}
	TorqueSensor.u8Valid = 1U;
#endif
}
