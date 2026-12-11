/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: chip_init.c
 ** Description:
 ** (1) init CCU8 timer period, compare, dead time 
 ** (2) synchronize startup CCU8 timer
 ** (3) Trap signal enable, disable and clear
 ** (4) PWM output enable and disable (disable: PWM off)
 ** (5) PWM output brake (low side drive pwm signal active and high side off)
 ** (6) MCU software reset
 ** (7) Alarm led flick control
 ** (8) ADC channel read
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/

/******************************************************************************/
/* Include files                                                              */
/******************************************************************************/
#include "DAVE.h"
#include "define.h"
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"
#include "h03_user\chip_init.h"


/******************************************************************************/
/* Local pre-processor symbols/macros('define')                               */
/******************************************************************************/
/* 编码器SPI读写缓冲区长度。 */
#define MU200_SINGLE_RW_BUF_LEN 2
#define MU200_MULTI_RW_BUF_LEN 4//3
#define MU128_SINGLE_RW_BUF_LEN 2
#define MU128_MULTI_RW_BUF_LEN 4//3

/******************************************************************************/
/* Global variable definitions (declared in header file with ('extern')       */
/******************************************************************************/
int16_t  Adc_i16RsltOfAdc[4][8]; //adc result
uint16_t   Adc_i16RsltOfAdc_raw[3]; 
int16_t  Adc_i16RsltOf3Shunt[3]; //adc result

uint8_t MU200_tx_init[MU200_SINGLE_RW_BUF_LEN] = {0xB0,0x83};
uint8_t MU200_rx_init[MU200_SINGLE_RW_BUF_LEN];
uint8_t MU200_tx_buffer[MU200_MULTI_RW_BUF_LEN] = {0xA6,0x00,0x00,0x00};
uint8_t MU200_rx_buffer[MU200_MULTI_RW_BUF_LEN+2];//前面要留两个空字节不然位移后数据不对

uint8_t MU128_tx_init[MU128_SINGLE_RW_BUF_LEN] = {0xB0,0x83};
uint8_t MU128_rx_init[MU128_SINGLE_RW_BUF_LEN];
uint8_t MU128_tx_buffer[MU128_MULTI_RW_BUF_LEN] = {0xA6,0x00,0x00,0x00};
uint8_t MU128_rx_buffer[MU128_MULTI_RW_BUF_LEN+2];//前面要留两个空字节不然位移后数据不对

#define ANGLE_SENSOR_INIT_RETRY_MAX  (100U)

#if (MOTOR_ENCODER_SPI_ENABLE != 0U)
volatile uint8_t Motor0_u8EncoderSpiActive = 1U;
#else
volatile uint8_t Motor0_u8EncoderSpiActive = 0U;
#endif
volatile uint8_t Motor0_u8EncoderSpiSyncPending = 0U;


/******************************************************************************/
/* Local type definitions ('typedef')                                         */
/******************************************************************************/

/******************************************************************************/
/* Local variable definitions ('static')                                      */
/******************************************************************************/
uint8_t PWM_M0_Status = PWM_OUTPUT_NORMAL;

/******************************************************************************/
/* Local function prototypes ('static')                                       */
/******************************************************************************/

/******************************************************************************/
/* Function implementation - global ('extern') and local ('static')           */
/******************************************************************************/
static void delay_ms(uint32_t ms)
{
  volatile uint32_t i;
  uint32_t cycles = ms*144000;
  for(i = 0UL; i < cycles ;++i)
  {
    __NOP();
  }
}
/**
********************************************************************************
** \brief inital 
**		  1. init CCU8 u,v,w timer period, compare, dead time
**        2. init CCU8 trigger timer compare, period
** \param [in] none
** \retval	   none
*******************************************************************************/
uint16_t read_Temp;
void PWM_M0_TimerInit(void)
{
#if (UC_SERIES == XMC14)
    XMC_CCU8_SetSuspendMode(CCU80,XMC_CCU8_SUSPEND_MODE_SAFE_STOP);
	XMC_CCU8_SetSuspendMode(CCU81,XMC_CCU8_SUSPEND_MODE_SAFE_STOP);
#elif (UC_SERIES == XMC48)
	XMC_CCU8_SetSuspendMode(CCU80,XMC_CCU8_SUSPEND_MODE_SAFE_STOP);
	XMC_CCU8_SetSuspendMode(CCU81,XMC_CCU8_SUSPEND_MODE_SAFE_STOP);
#else 
	XMC_CCU8_SetSuspendMode(CCU80,XMC_CCU8_SUSPEND_MODE_SAFE_STOP);
#endif
    // 设置死区时间
	uint16_t deadUp = (uint16_t)(ui_M0_f32DeadTimeUs * PWM_FREQUENCY_Mhz);	//0.07us*72=5.04，5个计数时钟周期  5*13.89 约等于 69.45ns
	uint16_t deadDn = (uint16_t)(ui_M0_f32DeadTimeUs * PWM_FREQUENCY_Mhz);
	PWM_CCU8_SetDeadTime(&PWM_CCU8_M0_U, PWM_CCU8_M0_U.config_ptr->ext_load_selector, deadUp, deadDn);
	PWM_CCU8_SetDeadTime(&PWM_CCU8_M0_V, PWM_CCU8_M0_V.config_ptr->ext_load_selector, deadUp, deadDn);
	PWM_CCU8_SetDeadTime(&PWM_CCU8_M0_W, PWM_CCU8_M0_W.config_ptr->ext_load_selector, deadUp, deadDn);

    /* configure CCU8 U,V,W timer period, compare */
    uint16_t temp_period = ((PWM_FREQUENCY_Hz/ui_M0_i32PWMCarryFreq) >> 1) - 1;		//72000000/20 000= 129600/2=64800, 64800-1=64799 ？
	read_Temp = temp_period;
    XMC_CCU8_SLICE_SetTimerPeriodMatch(PWM_CCU8_M0_U.ccu8_slice_ptr,temp_period);
    XMC_CCU8_SLICE_SetTimerPeriodMatch(PWM_CCU8_M0_V.ccu8_slice_ptr,temp_period);
    XMC_CCU8_SLICE_SetTimerPeriodMatch(PWM_CCU8_M0_W.ccu8_slice_ptr,temp_period);

    XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_U.ccu8_slice_ptr,temp_period);//初始占空比设为0
    XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_V.ccu8_slice_ptr,temp_period);
    XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_W.ccu8_slice_ptr,temp_period);
    XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_U.ccu8_slice_ptr,temp_period);
    XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_V.ccu8_slice_ptr,temp_period);
    XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_W.ccu8_slice_ptr,temp_period);

    /* configure CCU8 algorithm trigger timer period, compare *////trigger切片，专门触发ADC采样
    uint8_t periodK = (uint8_t)(ui_M0_i32PWMCarryFreq/ui_M0_i32CurrentCarryFreq);
    uint16_t temp_period_algo  = (((temp_period+1) << 1)*periodK) - 1;//触发定时器周期计数值=整个PWM周期计数值*载波频率/电流环采样频率
    XMC_CCU8_SLICE_SetTimerPeriodMatch(PWM_CCU8_M0_Trigger.ccu8_slice_ptr,temp_period_algo);
#if(SHUNT_M0_NUM != 1 )
    uint16_t temp_triggerCompare  = (uint16_t)(PWM_FREQUENCY_Mhz* ABS(ui_M0_f32AdcMultiShuntTrigOffsetUs));//触发偏移计数值
    if(ui_M0_f32AdcMultiShuntTrigOffsetUs >= 0) {
	  XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_Trigger.ccu8_slice_ptr,temp_triggerCompare);//计数值为0时，波谷采样
    } else {
	  XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_Trigger.ccu8_slice_ptr,temp_period_algo - temp_triggerCompare);
    }
#else
    XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_Trigger.ccu8_slice_ptr,temp_period_algo>>2);
    XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_Trigger.ccu8_slice_ptr,temp_period_algo>>1);  
#endif
    /* enable shadow buff transfer to compare register  */
    XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_U.ccu8_module_ptr, PWM_CCU8_M0_U.shadow_txfr_msk);
    XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_V.ccu8_module_ptr, PWM_CCU8_M0_V.shadow_txfr_msk);
    XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_W.ccu8_module_ptr, PWM_CCU8_M0_W.shadow_txfr_msk);
    XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_Trigger.ccu8_module_ptr, PWM_CCU8_M0_Trigger.shadow_txfr_msk);
}

/**
********************************************************************************
** \brief inital 
**		  read the motor phase pwm timer (middle alin mode) peak cycle
** \param [in] none
** \retval	   return the timer peak cycle
*******************************************************************************/
uint16_t PWM_M0_ReadPwmTimerCycle(void)
{
	return(XMC_CCU8_SLICE_GetTimerPeriodMatch(PWM_CCU8_M0_U.ccu8_slice_ptr) + 1);
}

/**
********************************************************************************
** \brief inital 
**		  read the algorithm timer (left alin mode) peak cycle
** \param [in] none
** \retval	   return the timer peak cycle
*******************************************************************************/
uint16_t PWM_M0_ReadAlgoTimerCycle(void)
{
    return(XMC_CCU8_SLICE_GetTimerPeriodMatch(PWM_CCU8_M0_Trigger.ccu8_slice_ptr)+1);
}

/**
********************************************************************************
** \brief 
**        1. write u,v,w drive timer compare at max peak cycle value.
**        2. u, v, w in brake status if pwm enabled
** \param [in] none
** \retval	 none
*******************************************************************************/
void PWM_M0_WriteCompareMax(void)
{
	/* get PWM peak cycle */
	uint16_t Period = XMC_CCU8_SLICE_GetTimerPeriodMatch(PWM_CCU8_M0_U.ccu8_slice_ptr) + 1;
	/* write compare shadow as period max */
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_U.ccu8_slice_ptr,Period);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_V.ccu8_slice_ptr,Period);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_W.ccu8_slice_ptr,Period);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_U.ccu8_slice_ptr,Period);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_V.ccu8_slice_ptr,Period);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_W.ccu8_slice_ptr,Period);
	/* enable shadow transfer */
    XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_U.ccu8_module_ptr, PWM_CCU8_M0_U.shadow_txfr_msk);
    XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_V.ccu8_module_ptr, PWM_CCU8_M0_V.shadow_txfr_msk);
    XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_W.ccu8_module_ptr, PWM_CCU8_M0_W.shadow_txfr_msk);
}

/**
********************************************************************************
** \brief 
**        1. enable U,V,W timer trap signal kill function.
**        2. if trap signal still active, this function can't clear flag
**        3. before pwm enable, must clear trap and read trap signal
** \param [in] none
** \retval	 none
*******************************************************************************/
void PWM_M0_TrapEnable(void)
{
    XMC_CCU8_SLICE_EnableTrap(PWM_CCU8_M0_U.ccu8_slice_ptr, (uint32_t)(XMC_CCU8_SLICE_OUTPUT_0 | XMC_CCU8_SLICE_OUTPUT_1 | XMC_CCU8_SLICE_OUTPUT_2 | XMC_CCU8_SLICE_OUTPUT_3));
    XMC_CCU8_SLICE_EnableTrap(PWM_CCU8_M0_V.ccu8_slice_ptr, (uint32_t)(XMC_CCU8_SLICE_OUTPUT_0 | XMC_CCU8_SLICE_OUTPUT_1 | XMC_CCU8_SLICE_OUTPUT_2 | XMC_CCU8_SLICE_OUTPUT_3));
    XMC_CCU8_SLICE_EnableTrap(PWM_CCU8_M0_W.ccu8_slice_ptr, (uint32_t)(XMC_CCU8_SLICE_OUTPUT_0 | XMC_CCU8_SLICE_OUTPUT_1 | XMC_CCU8_SLICE_OUTPUT_2 | XMC_CCU8_SLICE_OUTPUT_3));
}

/**
********************************************************************************
** \brief disable U,V,W timer trap signal kill function.
** \param [in] none
** \retval	 none
*******************************************************************************/
void PWM_M0_TrapDisable(void)
{
    XMC_CCU8_SLICE_DisableTrap(PWM_CCU8_M0_U.ccu8_slice_ptr, (uint32_t)(XMC_CCU8_SLICE_OUTPUT_0 | XMC_CCU8_SLICE_OUTPUT_1 | XMC_CCU8_SLICE_OUTPUT_2 | XMC_CCU8_SLICE_OUTPUT_3));
    XMC_CCU8_SLICE_DisableTrap(PWM_CCU8_M0_V.ccu8_slice_ptr, (uint32_t)(XMC_CCU8_SLICE_OUTPUT_0 | XMC_CCU8_SLICE_OUTPUT_1 | XMC_CCU8_SLICE_OUTPUT_2 | XMC_CCU8_SLICE_OUTPUT_3));
    XMC_CCU8_SLICE_DisableTrap(PWM_CCU8_M0_W.ccu8_slice_ptr, (uint32_t)(XMC_CCU8_SLICE_OUTPUT_0 | XMC_CCU8_SLICE_OUTPUT_1 | XMC_CCU8_SLICE_OUTPUT_2 | XMC_CCU8_SLICE_OUTPUT_3));
}

/**
******************************************************************************
** \brief clear trap signal event2 
**        
** \param [in] none
** \retval	 trap active or inactive
******************************************************************************/
uint8_t PWM_M0_TrapClear(void)
{
	XMC_CCU8_SLICE_ClearEvent(PWM_CCU8_M0_U.ccu8_slice_ptr, XMC_CCU8_SLICE_IRQ_ID_EVENT2);
	XMC_CCU8_SLICE_ClearEvent(PWM_CCU8_M0_V.ccu8_slice_ptr, XMC_CCU8_SLICE_IRQ_ID_EVENT2);
	XMC_CCU8_SLICE_ClearEvent(PWM_CCU8_M0_W.ccu8_slice_ptr, XMC_CCU8_SLICE_IRQ_ID_EVENT2);
    XMC_CCU8_SLICE_ClearEvent(PWM_CCU8_M0_U.ccu8_slice_ptr, XMC_CCU8_SLICE_IRQ_ID_TRAP);
	XMC_CCU8_SLICE_ClearEvent(PWM_CCU8_M0_V.ccu8_slice_ptr, XMC_CCU8_SLICE_IRQ_ID_TRAP);
	XMC_CCU8_SLICE_ClearEvent(PWM_CCU8_M0_W.ccu8_slice_ptr, XMC_CCU8_SLICE_IRQ_ID_TRAP);
	if(XMC_CCU8_SLICE_GetEvent(PWM_CCU8_M0_U.ccu8_slice_ptr, XMC_CCU8_SLICE_IRQ_ID_EVENT2))
	{
		/* indicate the trap signal still active */
	    /* user shoudl set fault code here */
		return (false);
	}
	else
	{
		return (true);
	}
}

/**
********************************************************************************
** \brief PWM output enable
**        1. write compare max to u,v,w timer
**        2. clear trap signal 
**        3. check trap signal
**        4. trap enable
**        5. set GPIO IO as pwm output IO
** \param [in] none
** \retval	PWM output sucessful or failure
*******************************************************************************/
__RAM_FUNC uint8_t PWM_M0_OutputEnable(void)
{
	/* PWM driver signal off: avoid PWM output abnoraml from PWM_OUTPUT_BRAKE to PWM_OUTPUT_NORMAL */
    /* for some case, don't need this stage */
	if(PWM_M0_Status == PWM_OUTPUT_BRAKE)
	{
		PWM_M0_OutputDisable(); 
	}
	/* write PWM compare at period */
	PWM_M0_WriteCompareMax();

	#if(MOTOR0_TRAP_EN == TRUE)
		/* check trap signal: if still has trap siganl, return */
		if(false == PWM_M0_TrapClear())
		{
			return false;
		}
		PWM_M0_TrapEnable();
	#else
		PWM_M0_TrapDisable();
		PWM_M0_TrapClear();
	#endif
	/* configure PWM signal as PWM CCU8 mode */
	uint32_t status = __get_PRIMASK();
    __disable_irq ();
	PWM_M0_Status = PWM_OUTPUT_NORMAL;
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_pin, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_pin, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_pin, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_config_ptr->mode);
	__set_PRIMASK(status);
	return (true);
}

/**
********************************************************************************
** \brief PWM output disable
**        1. set pwm drive IO as normal gpio and set to passive status
** \param [in] none
** \retval	 none
********************************************************************************/
__RAM_FUNC void PWM_M0_OutputDisable(void)
{
	if(PWM_M0_Status == PWM_OUTPUT_OFF) return;
	
	/* configure driver signal GPIO output register as passive status */
	if(PWM_CCU8_M0_U.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_pin);
	}
	if(PWM_CCU8_M0_V.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_pin);
	}

	if(PWM_CCU8_M0_W.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_pin);
	}
	
	/* configure driver signal pin as GPIO mode, below code can't be interrupted */
	uint32_t status = __get_PRIMASK();
    __disable_irq ();
	PWM_M0_Status = PWM_OUTPUT_OFF;
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	__set_PRIMASK(status);
	PWM_M0_WriteCompareMax();
}

/**
********************************************************************************
** \brief PWM high side drive signal IO attribute changed as GPIO
**        this function main used in BSC charge application
** \param [in] none
** \retval	 none
********************************************************************************/
__RAM_FUNC void PWM_M0_HighSidePwmDisable(void)
{
	/* configure driver signal GPIO output register as passive status */
	if(PWM_CCU8_M0_U.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin);
	}
	if(PWM_CCU8_M0_V.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin);
	}
	if(PWM_CCU8_M0_W.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin);
	}
	/* configure driver signal pin as GPIO mode, below code can't be interrupted */
	uint32_t status = __get_PRIMASK();
    __disable_irq ();
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	__set_PRIMASK(status);
}

/**
********************************************************************************
** \brief PWM high side drive signal IO attribute recovered to PWM output mode
**        this function main used in BSC charge application
** \param [in] none
** \retval	 none
********************************************************************************/
__RAM_FUNC void PWM_M0_HighSidePwmEnale(void)
{
	/* configure driver signal pin as PWM mode, below code can't be interrupted */
	uint32_t status = __get_PRIMASK();
    __disable_irq ();
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_config_ptr->mode);

	__set_PRIMASK(status);
}

/**
********************************************************************************
** \brief PWM high side drive signal IO attribute recovered to PWM output mode
**        this function main used in BSC charge application
** \param [in] none
** \retval	 none
********************************************************************************/
__RAM_FUNC void PWM_M0_LowSidePwmEnale(void)
{
	/* configure driver signal pin as PWM mode, below code can't be interrupted */
	uint32_t status = __get_PRIMASK();
    __disable_irq ();
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_pin, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_pin, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_config_ptr->mode);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_pin, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_config_ptr->mode);

	__set_PRIMASK(status);
}

/**
********************************************************************************
** \brief pwm output brake mode
**        1. low side drive signal are high, high side dirve signal off
** \param [in] none
** \retval	 none
*******************************************************************************/
__RAM_FUNC void PWM_M0_OutputBrake(void)
{
	//if PWM already in brake status, don't need to execute code again
	if(PWM_M0_Status == PWM_OUTPUT_BRAKE) return;
	
	/* configure driver signal GPIO output register as passive status */
	if(PWM_CCU8_M0_U.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_pin);
	}
	if(PWM_CCU8_M0_V.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_pin);
	}
	if(PWM_CCU8_M0_W.config_ptr->ccu8_cc8_slice_timer_ptr->passive_level_out0 == XMC_CCU8_SLICE_OUTPUT_PASSIVE_LEVEL_LOW) {
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_pin);
	} else {
		XMC_GPIO_SetOutputHigh(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin);
		XMC_GPIO_SetOutputLow(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_pin);
	}

	/* configure driver signal pin as GPIO mode, below code can't be interrupted */
	uint32_t status = __get_PRIMASK();
    __disable_irq ();
	PWM_M0_Status = PWM_OUTPUT_BRAKE;
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_U.config_ptr->gpio_ch1_out1_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_V.config_ptr->gpio_ch1_out1_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out0_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	XMC_GPIO_SetMode(PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_ptr, PWM_CCU8_M0_W.config_ptr->gpio_ch1_out1_pin, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
	__set_PRIMASK(status);
	PWM_M0_WriteCompareMax();
}

/**
********************************************************************************
** \brief start PWM timer counter
**        1. sw trigger u,v,w and algorithm timer start sychnorize
** \param [in] none
** \retval	 none
*******************************************************************************/
void PWM_M0_TimerStart(void)
{
  PWM_M0_OutputDisable();

  /* clear IDLE mode for the slice */
  XMC_CCU8_EnableClock(PWM_CCU8_M0_U.ccu8_module_ptr, PWM_CCU8_M0_U.slice_number);
  XMC_CCU8_EnableClock(PWM_CCU8_M0_V.ccu8_module_ptr, PWM_CCU8_M0_V.slice_number);
  XMC_CCU8_EnableClock(PWM_CCU8_M0_W.ccu8_module_ptr, PWM_CCU8_M0_W.slice_number);
  XMC_CCU8_EnableClock(PWM_CCU8_M0_Trigger.ccu8_module_ptr, PWM_CCU8_M0_Trigger.slice_number);

  /* configure slice event 0 as timer start signal */
  XMC_CCU8_SLICE_StartConfig(PWM_CCU8_M0_U.ccu8_slice_ptr, PWM_CCU8_M0_U.config_ptr->ext_start_event, PWM_CCU8_M0_U.config_ptr->ext_start_mode);
  XMC_CCU8_SLICE_StartConfig(PWM_CCU8_M0_V.ccu8_slice_ptr, PWM_CCU8_M0_V.config_ptr->ext_start_event, PWM_CCU8_M0_V.config_ptr->ext_start_mode);
  XMC_CCU8_SLICE_StartConfig(PWM_CCU8_M0_W.ccu8_slice_ptr, PWM_CCU8_M0_W.config_ptr->ext_start_event, PWM_CCU8_M0_W.config_ptr->ext_start_mode);
  XMC_CCU8_SLICE_StartConfig(PWM_CCU8_M0_Trigger.ccu8_slice_ptr, PWM_CCU8_M0_Trigger.config_ptr->ext_start_event, PWM_CCU8_M0_Trigger.config_ptr->ext_start_mode);

  /* Start CCU80 slice timer from global SCU CCU80 bit signal */
  XMC_SCU_SetCcuTriggerHigh(XMC_SCU_CCU_TRIGGER_CCU80);

  /* Disconnect SCU CCU80 global signal for other slice use*/
  XMC_CCU8_SLICE_StartConfig(PWM_CCU8_M0_U.ccu8_slice_ptr,XMC_CCU8_SLICE_EVENT_NONE, PWM_CCU8_M0_U.config_ptr->ext_start_mode);
  XMC_CCU8_SLICE_StartConfig(PWM_CCU8_M0_V.ccu8_slice_ptr, XMC_CCU8_SLICE_EVENT_NONE, PWM_CCU8_M0_V.config_ptr->ext_start_mode);
  XMC_CCU8_SLICE_StartConfig(PWM_CCU8_M0_W.ccu8_slice_ptr, XMC_CCU8_SLICE_EVENT_NONE, PWM_CCU8_M0_W.config_ptr->ext_start_mode);
  XMC_CCU8_SLICE_StartConfig(PWM_CCU8_M0_Trigger.ccu8_slice_ptr, XMC_CCU8_SLICE_EVENT_NONE, PWM_CCU8_M0_Trigger.config_ptr->ext_start_mode);

  /* set SCU CCU80 global signal to low*/
  XMC_SCU_SetCcuTriggerLow(XMC_SCU_CCU_TRIGGER_CCU80);

  /* clear trap signal */
  PWM_M0_TrapClear();
  PWM_M0_TrapEnable();
}

__RAM_FUNC void PWM_M0_UpdateCCBuff(stc_svm_gen_t *pstcVal) //call in PWM interrupt
{
	#if(SHUNT_M0_NUM == 1)
		if(RunDir == CW)
		{
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_U.ccu8_slice_ptr,pstcVal->i16AonUp);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_V.ccu8_slice_ptr,pstcVal->i16BonUp);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_W.ccu8_slice_ptr,pstcVal->i16ConUp);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_U.ccu8_slice_ptr,pstcVal->i16AonDown);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_V.ccu8_slice_ptr,pstcVal->i16BonDown);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_W.ccu8_slice_ptr,pstcVal->i16ConDown);
		}
		else
		{
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_U.ccu8_slice_ptr,pstcVal->i16BonUp);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_V.ccu8_slice_ptr,pstcVal->i16AonUp);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_W.ccu8_slice_ptr,pstcVal->i16ConUp);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_U.ccu8_slice_ptr,pstcVal->i16BonDown);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_V.ccu8_slice_ptr,pstcVal->i16AonDown);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_W.ccu8_slice_ptr,pstcVal->i16ConDown);
		}
		XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_Trigger.ccu8_slice_ptr,pstcVal->i16AdcTrigCCT2);
		XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_Trigger.ccu8_slice_ptr,pstcVal->i16AdcTrigCCT1);

		XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_Trigger.ccu8_module_ptr, PWM_CCU8_M0_Trigger.shadow_txfr_msk);
		XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_U.ccu8_module_ptr, PWM_CCU8_M0_U.shadow_txfr_msk);
    	XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_V.ccu8_module_ptr, PWM_CCU8_M0_V.shadow_txfr_msk);
    	XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_W.ccu8_module_ptr, PWM_CCU8_M0_W.shadow_txfr_msk);
	#else

			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_U.ccu8_slice_ptr,pstcVal->i16Aon);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_V.ccu8_slice_ptr,pstcVal->i16Bon);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_W.ccu8_slice_ptr,pstcVal->i16Con);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_U.ccu8_slice_ptr,pstcVal->i16Aon);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_V.ccu8_slice_ptr,pstcVal->i16Bon);
			XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_W.ccu8_slice_ptr,pstcVal->i16Con);

		XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_U.ccu8_module_ptr, PWM_CCU8_M0_U.shadow_txfr_msk);
    	XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_V.ccu8_module_ptr, PWM_CCU8_M0_V.shadow_txfr_msk);
    	XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_W.ccu8_module_ptr, PWM_CCU8_M0_W.shadow_txfr_msk);
	#endif
}

__RAM_FUNC void PWM_M0_UpdateBrakeCCBuff(uint16_t compValue) //call in PWM interrupt
{
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_U.ccu8_slice_ptr,compValue);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_V.ccu8_slice_ptr,compValue);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(PWM_CCU8_M0_W.ccu8_slice_ptr,compValue);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_U.ccu8_slice_ptr,compValue);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_V.ccu8_slice_ptr,compValue);
	XMC_CCU8_SLICE_SetTimerCompareMatchChannel2(PWM_CCU8_M0_W.ccu8_slice_ptr,compValue);

	XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_U.ccu8_module_ptr, PWM_CCU8_M0_U.shadow_txfr_msk);
	XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_V.ccu8_module_ptr, PWM_CCU8_M0_V.shadow_txfr_msk);
	XMC_CCU8_EnableShadowTransfer(PWM_CCU8_M0_W.ccu8_module_ptr, PWM_CCU8_M0_W.shadow_txfr_msk);

}

/**
********************************************************************************
** \brief MCU software reset 
**        
** \param [in] none
** \retval	 none
*******************************************************************************/
void MCU_Reset(void)
{
	//XMC_SCU_RESET_AssertMasterReset();//reset MCU and all peripheral
}

/**
********************************************************************************
** \brief read over current GPIO input signal 
**        
** \param [in] none
** \retval	 none
*******************************************************************************/
uint8_t MCU_FO_InputRead(void)
{
	return(XMC_GPIO_GetInput(P0_6));//P0_12
}

/**
********************************************************************************
** \brief  turn on/off board AC line charge relay. Relay Pin is configured in Dave IDE
**        
** \param [in] none
** \retval	 none
*******************************************************************************/
void MCU_Relay_OutputWrite(uint8_t level)
{
	if(level == 0)
	{
		//XMC_GPIO_SetOutputLevel(RELAY.gpio_port, RELAY.gpio_pin, XMC_GPIO_OUTPUT_LEVEL_LOW);
	}
	else
	{
		//XMC_GPIO_SetOutputLevel(RELAY.gpio_port, RELAY.gpio_pin, XMC_GPIO_OUTPUT_LEVEL_HIGH);
	}
}


/**
********************************************************************************
** \brief turn on alarm led. LED is configured in Dave IDE
**        
** \param [in] none
** \retval	 none
*******************************************************************************/
void LED_Status_ON(void)
{
	static uint8_t s_u8LedInited = 0;
	if (!s_u8LedInited)
	{
		XMC_GPIO_SetMode(XMC_GPIO_PORT0, 11, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
		s_u8LedInited = 1;
	}
	XMC_GPIO_SetOutputLevel(XMC_GPIO_PORT0, 11, XMC_GPIO_OUTPUT_LEVEL_LOW);
}

/**
********************************************************************************
** \brief turn off alarm led. P0.11, active-low
**
** \param [in] none
** \retval	 none
*******************************************************************************/
void LED_Status_OFF(void)
{
	XMC_GPIO_SetOutputLevel(XMC_GPIO_PORT0, 11, XMC_GPIO_OUTPUT_LEVEL_HIGH);
}

/**
********************************************************************************
** \brief start read ADC back ground adc channel
**        Adc_i16RsltOfAdc table is the same with XMC13/14 ADC group 
** \param [in] none
** \retval	 none
*******************************************************************************/
//int16_t readPhaseU;

void ADC_M0_ReadBackGroundChannel(void)
{
	Adc_i16RsltOfAdc[ADC_GRP_VDC_NUM][ADC_CH_VDC] = XMC_VADC_GROUP_GetResult(ADC_GRP_VDC, ADC_CH_VDC);
	//Adc_i16RsltOfAdc[ADC_GRP_VSP_NUM][ADC_CH_VSP] = XMC_VADC_GROUP_GetResult(ADC_GRP_VSP, ADC_CH_VSP);
	Adc_i16RsltOfAdc[ADC_GRP_BOARD_TEMP_NUM][ADC_CH_BOARD_TEMP] = XMC_VADC_GROUP_GetResult(ADC_GRP_BOARD_TEMP, ADC_CH_BOARD_TEMP);
	Adc_i16RsltOfAdc[ADC_GRP_MOTOR_TEMP_NUM][ADC_CH_MOTOR_TEMP] = XMC_VADC_GROUP_GetResult(ADC_GRP_MOTOR_TEMP, ADC_CH_MOTOR_TEMP);	
}

/**
********************************************************************************
** \brief read 3 shunt current 
**        this functon only for 3 shunt application
** \param [in] u8dualShuntSmaleFlag: flag set by svpwm when PWM duty reach setting 
** \param [in] u8SvpwmSectorPre: previous svpwm sector

** \retval	 none
*******************************************************************************/

__RAM_FUNC void ADC_M0_ReadShunt3CurrentChannel(uint8_t u8dualShuntSmaleFlag, uint8_t u8SvpwmSectorPre)
{
	#if(3 == SHUNT_M0_NUM)
	if(u8dualShuntSmaleFlag == 0) //sample 3 shunt current
	{
		Adc_i16RsltOf3Shunt[CH_U] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_U, ADC_M0_CH_U);
		Adc_i16RsltOf3Shunt[CH_V] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_V, ADC_M0_CH_V);
		Adc_i16RsltOf3Shunt[CH_W] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_W, ADC_M0_CH_W);
		//readPhaseU = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_W, ADC_M0_CH_W);
	}
	else
	{
		if((u8SvpwmSectorPre == 2) || (u8SvpwmSectorPre == 3))//assign V,W to VADC group0 and 1
		{
			Adc_i16RsltOf3Shunt[CH_V] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_V, ADC_M0_CH_V);//G0CH3 I_V
			Adc_i16RsltOf3Shunt[CH_W] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_W, ADC_M0_CH_W);//G1CH3 I_W
		}
		else if((u8SvpwmSectorPre == 4) || (u8SvpwmSectorPre == 6))//assign V,U to VADC group0 and 1 
		{
			Adc_i16RsltOf3Shunt[CH_U] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_U, ADC_M0_CH_U);//G0CH2 I_U
			Adc_i16RsltOf3Shunt[CH_V] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_V, ADC_M0_CH_V);//G1CH2 I_V
		}
		else if((u8SvpwmSectorPre == 1) || (u8SvpwmSectorPre == 5))//assign W,U to VADC group0 and 1
		{
			Adc_i16RsltOf3Shunt[CH_W] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_W, ADC_M0_CH_W);//G0CH4 I_W
			Adc_i16RsltOf3Shunt[CH_U] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_U, ADC_M0_CH_U);//G1CH4 I_U
		}
	}
	#endif
}

/**
********************************************************************************
** \brief read adc data
** \param [in] u8dualShuntSmaleFlag: flag set by svpwm when PWM duty reach setting. Only for 3 shunt applicaiton 
** \param [in] u8SvpwmSectorPre: previous svpwm sector. Only for 3 shunt applicaiton 
** \retval	 read out the u, or u,v or u,v,w current
*******************************************************************************/
__RAM_FUNC void ADC_M0_ReadCurrentAd(uint8_t u8dualShuntSmaleFlag, uint8_t u8SvpwmSectorPre) //called in ADC interrupt
{
	#if(SHUNT_M0_NUM == 1)
		Adc_i16RsltOfAdc[ADC_M0_GRP_IDC_NUM][ADC_M0_CH_IDC] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_IDC, ADC_M0_CH_IDC);
		Adc_i16RsltOfAdc[ADC_M0_GRP_IDC_NUM_ALIAS][ADC_M0_CH_IDC_ALIAS] = XMC_VADC_GROUP_GetResult(ADC_M0_GRP_IDC_ALIAS, ADC_M0_CH_IDC_ALIAS);
	#elif(SHUNT_M0_NUM == 2)//电流采样极性反了，需要用4095-ADC值
		Adc_i16RsltOfAdc[ADC_M0_GRP_U_NUM][ADC_M0_CH_U] = 4095 - XMC_VADC_GROUP_GetResult(ADC_M0_GRP_U, ADC_M0_CH_U);
		Adc_i16RsltOfAdc[ADC_M0_GRP_W_NUM][ADC_M0_CH_W] = 4095 - XMC_VADC_GROUP_GetResult(ADC_M0_GRP_W, ADC_M0_CH_W);
		Adc_i16RsltOfAdc_raw[ADC_M0_GRP_U_NUM] =  XMC_VADC_GROUP_GetResult(ADC_M0_GRP_U, ADC_M0_CH_U);
		Adc_i16RsltOfAdc_raw[ADC_M0_GRP_W_NUM] =  XMC_VADC_GROUP_GetResult(ADC_M0_GRP_W, ADC_M0_CH_W);
	#else 
		ADC_M0_ReadShunt3CurrentChannel(u8dualShuntSmaleFlag, u8SvpwmSectorPre);
	#endif
}

/**
********************************************************************************
** \brief trigger 2 channel synch-sample  in 3 shunt application 
**        
** \param [in] u8dualShuntSmaleFlag: flag set by svpwm when PWM duty reach setting 
** \param [in] u8SvpwmSector: svpwm sector

** \retval	 none
*******************************************************************************/
__RAM_FUNC void ADC_M0_Trigger(uint8_t u8dualShuntSmaleFlag, uint8_t u8SvpwmSector)
{
 	if(u8dualShuntSmaleFlag == 1)
 	{
 		/*******Group0 is master so set the Group0 scan channel**************/
		if((u8SvpwmSector == 2) || (u8SvpwmSector == 3)) //assign V,W to VADC group0 and 1
		{
			XMC_VADC_GROUP_ScanAddMultipleChannels(VADC0_GROUP_PTR, 0x06);//channel 1,2 0000 0110
		}
		else if((u8SvpwmSector == 4) || (u8SvpwmSector == 6)) //assign V,U to VADC group0 and 1
		{
			XMC_VADC_GROUP_ScanAddMultipleChannels(VADC0_GROUP_PTR, 0x03);//channel 0,1 0000 0011
		}
		else if((u8SvpwmSector == 1) || (u8SvpwmSector == 5)) //assign W,U to VADC group0 and 1
		{
			XMC_VADC_GROUP_ScanAddMultipleChannels(VADC0_GROUP_PTR, 0x05);//channel 0,2 0000 0101
		}
 	}
	else
	{
		XMC_VADC_GROUP_ScanAddMultipleChannels(VADC0_GROUP_PTR, 0x07);//channel 0,1,2 0000 0111
	}
}
void ADC_M0_3ShuntInit(void)
{
	#if(3 == SHUNT_M0_NUM)		//add w phase current sample channel based on the 2shunts code 
		XMC_VADC_GROUP_ScanAddMultipleChannels(VADC0_GROUP_PTR, 0x07);//channel 7 and channel6,channel5 1110 0000
	#endif
}




//MU-Series-encoder
int8_t AngleSensorMU200_Init()
{
    uint32_t retry;
    delay_ms(50);
    MU200_rx_init[0] = 0U;
    for (retry = 0U; retry < ANGLE_SENSOR_INIT_RETRY_MAX; ++retry)
    {
        if ((!SPI_MASTER_1.runtime->tx_busy) && (!SPI_MASTER_1.runtime->rx_busy) &&
            (SPI_MASTER_Transfer(&SPI_MASTER_1, MU200_tx_init, MU200_rx_init, 2U) ==
             SPI_MASTER_STATUS_SUCCESS) &&
            (MU200_rx_init[0] == MU200_tx_init[0]))
        {
            return (int8_t)SPI_MASTER_STATUS_SUCCESS;
        }
    }
    return (int8_t)SPI_MASTER_STATUS_FAILURE;
}

int32_t AngleSensorMU200_Read()
{
	int32_t readValue_SPI1;
//  DIGITAL_IO_SetOutputLow(&SPI1_CS);
	while (SPI_MASTER_1.runtime->tx_busy || SPI_MASTER_1.runtime->rx_busy) 
	{
		;
	}
	if (!SPI_MASTER_1.runtime->tx_busy && !SPI_MASTER_1.runtime->rx_busy) {

			SPI_MASTER_Transfer(&SPI_MASTER_1, MU200_tx_buffer, &MU200_rx_buffer[2], 4);
//  DIGITAL_IO_SetOutputHigh(&SPI1_CS);
	}
	readValue_SPI1 = (((MU200_rx_buffer[3]&0xFF)<<11)|((MU200_rx_buffer[4])<<3)|(MU200_rx_buffer[5]>>5));
	return readValue_SPI1;
}

int8_t AngleSensorMU128_Init()
{
    uint32_t retry;
    MU128_rx_init[0] = 0U;
    for (retry = 0U; retry < ANGLE_SENSOR_INIT_RETRY_MAX; ++retry)
    {
        if ((!SPI_MASTER_0.runtime->tx_busy) && (!SPI_MASTER_0.runtime->rx_busy) &&
            (SPI_MASTER_Transfer(&SPI_MASTER_0, MU128_tx_init, MU128_rx_init, 2U) ==
             SPI_MASTER_STATUS_SUCCESS) &&
            (MU128_rx_init[0] == MU128_tx_init[0]))
        {
            return (int8_t)SPI_MASTER_STATUS_SUCCESS;
        }
    }
    return (int8_t)SPI_MASTER_STATUS_FAILURE;
}
int32_t AngleSensorMU128_Read()
{
//  DIGITAL_IO_SetOutputLow(&SPI0_CS);
	int32_t readValue_SPI0;
	while (SPI_MASTER_0.runtime->tx_busy || SPI_MASTER_0.runtime->rx_busy) 
	{
		;
	}
	if (!SPI_MASTER_0.runtime->tx_busy && !SPI_MASTER_0.runtime->rx_busy) {

			SPI_MASTER_Transfer(&SPI_MASTER_0, MU128_tx_buffer, &MU128_rx_buffer[2], 4);
//  DIGITAL_IO_SetOutputHigh(&SPI0_CS);
	}
	readValue_SPI0 = (((MU128_rx_buffer[3]&0xFF)<<11)|((MU128_rx_buffer[4])<<3)|(MU128_rx_buffer[5]>>5));
	return readValue_SPI0;
}

static void EncoderSpi_SetPinsHighImpedance(const SPI_MASTER_t *handle)
{
    uint32_t index;

    XMC_GPIO_SetHardwareControl(handle->config->mosi_0_pin->port,
        handle->config->mosi_0_pin->pin, XMC_GPIO_HWCTRL_DISABLED);
    XMC_GPIO_SetMode(handle->config->mosi_0_pin->port,
        handle->config->mosi_0_pin->pin, XMC_GPIO_MODE_INPUT_TRISTATE);
    XMC_GPIO_SetMode(handle->config->mosi_1_pin->port,
        handle->config->mosi_1_pin->pin, XMC_GPIO_MODE_INPUT_TRISTATE);
    XMC_GPIO_SetMode(handle->config->sclk_out_pin->port,
        handle->config->sclk_out_pin->pin, XMC_GPIO_MODE_INPUT_TRISTATE);

    for (index = 0U; index < handle->config->slave_select_lines; ++index)
    {
        if (handle->config->slave_select_pin[index] != NULL)
        {
            XMC_GPIO_SetOutputHigh(handle->config->slave_select_pin[index]->port,
                handle->config->slave_select_pin[index]->pin);
            XMC_GPIO_SetMode(handle->config->slave_select_pin[index]->port,
                handle->config->slave_select_pin[index]->pin,
                XMC_GPIO_MODE_INPUT_TRISTATE);
        }
    }
}

static void EncoderSpi_ResetRuntime(SPI_MASTER_t *handle)
{
    XMC_USIC_CH_TXFIFO_Flush(handle->channel);
    XMC_USIC_CH_RXFIFO_Flush(handle->channel);
    handle->runtime->tx_busy = false;
    handle->runtime->rx_busy = false;
    handle->runtime->tx_data = NULL;
    handle->runtime->rx_data = NULL;
}

uint8_t EncoderSpi_BusRelease(void)
{
#if (MOTOR_ENCODER_SPI_ENABLE == 0U)
    return 0U;
#else
    XMC_SPI_CH_STATUS_t spi0_status;
    XMC_SPI_CH_STATUS_t spi1_status;

    /* 先阻止电机中断发起下一次传输，再撤销片选并释放引脚。 */
    Motor0_u8EncoderSpiActive = 0U;
    Motor0_u8EncoderSpiSyncPending = 0U;

    XMC_SPI_CH_DisableSlaveSelect(SPI_MASTER_0.channel);
    XMC_SPI_CH_DisableSlaveSelect(SPI_MASTER_1.channel);
    spi0_status = XMC_SPI_CH_Stop(SPI_MASTER_0.channel);
    spi1_status = XMC_SPI_CH_Stop(SPI_MASTER_1.channel);

    /* 即使 USIC 报忙，也优先切断 GPIO 输出，确保不会和外部主机争用。 */
    EncoderSpi_ResetRuntime(&SPI_MASTER_0);
    EncoderSpi_ResetRuntime(&SPI_MASTER_1);
    EncoderSpi_SetPinsHighImpedance(&SPI_MASTER_0);
    EncoderSpi_SetPinsHighImpedance(&SPI_MASTER_1);
    return ((spi0_status == XMC_SPI_CH_STATUS_OK) &&
            (spi1_status == XMC_SPI_CH_STATUS_OK)) ? 1U : 0U;
#endif
}

uint8_t EncoderSpi_BusAcquire(void)
{
#if (MOTOR_ENCODER_SPI_ENABLE == 0U)
    return 0U;
#else
    if (Motor0_u8EncoderSpiActive != 0U)
    {
        return 1U;
    }

    EncoderSpi_ResetRuntime(&SPI_MASTER_0);
    EncoderSpi_ResetRuntime(&SPI_MASTER_1);
    if ((SPI_MASTER_Init(&SPI_MASTER_0) != SPI_MASTER_STATUS_SUCCESS) ||
        (SPI_MASTER_Init(&SPI_MASTER_1) != SPI_MASTER_STATUS_SUCCESS) ||
        (AngleSensorMU200_Init() != (int8_t)SPI_MASTER_STATUS_SUCCESS) ||
        (AngleSensorMU128_Init() != (int8_t)SPI_MASTER_STATUS_SUCCESS))
    {
        (void)EncoderSpi_BusRelease();
        return 0U;
    }

    /* 第一个中断采样只建立新的角度/速度基准，禁止产生虚假速度。 */
    Motor0_u8EncoderSpiSyncPending = 1U;
    Motor0_u8EncoderSpiActive = 1U;
    return 1U;
#endif
}
