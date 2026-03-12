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
	
	pstcPid->i32_E0 = Error;
	pstcPid->i32_Pout = (pstcPid->i32_E0 * pstcPid->i32QN_Kp)/32768;//>> Qn; 
	if(pstcPid->i32_E0 > pstcPid->i32_E0Max)
	{
		pstcPid->i32_E0 = pstcPid->i32_E0Max;
	}
	else if(pstcPid->i32_E0 < pstcPid->i32_E0Min)
	{
		pstcPid->i32_E0 = pstcPid->i32_E0Min;
	}
	pstcPid->i32QN_Iout += (pstcPid->i32QN_Ki * pstcPid->i32_E0);
	i32_Temp = pstcPid->i32QN_Iout/32768; //>> Qn;
	pstcPid->i32QN_Iout -= (i32_Temp*32768);// << Qn);
	pstcPid->i32_Iout += i32_Temp;
	if(pstcPid->i32_Iout > pstcPid->i32_IOutMax)
	{
		pstcPid->i32_Iout = pstcPid->i32_IOutMax;
	}
	if(pstcPid->i32_Iout < pstcPid->i32_IOutMin)
	{
		pstcPid->i32_Iout = pstcPid->i32_IOutMin;
	}
	pstcPid->i32_Out = pstcPid->i32_Pout + pstcPid->i32_Iout;
	if(pstcPid->i32_Out > pstcPid->i32_OutMax)
	{
		pstcPid->i32_Out = pstcPid->i32_OutMax;
	}
	if(pstcPid->i32_Out < pstcPid->i32_OutMin)
	{
		pstcPid->i32_Out = pstcPid->i32_OutMin;
	}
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

	int32_t i32_Temp;

	pstcPid->i32_E0 = Error;
	pstcPid->i32_Pout = (pstcPid->i32_E0 - pstcPid->i32_E1) * pstcPid->i32QN_Kp;
	if(pstcPid->i32_E0 > pstcPid->i32_E0Max)
	{
		pstcPid->i32_E0 = pstcPid->i32_E0Max;
	}
	else if(pstcPid->i32_E0 < pstcPid->i32_E0Min)
	{
		pstcPid->i32_E0 = pstcPid->i32_E0Min;
	}
	pstcPid->i32_Iout = pstcPid->i32_E0 *pstcPid->i32QN_Ki;
	pstcPid->i32QN_Iout +=(pstcPid->i32_Pout + pstcPid->i32_Iout);
	i32_Temp = pstcPid->i32QN_Iout >> Qn;
	pstcPid->i32QN_Iout -= (i32_Temp << Qn);
	pstcPid->i32_Out = pstcPid->i32_OutPre + i32_Temp;
	if(pstcPid->i32_Out > pstcPid->i32_OutMax)
	{
		pstcPid->i32_Out = pstcPid->i32_OutMax;
	}
	else if(pstcPid->i32_Out < pstcPid->i32_OutMin)
	{
		pstcPid->i32_Out = pstcPid->i32_OutMin;
	}
	pstcPid->i32_OutPre = pstcPid->i32_Out;
	pstcPid->i32_E1 = pstcPid->i32_E0;
}
