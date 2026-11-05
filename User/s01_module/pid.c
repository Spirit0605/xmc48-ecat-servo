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
    int64_t proportional, integral, increment, output;
    const int64_t scale = (int64_t)1 << Qn;
    int64_t outmax_q19, outmin_q19, ioutmax_q19, ioutmin_q19;    

    /* 临时把输出 Q0 限幅升到 Q19，用于本函数比较，不写回结构体 */
    outmax_q19  = (int64_t)pstcPid->i32_OutMax  << 19;
    outmin_q19  = -((int64_t)pstcPid->i32_OutMax  << 19);
    ioutmax_q19 = (int64_t)pstcPid->i32_IOutMax << 19;
    ioutmin_q19 = -((int64_t)pstcPid->i32_IOutMax  << 19);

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
    proportional = (int64_t)pstcPid->i32_E0 * pstcPid->i32QN_Kp / scale;     //得到Q19格式+防溢出
    pstcPid->i32_Pout = proportional > INT32_MAX ? INT32_MAX :
        (proportional < INT32_MIN ? INT32_MIN : (int32_t)proportional);

    // 4. 积分项计算（高精度累加 + 整数提取）
    /* 先扩位再乘加，保留原除法向零取整和积分余数。 */
    integral = (int64_t)pstcPid->i32QN_Iout +
        (int64_t)pstcPid->i32QN_Ki * pstcPid->i32_E0;//上次的积分余数+本次的积分增量
    increment = integral / scale;                    //本次积分整数
    pstcPid->i32QN_Iout = (int32_t)(integral - increment * scale);//本次积分余数
    integral = (int64_t)pstcPid->i32_Iout + increment;            //积分项输出=上次输出+本次积分整数（Q19）

    // 5. 积分限幅（抗积分饱和）
    if (integral > ioutmax_q19)          
    {
        pstcPid->i32_Iout = (int32_t)(ioutmax_q19);
    }
    else if (integral < ioutmin_q19)
    {
        pstcPid->i32_Iout = (int32_t)(ioutmin_q19);
    }
    else
    {
        pstcPid->i32_Iout = (int32_t)integral;
    }

    // 6. 输出累加 = P + I
    output = proportional + pstcPid->i32_Iout;

    // 7. 总输出限幅（保护电机/驱动器）
    if (output > outmax_q19)
    {
        pstcPid->i32_Out = (int32_t)outmax_q19;
    }
    else if (output < outmin_q19)
    {
        pstcPid->i32_Out = (int32_t)outmin_q19;
    }
    else
    {
        pstcPid->i32_Out = (int32_t)output;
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
/* 由下方两个入口指定格式：KiQn等于Qn，或速度环Kp Q15/Ki Q24。 */
static __RAM_FUNC void Pid_IncCalc(int32_t Error, stc_pid_t *pstcPid, uint8_t Qn, uint8_t KiQn)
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
	/* 诊断仍用原Qn；控制累加统一到KiQn，保留高精度积分余数。 */
	accumulator = integral >> (KiQn - Qn);
	pstcPid->i32_Iout = accumulator > INT32_MAX ? INT32_MAX :
	    (accumulator < INT32_MIN ? INT32_MIN : (int32_t)accumulator);

	proportional *= (int64_t)1 << (KiQn - Qn);
	accumulator = (int64_t)pstcPid->i32QN_Iout + proportional + integral;
	increment = accumulator >> KiQn; /* 保留原算术右移及积分余数。 */
	pstcPid->i32QN_Iout = (int32_t)(accumulator - increment * ((int64_t)1 << KiQn));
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

__RAM_FUNC void Pid_Inc(int32_t Error, stc_pid_t *pstcPid, uint8_t Qn)
{
    Pid_IncCalc(Error, pstcPid, Qn, Qn);
}

/* 速度环专用：Kp为Q15，Ki及积分余数为Q24，输出单位保持不变。 */
__RAM_FUNC void Pid_IncKiQ24(int32_t Error, stc_pid_t *pstcPid)
{
    Pid_IncCalc(Error, pstcPid, 15, 24);
}
