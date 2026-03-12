/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: adc_sample.c
 ** Description: 
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h02_app\adc_sample.h"
#include "h01_module\coordinate_transform.h"
#include "h02_app\motor_ctrl.h"
#include "h03_user\chip_init.h"
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"



/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/
stc_sensor_t Adc_M0_stcSample;//structure for calculate ADC value
volatile uint8_t Adc_M0_u8Status = SENSOR_STOP;

/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/
static uint32_t Adc_M0_u32OffsetCheckDelay = 0;//delay time before calculate offset
static stc_muti_shunt_offest_t  Adc_M0_stcOffset;//structure for calculate ADC offset value
static stc_single_shunt_sense_t Adc_M0_stcShunt;

static int32_t *Adc_M0_UiViWiMap[7][3] =  /** array for single-shunt re-construction */
{
    { &Adc_M0_stcShunt.it2_sub_it1, &Adc_M0_stcShunt.it1, &Adc_M0_stcShunt.neg_it2}, /* sector = 0, not use */
    { &Adc_M0_stcShunt.it2_sub_it1, &Adc_M0_stcShunt.it1, &Adc_M0_stcShunt.neg_it2}, /* sector = 1 */
    { &Adc_M0_stcShunt.it1, &Adc_M0_stcShunt.neg_it2, &Adc_M0_stcShunt.it2_sub_it1}, /* sector = 2 */
    { &Adc_M0_stcShunt.it1, &Adc_M0_stcShunt.it2_sub_it1, &Adc_M0_stcShunt.neg_it2}, /* sector = 3 */
    { &Adc_M0_stcShunt.neg_it2, &Adc_M0_stcShunt.it2_sub_it1, &Adc_M0_stcShunt.it1}, /* sector = 4 */
    { &Adc_M0_stcShunt.neg_it2, &Adc_M0_stcShunt.it1, &Adc_M0_stcShunt.it2_sub_it1}, /* sector = 5 */
    { &Adc_M0_stcShunt.it2_sub_it1, &Adc_M0_stcShunt.neg_it2, &Adc_M0_stcShunt.it1}, /* sector = 6 */
};

/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/

/**
********************************************************************************
** \brief init motor 0 ADC sample parameters
** \param [in] u16SampleFreq: motor algorithm frequency
** \retval	 none
*******************************************************************************/
void Adc_M0_InitPar(uint16_t u16SampleFreq)
{
	Adc_M0_u32OffsetCheckDelay = Q0(u16SampleFreq  * 0.01f);
	Adc_M0_u8Status = SENSOR_STOP;
	Adc_M0_stcOffset.u32SampleNum = 0;
	Adc_M0_stcOffset.i32Xu = 0;
	Adc_M0_stcOffset.i32Xv = 0;
	Adc_M0_stcOffset.i32Xw = 0;
	Adc_M0_stcSample.i32Q14_CurrentFactor = Q14(ADC_VOLT_REF / (ADC_M0_SHUNT_RS * ADC_M0_SHUNT_GAIN * (1<<ADC_DigitBit)));
	Adc_M0_stcSample.i32Q14_Vbusk         = Q14(ADC_VOLT_REF * ADC_VDC_GAIN / (1<<ADC_DigitBit));

	ADC_M0_3ShuntInit();
}

/**
********************************************************************************
** \brief motor 0 current AD middle offset check
** \param [in] none
** \retval	 none
*******************************************************************************/
void Adc_M0_OffesetDetect(void)
{
	if(Adc_M0_u32OffsetCheckDelay > 1)
	{
		Adc_M0_u32OffsetCheckDelay--;
	}
	else
	{
#if(1 == SHUNT_M0_NUM)
		Adc_M0_stcOffset.i32Xu += (Adc_i16RsltOfAdc[ADC_M0_GRP_IDC_NUM][ADC_M0_CH_IDC] + Adc_i16RsltOfAdc[ADC_M0_GRP_IDC_NUM_ALIAS][ADC_M0_CH_IDC_ALIAS]);
		if(++Adc_M0_stcOffset.u32SampleNum >= 256)
		{
			Adc_M0_stcShunt.AD_Offset = Adc_M0_stcOffset.i32Xu >> 9;
			Adc_M0_stcOffset.i32XuTemp = Adc_M0_stcShunt.AD_Offset;
			Adc_M0_stcOffset.u32SampleNum = 0;
			if((Adc_M0_stcShunt.AD_Offset < (ADC_M0_OffsetAD - ADC_M0_OffsetBias)) || (Adc_M0_stcShunt.AD_Offset > (ADC_M0_OffsetAD + ADC_M0_OffsetBias)))
			{
				Adc_M0_stcOffset.i32Xu = 0;
				Adc_M0_u32OffsetCheckDelay = ui_M0_i32PWMCarryFreq*4;
				Motor0_stcRunPar.u32ErrorType |=  ERROR_ADOFFSET;
			}
			else
			{
				Motor0_stcRunPar.u32ErrorType &= ~ERROR_ADOFFSET; //2022.3.23
				Adc_M0_u8Status = SENSOR_RUNNING;
			}
		}
#elif(2 == SHUNT_M0_NUM)
		Adc_M0_stcOffset.i32Xu += Adc_i16RsltOfAdc[ADC_M0_GRP_U_NUM][ADC_M0_CH_U];
		Adc_M0_stcOffset.i32Xw += Adc_i16RsltOfAdc[ADC_M0_GRP_W_NUM][ADC_M0_CH_W];
		Adc_M0_stcOffset.u32SampleNum++;
		if(Adc_M0_stcOffset.u32SampleNum >= 256)
		{
			Adc_M0_stcOffset.i32Xu >>= 8;
			Adc_M0_stcOffset.i32Xw >>= 8;
			Adc_M0_stcOffset.i32XuTemp = Adc_M0_stcOffset.i32Xu;
			Adc_M0_stcOffset.i32XwTemp = Adc_M0_stcOffset.i32Xw;
			Adc_M0_stcOffset.u32SampleNum = 0;
			if((Adc_M0_stcOffset.i32Xu < (ADC_M0_OffsetAD - ADC_M0_OffsetBias)) || (Adc_M0_stcOffset.i32Xu > (ADC_M0_OffsetAD + ADC_M0_OffsetBias)))
			{
				Adc_M0_stcOffset.i32Xu = 0;
				Adc_M0_u32OffsetCheckDelay = ui_M0_i32PWMCarryFreq*4;
				Motor0_stcRunPar.u32ErrorType |= ERROR_ADOFFSET;
			}
			else if((Adc_M0_stcOffset.i32Xw < (ADC_M0_OffsetAD - ADC_M0_OffsetBias)) || (Adc_M0_stcOffset.i32Xw > (ADC_M0_OffsetAD + ADC_M0_OffsetBias)))
			{
				Adc_M0_stcOffset.i32Xw = 0;
				Adc_M0_u32OffsetCheckDelay = ui_M0_i32PWMCarryFreq*4;
				Motor0_stcRunPar.u32ErrorType |= ERROR_ADOFFSET;
			}
			else
			{
				Motor0_stcRunPar.u32ErrorType &= ~ERROR_ADOFFSET; 
				Adc_M0_u8Status = SENSOR_RUNNING;
			}
		}
#else
		Adc_M0_stcOffset.i32Xu +=  Adc_i16RsltOf3Shunt[CH_U];
		Adc_M0_stcOffset.i32Xv +=  Adc_i16RsltOf3Shunt[CH_V];
        Adc_M0_stcOffset.i32Xw +=  Adc_i16RsltOf3Shunt[CH_W];
		Adc_M0_stcOffset.u32SampleNum++;
		if(Adc_M0_stcOffset.u32SampleNum >= 256)
		{
			Adc_M0_stcOffset.i32Xu >>= 8;
			Adc_M0_stcOffset.i32Xv >>= 8;
            Adc_M0_stcOffset.i32Xw >>= 8;
			Adc_M0_stcOffset.i32XuTemp = Adc_M0_stcOffset.i32Xu;
			Adc_M0_stcOffset.i32XvTemp = Adc_M0_stcOffset.i32Xv;
            Adc_M0_stcOffset.i32XwTemp = Adc_M0_stcOffset.i32Xw;
			Adc_M0_stcOffset.u32SampleNum = 0;
			if((Adc_M0_stcOffset.i32Xu < (ADC_M0_OffsetAD - ADC_M0_OffsetBias)) || (Adc_M0_stcOffset.i32Xu > (ADC_M0_OffsetAD + ADC_M0_OffsetBias)))
			{
				Adc_M0_stcOffset.i32Xu = 0;
				Adc_M0_u32OffsetCheckDelay = ui_M0_i32PWMCarryFreq*4;
				Motor0_stcRunPar.u32ErrorType |= ERROR_ADOFFSET;
			}
			else if((Adc_M0_stcOffset.i32Xv < (ADC_M0_OffsetAD - ADC_M0_OffsetBias)) || (Adc_M0_stcOffset.i32Xv > (ADC_M0_OffsetAD + ADC_M0_OffsetBias)))
			{
				Adc_M0_stcOffset.i32Xv = 0;
				Adc_M0_u32OffsetCheckDelay = ui_M0_i32PWMCarryFreq*4;
				Motor0_stcRunPar.u32ErrorType |= ERROR_ADOFFSET;
			}
            else if((Adc_M0_stcOffset.i32Xw < (ADC_M0_OffsetAD - ADC_M0_OffsetBias)) || (Adc_M0_stcOffset.i32Xw > (ADC_M0_OffsetAD + ADC_M0_OffsetBias)))
			{
				Adc_M0_stcOffset.i32Xw = 0;
				Adc_M0_u32OffsetCheckDelay = ui_M0_i32PWMCarryFreq*4;
				Motor0_stcRunPar.u32ErrorType |= ERROR_ADOFFSET;
			}
            else
			{
				Motor0_stcRunPar.u32ErrorType &= ~ERROR_ADOFFSET; //2022.3.23
				Adc_M0_u8Status = SENSOR_RUNNING;
			}
		}     
#endif
	}
}

__RAM_FUNC void Adc_M0_3ShuntCurrentSense(uint8_t u8Sector, uint8_t u8dualShuntSmaleFlag)
{
  #if(3 == SHUNT_M0_NUM)
	if(u8dualShuntSmaleFlag == 1)
	{
		if((u8Sector == 2) || (u8Sector == 3)) //sample V,W
		{
			Motor0_stcIuvw.i32Q8_Xv = ((Adc_M0_stcOffset.i32Xv - Adc_i16RsltOf3Shunt[CH_V]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
			Motor0_stcIuvw.i32Q8_Xw = ((Adc_M0_stcOffset.i32Xw - Adc_i16RsltOf3Shunt[CH_W]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
			Motor0_stcIuvw.i32Q8_Xu = -(Motor0_stcIuvw.i32Q8_Xv + Motor0_stcIuvw.i32Q8_Xw);
		}
		else if((u8Sector == 4) || (u8Sector == 6)) //sample U,V
		{
			Motor0_stcIuvw.i32Q8_Xu = ((Adc_M0_stcOffset.i32Xu - Adc_i16RsltOf3Shunt[CH_U]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
			Motor0_stcIuvw.i32Q8_Xv = ((Adc_M0_stcOffset.i32Xv - Adc_i16RsltOf3Shunt[CH_V]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
			Motor0_stcIuvw.i32Q8_Xw = -(Motor0_stcIuvw.i32Q8_Xu + Motor0_stcIuvw.i32Q8_Xv);
		}
		else if((u8Sector == 1) || (u8Sector == 5)) //sample U,W
		{
			Motor0_stcIuvw.i32Q8_Xu = ((Adc_M0_stcOffset.i32Xu - Adc_i16RsltOf3Shunt[CH_U]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
			Motor0_stcIuvw.i32Q8_Xw = ((Adc_M0_stcOffset.i32Xw - Adc_i16RsltOf3Shunt[CH_W]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
			Motor0_stcIuvw.i32Q8_Xv = -(Motor0_stcIuvw.i32Q8_Xu + Motor0_stcIuvw.i32Q8_Xw);
		}
	}
	else
	{
		Motor0_stcIuvw.i32Q8_Xu = ((Adc_M0_stcOffset.i32Xu - Adc_i16RsltOf3Shunt[CH_U]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
		Motor0_stcIuvw.i32Q8_Xv = ((Adc_M0_stcOffset.i32Xv - Adc_i16RsltOf3Shunt[CH_V]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
		Motor0_stcIuvw.i32Q8_Xw = ((Adc_M0_stcOffset.i32Xw - Adc_i16RsltOf3Shunt[CH_W]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
	}
	if(Motor0_stcRunPar.u8RunDir == CCW)
	{
		int32_t temp = Motor0_stcIuvw.i32Q8_Xu;
		Motor0_stcIuvw.i32Q8_Xu = Motor0_stcIuvw.i32Q8_Xv;
		Motor0_stcIuvw.i32Q8_Xv = temp;
	}
#endif
}

/**
********************************************************************************
** \brief motor 0 current calculate from AD
** \param [in] u8SectorPre: for single shunt application
** \retval	 none
*******************************************************************************/
__RAM_FUNC void Adc_M0_CurrentCalculate(uint8_t u8SectorPre)
{
	if(Adc_M0_u8Status == SENSOR_RUNNING)
	{
#if(1 == SHUNT_M0_NUM)
		uint16_t sector;
		/* get the real current with sampling result */
		Adc_M0_stcShunt.ad_t2 = Adc_i16RsltOfAdc[ADC_M0_GRP_IDC_NUM][ADC_M0_CH_IDC];
		Adc_M0_stcShunt.ad_t1 = Adc_i16RsltOfAdc[ADC_M0_GRP_IDC_NUM_ALIAS][ADC_M0_CH_IDC_ALIAS];
		Adc_M0_stcShunt.it1 = ((Adc_M0_stcShunt.ad_t1 - Adc_M0_stcShunt.AD_Offset)* Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
		Adc_M0_stcShunt.it2_sub_it1 = ((Adc_M0_stcShunt.ad_t2 - Adc_M0_stcShunt.ad_t1)* Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
		Adc_M0_stcShunt.neg_it2 = ((Adc_M0_stcShunt.AD_Offset - Adc_M0_stcShunt.ad_t2)* Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;
		/* current re-construction base on different sector */
		Motor0_stcIuvw.i32Q8_Xu = *Adc_M0_UiViWiMap[u8SectorPre][0];
		Motor0_stcIuvw.i32Q8_Xv = *Adc_M0_UiViWiMap[u8SectorPre][1];
		Motor0_stcIuvw.i32Q8_Xw = *Adc_M0_UiViWiMap[u8SectorPre][2];
        
#elif(2 == SHUNT_M0_NUM)
		if(Motor0_stcRunPar.u8RunDir == CW)
		{
			Motor0_stcIuvw.i32Q8_Xu = ((Adc_M0_stcOffset.i32Xu - Adc_i16RsltOfAdc[ADC_M0_GRP_U_NUM][ADC_M0_CH_U]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;//for sample resister
			Motor0_stcIuvw.i32Q8_Xw = ((Adc_M0_stcOffset.i32Xw - Adc_i16RsltOfAdc[ADC_M0_GRP_W_NUM][ADC_M0_CH_W]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;//for sample resister
			Motor0_stcIuvw.i32Q8_Xv = -(Motor0_stcIuvw.i32Q8_Xu + Motor0_stcIuvw.i32Q8_Xw);
		}
		else
		{
			Motor0_stcIuvw.i32Q8_Xw = ((Adc_M0_stcOffset.i32Xu - Adc_i16RsltOfAdc[ADC_M0_GRP_U_NUM][ADC_M0_CH_U]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;//for sample resister
			Motor0_stcIuvw.i32Q8_Xu = ((Adc_M0_stcOffset.i32Xw - Adc_i16RsltOfAdc[ADC_M0_GRP_W_NUM][ADC_M0_CH_W]) * Adc_M0_stcSample.i32Q14_CurrentFactor) >> 6;//for sample resister
			Motor0_stcIuvw.i32Q8_Xv = -(Motor0_stcIuvw.i32Q8_Xu + Motor0_stcIuvw.i32Q8_Xw);
		}
#else
		Adc_M0_3ShuntCurrentSense(u8SectorPre, Motor0_stcSvmGen.i8DualShuntEn);
#endif
	}
	else
	{
		Motor0_stcIuvw.i32Q8_Xu = 0;
		Motor0_stcIuvw.i32Q8_Xv = 0;
		Motor0_stcIuvw.i32Q8_Xw = 0;
		Adc_M0_OffesetDetect();
	}
	Motor0_stcIuvwAbs.i32Q8_Xu = abs(Motor0_stcIuvw.i32Q8_Xu);
	Motor0_stcIuvwAbs.i32Q8_Xv = abs(Motor0_stcIuvw.i32Q8_Xv);
	Motor0_stcIuvwAbs.i32Q8_Xw = abs(Motor0_stcIuvw.i32Q8_Xw);
	Motor0_stcRunPar.i32Q8_Vbus = (Adc_i16RsltOfAdc[ADC_GRP_VDC_NUM][ADC_CH_VDC]* Adc_M0_stcSample.i32Q14_Vbusk)>>6;
}

