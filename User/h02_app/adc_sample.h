/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: adc_sample.h
 ** Description: 
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __ADC_SAMPLE_H__
#define __ADC_SAMPLE_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/
#define SENSOR_STOP          0
#define SENSOR_RUNNING       1

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct stc_single_shunt_sense
{
	int32_t ad_t2;       /** the single-shunt sampling result at T2 */
	int32_t ad_t1;       /** the single-shunt sampling result at T1 */
	int32_t AD_Offset;   /** the ADC offset on OPAMP of single-shunt */
	
	int32_t it1;         /** the real current on single-shunt at T1 */
	int32_t it2_sub_it1; /** the difference real current T2-T1  */
	int32_t neg_it2;     /** the minus current on single-shunt at T2 */
} stc_single_shunt_sense_t;

typedef struct stc_nuti_shunt_offest
{
	int32_t i32Xu;
	int32_t i32Xv;
	int32_t i32Xw;
	int32_t i32XuTemp;
	int32_t i32XvTemp;
	int32_t i32XwTemp;
	uint32_t u32SampleNum;
} stc_muti_shunt_offest_t;

typedef struct
{
	int32_t i32Q14_CurrentFactor;
	int32_t i32Q14_Vbusk;
	int32_t i32Q12_Vack;
	int32_t i32Q14_Iack;
	volatile uint8_t u8CompleteFlag;
} stc_sensor_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern stc_sensor_t  Adc_M0_stcSample;
extern volatile uint8_t Adc_M0_u8Status;

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Adc_M0_InitPar(uint16_t u16SampleFreq);
extern void Adc_M0_OffesetDetect(void);
extern __RAM_FUNC void Adc_M0_CurrentCalculate(uint8_t u8SectorPre);

#endif


