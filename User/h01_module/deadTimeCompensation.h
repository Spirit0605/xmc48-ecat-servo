/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: deadTimeCompensation.h
 ** Description: pwm dead time compensation function declaration
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __DTCOMP_H__
#define __DTCOMP_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"
#include "h01_module\svpwm.h"
#include "h01_module\filter.h"
#include "h01_module\coordinate_transform.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct {
	uint8_t u8ShuntNumber;
	uint8_t u8CompTimeRiseTs;
	uint16_t u16PwmDeadTime;
	int32_t i32Q8_CurrentRatio;
	int32_t i32Q8_DtMaxRatio;
	int32_t i32Q8_DtMinRatio;
	int32_t i32Q15_DtLpfKts;
	int32_t i32Q12_DtInitLpf;
	int32_t i32Q12_DtMaxLpf;
	int32_t i32Q12_DtMinLpf;
}stc_DtComp_cfg_t;

typedef struct {
	char     cEnFlag;
	uint16_t u16CompTime;
	uint16_t u16CompTimeTemp;
	uint8_t	 u8MaxDeadtime;
	uint8_t	 u8MinDeadtime;
	uint8_t  u8CompRiseTs;
	uint8_t  u8CompRiseTsCnt;
	int32_t  i32Q8_CompCurrentRatio;
	
	int32_t  i32Q15_DtLpfKts;
	int32_t  i32Q12_DtMaxLpf;
	int32_t  i32Q12_DtMinLpf;
	int32_t  i32Q8_IqLpf;
	stc_oneOrderLpf_t stcIqCurrentLpf;

	stc_oneOrderLpf_t stcIdCurrentLpf;
	stc_dq_t  stc2rCurrent;
	stc_ab_t  stc2sCurrent;
	stc_uvw_t stc3sCurrent;
} stc_DtComp_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Deadtime_Init(stc_DtComp_cfg_t cfg, stc_DtComp_t *obj);
extern __RAM_FUNC void Deadtime_Compensation(stc_svm_gen_t *pstcSvpwm, int32_t i32Q8_Iq, stc_uvw_t stcIuvw, stc_DtComp_t *pstcDT);
extern void Deadtime_CurrentFilterSet(int32_t i32Q8_TargetSpeedHz, stc_DtComp_t *pstcDT);
extern __RAM_FUNC void Deadtime_Compensation2(stc_svm_gen_t *pstcSvpwm, stc_dq_t pstcDQcurrent, stc_DtComp_t *pstcDT);

#endif


