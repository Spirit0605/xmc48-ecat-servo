/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: limitation.h
 ** Description: voltage and current SVPWM limitation
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef _CV_LIMIT_
#define _CV_LIMIT_

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h01_module\filter.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct
{
	int32_t i32Q8_Vbusf;
	int32_t i32Q8_Vdf;
	int32_t i32Q8_Vqf;
	int32_t i32Q8_Idf;
	int32_t i32Q8_Iqf;
	int32_t i32Q12_VsUseRate;
	int32_t i32Q8_VdUseRate;
	int32_t i32Q8_IsMax;
	int32_t i32Q8_VqMax;
	int32_t i32Q8_IqMax;
	int32_t i32Q8_IsUse;
	int32_t i32Q8_VsUse;

	int32_t i32Q8_VbusMaxLpf;
	stc_dualOneOrderLpf_t stcVbusLpf;
	stc_dualOneOrderLpf_t stcVbusMaxLpf;
	
	stc_oneOrderLpf_t stcVdLpf;
	stc_oneOrderLpf_t stcVqLpf;
	stc_oneOrderLpf_t stcIdLpf;
	stc_oneOrderLpf_t stcIqLpf;
}stc_limit_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern stc_limit_t CV0_stcLimit;

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void CV0_LimitInit(void);
extern void CV0_LimitCtrl(void);

#endif
