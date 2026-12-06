/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: svpwm.h
 ** Description: svpwm module function declaration
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __SVPWM_H__
#define __SVPWM_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include <stdint.h>
/* 六步基波预算2/pi的Q12值，与过调制端点共用。 */
#define SVM_MAX_VOLTAGE_Q12 2607
#include "define.h"
//#include "h01_module\xmc_math_app.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct stc_SvpwmCfg{
    uint16_t u16Cycle;
    uint16_t u16DutyMax;
    uint16_t u16DpwmEn;
	uint16_t u16Q8_DpwmRatio;
}stc_svm_cfg_t;

typedef struct stc_SvpwmCalc{
    int32_t  i32QN_VaIn;
    int32_t  i32QN_VbIn; 
    int32_t  i32QN_VdcIn;
    int32_t  i32Q12_DutyK0;
    uint16_t u16Cylce;
    uint16_t u16DutyMax;
	int32_t  i32Q16_VbusCycle;
    int32_t  i32QN_VaReal;
    int32_t  i32QN_VbReal;
    uint16_t u16T1; 
    uint16_t u16T2;  
    uint16_t u16Uon; 
    uint16_t u16Von;  
    uint16_t u16Won;
    uint16_t u16Sector;
    uint16_t u16OvFlag;
    uint16_t u16DpwmEn;
	uint16_t u16DpwmEnDuty;
	int8_t  i8DualShuntEn;
}stc_svm_calc_t;

typedef struct stc_svm_gen
{
    int16_t    i16DutyMax;
    int16_t    i16Cycle;
	int16_t    i16PWMTriggerCycle;
    int16_t    i16DeadTime;
    int16_t    i16SampleWind;
    int16_t    i16SampleOffeset;
	int16_t    i16pwmToffMin;
	int16_t    i16pwmCCMin;
	
    int16_t    i16T1;
    int16_t    i16T2;

    int16_t    i16Aon;
    int16_t    i16Bon;
    int16_t    i16Con;

    int16_t    i16AonUp;
    int16_t    i16BonUp;
    int16_t    i16ConUp;
    int16_t    i16AonDown;
    int16_t    i16BonDown;
    int16_t    i16ConDown;
    int16_t    i16AonDownPre;
    int16_t    i16BonDownPre;
    int16_t    i16ConDownPre;

    int16_t i16AdcTrigT2;
    int16_t i16AdcTrigT1;
	int16_t i16AdcTrigCCT2;
	int16_t i16AdcTrigCCT1;
    int16_t i16AdcTrigIndex;

    int8_t i8ShuntNum;
    int8_t i8Sector;
    int8_t i8SectorPre;
	int8_t i8DualShuntEn;
}stc_svm_gen_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern  int8_t Svm_InitCalc(stc_svm_cfg_t *cfg, stc_svm_calc_t *obj);
extern __RAM_FUNC void Svm_Calc(stc_svm_calc_t *obj);
/* 过调制预处理；不改变扇区、采样和PWM接口。 */
extern __RAM_FUNC void Svm_Overmodulate(stc_svm_calc_t *obj);

extern int8_t Svm_InitCalc_hwDiv(stc_svm_cfg_t *cfg, stc_svm_calc_t *obj);
extern __RAM_FUNC void Svm_Calc_hwDiv(stc_svm_calc_t *obj);

extern __RAM_FUNC void SVPWM(stc_svm_calc_t *SvmCalc);

#endif
