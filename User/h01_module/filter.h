/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: filter.c\h
 ** Description: one order low pass filter function declaration
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __FILTER_H__
#define __FILTER_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include <stdint.h>
#include "define.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct
{
    int32_t i32Q12_LPFK;
    int32_t i32Q20_LowBits;
}stc_oneOrderLpf_t;

typedef struct
{
    int32_t UP_Q12_LPFK;
    int32_t DO_Q12_LPFK;
    int32_t Q20_LowBits;
} stc_dualOneOrderLpf_t;

typedef struct 
{
	int32_t i32Q8_X1; 
    int32_t i32Q12_LPFK;
    int32_t i32Q20_LowBits;
}stc_oneOrderBilinearLpf_t;

typedef struct 
{
    stc_oneOrderBilinearLpf_t stc_LPF;
    int32_t i32Q8_LpfY;
}stc_oneOrderBilinearHpf_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/

/**
********************************************************************************
** \brief one order low pass filter
**        cut off frequency parameter: stc_oneOrderLpf_t.i32Q12_LPFK = 2*pi*fc/Ts
** \param [in] i32Input: the input source value
** \param [in] *pstcLpfPar: the filter parameter
** \param [Out] *pi32Output: the filtered value
** \retval	 none
*******************************************************************************/
static inline void Filter_OneOderLpf(int32_t i32Input, int32_t *pi32Output, stc_oneOrderLpf_t *pstcLpfPar)
{
    int32_t  i32Temp0;
    int32_t  i32Temp1;

    i32Temp0 = *pi32Output;
    i32Temp1 = i32Input - i32Temp0;
    i32Temp1 = i32Temp1 * pstcLpfPar->i32Q12_LPFK;
    pstcLpfPar->i32Q20_LowBits += i32Temp1;
    i32Temp1 = pstcLpfPar->i32Q20_LowBits>>12;
    pstcLpfPar->i32Q20_LowBits -= i32Temp1<<12;
    *pi32Output = i32Temp0 + i32Temp1;
}

/**
********************************************************************************
** \brief one order dual direction low pass filter
**        upper cut off frequency parameter: stc_oneOrderLpf_t.UP_Q12_LPFK = 2*pi*fup/Ts
**        lower cut off frequency parameter: stc_oneOrderLpf_t.DO_Q12_LPFK = 2*pi*fdn/Ts

** \param [in] i32Input: the input source value
** \param [in] *pstcLpfPar: the filter parameter
** \param [Out] *pi32Output: the filtered value
** \retval	 none
*******************************************************************************/
static inline void Filter_DualOneOderLpf(int32_t i32Input, int32_t *Output, stc_dualOneOrderLpf_t *pstcLpfPar)
{
    int32_t sltmp0;
    int32_t sltmp1;

    sltmp0 = *Output;
    sltmp1 = i32Input - sltmp0;
    if(0 < sltmp1) 
	{
		sltmp1 = sltmp1 * pstcLpfPar->UP_Q12_LPFK;
    } 
	else 
	{
		sltmp1 = sltmp1 * pstcLpfPar->DO_Q12_LPFK;
    }
    pstcLpfPar->Q20_LowBits += sltmp1;
    sltmp1 = pstcLpfPar->Q20_LowBits>>12;
    pstcLpfPar->Q20_LowBits -= sltmp1<<12;
    *Output = sltmp0 + sltmp1;
}

extern void Filter_InitOneOrderLpf_Bilinear(int32_t i32Fc, int32_t i32Fs, stc_oneOrderBilinearLpf_t *pstcLpfPar);

extern void Filter_OneOrderLpf_Bilinear(int32_t i32Input, int32_t *pi32Output,stc_oneOrderBilinearLpf_t *pstcLpfPar);

extern void Filter_InitOneOrderHpf_Bilinear(int32_t i32Fc, int32_t i32Fs, stc_oneOrderBilinearHpf_t *pstcHpfPar);

extern void Filter_OneOrderHpf_Bilinear(int32_t i32Input, int32_t *pi32Output,stc_oneOrderBilinearHpf_t *pstcHpfPar);

#endif

