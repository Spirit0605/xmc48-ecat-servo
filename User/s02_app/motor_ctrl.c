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

#if(MOTOR0_MATH_EN == TRUE)
#include "h01_module\xmc_math_app.h"
#endif

#if(uCPROBE_GUI_OSCILLOSCOPE == TRUE)
#include "ProbeScope\probe_scope.h"
#endif

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/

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

/**
********************************************************************************
** \brief motor speed hz low order filter, executed in foc interrupt
**        Note: this speed used for seed PI loop
** \param [in] none
** \retval	none
*******************************************************************************/
__RAM_FUNC void Motor0_SpeedHzLpf(void)
{
	Motor0_stcRunPar.i32Q8_EstimWmHz = Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz;//Motor0_stcPll.i32Q8_EstimWmHz;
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
	int32_t Sltemp;
	Sltemp = Motor0_stcSpdLpfPar.i32Q15_SpdLpfKts*Motor0_stcRunPar.i32Q8_TargetSpeedWmHz>>11;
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
	int32_t i32Temp = abs(Motor0_stcIab.i32Q8_Xa*Motor0_stcVabReal.i32Q8_Xa) + \
						abs(Motor0_stcIab.i32Q8_Xb*Motor0_stcVabReal.i32Q8_Xb);
	Motor0_stcPowerPar.i32PowerRt = ((i32Temp >> 16) * Motor0_stcPowerPar.i32Q8_PowerK) >> 8;
#endif
#if 0
	//use Idc to calculate power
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
** \brief motor dead time compensation turn off in high speed
** \param [in] none
** \retval	none
** \note: function executed when motor startup completed
*******************************************************************************/
void Motor0_DeadTimeDisEnSet(void)
{
	if(ui_M0_u8DtCompEn != 0)
	{
		if(Motor0_stcRunPar.i32SpdRpmLpf > 1000) 
		{
			Motor0_stcDeadTimeComp.cEnFlag = 0;
		}
		else
		{
			Motor0_stcDeadTimeComp.cEnFlag = ui_M0_u8DtCompEn;
		}
	}
	else
	{
		Motor0_stcDeadTimeComp.cEnFlag = 0;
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
	int32_t i32_tempAngle;
	if(Motor0_stcRunPar.u8CloseLoopFlag == 1) 
	{
		Motor0_stcRunPar.i32Q22_ElecAngle = Motor0_stcAngleSensor.i32Q22_ElecAngleCal;//Motor0_stcPll.i32Q22_Theta;

	} 
	else
	{
		Motor0_stcRunPar.i32Q22_ElecAngle += Motor0_stcRunPar.i32Q22_DeltaThetaTs;
		Motor0_stcRunPar.i32Q22_ElecAngle += 0x400000;
	}

	Motor0_stcRunPar.i32Q22_ElecAngle &= 0x3FFFFF;

	#if(MOTOR0_MATH_EN == TRUE)
		XMC_MATH_CORDIC_SinCosNB(Motor0_stcRunPar.i32Q22_ElecAngle);
	#else
		i32_tempAngle = Motor0_stcRunPar.i32Q22_ElecAngle >> 12;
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
void Motor0_SpdReg1ms(void)
{

	/*Targe Speed Regulate*/
	if(Motor0_stcRunPar.u8ChangeSpeedEn == 1) 
	{
		/* limit motor power and speed */
		Motor_PowerSpdLimt(Motor0_stcPowerPar.i32PowerLpf, Motor0_stcRunPar.i32SpdRpmLpf, Motor0_stcRunPar.i32CmdSpdRpm, CV0_stcLimit.i32Q8_IqMax, &Motor0_stcPowerSpdLimit);

		if((Motor0_stcPowerSpdLimit.u8PowerSpdLimitEn == 0) || (Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode == POWER_LIMIT_BY_CURRENT_DOWN))
		{
			/*rise target spd to setting spd at acc and dec rate*/
			if((Motor0_stcRunPar.i32Q8_CmdSpdHz - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) > (Motor0_stcRunPar.i32Q22_TargetWmIncTs>> 14)) 
			{
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz += Motor0_stcRunPar.i32Q22_TargetWmIncTs;
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;
			} 
			else if((Motor0_stcRunPar.i32Q8_CmdSpdHz - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) < -(Motor0_stcRunPar.i32Q22_TargetWmDecTs >> 14)) 
			{
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz -= Motor0_stcRunPar.i32Q22_TargetWmDecTs;
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;
			}
			else
			{
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q8_CmdSpdHz;
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Motor0_stcRunPar.i32Q8_CmdSpdHz<<14;
			}
			Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz*60>>8;
		}
		else // Target speed comes from the power speed limitation function
		{
			int32_t Q8_TargetSpeed_Hz_temp = Motor0_stcPowerSpdLimit.i32Q8_TargetSpdHz;
			
			if(Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg == 0 || Motor0_stcRunPar.u32CmdSpdRpm < Motor0_stcRunPar.i32TargetSpdRpm) 
			{
				Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg = 0;
				if ((Q8_TargetSpeed_Hz_temp - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) > (Motor0_stcRunPar.i32Q22_TargetWmIncTs >> 14))
				{
					Motor0_stcRunPar.i32Q22_TargetSpeedWmHz += Motor0_stcRunPar.i32Q22_TargetWmIncTs;
					Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;
				}
				else if ((Q8_TargetSpeed_Hz_temp - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) < -(Motor0_stcRunPar.i32Q22_TargetWmDecTs >> 14))
				{
					Motor0_stcRunPar.i32Q22_TargetSpeedWmHz -= Motor0_stcRunPar.i32Q22_TargetWmDecTs;
					Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;
				}
				else
				{
					Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp;
					Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp<<14;
				}
				Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz*60>>8;
			}
			else
			{
				if(Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg == 0) 
				{
					Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg = 1;
					if(Motor0_stcRunPar.u32CmdSpdRpm < Motor0_stcPowerSpdLimit.stcPiPower.i32_OutPre)
					{
						Motor0_stcPowerSpdLimit.stcPiPower.i32_OutPre = Motor0_stcRunPar.u32CmdSpdRpm;
						Motor0_stcPowerSpdLimit.stcPiPower.i32_Out = Motor0_stcRunPar.u32CmdSpdRpm;
						Q8_TargetSpeed_Hz_temp = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz;
					}
				}
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp;
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp<<14;
			}
			Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz*60>>8;
		}
	}

	if(Motor0_stcRunPar.u8StartupCompleteFlag == 1)
	{
		/* speed filter set */
		Motor0_SpeedHzFilterSet();
		
		
		/* dual svpwm enable set */
		Motor0_SvpwmDualEnSet();

		/* motor power lpf */
		Motor0_PowerLpf();

		Motor0_DeadTimeDisEnSet();
	}
	
	/*dead time current filter set*/
	Deadtime_CurrentFilterSet(Motor0_stcRunPar.i32Q8_TargetSpeedWmHz, &Motor0_stcDeadTimeComp);	
}

__RAM_FUNC void Motor0_SpdReg(void) 
{
	int32_t Sltemp;
	#if 0
	/*Targe Speed Regulate*/
	if(Motor0_stcRunPar.u8ChangeSpeedEn == 1) 
	{
		/* limit motor power and speed */
		Motor_PowerSpdLimt(Motor0_stcPowerPar.i32PowerLpf, Motor0_stcRunPar.i32SpdRpmLpf, Motor0_stcRunPar.i32CmdSpdRpm, CV0_stcLimit.i32Q8_IqMax, &Motor0_stcPowerSpdLimit);

		if((Motor0_stcPowerSpdLimit.u8PowerSpdLimitEn == 0) || (Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode == POWER_LIMIT_BY_CURRENT_DOWN))
		{
			/*rise target spd to setting spd at acc and dec rate*/
			if((Motor0_stcRunPar.i32Q8_CmdSpdHz - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) > (Motor0_stcRunPar.i32Q22_TargetWmIncTs>> 14)) 
			{
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz += Motor0_stcRunPar.i32Q22_TargetWmIncTs;
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;
			} 
			else if((Motor0_stcRunPar.i32Q8_CmdSpdHz - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) < -(Motor0_stcRunPar.i32Q22_TargetWmDecTs >> 14)) 
			{
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz -= Motor0_stcRunPar.i32Q22_TargetWmDecTs;
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;
			}
			else
			{
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q8_CmdSpdHz;
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Motor0_stcRunPar.i32Q8_CmdSpdHz<<14;
			}
			Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz*60>>8;
		}
		else // Target speed comes from the power speed limitation function
		{
			int32_t Q8_TargetSpeed_Hz_temp = Motor0_stcPowerSpdLimit.i32Q8_TargetSpdHz;
			
			if(Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg == 0 || Motor0_stcRunPar.u32CmdSpdRpm < Motor0_stcRunPar.i32TargetSpdRpm) 
			{
				Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg = 0;
				if ((Q8_TargetSpeed_Hz_temp - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) > (Motor0_stcRunPar.i32Q22_TargetWmIncTs >> 14))
				{
					Motor0_stcRunPar.i32Q22_TargetSpeedWmHz += Motor0_stcRunPar.i32Q22_TargetWmIncTs;
					Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;
				}
				else if ((Q8_TargetSpeed_Hz_temp - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz) < -(Motor0_stcRunPar.i32Q22_TargetWmDecTs >> 14))
				{
					Motor0_stcRunPar.i32Q22_TargetSpeedWmHz -= Motor0_stcRunPar.i32Q22_TargetWmDecTs;
					Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Motor0_stcRunPar.i32Q22_TargetSpeedWmHz >> 14;
				}
				else
				{
					Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp;
					Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp<<14;
				}
				Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz*60>>8;
			}
			else
			{
				if(Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg == 0) 
				{
					Motor0_stcPowerSpdLimit.u8Mode1TargetSpdLimitFlg = 1;
					if(Motor0_stcRunPar.u32CmdSpdRpm < Motor0_stcPowerSpdLimit.stcPiPower.i32_OutPre)
					{
						Motor0_stcPowerSpdLimit.stcPiPower.i32_OutPre = Motor0_stcRunPar.u32CmdSpdRpm;
						Motor0_stcPowerSpdLimit.stcPiPower.i32_Out = Motor0_stcRunPar.u32CmdSpdRpm;
						Q8_TargetSpeed_Hz_temp = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz;
					}
				}
				Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp;
				Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = Q8_TargetSpeed_Hz_temp<<14;
			}
			Motor0_stcRunPar.i32TargetSpdRpm = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz*60>>8;
		}
	}
	
	if(Motor0_stcRunPar.u8StartupCompleteFlag == 1)
	{
		/* speed filter set */
		Motor0_SpeedHzFilterSet();
		
		/* Motor0 BEMF lpf parameter set */
		//Motor_PositionEstimateFilterSet(Motor0_stcRunPar.i32Q8_TargetSpeedWmHz, &Motor0_stcPll);

		/* Motor0 BEMF correct parameter set */
		//Motor0_ObserverEmfCorrectSet();
		
		/* dual svpwm enable set */
		Motor0_SvpwmDualEnSet();

		/* motor power lpf */
		Motor0_PowerLpf();

		Motor0_DeadTimeDisEnSet();
	}
	
	/*dead time current filter set*/
	Deadtime_CurrentFilterSet(Motor0_stcRunPar.i32Q8_TargetSpeedWmHz, &Motor0_stcDeadTimeComp);
	#endif
	
	/* spd pi loop */
	if(Motor0_stcRunPar.u8SpeedPiEn == 1)
	{ 
		if(++Motor0_SpdLoopCtrl.SpdLoopCnt >= Motor0_SpdLoopCtrl.SpdLoopCyl) 
		{
			Motor0_SpdLoopCtrl.SpdLoopCnt = 0;
			if(Motor0_stcRunPar.u8StartupCompleteFlag == 1)
			{
				if((Motor0_stcPowerSpdLimit.u8PowerSpdLimitEn == 0) || (Motor0_stcPowerSpdLimit.u8PowerSpdLimitMode == POWER_LIMIT_BY_SPEED_DOWN))
				{
					Motor0_stcPidQ15_SpdReg.i32_OutMax = CV0_stcLimit.i32Q8_IqMax;
				}
				else
				{
					Motor0_stcPidQ15_SpdReg.i32_OutMax = Motor0_stcPowerSpdLimit.i32Q8_SpdPiCurrentMax;
				}
				Motor0_stcPidQ15_SpdReg.i32_OutMax = Motor0_stcPidQ15_SpdReg.i32_OutMax>Motor0_stcRunPar.i32Q8CmdIqRefMax?Motor0_stcRunPar.i32Q8CmdIqRefMax:Motor0_stcPidQ15_SpdReg.i32_OutMax;
				Motor0_stcPidQ15_SpdReg.i32_OutMin = - Motor0_stcPidQ15_SpdReg.i32_OutMax;
				Motor0_stcPidQ15_SpdReg.i32QN_Kp = Q15(ui_M0_f32spdKp);
				Motor0_stcPidQ15_SpdReg.i32QN_Ki = Q15(ui_M0_f32spdKi);
			}
			int32_t TempSpeedError = 0;

			if(Motor0_stcRunPar.u8RunDir == ui_M0_u8RunDir)
			{
				TempSpeedError = Motor0_stcRunPar.i32Q8_TargetSpeedWmHz - Motor0_stcRunPar.i32Q8_EstimWmHzf;
			}
			else
			{
				TempSpeedError = Motor0_stcRunPar.i32Q8_EstimWmHzf - Motor0_stcRunPar.i32Q8_TargetSpeedWmHz;
			}
			Pid_Inc(TempSpeedError, &Motor0_stcPidQ15_SpdReg, 15);
			Motor0_stcIdqRef.i32Q8_Xq = Motor0_stcPidQ15_SpdReg.i32_Out;
		}
	}
}

#if (HARDWARE_BOARD_TEST == TRUE)
/**
********************************************************************************
** \brief Hardware AD sample noise test
** \param [in] HwTest_i16Q8_VqRef: voltage test input Q8(v). Keep voltage < Motor_Rs*Safety Current
** \param [in] HwTest_i16Q8_IqRef: Current test input Q8(A). Keep Current < Safety Current
** \param [in] HwTest_u8ReadStart: start record data in HwTest_ReadTable[] table
** \param [in] Motor0_stcRunPar.i32CmdSpdRpm: set not zero speed command to make motor in running status

** \retval	HwTest_ReadTable[]: review the this table record data in different test mode
*******************************************************************************/
uint8_t HwTest_u8TestMode = HW_TEST_VOLTAGE;  // enable or disable voltage open test.

/* test input parameter */
int32_t HwTest_i32Angle = Q22(270.0f/360);//0.0f  // (Q22 degree) test rotor orient angle: 30 degree
int16_t HwTest_i16Q8_VqRef = Q8(0.5);//1       // (v) voltage open test input reference, Q8 Q format
int16_t HwTest_i16Q8_IqRef = Q8(0.5);      // (A) Current close loop input refernce, Q8 Q format

uint8_t HwTest_u8ReadStart = 0;     // flag to begin record current
uint16_t HwTest_u8ReadCnt = 0;       // current store table counter

/* test output data */
int16_t HwTest_ReadTable[200];    // current store table for user watch AD sample noise

uint8_t setAngle;
uint8_t testServoFlag = 1;
uint8_t testServoFlag1;

void HW_Test(void)
{
	if(HwTest_u8TestMode == HW_TEST_VOLTAGE)
	{
		Motor0_stcVdqRef.i32Q8_Xd = 0;
		Motor0_stcVdqRef.i32Q8_Xq = HwTest_i16Q8_VqRef;
		//Motor0_stcRunPar.i32Q22_ElecAngle = HwTest_i32Angle;
		if(testServoFlag == 0)
		{
			AngleSensor_ElecAngleLinear(&Motor0_stcAngleFactor,&Motor0_stcAngleSensor);
			Motor0_stcRunPar.i32Q22_ElecAngle = Motor0_stcAngleSensor.i32Q22_ElecAngleCal;
			if(Motor0_stcRunPar.i32Q22_ElecAngle < 0 )
			{
				Motor0_stcRunPar.i32Q22_ElecAngle += 4194304;
			}
			Motor0_stcRunPar.i32Q22_ElecAngle &= 0x3FFFFF;
		}
		else
		{
			if(testServoFlag1 == 0)
			{
				Motor0_stcRunPar.i32Q22_ElecAngle = HwTest_i32Angle; // reference angle
				Motor0_stcRunPar.i32Q22_DeltaThetaTs = 0; // open loop speed at zero
			}
			else
			{
				Motor0_stcRunPar.i32Q22_DeltaThetaTs = (Motor0_stcRunPar.i32Q22_DeltaThetaKTs>>4);
			}
		}

		
		if(HwTest_u8ReadStart == 1)
		{
			if(HwTest_u8ReadCnt < 200)
			{
				HwTest_ReadTable[HwTest_u8ReadCnt] = Motor0_stcIdq.i32Q8_Xq;
				HwTest_u8ReadCnt++;
			}
		}
	}
	else if(HwTest_u8TestMode == HW_TEST_CURRENT)
	{
		Motor0_stcIdqRef.i32Q8_Xd = 0;
		Motor0_stcIdqRef.i32Q8_Xq = HwTest_i16Q8_IqRef;
		if(setAngle == 0)
		{
			Motor0_stcRunPar.i32Q22_ElecAngle = HwTest_i32Angle;
		}
		else
		{
			Motor0_stcRunPar.i32Q22_DeltaThetaTs = Motor0_stcRunPar.i32Q22_DeltaThetaKTs;//0
		}

		/* limit d/q axis voltage to avoid over current */
		if(Motor0_stcVdqRef.i32Q8_Xd > Q8(3.0)) Motor0_stcVdqRef.i32Q8_Xd = Q8(3.0); // 20V
		else if(Motor0_stcVdqRef.i32Q8_Xd < Q8(-3.0)) Motor0_stcVdqRef.i32Q8_Xd = Q8(-3.0); // 20V
		if(Motor0_stcVdqRef.i32Q8_Xq > Q8(3.0)) Motor0_stcVdqRef.i32Q8_Xq = Q8(3.0); // 20V
		else if(Motor0_stcVdqRef.i32Q8_Xq < Q8(-3.0)) Motor0_stcVdqRef.i32Q8_Xq = Q8(-3.0); // 20V
		
		if(HwTest_u8ReadStart == 1)
		{
			if(HwTest_u8ReadCnt < 200)
			{
				HwTest_ReadTable[HwTest_u8ReadCnt] = Motor0_stcIdq.i32Q8_Xq;
				HwTest_u8ReadCnt++;
			}
		}
	}
	else if(HwTest_u8TestMode == HW_TEST_ZERO_VECTOR_NOISE)
	{
		Motor0_stcVdqRef.i32Q8_Xd = 0;
		Motor0_stcVdqRef.i32Q8_Xq = 0;
		Motor0_stcRunPar.i32Q22_ElecAngle = HwTest_i32Angle;
		if(HwTest_u8ReadStart == 1)
		{
			if(HwTest_u8ReadCnt < 200)
			{
				HwTest_ReadTable[HwTest_u8ReadCnt] = Motor0_stcIuvw.i32Q8_Xu;
				HwTest_u8ReadCnt++;
			}
		}
	}
}
#endif

/**
********************************************************************************
** \brief FOC control process. execute in FOC interrupt. XMC1302 < 50us
** \param [in] none
** \retval	none
*******************************************************************************/
int32_t MU200 = 0,MU128 = 0,BIT_MOVE = 0;        
__RAM_FUNC void Motor0_CtrlProcess(void)
{
	Adc_M0_CurrentCalculate(Motor0_stcSvmGen.i8SectorPre);
	Clark(&Motor0_stcIuvw, &Motor0_stcIab);
        
//get angle from MU200
          if(Motor0_stcRunPar.i32Q0_Vbus > 20){
            
            MU200 = AngleSensorMU200_Read();
            MU128 = AngleSensorMU128_Read();
          
          }
//	Motor0_stcAngleSensor.i32AngleSensorValue = (MT_rx_buffer[1]<<10)|((MT_rx_buffer[2]&0XFC)<<2)|(MT_rx_buffer[3]>>4);
//	Motor0_stcAngleSensor.fAngleSensorValue = Motor0_stcAngleSensor.i32AngleSensorValue*360.0/262144;
//	Motor0_stcAngleSensor.i32AngleSensorValue1 = MT6816Value<<10;//MT6816_rx_buffer1[1]<<10;

//        MU150 = (MU150_rx_buffer[1]&0xFF<<11)|((MU150_rx_buffer[2])<<2)|(MU150_rx_buffer[3]>>5);

        Motor0_stcAngleSensor.i32AngleSensorValue = MU200>>4; //原15BIT
//        Motor0_stcAngleSensor.i32AngleSensorValue1 = MU128 ;
//        Motor0_stcAngleSensor.fAngleSensorValue = Motor0_stcAngleSensor.i32AngleSensorValue;
          
	AngleSensor_SpeedCalculate(&Motor0_stcAngleSensor);
	
	AngleSensor_ElecAngleLinear(&Motor0_stcAngleFactor,&Motor0_stcAngleSensor);
	Motor0_stcRunPar.u8PosCompleteFlag = AngleSensor_Position(&Motor0_stcAngleSensor,&Motor0_stcAngleFactor);

	if(Motor0_stcRunPar.u8ControlDoingFlag == TRUE) 
	{
		Park(&Motor0_stcIab, &Motor0_stcIdq);
		// #if (HARDWARE_BOARD_TEST == FALSE)
		// if((Motor0_stcStartup.u8DisablePwmFlag == 0) && (Motor0_stcStartup.u8IpdDoingFlag == 0))
		// {
		// 	AngleSensor_ElecAngleLinear(&Motor0_stcAngleFactor,&Motor0_stcAngleSensor);
		// 	Motor0_stcRunPar.u8PosCompleteFlag = AngleSensor_Position(&Motor0_stcAngleSensor,&Motor0_stcAngleFactor);
			
		// }
		// #endif

		
		Motor0_ThetaGen();
		Motor0_SpeedHzLpf();

		Motor0_SpdReg();//move the function from 1ms ISR to main loop
		#if(MOTOR0_TYPE == MOTOR_COMPRESSOR) // suggest drive compressor on XMC14
			AverSpd_Calc(&Motor0_stcAverSpd, Motor0_stcPll.i32Q22_Theta);
		#endif
		Motor0_stcSoftTimer.u32Timer0++;
		Motor0_stcSoftTimer.u32Timer0 &= 0x03;
		if(0 == Motor0_stcSoftTimer.u32Timer0) 
		{
			//Protect_LockRotor(Motor0_stcRunPar.i32SpdRpmLpf, Motor0_stcPll.i32Q8_Edf, Motor0_stcPll.i32Q8_Eqf, &Motor0_stcProtectLock);
			Protect_SwOverAverCurrent(Motor0_stcIdq, &Motor0_stcProtectOc);
		} 
		else if(1 == Motor0_stcSoftTimer.u32Timer0) 
		{
			Protect_LosePhase(Motor0_stcIuvw, Motor0_stcIdqRef.i32Q8_Xq, &Motor0_stcProtectLose); 
		} 
		else if(2 == Motor0_stcSoftTimer.u32Timer0) 
		{
			if(Motor0_stcStartup.u8DisablePwmFlag == 0) 
			{
				Protect_SwOverCurrent(Motor0_stcIuvwAbs, &Motor0_stcProtectOc);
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
		if(Motor0_stcStartup.u8IpdDoingFlag == 0)
		{
			Pid_Inc(Motor0_stcIdqRef.i32Q8_Xd - Motor0_stcIdq.i32Q8_Xd, &Motor0_stcPidQ12_IdReg, 12);
			Motor0_stcVdqRef.i32Q8_Xd = Motor0_stcPidQ12_IdReg.i32_Out;
			Pid_Inc(Motor0_stcIdqRef.i32Q8_Xq - Motor0_stcIdq.i32Q8_Xq, &Motor0_stcPidQ12_IqReg, 12);
			Motor0_stcVdqRef.i32Q8_Xq = Motor0_stcPidQ12_IqReg.i32_Out;
			if(Motor0_stcVdqRef.i32Q8_Xq > CV0_stcLimit.i32Q8_VqMax) {
				Motor0_stcVdqRef.i32Q8_Xq = CV0_stcLimit.i32Q8_VqMax;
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
		
		if(Motor0_stcStartup.u8DisablePwmFlag == 0)
		{ 
			Motor0_stcSvmCalc.i32QN_VaIn = Motor0_stcVabRef.i32Q8_Xa;
			Motor0_stcSvmCalc.i32QN_VbIn = Motor0_stcVabRef.i32Q8_Xb;
			Motor0_stcSvmCalc.i32QN_VdcIn = Motor0_stcRunPar.i32Q8_Vbus;
			#if(MOTOR0_MATH_EN == TRUE)
			  Svm_Calc_hwDiv(&Motor0_stcSvmCalc);
			#else
			  Svm_Calc(&Motor0_stcSvmCalc);
			#endif
			Motor0_stcSvmGen.i16Aon = Motor0_stcSvmCalc.u16Uon;
			Motor0_stcSvmGen.i16Bon = Motor0_stcSvmCalc.u16Von;
			Motor0_stcSvmGen.i16Con = Motor0_stcSvmCalc.u16Won;
			Motor0_stcVabReal.i32Q8_Xa = Motor0_stcSvmCalc.i32QN_VaReal;
			Motor0_stcVabReal.i32Q8_Xb = Motor0_stcSvmCalc.i32QN_VbReal;
		    Motor0_stcSvmGen.i8DualShuntEn = Motor0_stcSvmCalc.i8DualShuntEn;
			Motor0_stcSvmGen.i8SectorPre = Motor0_stcSvmGen.i8Sector;
			Motor0_stcSvmGen.i8Sector = Motor0_stcSvmCalc.u16Sector;
			Deadtime_Compensation(&Motor0_stcSvmGen, Motor0_stcIdq.i32Q8_Xq, Motor0_stcIuvw, &Motor0_stcDeadTimeComp);
		   //Deadtime_Compensation2(&Motor0_stcSvmGen, Motor0_stcIdq,  &Motor0_stcDeadTimeComp);

           #if(SHUNT_M0_NUM == 3)
			ADC_M0_Trigger(Motor0_stcSvmGen.i8DualShuntEn, Motor0_stcSvmGen.i8SectorPre);
			#endif
			#if(SHUNT_M0_NUM == 1)
				Motor0_stcSvmGen.i16T1 = Motor0_stcSvmCalc.u16T1;
				Motor0_stcSvmGen.i16T2 = Motor0_stcSvmCalc.u16T2;
				SingleShunt(&Motor0_stcSvmGen);
			#endif
		}
		
		PWM_M0_UpdateCCBuff(&Motor0_stcSvmGen, Motor0_stcRunPar.u8RunDir);

	}
}
