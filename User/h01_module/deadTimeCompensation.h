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
#include "h01_module\coordinate_transform.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct {
	uint32_t u32PwmPeriodTicks;       /* 中心对齐PWM的完整周期，非半周期。 */
	uint32_t u32UpdateFreqHz;
	float f32EffectiveDeadTimeTicks; /* 硬件死区计数加器件等效延迟。 */
	float f32CompRatio;
	float f32CurrentWindowA;
}stc_DtComp_cfg_t;

typedef struct {
	char cEnFlag; /* 必须保留在偏移0：旧启动库只写此字节，新补偿不读取它。 */
	uint8_t u8ConfigValid;
	uint8_t u8Active;
	int32_t i32Q24_DutyLoss;
	int32_t i32Q8_CurrentWindow;
	int32_t i32Q15_RampStep;
	int32_t i32Q15_Ramp;
	int32_t i32Q15_Headroom;
	stc_ab_t stcCompVoltage; /* 本周期实际叠加的α/β补偿电压，Q8 V。 */
} stc_DtComp_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
void DeadtimeComp_Init(const stc_DtComp_cfg_t *cfg, stc_DtComp_t *obj);
__RAM_FUNC void DeadtimeComp_Reset(stc_DtComp_t *obj);
/* 在InvPark之后、SVPWM之前调用；电流和电压均为Q8，enable支持渐入渐出。 */
__RAM_FUNC void DeadtimeComp_Apply(stc_ab_t *voltage, const stc_uvw_t *current,
    int32_t bus_q8, int32_t limit_q8, uint8_t enable, stc_DtComp_t *obj);

#endif


