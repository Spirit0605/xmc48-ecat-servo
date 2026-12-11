/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: filter.c
 ** Description:
 ** 1. one order lpf
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h01_module\filter.h"
#include "h01_module\math.h"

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
void Filter_OneOrderLpf_Bilinear(int32_t i32Input, int32_t *pi32Output, stc_oneOrderBilinearLpf_t *pstcLpfPar)
{
    int32_t  i32Temp0;
    int32_t  i32Temp1;

    i32Temp0  = *pi32Output;
    i32Temp1  = i32Input + pstcLpfPar->i32Q8_X1 - ((i32Temp0 << 1) + \
                                            (pstcLpfPar->i32Q20_LowBits >> 11));  
    i32Temp1  = i32Temp1 * pstcLpfPar->i32Q12_LPFK; 
    pstcLpfPar->i32Q20_LowBits += i32Temp1;
    i32Temp1 = pstcLpfPar->i32Q20_LowBits>>12;
    pstcLpfPar->i32Q20_LowBits -= i32Temp1<<12;
    *pi32Output = i32Temp0 + i32Temp1;
    pstcLpfPar->i32Q8_X1 = i32Input;  
}

void Filter_InitOneOrderLpf_Bilinear(int32_t i32Fc, int32_t i32Fs, stc_oneOrderBilinearLpf_t *pstcLpfPar)
{
    float f32gama;
    int32_t i32SinValue;
    int32_t i32CosValue;
    if ((i32Fc > 0)&&((2*i32Fc) < i32Fs))
    {
		f32gama = ((float)(i32Fc))/((float)(i32Fs));
        i32SinValue = Math_Sin((int32_t)(f32gama *(0x3FFFFF>>12)));
        i32CosValue = Math_Cos((int32_t)(f32gama *(0x3FFFFF>>12)));
        pstcLpfPar->i32Q12_LPFK = Q12((float)i32SinValue/(float)(Q12(1.0)+i32SinValue+i32CosValue));
		pstcLpfPar->i32Q20_LowBits = 0;
		pstcLpfPar->i32Q8_X1 = 0;
   }
}

void Filter_OneOrderHpf_Bilinear(int32_t i32Input, int32_t *pi32Output, stc_oneOrderBilinearHpf_t *pstcHpfPar)
{
    Filter_OneOrderLpf_Bilinear(i32Input,&(pstcHpfPar->i32Q8_LpfY),&(pstcHpfPar->stc_LPF));
    *pi32Output = i32Input - pstcHpfPar->i32Q8_LpfY;
}

void Filter_InitOneOrderHpf_Bilinear(int32_t i32Fc, int32_t i32Fs, stc_oneOrderBilinearHpf_t *pstcHpfPar)
{
    float f32gama;
    int32_t i32SinValue;
    int32_t i32CosValue;
    if ((i32Fc > 0)&&((2*i32Fc) < i32Fs))
    {
		f32gama = ((float)(i32Fc))/((float)(i32Fs));
        i32SinValue = Math_Sin((int32_t)(f32gama *(0x3FFFFF>>12)));
        i32CosValue = Math_Cos((int32_t)(f32gama *(0x3FFFFF>>12)));
		pstcHpfPar->stc_LPF.i32Q12_LPFK = Q12((float)i32SinValue/(float)(Q12(1.0)+i32SinValue+i32CosValue));
		pstcHpfPar->stc_LPF.i32Q20_LowBits = 0;
		pstcHpfPar->stc_LPF.i32Q8_X1 = 0;
		pstcHpfPar->i32Q8_LpfY = 0;
    }
}
