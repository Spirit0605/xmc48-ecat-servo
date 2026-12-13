/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: chip_init.h
 ** Description:
 ** (1) init CCU8 timer period, compare, dead time 
 ** (2) synchronize startup CCU8 timer
 ** (3) Trap signal enable, disable and clear
 ** (4) PWM output enable and disable (disable: PWM off)
 ** (5) PWM output brake (low side drive pwm signal active and high side off)
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __CHIP_INIT_H__
#define __CHIP_INIT_H__

/*******************************************************************************
** Includes files                                                             
*******************************************************************************/
#include "define.h"
#include "DAVE.h"
#include "h01_module\svpwm.h"

/******************************************************************************/
/* Global pre-processor symbols/macros ('#define')                            */
/******************************************************************************/
#if(UC_DEVICE == XMC1302) 
    #define PWM_FREQUENCY_Mhz    64        // Mhz
    #define PWM_FREQUENCY_Hz     64000000  // Hz
#elif(UC_DEVICE == XMC1402) 
    #define PWM_FREQUENCY_Mhz	 96        // Mhz
    #define PWM_FREQUENCY_Hz	 96000000  // Hz
#elif(UC_DEVICE == XMC4800) 
    #define PWM_FREQUENCY_Mhz	 72        // Mhz
    #define PWM_FREQUENCY_Hz	 72000000  // Hz

#endif

#define PWM_OUTPUT_NORMAL   0   // PWM GPIO normal output
#define PWM_OUTPUT_OFF      1   // 3 group PWM drive signals off
#define PWM_OUTPUT_BRAKE    2   // low side 3 group PWM drive signals on

/******************************************************************************/
/* Global type definitions ('typedef')                                        */
/******************************************************************************/

/******************************************************************************/
/* Global variable declarations ('extern', definition in C source)            */
/******************************************************************************/
extern int16_t  Adc_i16RsltOfAdc[4][8]; //adc result
extern uint16_t  Adc_i16RsltOfAdc_raw[3]; 

extern int16_t  Adc_i16RsltOf3Shunt[3];
extern uint8_t PWM_M0_Status;

/******************************************************************************/
/* Global function prototypes ('extern', definition in C source)              */
/******************************************************************************/
extern void PWM_M0_TimerInit(void);
extern uint16_t PWM_M0_ReadPwmTimerCycle(void);
extern uint16_t PWM_M0_ReadAlgoTimerCycle(void);
extern __RAM_FUNC void PWM_M0_OutputBrake(void);
extern __RAM_FUNC void PWM_M0_OutputDisable(void);
extern __RAM_FUNC void PWM_M0_HighSidePwmDisable(void);
extern __RAM_FUNC void PWM_M0_HighSidePwmEnale(void);
extern __RAM_FUNC void PWM_M0_LowSidePwmEnale(void);
extern __RAM_FUNC uint8_t PWM_M0_OutputEnable(void);
extern __RAM_FUNC uint8_t PWM_M0_TrapClear(void);
extern void PWM_M0_TimerStart(void);
extern __RAM_FUNC void PWM_M0_UpdateCCBuff(stc_svm_gen_t *pstcVal);
extern __RAM_FUNC void PWM_M0_UpdateBrakeCCBuff(uint16_t compValue);
extern __RAM_FUNC uint8_t MCU_FO_InputRead(void);
extern void MCU_Relay_OutputWrite(uint8_t level);

extern void MCU_Reset(void);

extern void LED_Status_ON(void);
extern void LED_Status_OFF(void);

extern void ADC_M0_ReadBackGroundChannel(void);
extern __RAM_FUNC void ADC_M0_ReadShunt3CurrentChannel(uint8_t u8dualShuntSmaleFlag, uint8_t u8SvpwmSectorPre);
extern __RAM_FUNC void ADC_M0_ReadCurrentAd(uint8_t u8dualShuntSmaleFlag, uint8_t u8SvpwmSectorPre);
extern __RAM_FUNC void ADC_M0_Trigger(uint8_t u8dualShuntSmaleFlag, uint8_t u8SvpwmSector);
extern void ADC_M0_3ShuntInit(void);

/* A pair is published only after both 32-bit SPI frames have completed. */
typedef struct
{
    int32_t mu200;
    int32_t mu128;
    uint32_t triggerCycles;
} EncoderSpi_Pair_t;

typedef enum
{
    ENCODER_SPI_IDLE,      /* no frame requested yet */
    ENCODER_SPI_READY,
    ENCODER_SPI_LATE,      /* first missed deadline */
    ENCODER_SPI_FAULT
} EncoderSpi_Result_t;

extern uint8_t EncoderSpi_DmaInit(void);
extern __RAM_FUNC EncoderSpi_Result_t EncoderSpi_TakePair(EncoderSpi_Pair_t *pair);
extern __RAM_FUNC void EncoderSpi_TriggerNext(void);

/* 编码器 SPI 总线运行时接管/释放。释放后两路 SPI 的全部引脚均为输入高阻。 */
extern volatile uint8_t Motor0_u8EncoderSpiActive;
extern volatile uint8_t Motor0_u8EncoderSpiSyncPending;
extern uint8_t EncoderSpi_BusAcquire(void);
extern uint8_t EncoderSpi_BusRelease(void);

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/


#endif /* __CHIP_INIT_H__ */
