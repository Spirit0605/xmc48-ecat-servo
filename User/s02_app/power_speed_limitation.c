/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: power_speed_limitation.c
 ** Description: 
 ** this file used to implement power speed limitaiton and power-torque-speed limitaion
 ** for fan application, power-speed-torque function is used
 ** for application scenarios that are sensitive to torque and current, power-speed limitation is used
 ** in this file, both up 2 functions are implemented. 
 ** User should only select one type in the dedicated application project
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"
#include "h02_app\power_speed_limitation.h"
#include "h02_app\motor_ctrlInit.h"

/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/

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
// 功率-转速限制控制函数
// 参数：
//  MotorPower      当前电机实际功率 (W)
//  MotorSpdRpm     当前电机实际转速 (RPM)
//  MotorCmdSpdRpm  目标转速命令 (RPM)
//  IqRefMax       参考最大Iq电流限幅
//  pstc           功率-转速限制参数结构体指针
void Motor_PowerSpdLimt(int32_t MotorPower, int32_t MotorSpdRpm, int32_t MotorCmdSpdRpm, int32_t IqRefMax, stc_powerSpdLimit_t* pstc)
{
	// 如果未使能，直接退出
	if(pstc->u8PowerSpdLimitEn == 0) return;
	
	// PI 调节周期控制（按 ms）
	if(++pstc->u8PiRegulateCnt >= pstc->u8PiRegulateCycleMs)
	{
		pstc->u8PiRegulateCnt = 0;
		if(pstc->u8PowerSpdLimitMode == POWER_LIMIT_BY_CURRENT_DOWN)
		{
			// 电流下降模式：用功率差驱动 PI，获得电流上限
			pstc->stcPiPower.i32_OutMax = IqRefMax;
			Pid_Inc(pstc->i32PowerRefMaxW - MotorPower, &pstc->stcPiPower, 15);
			pstc->i32Q8_SpdPiCurrentMax = pstc->stcPiPower.i32_Out;
		}
		else
		{
			// 速度下降模式：用功率差驱动 PI，获得目标速度限制
			pstc->stcPiPower.i32_OutMax = abs(MotorCmdSpdRpm); // MotorCmdSpdRpm is Q0 from caller
			Pid_Inc(pstc->i32PowerRefMaxW - MotorPower, &pstc->stcPiPower, 15);
			// 状态量判断，用于防止抖动：
			if(pstc->stcPiPower.i32_E0 > 0) 
			{
				pstc->u8Mode1TargetSpdLimitFlg = 0; // 不限速
			} 
			else if(pstc->stcPiPower.i32_E0  < -20) 
			{
				pstc->u8Mode1TargetSpdLimitFlg = 1; // 开始限速
			}
			// 输出限速幅值 (Q8 Hz)
			pstc->i32Q8_TargetSpdHz = (pstc->stcPiPower.i32_Out << 8) / 60;
		}
	}

	/* 方向每次调用都同步，不能等待功率PI的低频更新周期。 */
	if(pstc->u8PowerSpdLimitMode == POWER_LIMIT_BY_SPEED_DOWN)
	{
		int32_t target_spd_hz = abs(pstc->i32Q8_TargetSpdHz);
		if(MotorCmdSpdRpm < 0)
			pstc->i32Q8_TargetSpdHz = -target_spd_hz;
		else if(MotorCmdSpdRpm > 0)
			pstc->i32Q8_TargetSpdHz = target_spd_hz;
		else
			pstc->i32Q8_TargetSpdHz = 0;
	}

	// 检测功率过载
	if(MotorPower > pstc->i32PowerRefMaxW + ui_M0_u16PowerOverMaxWt)
	{
		if(++pstc->u32PowerOverCnt >= pstc->u32PowerOverCntMaxMs)
		{
			pstc->u32PowerOverCnt = 0;
			Motor0_stcRunPar.u32ErrorType |= ERROR_POWER_OVER;
			Motor0_stcRunPar.u32ErrorTypeBack = ERROR_POWER_OVER;
		}
	}
	else if(MotorPower < pstc->i32PowerRefMaxW + 10)
	{
		// 过载计数器恢复
		if(pstc->u32PowerOverCnt != 0)
		{
			pstc->u32PowerOverCnt--;
		}
	}
}


// 清除功率故障（仅在电机停止状态时清除）
void Motor_PowerFaultClear(stc_powerSpdLimit_t* pstc)
{
	if(Motor0_stcRunPar.u8Status == MOTOR_STOP) 
	{
		if(Motor0_stcRunPar.u32ErrorType & ERROR_POWER_OVER) 
		{
			if (++pstc->u32PowerOverCnt > pstc->u32PowerFaultClearTime5Ms)
			{
				pstc->u32PowerOverCnt = 0;
				Motor0_stcRunPar.u32ErrorType &= ~ERROR_POWER_OVER;
			}
		}
	}
}
/* [] END OF FILE */
