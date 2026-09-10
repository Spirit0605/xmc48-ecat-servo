/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: pid.c
 ** Description: Positional and incremental PID function
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h01_module\pid.h"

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

/**
 ******************************************************************************
 ** \brief Positional PI regulator
 **
 ** \param [in] Error: PI input error: reference - feedback 
 ** \param [in] *pstcPid: PI regulator structure
 ** \param [Qn] Qn: Kp, Ki Q format 
 ** \retval   *pstcPid.i32_Out
 ******************************************************************************/
__RAM_FUNC void Pid_Pos(int32_t Error, stc_pid_t *pstcPid, uint8_t Qn)
{
 int32_t i32_Temp;

    // 1. 保存当前误差
    pstcPid->i32_E0 = Error;

    // 2. 误差限幅（防止积分过大）
    if (pstcPid->i32_E0 > pstcPid->i32_E0Max)
    {
        pstcPid->i32_E0 = pstcPid->i32_E0Max;
    }
    else if (pstcPid->i32_E0 < pstcPid->i32_E0Min)
    {
        pstcPid->i32_E0 = pstcPid->i32_E0Min;
    }

    // 3. 比例项计算 P = Kp * Error / 32768 (Q15)
    pstcPid->i32_Pout = (int32_t)(((int64_t)pstcPid->i32_E0 * pstcPid->i32QN_Kp) / 32768);

    // 4. 积分项计算（高精度累加 + 整数提取）
    pstcPid->i32QN_Iout += (pstcPid->i32QN_Ki * pstcPid->i32_E0);
    i32_Temp = pstcPid->i32QN_Iout / 32768;
    pstcPid->i32QN_Iout -= (i32_Temp * 32768);
    pstcPid->i32_Iout += i32_Temp;

    // 5. 积分限幅（抗积分饱和）
    if (pstcPid->i32_Iout > pstcPid->i32_IOutMax)
    {
        pstcPid->i32_Iout = pstcPid->i32_IOutMax;
    }
    else if (pstcPid->i32_Iout < pstcPid->i32_IOutMin)
    {
        pstcPid->i32_Iout = pstcPid->i32_IOutMin;
    }

    // 6. 输出累加 = P + I
    pstcPid->i32_Out = pstcPid->i32_Pout + pstcPid->i32_Iout;

    // 7. 总输出限幅（保护电机/驱动器）
    if (pstcPid->i32_Out > pstcPid->i32_OutMax)
    {
        pstcPid->i32_Out = pstcPid->i32_OutMax;
    }
    else if (pstcPid->i32_Out < pstcPid->i32_OutMin)
    {
        pstcPid->i32_Out = pstcPid->i32_OutMin;
    }

    // 8. 保存上一时刻误差（为D项预留）
    pstcPid->i32_E1 = pstcPid->i32_E0;
}

/**
 ******************************************************************************
 ** \brief incremental PI regulator
 **
 ** \param [in] Error: PI input error: reference - feedback 
 ** \param [in] *pstcPid: PI regulator structure
 ** \param [Qn] Qn: Kp, Ki Q format 
 ** \retval   *pstcPid.i32_Out
 ******************************************************************************/
__RAM_FUNC void Pid_Inc(int32_t Error, stc_pid_t *pstcPid, uint8_t Qn)
{

	int64_t proportional, integral;
	int64_t accumulator, increment;

	pstcPid->i32_E0 = Error;
	if(pstcPid->i32_E0 > pstcPid->i32_E0Max)
	{
		pstcPid->i32_E0 = pstcPid->i32_E0Max;
	}
	else if(pstcPid->i32_E0 < pstcPid->i32_E0Min)
	{
		pstcPid->i32_E0 = pstcPid->i32_E0Min;
	}
	/* 先扩位再相减、相乘；控制计算不能经过32位诊断字段。 */
	proportional = ((int64_t)pstcPid->i32_E0 - pstcPid->i32_E1) * pstcPid->i32QN_Kp;
	integral = (int64_t)pstcPid->i32_E0 * pstcPid->i32QN_Ki;
	/* 仅诊断显示限于32位，未溢出时与原值一致。 */
	pstcPid->i32_Pout = proportional > INT32_MAX ? INT32_MAX :
	    (proportional < INT32_MIN ? INT32_MIN : (int32_t)proportional);
	pstcPid->i32_Iout = integral > INT32_MAX ? INT32_MAX :
	    (integral < INT32_MIN ? INT32_MIN : (int32_t)integral);

	accumulator = (int64_t)pstcPid->i32QN_Iout + proportional + integral;
	increment = accumulator >> Qn; /* 保留原算术右移及积分余数。 */
	pstcPid->i32QN_Iout = (int32_t)(accumulator - increment * ((int64_t)1 << Qn));
	accumulator = (int64_t)pstcPid->i32_OutPre + increment;
	if(accumulator > pstcPid->i32_OutMax)
	{
		pstcPid->i32_Out = pstcPid->i32_OutMax;
		pstcPid->i32QN_Iout = 0;
	}
	else if(accumulator < pstcPid->i32_OutMin)
	{
		pstcPid->i32_Out = pstcPid->i32_OutMin;
		pstcPid->i32QN_Iout = 0;
	}
	else
	{
		pstcPid->i32_Out = (int32_t)accumulator;
	}
	pstcPid->i32_OutPre = pstcPid->i32_Out;
	pstcPid->i32_E1 = pstcPid->i32_E0;
}
