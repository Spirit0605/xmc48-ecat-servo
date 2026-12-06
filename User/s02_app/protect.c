/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: protect.c
 ** Description: motor protect function implementation
 **              (1) DC voltage protect, execute in 1ms timer event
 **              (2) software over current protect, execute in 1/4 algorithm pwm cycle
 **              (3) lock/stall/lose step protect, execute in 1/4 algorithm pwm cycle
 **              (4) lose phase protect, execute  in 1/4 algorithm pwm cycle
 **              (5) IPM temperature protect, execute in 5ms timer event
 **              (6) alram led flick control
 **              (7) all error types are auto-cleared in default.
 **              (8) user should configure protect parameters in customer_interface.c file
 **                
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"
#include "h03_user\chip_init.h"
#include "h02_app\protect.h"
#include "h02_app\motor_ctrlInit.h"
#include "h02_app\limitation.h"
#include "h02_app\position_set.h"

uint16_t g_u16FaultRecoveryCnt = 0;  // 故障恢复计数，达到E2-11时上报0xFF03
uint8_t g_u8LoseConfirmCnt = 0;    // 缺相连续确认计数, 发波时清零

static void Protect_CountFaultRecovery(void)
{
    if (g_u16FaultRecoveryCnt < UINT16_MAX)
    {
        ++g_u16FaultRecoveryCnt;
    }
}

/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/
#define LOSE_PHASE_MIN_SPEED_RPM  (30)

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/


/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/
const uint16_t Board_NTC_table[35]=	 // IPM NTC table
{
    638,  774,  923,  1085,  1358, // 0~20
    1568, 1788, 2000,  2208,  2396, // 25~45
    2591, 2731, 2919,  3060,  3174, // 50~70
    3256, 3386, 3479,  3527,  3577, // 75~95
    3680, 3735, 3790,  3790,  3848,  // 100~120
    3900,// >125
};

/* I²t 过载曲线查表: ratio(Q8) → 每ms等效过载时间权重 weight(Q8)
 * weight = Q8(基准时间 / 允许时间), 基准 = 1.0×额定允许时间(208s)
 * 实测(48V): 0.7×连续 / 0.85×=296s / 1.0×=208s / 1.1×=169s / 1.2×=124s
 *            1.5×=76s / 2.0×=15s / 3.0×=1s */
#if (MOTOR_TYPE == MOTOR_TYPE_75NM) /* 75 Nm：倍数使用Q16，保留三位小数的曲线精度。 */
static const int32_t I2tRatioTbl[] = {
    Q16(0.411), Q16(0.567), Q16(0.700), Q16(0.844),
    Q16(1.016), Q16(1.069), Q16(1.200), Q16(1.533)
};
/* 每毫秒累加Q8权重=1200*256/允许秒数；低于首点冷却。 */
static const int32_t I2tWeightTbl[] = {
    0, 256, 819, 2048, 5120, 5585, 10240, 15360
};
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) || \
      (MOTOR_TYPE == MOTOR_TYPE_28NM) || (MOTOR_TYPE == MOTOR_TYPE_45NM)
/* 30 Nm原曲线与Q8倍数；28/45 Nm暂用此曲线，待实测标定。 */
static const int32_t I2tRatioTbl[] = {
    Q8(0.70), Q8(0.85), Q8(1.00), Q8(1.10), Q8(1.20), Q8(1.50), Q8(2.00), Q8(3.00)
};
static const int32_t I2tWeightTbl[] = {
    0, 180, 256, 315, 429, 701, 3550, 53248
};
#endif
#define I2T_TBL_NUM  8

/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/

/**
********************************************************************************
** \brief protect dc voltage.
**        1. function is called in 1ms timer event
**        2. over/under voltage has 2 thold protect: direct report over error and delay detect error
**        3. error will be auto-cleared when dc in safety range and motor in stoped status
**        4. function is enabled after 2 seconds when mcu power on  
**        
** \param [in] u16DCVoltageV: DC real time voltage
** \param [in] pstc: dc protect structure
** \retval	 Motor0_stcRunPar.u32ErrorType
*******************************************************************************/
__RAM_FUNC void Protect_DcVoltage0(uint16_t u16DCVoltageV, stc_ProtectDcVoltage_t* pstc)
{
	/* power on delay a time */
	if(pstc->u16PowerOnDelayMs != 0)
	{
		pstc->u16PowerOnDelayMs--;
		return;
	}
	if(pstc->u8DcEnFlg  == 0) return; // for debug
	
	/* DC bus error check */
	if(pstc->cDCError == FALSE) 
	{
		/* DC emergence protect */
		if(u16DCVoltageV > pstc->u16MaxEmgV)
		{
			pstc->cDCError = TRUE;
			pstc->cDCOver = TRUE;
			pstc->cDCUnder = FALSE;
			pstc->u16Cnt = 0;
			Motor0_stcRunPar.u32ErrorType |= ERROR_DCOVER;
			Motor0_stcRunPar.u32ErrorTypeBack = ERROR_DCOVER;
		}
		else if(u16DCVoltageV < pstc->u16MinEmgV)
		{
			pstc->cDCError = TRUE;
			pstc->cDCOver = FALSE;
			pstc->cDCUnder = TRUE;
			pstc->u16Cnt = 0;
			Motor0_stcRunPar.u32ErrorType |= ERROR_DCUNDER;
			Motor0_stcRunPar.u32ErrorTypeBack = ERROR_DCUNDER;
		}
		else /* DC protect delay a time */
		{
			if(u16DCVoltageV > pstc->u16MaxV) 
			{
				if(++pstc->u16OverCnt > pstc->u16OverMaxTimeMs)
				{
					pstc->u16OverCnt = 0;
					pstc->cDCError = TRUE;
					pstc->cDCOver = TRUE;
					pstc->cDCUnder = FALSE;
					pstc->u16Cnt = 0;
					Motor0_stcRunPar.u32ErrorType |= ERROR_DCOVER;
					Motor0_stcRunPar.u32ErrorTypeBack = ERROR_DCOVER;
				}
			}
			else
			{
				pstc->u16OverCnt = 0;
				if(u16DCVoltageV < pstc->u16MinV) 
				{
					if(++pstc->u16UnderCnt >= pstc->u16UnderMaxTimeMs)
					{
						pstc->u16UnderCnt = 0;
						pstc->cDCError = TRUE;
						pstc->cDCOver = FALSE;
						pstc->cDCUnder = TRUE;
						pstc->u16Cnt = 0;
						Motor0_stcRunPar.u32ErrorType |= ERROR_DCUNDER;
						Motor0_stcRunPar.u32ErrorTypeBack = ERROR_DCUNDER;
					}
				}
				else
				{
					pstc->u16UnderCnt = 0;
				}
			}
		}
	} 
	else 
	{
		/* DC恢复: 电压恢复→解DC锁→停稳→清故障 */
		if(ui_M0_u8FaultClearEn == TRUE && pstc->u8DcLatched == 0)
		{
			if((u16DCVoltageV < pstc->u16MaxV) && (u16DCVoltageV > pstc->u16MinV)) 
			{
				if(++pstc->u16Cnt > pstc->u16ClearErrorTimeMs) 
				{
					/* 步骤①: 电压稳定→先解DC保护 */
					pstc->cDCError = FALSE;
					pstc->cDCOver = FALSE;
					pstc->cDCUnder = FALSE;
					/* 步骤②: 等电机停稳再清总故障 */
					if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
					{
						if(!pstc->cDCError && !pstc->cDCUnder && !pstc->cDCOver)
						{
							pstc->u16Cnt = 0;
							/* 反复故障锁存: 超次后不再自动清除 */
							if(Motor0_stcRunPar.u32ErrorType & ERROR_DCOVER)
								pstc->u8OverRetryCnt++;
							if(Motor0_stcRunPar.u32ErrorType & ERROR_DCUNDER)
								pstc->u8UnderRetryCnt++;
							if(pstc->u8OverRetryCnt >= pstc->u8RetryTimes
							   || pstc->u8UnderRetryCnt >= pstc->u8RetryTimes)
							{
								pstc->u8DcLatched = 1;
								Protect_CountFaultRecovery();
							}
							else
							{
								Motor0_stcRunPar.u32ErrorType &= ~ERROR_DCOVER;
								Motor0_stcRunPar.u32ErrorType &= ~ERROR_DCUNDER;
								Protect_CountFaultRecovery();
							}
						}
					}
				}
			}
			else
			{
				pstc->u16Cnt = 0;
			}
		}
	}
}

/**
********************************************************************************
** \brief software over current protect.
**        1. software over current called every 1/4 algorithm pwm cycle
**        2. current detecting over cycle is configured by variable: ui_M0_u8SwOcPwmCycle
**        3. fault happen times is recorded for restart logical control
**        4. when fault happen, motor stoped and restart once fault cleared
**        
** \param [in] stcIuvw: u,v,w abs current
** \param [in] pstc: software over current structure
** \retval	 Motor0_stcRunPar.u32ErrorType
*******************************************************************************/
__RAM_FUNC void Protect_SwOverCurrent0(stc_uvw_t stcIuvw, stc_ProtectOC_t* pstc)
{
	if ((stcIuvw.i32Q8_Xu > pstc->i32Q8_CurrentMaxA)  \
		|| (stcIuvw.i32Q8_Xv > pstc->i32Q8_CurrentMaxA) \
		|| (stcIuvw.i32Q8_Xw > pstc->i32Q8_CurrentMaxA))
	{
		if(pstc->u8SwOcEnFlg == 1)
		{
			if(++pstc->u8Cnt >= pstc->u8OverPwmCycle)  // continous over current greater than the setting PWM cycle
			{
				pstc->u8Cnt = 0;
				pstc->u8ClearErrorCnt5ms = 0;
				pstc->cSwOver = TRUE;
				Motor0_stcRunPar.u32ErrorType |= ERROR_SWOC;
				Motor0_stcRunPar.u32ErrorTypeBack = ERROR_SWOC;
			}
		}
	}
	else //clear over current counter
	{
		if(pstc->u8Cnt != 0) 
		{
			pstc->u8Cnt--;
		}
	}
}
/**
********************************************************************************
** \brief software over current protect.
**        1. software over current called every 1/4 algorithm pwm cycle
**        2. current detecting over cycle is configured by variable: ui_M0_u8SwOcPwmCycle
**        3. fault happen times is recorded for restart logical control
**        4. when fault happen, motor stoped and restart once fault cleared
**        
** \param [in] stcIuvw: u,v,w abs current
** \param [in] pstc: software over current structure
** \retval	 Motor0_stcRunPar.u32ErrorType
*******************************************************************************/
__RAM_FUNC void Protect_SwOverAverCurrent0(stc_dq_t stc_Idq, stc_ProtectOC_t* pstc)
{
	if(pstc->u8SwOcEnFlg == 0) return;

	if(pstc->u16AverCurrentCnt1 < pstc->u16AverCurrentCntRef1)//cnt 50ms sum RMS current
	{
		pstc->i32AverCurrentSum += CV0_stcLimit.i32Q8_IsUse; // 与PDO 0x6078一致: RMS有效值
		pstc->u16AverCurrentCnt1++;
	}
	else
	{
		pstc->i32AverCurrentArray[pstc->u16AverCurrentCnt2] = pstc->i32AverCurrentSum;//record every 50ms data
		pstc->u16AverCurrentCnt2++;
		pstc->u16AverCurrentCnt1 = 0;
		pstc->i32AverCurrentSum2 += pstc->i32AverCurrentSum;//add the 4*50ms sum current
		pstc->i32AverCurrentSum = 0;
	}
	
	if(pstc->u16AverCurrentCnt2 == pstc->u16AverCurrentCntRef2)//if arrive 200ms
	{
		if(pstc->i32AverCurrentSum2 > pstc->i32AverCurrentSumRef2)//check if over current
		{
			pstc->u8ClearErrorCnt5ms = 0;
			pstc->cSwOver = TRUE;
			Motor0_stcRunPar.u32ErrorType |= ERROR_AVER_SWOC;
			Motor0_stcRunPar.u32ErrorTypeBack = ERROR_AVER_SWOC;
		}
		pstc->u16AverCurrentCnt2 -= 1;
		pstc->i32AverCurrentSum2 -= pstc->i32AverCurrentArray[0];
		for(uint8_t i=0;i<pstc->u16AverCurrentCnt2;i++)//refresh data in array
		{
			pstc->i32AverCurrentArray[i] = pstc->i32AverCurrentArray[i+1];
		}

	}
	
}
/**
********************************************************************************
** \brief over current fault clear function
**        1. clear or disable clear is enabled by variable: ui_M0_u8FaultClearEn
**        2. when oc happen, fault clear rapidly after delay ui_M0_u16RestartTime5Ms
**        3. restart times is set by variable pstc->u8RetryTimes = ui_M0_u8SWHwRetryTimes
**        4. when restart time reach max setting time, wait a more longer period to clear error:
**        u16ClearRetryTime5Ms = ui_M0_u16OcClearRetryTime5Ms. This is used for notice user
**        the fault may caused by hardware board.
**
** \param [in] pstc: software over current structure
** \retval	 Motor0_stcRunPar.u32ErrorType
*******************************************************************************/
void Protect_OverCurrentErrorClear0(stc_ProtectOC_t* pstc)
{
	if(ui_M0_u8FaultClearEn == FALSE) return; //don't clear error

	/* clear over current error and retry times */
	if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
	{
		if((Motor0_stcRunPar.u32ErrorType & ERROR_SWOC) \
			|| (Motor0_stcRunPar.u32ErrorType & ERROR_AVER_SWOC))  // HWOC锁存,不在此自动清除
		{
            pstc->u8ClearRetycnt5ms = 0;
			if(pstc->u8RetryCnt < pstc->u8RetryTimes)
			{
				if(++pstc->u8ClearErrorCnt5ms > pstc->u16ClearErrorTime5Ms)
				{
					pstc->u8ClearErrorCnt5ms = 0;
					pstc->cSwOver = FALSE;
					pstc->cHwOver = FALSE;
					pstc->u8RetryCnt++;
					if(!pstc->cSwOver && !pstc->cHwOver)
					{
						Motor0_stcRunPar.u32ErrorType &= ~ERROR_SWOC;
						Motor0_stcRunPar.u32ErrorType &= ~ERROR_HWOC;
						Motor0_stcRunPar.u32ErrorType &= ~ERROR_AVER_SWOC;
						Protect_CountFaultRecovery();
					}
				}
			}
			else 
			{
				if(++pstc->u8ClearErrorCnt5ms > pstc->u16ClearRetryTime5Ms)
				{
					pstc->u8ClearErrorCnt5ms = 0;
					pstc->u8RetryCnt = 0;
					pstc->cSwOver = FALSE;
					pstc->cHwOver = FALSE;
					if(!pstc->cSwOver && !pstc->cHwOver)
					{
						Motor0_stcRunPar.u32ErrorType &= ~ERROR_SWOC;
						Motor0_stcRunPar.u32ErrorType &= ~ERROR_HWOC;
						Motor0_stcRunPar.u32ErrorType &= ~ERROR_AVER_SWOC;
					}
				}
			}
		}
	}
	else if(Motor0_stcRunPar.u8Status == MOTOR_RUNNING)
	{
		if(pstc->u8RetryCnt != 0)
		{
			if(++pstc->u8ClearRetycnt5ms > (pstc->u16ClearRetryTime5Ms>>1))
			{
				pstc->u8ClearRetycnt5ms = 0;
				pstc->u8RetryCnt--;
			}
		}
	}
		
}

/**
********************************************************************************
** \brief lock rotor protect function
**        1. 2 method used for lock rotor protect: speed min detect and back-emf abnormal detect
**        2. when speed smaller than setting and keep a time, report error
**        3. when back-emf (edf/eqf) abnormal, keep a time and report error
**        4. this function called called every 1/4 algorithm pwm cycle
**
** \param [in] i32SpdInput: actual motor speed, rpm
** \param [in] i32Edf: observer low pass filter Edf
** \param [in] i32Eqf: observer low pass filter Eqf
** \param [in] pstc: lock rotor control structure
** \retval	 Motor0_stcRunPar.u32ErrorType
*******************************************************************************/
__RAM_FUNC void Protect_LockRotor0(int32_t i32SpdInput, int32_t i32Edf, int32_t i32Eqf, stc_ProtectLock_t* pstc)
{
#if 1
    uint32_t chip_id=0;  
    chip_id = (* (uint32_t *) 0x50004000     ) ;//chip_id = SCU_GENERAL->IDCHIP;
    if(MCU_IDCHIP != chip_id) return;
#endif

	if(Motor0_stcRunPar.u8StartupCompleteFlag == 0 || pstc->u8LockEnFlg == 0) return;
	
	#if(MOTOR0_MATH_EN == TRUE)
		__disable_irq();
		XMC_MATH_idivNB(abs(i32Edf<<8), (abs(i32Eqf) + 1));
	#endif
	
	/* 转速绝对值低于门槛时累计堵转时间，正反转采用相同判据。 */
	pstc->i32SpdErrorInter += (abs(i32SpdInput) - pstc->i16SpdMin);
	if(++pstc->u16SpdErrorInterCnt >= pstc->u16SpdErrorInterCntCycle)
	{
		pstc->u16SpdErrorInterCnt = 0;
		if(pstc->i32SpdErrorInter < 0)
		{
			if(++pstc->u16SpdLockCnt >= pstc->u16SpdLockCntMax)
			{
				pstc->u16SpdLockCnt = 0;
				pstc->u8ErrorFlg = 1;
				Motor0_stcRunPar.u32ErrorType |= ERROR_LOCK;
				Motor0_stcRunPar.u32ErrorTypeBack = ERROR_LOCK;
			}
		}
		else
		{
			/* 实际转速恢复到门槛以上即重新计时，堵转必须连续成立。 */
			pstc->u16SpdLockCnt = 0;
		}
		pstc->i32SpdErrorInter = 0;
	}
	
	/* EMF check lose step check */
	#if(MOTOR0_MATH_EN == TRUE)
		int32_t i32_Temp0 = XMC_MATH_DIV_GetSignedDivResult();
		__enable_irq();
	#else
		int32_t i32_Temp0 = (abs(i32Edf<<8))/(abs(i32Eqf) + 1);
	#endif
	#if 0
    pstc->i32EmfErrorInter += (i32_Temp0 - pstc->i32Q8_EmfRatioMax);
    if(i32Eqf < 0)
    {
       pstc->i32EmfErrorEqNegInter ++;
    }
    else
    {
       pstc->i32EmfErrorEqNegInter --;
    }
	if(++pstc->u16EmfErrorInterCnt >= pstc->u16EmfErrorInterCntCycle)
	{
		pstc->u16EmfErrorInterCnt = 0;
		if((pstc->i32EmfErrorInter > 0) || (pstc->i32EmfErrorEqNegInter > 0))
		{
			if(++pstc->u16EmfLockCnt >= pstc->u16EmfLockCntMax)
			{
				pstc->u16EmfLockCnt = 0;
				pstc->u8ErrorFlg = 2;
				Motor0_stcRunPar.u32ErrorType |= ERROR_LOCK;
				Motor0_stcRunPar.u32ErrorTypeBack = ERROR_LOCK;
			}
		}
		else
		{
			if(pstc->u16EmfLockCnt > 0)
			{
				pstc->u16EmfLockCnt--;
			}
		}
		pstc->i32EmfErrorInter = 0;
		pstc->i32EmfErrorEqNegInter = 0;
	}
	#else
	//check Edf/Eqf in regual cycle: if Edf/Eqf > set and matain a time: motor lock rotor
	if(i32_Temp0 > pstc->i32Q8_EmfRatioMax)  // user modify this ratio parameter  stc->i32Q8_EmfRatioMax = Edf/Eqf
	{
		if(++pstc->u16EmfLockCnt > pstc->u16EmfLockCntMax)
		{
			pstc->u16EmfLockCnt = 0;
			pstc->u8ErrorFlg = 2;
			Motor0_stcRunPar.u32ErrorType |= ERROR_LOCK;
			Motor0_stcRunPar.u32ErrorTypeBack = ERROR_LOCK;
		}
	}
	//clear counter in checking cycle
	if(++pstc->u16EmfErrorInterCnt > pstc->u16EmfErrorInterCntCycle)
	{
		pstc->u16EmfErrorInterCnt = 0;
		pstc->u16EmfLockCnt  = 0;
	}
	#endif
}

/**
********************************************************************************
** \brief lock rotor fault clear function
**        1. clear or disable clear is enabled by variable: ui_M0_u8FaultClearEn
**        2. when lock happen, fault clear rapidly after delay ui_M0_u16LockRestartTime5Ms
**        3. restart times is set by variable pstc->u8RetryTimes = ui_M0_u8LockRetryTimes
**        4. when restart time reach max setting time, wait a more longer timer to clear error:
**        u16ClearRetryTime5Ms = ui_M0_u16LockClearRetryTime5Ms. This is used for notice user
**        the fault may caused by hardware board.
**
** \param [in] pstc: lock rotor control structure
** \retval	 Motor0_stcRunPar.u32ErrorType
*******************************************************************************/
void Protect_LockRotorErrorClear0(stc_ProtectLock_t * pstc)
{
	/* HWOC/LOCK 锁存, 仅下电或FaultReset清除, 不做自动恢复 */
#if 0
	if(ui_M0_u8FaultClearEn == FALSE) return; //don't clear error

	/* clear over current error and retry times */
	if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
	{
		if(Motor0_stcRunPar.u32ErrorType & ERROR_LOCK)
		{
            pstc->u8ClearRetycnt5ms = 0;
			if(pstc->u8RetryCnt < pstc->u8RetryTimes)
			{
				if(++pstc->u8ClearErrorCnt5ms > pstc->u16ClearErrorTime5Ms)
				{
					pstc->u8ClearErrorCnt5ms = 0;
					pstc->u8ErrorFlg = 0;
					pstc->u8RetryCnt++;
					Motor0_stcRunPar.u32ErrorType &= ~ERROR_LOCK;
				}
			}
			else 
			{
                /*after retrytimes, stop motor for a period of time, refer to u16ClearRetryTime5Ms*/
                /* u16ClearRetryTime5Ms refer to ui_M0_u16LockClearRetryTime5Ms*/
				if(++pstc->u8ClearErrorCnt5ms > pstc->u16ClearRetryTime5Ms)
				{
					pstc->u8ClearErrorCnt5ms = 0;
					pstc->u8RetryCnt = 0;
					pstc->u8ErrorFlg = 0;
					Motor0_stcRunPar.u32ErrorType &= ~ERROR_LOCK;
				}
			}
		}
	}
	else if(Motor0_stcRunPar.u8Status == MOTOR_RUNNING)
	{
		if(pstc->u8RetryCnt != 0 && Motor0_stcRunPar.u8StartupCompleteFlag)
		{
            /*after running motor for the time of ui_M0_u16LockClearRetryTime5Ms >> 1, u8RetryCnt--*/
            /* it means that motor lock should be detected within time of  "ui_M0_u16LockClearRetryTime5Ms >> 1" , or retry will not be stopped*/
			if(++pstc->u8ClearRetycnt5ms > (pstc->u16ClearRetryTime5Ms>>1))
			{
				pstc->u8ClearRetycnt5ms = 0;
				pstc->u8RetryCnt--;
			}
		}
	}
#endif
}

/**
********************************************************************************
** \brief lose phase protect function
**        1. check I_uv, I_uw, I_vw error to detect lose phase
**        2. when reference current is too small, don't detect lose phase
**        3. function is called every 1/4 algorithm pwm cycle
**
** \param [in] stcIuvw: u,v,w abs current
** \param [in] i32Q8_IqRef: reference q axis current
** \param [in] pstc: lose phase control structure
** \retval	 Motor0_stcRunPar.u32ErrorType
*******************************************************************************/
__RAM_FUNC void Protect_LosePhase0(stc_uvw_t stcIuvw, int32_t i32Q8_IqRef, stc_ProtectLosePhase_t* pstc)//缺相保护函数
{  
	int32_t temp0;   // min
	int32_t temp1;   // mid
	int32_t temp2;   // max
	uint8_t  u8LoseDetected = 0;
  
	if((pstc->u8LoseEnFlg == 0) || (pstc->u8StartFlg == 0)) return;

	if(pstc->u8ErrorFlg == 1) return;
	
	/* 已存在其他故障(堵转/过流等)时抑制缺相, 避免误报 */
	if(Motor0_stcRunPar.u32ErrorType != 0) return;
	
	/* 指令或实际转速不高于30 rpm时跳过，避免极低速测速波动触发检测。 */
	if((abs(Motor0_stcRunPar.i32CmdSpdRpm) <= Q8(LOSE_PHASE_MIN_SPEED_RPM)) ||
	   (abs(Motor0_stcRunPar.i32SpdRpmLpf) <= LOSE_PHASE_MIN_SPEED_RPM))
	{
		pstc->u16DetectCnt = 0;
		pstc->i32AccUVEr = 0;
		pstc->i32AccUWEr = 0;
		pstc->i32AccVWEr = 0;
		pstc->i32AccUAbs = 0;
		pstc->i32AccVAbs = 0;
		pstc->i32AccWAbs = 0;
		pstc->i32IqRefSum = 0;
		g_u8LoseConfirmCnt = 0;
		return;
	}

	/* 位置模式(PP/CSP)下跳过: 定位保持时某相电流自然为零, 堵转保护兜底 */
	if(Motor0_stcPosSet.i32PosCtrlEn == 1)
		return;
	
	if(pstc->u16DelayCnt < pstc->u16DelayTimeMs)
	{
		pstc->u16DelayCnt++;
	}
	else
	{
		pstc->i32AccUVEr += abs(stcIuvw.i32Q8_Xu - stcIuvw.i32Q8_Xv);
		pstc->i32AccUWEr += abs(stcIuvw.i32Q8_Xu - stcIuvw.i32Q8_Xw);
		pstc->i32AccVWEr += abs(stcIuvw.i32Q8_Xv - stcIuvw.i32Q8_Xw);
		pstc->i32AccUAbs += abs(stcIuvw.i32Q8_Xu);
		pstc->i32AccVAbs += abs(stcIuvw.i32Q8_Xv);
		pstc->i32AccWAbs += abs(stcIuvw.i32Q8_Xw);
		pstc->i32IqRefSum += CV0_stcLimit.i32Q8_IsUse;  // 用实际RMS电流, 而非IqRef目标值
		
		if(++pstc->u16DetectCnt >= pstc->u16DetectTime)
		{          
            pstc->i32IqRefAve = pstc->i32IqRefSum>>pstc->u8ShiftBit;
            
            /* 三值排序: temp0=min, temp1=mid, temp2=max */
            if(pstc->i32AccUVEr >  pstc->i32AccUWEr)
            {
               temp0 = pstc->i32AccUWEr;
               temp1 = pstc->i32AccUVEr;
            }
            else
            {
               temp0 = pstc->i32AccUVEr;
               temp1 = pstc->i32AccUWEr; 
            }
            if(pstc->i32AccVWEr <= temp0)
            {
               temp2 = temp1;  temp1 = temp0;  temp0 = pstc->i32AccVWEr;
            }
            else if(pstc->i32AccVWEr <= temp1)
            {
               temp2 = temp1;  temp1 = pstc->i32AccVWEr;
            }
            else
            {
               temp2 = pstc->i32AccVWEr;
            }
            
			/* 低电流跳过: 实际RMS < 检测下限时噪声占比大, 防止误报 */
			{
				if (pstc->i32IqRefAve < (int32_t)pstc->u16DetectLowLimit)
				{
					pstc->u16DetectCnt = 0;
					pstc->i32AccUVEr = 0;
					pstc->i32AccUWEr = 0;
					pstc->i32AccVWEr = 0;
					pstc->i32AccUAbs = 0;
					pstc->i32AccVAbs = 0;
					pstc->i32AccWAbs = 0;
					pstc->i32IqRefSum = 0;
					return;
				}
			}

			u8LoseDetected = 0; // 复位标记

			/* 2-Shunt一相断线: min≈mid 且 max≈2*min (两差相等一差翻倍) */
            if((temp1 - temp0) < temp0 && temp2 > (temp0 << 1) && temp0 > 0)
            {
				u8LoseDetected = 1;
            }
            else if((temp1 - temp0) >= temp0)//极度不平衡时
            {
				u8LoseDetected = 1;
            }
            else
            {
              if(temp1 < pstc->u16DetectUpLimit && temp0 < pstc->u16DetectUpLimit)//线电流差很小但是总电流RMS很大时, 电流未做工，也判定为缺相
                   if(pstc->i32IqRefAve > pstc->u16DetectUpLimit)
						u8LoseDetected = 1;
            }

			/* 连续2窗口确认: T=410ms标记, T=820ms报, 落闸后堵转先触发抑制 */
			if (u8LoseDetected)
			{
				if (++g_u8LoseConfirmCnt >= 3)
				{
					g_u8LoseConfirmCnt = 0;
					pstc->u8ErrorFlg = 1;
					pstc->u8LoseFlgRe = 3;
					pstc->u8ClearErrorCnt5ms = 0;
					Motor0_stcRunPar.u32ErrorType |= ERROR_LOSE;
					Motor0_stcRunPar.u32ErrorTypeBack = ERROR_LOSE;
				}
			}
			else
			{
				g_u8LoseConfirmCnt = 0;
			}

            if(pstc->u8ErrorFlg == 0)
            {
              pstc->u16DetectCnt = 0;
              pstc->i32AccUVEr = 0;
              pstc->i32AccUWEr = 0;
              pstc->i32AccVWEr = 0;
              pstc->i32AccUAbs = 0;
              pstc->i32AccVAbs = 0;
              pstc->i32AccWAbs = 0;
              pstc->i32IqRefSum = 0;
            }
		}
	}
}

/**
********************************************************************************
** \brief lose phase fault clear function
**        1. enbale or disable clear is defined by variable: ui_M0_u8FaultClearEn
**        2. when lose happen, fault clear rapidly after delay ui_M0_u16LoseRestartTime5Ms
**        3. restart times is set by variable pstc->u8RetryTimes = ui_M0_u8LoseRetryTimes
**        4. when restart time reach max setting time, wait a more long time to clear error:
**        u16ClearRetryTime5Ms = ui_M0_u16LoseClearRetryTime5Ms. This is used for notice user
**        the fault may caused by hardware board.
**
** \param [in] pstc: lose phase protect structure
** \retval	 Motor0_stcRunPar.u32ErrorType
*******************************************************************************/
void Protect_LosePhaseErrorClear0(stc_ProtectLosePhase_t* pstc) //5ms timer
{
	// 缺相=硬件故障，锁存，仅Fault Reset或下电清除
#if 0
	if(ui_M0_u8FaultClearEn == FALSE) return; //don't clear error

	/* clear over current error and retry times */
	if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
	{
		if(Motor0_stcRunPar.u32ErrorType & ERROR_LOSE)
		{
            pstc->u8ClearRetycnt5ms = 0; 
			if(pstc->u8RetryCnt < pstc->u8RetryTimes)
			{
				if(++pstc->u8ClearErrorCnt5ms > pstc->u16ClearErrorTime5Ms)
				{
					pstc->u8ClearErrorCnt5ms = 0;
					pstc->u8ErrorFlg = 0;
					pstc->u8RetryCnt++;
					Motor0_stcRunPar.u32ErrorType &= ~ERROR_LOSE;
				}
			}
			else 
			{
				if(++pstc->u8ClearErrorCnt5ms > pstc->u16ClearRetryTime5Ms)
				{
					pstc->u8ClearErrorCnt5ms = 0;
					pstc->u8RetryCnt = 0;
					pstc->u8ErrorFlg = 0;
					Motor0_stcRunPar.u32ErrorType &= ~ERROR_LOSE;
				}
			}
		}
	}
	else if(Motor0_stcRunPar.u8Status == MOTOR_RUNNING)
	{
		if(pstc->u8RetryCnt != 0 && Motor0_stcRunPar.u8StartupCompleteFlag)
		{
			if(++pstc->u8ClearRetycnt5ms > (pstc->u16ClearRetryTime5Ms>>1))
			{
				pstc->u8ClearRetycnt5ms = 0;
				pstc->u8RetryCnt--;
			}
		}
	}
#endif
}

/**
********************************************************************************
** \brief IPM temperature protect: function execute in 50ms timer
**        1. filter IPM NTC AD
**        2. find the dedicate temperature from Board_NTC_table[]
**        3. user should first define the Board_NTC_table[] based on IPM user manual
**        4. temperature is calculated by piecewise linner function 
**        5. protect temperature threshold is defined in customer_interface.c file
**
** \param [in] i32IpmTempAd: input IPM NTC AD
** \param [in] pstc: IPM temperature protect structure
** \retval	 Motor0_stcRunPar.u32ErrorType, IPM temperature: i16Temperature
*******************************************************************************/
/* 电机温度NTC表 */
static const uint16_t Motor_NTC_table[35] =
{ 638,  774,  923,  1085, 1358, // 0~20
  1568, 1788, 2000, 2208, 2396, // 25~45
  2591, 2731, 2919, 3060, 3174, // 50~70
  3256, 3386, 3479, 3527, 3577, // 75~95
  3680, 3735, 3790, 3790, 3848, // 100~120
  3900};// >125

void Protect_MotorTemperature0(int16_t i32MotorTempAd, stc_ProtectIpm_t* pstc)
{
    if(i32MotorTempAd == 0 || i32MotorTempAd > 4080) return;  // 短路/开路跳过
	if(pstc->i32TempAdLpf == 0)
		pstc->i32TempAdLpf = i32MotorTempAd;
    
	Filter_OneOderLpf(i32MotorTempAd, &pstc->i32TempAdLpf, &pstc->stcTempAdLpfPar);
    
	uint8_t i;
	for(i=0; i<= 25;)
	{
		if(pstc->i32TempAdLpf > Motor_NTC_table[i]) i++;
		else break;
	}
	if(i == 0 || i == 25)
		pstc->i16Temperature = i*5;
	else
		pstc->i16Temperature = (i*5)-(((pstc->i32TempAdLpf-Motor_NTC_table[i])*5)/(Motor_NTC_table[i-1]-Motor_NTC_table[i]));
    
	if(pstc->u8En == 0)
	{
		/* 保护关闭时清除残留故障位, 否则0x603F一直锁存0x4210 */
		Motor0_stcRunPar.u32ErrorType &= ~ERROR_MOTORTEMP_OVER;
		return;
	}
    
	if(pstc->i16Temperature >= pstc->i16MaxTemperature)
	{
		pstc->cTempOver = 1;
		Motor0_stcRunPar.u32ErrorType |= ERROR_MOTORTEMP_OVER;
		Motor0_stcRunPar.u32ErrorTypeBack = ERROR_MOTORTEMP_OVER;
	}
	else if(pstc->i16Temperature <= pstc->i16RecoverTemperature)
	{
		pstc->cTempOver = 0;
		Motor0_stcRunPar.u32ErrorType &= ~ERROR_MOTORTEMP_OVER;
	}
}

void Protect_IpmTemperature0(int16_t i32IpmTempAd, stc_ProtectIpm_t* pstc)
{
    if(i32IpmTempAd == 0) return;
	
	if(pstc->i32TempAdLpf == 0)
	{
		pstc->i32TempAdLpf = i32IpmTempAd;
	}
	Filter_OneOderLpf(i32IpmTempAd, &pstc->i32TempAdLpf,&pstc->stcTempAdLpfPar);

	/** find the temperature by searching ntc table */
	uint8_t i;
	for(i=0; i<= 25;)
	{
		if(pstc->i32TempAdLpf > Board_NTC_table[i]) i++;
		else break;
	}
	if(i == 0 || i == 25)
	{
		pstc->i16Temperature = i*5;
	}
	else
	{
		pstc->i16Temperature = (i*5)-(((pstc->i32TempAdLpf-Board_NTC_table[i])*5)/(Board_NTC_table[i-1]-Board_NTC_table[i]));
		//pstc->i16Temperature = pstc->i16Temperature;
	}

	/* 保护未使能时: 恢复满额电流, 不降额也不报故障 */
	if(pstc->u8En == 0)
	{
		pstc->i16DerateFactorQ8 = Q8(1.0f);
		return;
	}

	/* ====== 温度降额: 线性降低 Iq 电流限幅 ====== */
	{
		int32_t derateQ8;
		int16_t temp = pstc->i16Temperature;

		if (temp <= pstc->i16DerateStartTemp)
		{
			/* 温度正常, 不降额 */
			derateQ8 = Q8(1.0f);
		}
		else if (temp < pstc->i16DerateEndTemp)
		{
			/* 线性降额: 100% → DerateMinPercent */
			int32_t range   = (int32_t)(pstc->i16DerateEndTemp - pstc->i16DerateStartTemp);
			int32_t offset  = (int32_t)(temp - pstc->i16DerateStartTemp);
			int32_t percentQ8 = Q8(1.0f)
				- ((Q8(1.0f) - Q8(pstc->u8DerateMinPercent / 100.0f)) * offset) / range;
			derateQ8 = percentQ8;
		}
		else
		{
			/* 温度 >= 终止温度, 降到最低百分比 */
			derateQ8 = Q8(pstc->u8DerateMinPercent / 100.0f);
		}

		/* 限幅: 不低于最低百分比, 不超过 100% */
		if (derateQ8 > Q8(1.0f))  derateQ8 = Q8(1.0f);
		if (derateQ8 < Q8(pstc->u8DerateMinPercent / 100.0f))
			derateQ8 = Q8(pstc->u8DerateMinPercent / 100.0f);

		pstc->i16DerateFactorQ8 = (int16_t)derateQ8;
	}

	/* ====== 过温警告: ≥WarnTemp 但不触发故障 ====== */
	if(pstc->i16Temperature >= pstc->i16WarnTemperature)
	{
		pstc->cTempWarn = 1;
	}
	else
	{
		pstc->cTempWarn = 0;
	}

	/* ====== 过温故障判断 ====== */
	if(pstc->i16Temperature > pstc->i16MaxTemperature) 
	{
		pstc->cTempOver = 1;
		Motor0_stcRunPar.u32ErrorType |= ERROR_IPM_TEMP_OVER;
		Motor0_stcRunPar.u32ErrorTypeBack = ERROR_IPM_TEMP_OVER;
	}
	else
	{
		if(pstc->cTempOver == 1)
		{
			if(pstc->i16Temperature < pstc->i16RecoverTemperature)
			{
				pstc->cTempOver = 0;
				Motor0_stcRunPar.u32ErrorType &= ~ERROR_IPM_TEMP_OVER;
				Protect_CountFaultRecovery();
			}
		}
	}
}

/**
********************************************************************************
** \brief led flick control based on motor type. Function execute in 5ms timer
**        1. when no error: led turn off in 200ms and then keep 2800ms on...
**        2. when error happen: led flick in 500ms cycle and then keep 2 seconds turn on
**        3. when class B error happen, after flick cycle compelted, MCU reset
**
** \param [in] pstc: led control structure
** \param [in] pstc: error type
** \retval	 Motor0_stcRunPar.u32ErrorType, led flick
*******************************************************************************/
void LedAlarmFlickControl0(stc_ledstate_t* pstc)
{
	if(Motor0_stcRunPar.u32ErrorType == 0) 
	{
		/* no fault led flick: 200ms led on in 3000 ms period to indicate MCU normal */
		pstc->u16BaseCnt++;
		if(pstc->u16BaseCnt < (1000/5))   
		{ 
			LED_Status_ON();
		} 
		else 
		{
			LED_Status_OFF();
		}
		if(pstc->u16BaseCnt >= (2000/5))
		{
			pstc->u16BaseCnt = 0;
		}
	} 
	else 
	{
		/* get led flick times based on error type */
		uint8_t LedFlick = 0;
		if(Motor0_stcRunPar.u32ErrorType & ERROR_LOCK) {
			LedFlick = ERROR_LOCK_FLICK;
		} 
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_LOSE) {
			LedFlick = ERROR_LOSE_FLICK;
		} 
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_SWOC) {
			LedFlick = ERROR_SWOC_FLICK;
		} 
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_HWOC) {
			LedFlick = ERROR_HWOC_FLICK;
		}
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_ADOFFSET) {
			LedFlick = ERROR_ADOFFSET_FLICK;
		} 
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_DCOVER) {
			LedFlick = ERROR_DCOVER_FLICK;
		}
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_DCUNDER) {
			LedFlick = ERROR_DCUNDER_FLICK;
		}
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_IPM_TEMP_OVER) {
			LedFlick = ERROR_IPM_TEMP_OVER_FLICK;
		}
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_COM_LOSE) {
			LedFlick = ERROR_COM_LOSE_FLICK;
		}
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_POWER_OVER) {
			LedFlick = ERROR_POWER_OVER_FLICK;
		}
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_MOTORTEMP_OVER) {
			LedFlick = ERROR_MOTORTEMP_OVER_FLICK;
		}
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_VAC_UNDER) {
			LedFlick = ERROR_VAC_UNDER_FLICK;
		}
		else if(Motor0_stcRunPar.u32ErrorType & ERROR_CLASSB_ERROR) {
			LedFlick = ERROR_CLASSB_ERROR_FLICK;
		}

		/* control led flick to notice error type */
		pstc->u16TwinkleTimes = LedFlick<<1;
		pstc->u16BaseCnt ++;
		if(pstc->u16BaseCnt >= pstc->u16BaseCycleTime) 
		{
			pstc->u16BaseCnt = 0;
			pstc->u16TwinkleCnt ++;
			if(pstc->u16TwinkleCnt < pstc->u16TwinkleTimes) 
			{
				pstc->u8LedState++;
				pstc->u8LedState = (pstc->u8LedState & 1);
			} 
			else if (pstc->u16TwinkleCnt < (pstc->u16TwinkleTimes + 4)) 
			{
				pstc->u8LedState = 1;
				if((Motor0_stcRunPar.u32ErrorType & ERROR_CLASSB_ERROR) != 0)
				{
					MCU_Reset();
				}
			} 
			else 
			{
				pstc->u16TwinkleCnt = 0;
				pstc->u8LedState = 1;
				pstc->u16BaseCnt = 0;
			}
		}
		if(pstc->u8LedState == 1)
		{
			LED_Status_ON();
		}
		else
		{
			LED_Status_OFF();
		}
	}
}

/*******************************************************************************
 * I²t overload protection
 * 按电机类型查实测负载曲线，累积热量；不是单一平方律。
 * 每1ms调用；从零累积起算各档时间，已有热量时提前触发。
 * 75 Nm在≤0.411倍冷却；30 Nm保留≤0.5倍冷却、0.5～0.7倍保持。
 ******************************************************************************/
void Protect_Overload0(int32_t i32Q8_Iq, stc_ProtectOverload_t* pstc)
{
    if (pstc->u8EnFlg == 0 || pstc->i32RatedIqQ8 <= 0) return;

    int32_t i32IqAbs = (i32Q8_Iq >= 0) ? i32Q8_Iq : -i32Q8_Iq;

    /* 电流折算负载倍数：75 Nm用Q16，30 Nm保留Q8。 */
#if (MOTOR_TYPE == MOTOR_TYPE_75NM)
    int64_t ratio = ((int64_t)i32IqAbs << 16) / pstc->i32RatedIqQ8;
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) || \
      (MOTOR_TYPE == MOTOR_TYPE_28NM) || (MOTOR_TYPE == MOTOR_TYPE_45NM)
    int64_t ratio = ((int64_t)i32IqAbs << 8) / pstc->i32RatedIqQ8;
#endif

    /* 首点以下不加热；点间按加热速率插值，末点以上保持最快速率。 */
    int32_t weight = 0;
    if (ratio > I2tRatioTbl[0])
    {
        if (ratio >= I2tRatioTbl[I2T_TBL_NUM - 1])
        {
            weight = I2tWeightTbl[I2T_TBL_NUM - 1];
        }
        else
        {
            int32_t i;
            for (i = 0; i < I2T_TBL_NUM - 1; i++)
            {
                if (ratio >= I2tRatioTbl[i] && ratio <= I2tRatioTbl[i + 1])
                {
                    int32_t i32RSpan = I2tRatioTbl[i + 1] - I2tRatioTbl[i];
                    int32_t i32WSpan = I2tWeightTbl[i + 1] - I2tWeightTbl[i];
                    weight = I2tWeightTbl[i]
                           + (int32_t)(((int64_t)(ratio - I2tRatioTbl[i]) * i32WSpan) / i32RSpan);
                    break;
                }
            }
        }
    }

    if (weight > 0)
    {
        /* 过载: 按权重累积等效时间 */
        /* 75 Nm持续饱和时不让累计量溢出；保留原判故的严格大于条件。 */
#if (MOTOR_TYPE == MOTOR_TYPE_75NM)
        int64_t accumulated = (int64_t)pstc->i32Accum + weight;
        pstc->i32Accum = (accumulated > pstc->i32TripThreshold) ?
                         pstc->i32TripThreshold + 1 : (int32_t)accumulated;
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) || \
      (MOTOR_TYPE == MOTOR_TYPE_28NM) || (MOTOR_TYPE == MOTOR_TYPE_45NM)
        pstc->i32Accum += weight;
#endif
    }
    else
    {
        /* 冷却门槛按电机类型区分，沿用配置的冷却时间。 */
#if (MOTOR_TYPE == MOTOR_TYPE_75NM)
        if (ratio <= I2tRatioTbl[0]) /* 75 Nm：≤0.411倍衰减热累积。 */
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM) || \
      (MOTOR_TYPE == MOTOR_TYPE_28NM) || (MOTOR_TYPE == MOTOR_TYPE_45NM)
        if (i32IqAbs <= (pstc->i32RatedIqQ8 >> 1))  /* 30 Nm：≤0.5倍冷却。 */
#endif
        {
            if (pstc->i32Accum > 0)
            {
                pstc->i32Accum -= pstc->i32CoolDownRate;
                if (pstc->i32Accum < 0) pstc->i32Accum = 0;
            }
        }
    }

    /* 判故 */
    if (pstc->i32Accum > pstc->i32TripThreshold)
    {
        pstc->u8ErrorFlg = 1;
        Motor0_stcRunPar.u32ErrorType |= ERROR_OVERLOAD;
        Motor0_stcRunPar.u32ErrorTypeBack = ERROR_OVERLOAD;
    }
    /* 自动恢复: 冷却到阈值30%以下且电流低于额定时, 清除故障 */
    else if (pstc->u8ErrorFlg == 1
             && pstc->i32Accum < (pstc->i32TripThreshold * 3 / 10)
             && i32IqAbs < pstc->i32RatedIqQ8)
    {
        pstc->u8ErrorFlg = 0;
        Motor0_stcRunPar.u32ErrorType &= ~ERROR_OVERLOAD;
    }
}

