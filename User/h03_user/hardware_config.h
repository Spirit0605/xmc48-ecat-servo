/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: hardware_config.h
 ** Description:
 ** 1. shunt number setting, AD sample settting
 ** 2. PWM kill settting
 ** 3. motor control mode setting
 ** 4. GPIO setting
 ** 5. system fault code setting
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __HW_CFG_H__
#define __HW_CFG_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/
#define HARDWARE_BOARD_TEST	   FALSE // Enable or disable hardware AD sample test

//#define uCPROBE_GUI_OSCILLOSCOPE TRUE //YQY-030035
#define uCPROBE_GUI_OSCILLOSCOPE FALSE
/*******************************************************************************
** MCU hardware MATH enable or disable: 
*******************************************************************************/
#define MOTOR0_MATH_EN	FALSE  // Enable or disable MATH function

/*******************************************************************************
** MCU PWM Kill or Trap Enable or disable: 
*******************************************************************************/
#define MOTOR0_TRAP_EN	TRUE  // Enable or disable trap or kill function

/*******************************************************************************
** motor type: 
*******************************************************************************/
#define MOTOR0_TYPE     MOTOR_BLDC   // motor 0 shunt number

/*******************************************************************************
** motor shunt number define: 1, 2 or 3
*******************************************************************************/
#define SHUNT_M0_NUM    	2      // motor 0 shunt number

/*******************************************************************************
** ADC sample parameter configure
*******************************************************************************/
#define ADC_DigitBit       12    // ADC sample precision bit: 12 bit. Fixed not change
#define ADC_VOLT_REF	  (3.3f) // ADC reference voltage value: 5V or 3.3V 

#define ADC_CH_VDC    		4 	 // P14.12, G1.CH4   
#define ADC_GRP_VDC   		VADC1_GROUP_PTR
#define ADC_GRP_VDC_NUM     VADC1_GROUP_NUM
#define ADC_VDC_GAIN		31.3f//for Vbus

// #define ADC_CH_VSP    		7 	// P2.5, G1.CH7  
// #define ADC_GRP_VSP   		VADC1_GROUP_PTR
// #define ADC_GRP_VSP_NUM     VADC1_GROUP_NUM

#define ADC_CH_BOARD_TEMP    		4 	// P15.4, G2.CH4  
#define ADC_GRP_BOARD_TEMP   	   VADC2_GROUP_PTR
#define ADC_GRP_BOARD_TEMP_NUM     VADC2_GROUP_NUM
#define ADC_CH_MOTOR_TEMP    		6 	// P15.14, G3.CH6, 电机NTC
#define ADC_GRP_MOTOR_TEMP   	   VADC3_GROUP_PTR
#define ADC_GRP_MOTOR_TEMP_NUM     VADC3_GROUP_NUM

#if (SHUNT_M0_NUM == 1)
    #define ADC_M0_CH_IDC        		1 /** P2.7, G1.CH1                    */
    #define ADC_M0_GRP_IDC   	   		VADC1_GROUP_PTR
    #define ADC_M0_GRP_IDC_NUM   		VADC1_GROUP_NUM

    #define ADC_M0_CH_IDC_ALIAS         0 /** G1.CH0                          */
    #define ADC_M0_GRP_IDC_ALIAS        VADC1_GROUP_PTR
    #define ADC_M0_GRP_IDC_NUM_ALIAS    VADC1_GROUP_NUM

    #define ADC_M0_SHUNT_RS     (0.25f) /** current sample resistance     */
    #define ADC_M0_SHUNT_GAIN   (0.917f) /** current sample gain             */
    #define ADC_M0_OffsetAD	   (341)
    #define ADC_M0_OffsetBias   (80)  
#endif

#if (SHUNT_M0_NUM == 2)
	#define ADC_M0_CH_U 			0 /** P14.0, G0.CH0						  */
	#define ADC_M0_GRP_U			VADC0_GROUP_PTR
	#define ADC_M0_GRP_U_NUM		VADC0_GROUP_NUM

	#define ADC_M0_CH_W 			0 /** P14.4, G2.CH0 					  */
	#define ADC_M0_GRP_W			VADC2_GROUP_PTR
	#define ADC_M0_GRP_W_NUM		VADC2_GROUP_NUM

    #if (MOTOR_TYPE == MOTOR_TYPE_75NM) || \
        (MOTOR_TYPE == MOTOR_TYPE_28NM) || (MOTOR_TYPE == MOTOR_TYPE_45NM)
    /* 75/28/45 Nm：采样电阻1 mΩ，28/45 Nm其余参数暂用30 Nm初值。 */
    #define ADC_M0_SHUNT_RS      (0.002f) /** current sample resistance      */
    #elif (MOTOR_TYPE == MOTOR_TYPE_30NM) /* 30 Nm：采样电阻2 mΩ。 */
    #define ADC_M0_SHUNT_RS      (0.002f) /** current sample resistance      */
    #else
    #error Unsupported MOTOR_TYPE for current shunt resistance
    #endif
    #define ADC_M0_SHUNT_GAIN    (20.0f) /** current sample gain            */
    #define ADC_M0_OffsetAD	    (2048)
    #define ADC_M0_OffsetBias    (150) 
#endif

#if (SHUNT_M0_NUM == 3) 
/***********I_U P2.9  G0.CH2 G1.CH4***********/
/***********I_V P2.10 G0.CH3 G1.CH2***********/
/***********I_W P2.11 G0.CH4 G1.CH3***********/
/**
 * when use 3 shunt ADC sample, after the duty reach setting value, 
 * in order to rise output duty, use 2 shunt synchronized sample
 * for example: ADC_M0_CH_U/ADC_M0_CH_U_SYNC are both used to sample u phase current in different sector
 *
 * VADC group0,group1 will synchronized sample 1 shunt voltage depend on the different SVPWM sector
 * VADC background scan will sample DC bus voltage and temperature voltage
 * Shunt voltage is set as P2.9(VADC G0.CH2 G1.CH4), P2.10 (G0.CH3 G1.CH2), P2.11 (VADC G0.CH4 G1.CH3)
 * VADC G0 ch2 channel is synchronized with G1 ch2 channel
 * VADC G0 ch3 channel is synchronized with G1 ch3 channel
 * VADC G0 ch4 channel is synchronized with G1 ch4 channel
 * When scan mode sample complete, interrupt will generate
 * The back ground channel is triggered from the CCU8 u phase drive timer's period event.
 * VADC back ground doesn't generate interrupt
 * Note: G0 and G1 Synchronize channel must the same. Suggest select P2.9, P2.10, P2.11 channel
 */

#define CH_U 	0
#define CH_V 	1
#define CH_W	2

#define ADC_M0_CH_U        		0 /** P14.13, G1.CH5                                */
#define ADC_M0_GRP_U   	   	   VADC0_GROUP_PTR
#define ADC_M0_GRP_U_NUM   	   VADC0_GROUP_NUM

#define ADC_M0_CH_U_SYNC        4 /** P2.9, G1.CH4                                */
#define ADC_M0_GRP_U_SYNC   	   VADC1_GROUP_PTR
#define ADC_M0_GRP_U_NUM_SYNC   VADC1_GROUP_NUM

#define ADC_M0_CH_V    	   		1 /** P14.14, G1.CH6                               */
#define ADC_M0_GRP_V   	   		VADC0_GROUP_PTR
#define ADC_M0_GRP_V_NUM   		VADC0_GROUP_NUM

#define ADC_M0_CH_V_SYNC    	   3 /** P2.10, G0.CH3                               */
#define ADC_M0_GRP_V_SYNC   	   VADC0_GROUP_PTR
#define ADC_M0_GRP_V_NUM_SYNC   VADC0_GROUP_NUM

#define ADC_M0_CH_W    	   		2 /** P14.15, G1.CH7                               */
#define ADC_M0_GRP_W   	   		VADC0_GROUP_PTR
#define ADC_M0_GRP_W_NUM   		VADC0_GROUP_NUM

#define ADC_M0_CH_W_SYNC    	   3 /** P2.11, G1.CH3                               */
#define ADC_M0_GRP_W_SYNC   	   VADC1_GROUP_PTR
#define ADC_M0_GRP_W_NUM_SYNC   VADC1_GROUP_NUM

#define ADC_M0_SHUNT_RS           (0.001f) /** current sample resistance           */
#define ADC_M0_SHUNT_GAIN        (15.0f) /** current sample gain                 */
#define ADC_M0_OffsetAD	       (2048)//(3103)
#define ADC_M0_OffsetBias        (150)    
#endif

/*******************************************************************************
** PWM Trap or Kill selection:PWM_KILL_ByTrapSignal, PWM_KILL_ByGPIOIsr
*******************************************************************************/
#define PWM_MOTOR0_KILL_MODE      PWM_KILL_ByTrapSignal
#define PWM_MOTOR1_KILL_MODE      PWM_KILL_ByTrapSignal
#define PWM_KILL_ACTIVE			  0    // 0: low or 1: high

/*******************************************************************************
** command source, default are all disabled. not implement in this project
*******************************************************************************/
#define VSP_SPDCMD_EN        FALSE  /** TRUE: enable potentiometer as command */
#define PWM_SPDCMD_EN        FALSE  /** TRUE: enable PWM input as command     */

/*******************************************************************************
** GPIO define
*******************************************************************************/
//#define LED_ON     0  /** warning led on status: 0 or 1                       */
#define RELAY_ON   1  /** board relay on status: 0 or 1                       */
#define RELAY_TRUN_ON_VBUS	0//140  /* only VDC > this settig value, relay can turn on*/

/*******************************************************************************
** 系统故障代码：Motor0_stcRunPar.u32FaultCode
*******************************************************************************/
#define ERROR_NONE                 0x0000     /** 无故障                         */
#define ERROR_LOCK                 0x0001     /** 电机堵转或失步                 */
#define ERROR_LOSE                 0x0002     /** 电机缺相                       */
#define ERROR_SWOC                 0x0004     /** 电机软件过流                   */
#define ERROR_HWOC                 0x0008     /** 电机硬件过流                   */
#define ERROR_ADOFFSET             0x0010     /** 电路板 ADC 中点偏移异常        */
#define ERROR_DCOVER               0x0020     /** 直流母线过压                   */
#define ERROR_DCUNDER              0x0040     /** 直流母线欠压                   */
#define ERROR_IPM_TEMP_OVER        0x0080     /** IPM 智能功率模块过温           */
#define ERROR_COM_LOSE             0x0100     /** 通信丢失                       */
#define ERROR_POWER_OVER           0x0200     /** 电机功率超限                   */
#define ERROR_MOTORTEMP_OVER       0x0400     /** 电机温度过高                   */
#define ERROR_VAC_UNDER            0x0800     /** 交流输入电压欠压               */
#define ERROR_CLASSB_ERROR         0x1000     /** Class B 安全检测故障           */
#define ERROR_AVER_SWOC            0x2000     /** 电机软件平均电流过流           */
#define ERROR_OVER_SPEED           0x4000     /** 电机超速保护                   */
#define ERROR_ANGLE_SENSOR         0x8000     /** 角度传感器故障保护             */
#define ERROR_OVERLOAD             0x00010000 /** I²t 过载保护                   */
#define ERROR_FOLLOWING            0x00020000 /** CiA402 位置跟随误差            */
#define ERROR_POSITION_LIMIT       0x00040000 /** 实际位置超出0x607D软件限位     */
#define ERROR_REPEATED_DC          0          /** DC反复故障锁存(非bit位,独立标志) */

/*******************************************************************************
** 系统故障警告 LED 闪烁周期
*******************************************************************************/
#define ERROR_LOCK_FLICK           2          /** 电机堵转或失步警告灯闪烁周期   */
#define ERROR_LOSE_FLICK           3          /** 电机缺相警告灯闪烁周期         */
#define ERROR_SWOC_FLICK           4          /** 软件过流警告灯闪烁周期         */
#define ERROR_HWOC_FLICK           5          /** 硬件过流警告灯闪烁周期         */
#define ERROR_ADOFFSET_FLICK       6          /** ADC 中点偏移警告灯闪烁周期     */
#define ERROR_DCOVER_FLICK         7          /** 直流母线过压警告灯闪烁周期     */
#define ERROR_DCUNDER_FLICK        8          /** 直流母线欠压警告灯闪烁周期     */
#define ERROR_IPM_TEMP_OVER_FLICK  9          /** IPM 模块过温警告灯闪烁周期     */
#define ERROR_COM_LOSE_FLICK       10         /** 通信丢失警告灯闪烁周期         */
#define ERROR_POWER_OVER_FLICK     11         /** 电机功率超限警告灯闪烁周期     */
#define ERROR_MOTORTEMP_OVER_FLICK 12         /** 电机过温警告灯闪烁周期         */
#define ERROR_VAC_UNDER_FLICK      13         /** 交流输入欠压警告灯闪烁周期     */
#define ERROR_CLASSB_ERROR_FLICK   14         /** Class B 故障警告灯闪烁周期     */

/*******************************************************************************
** Class B 安全检测功能使能配置
*******************************************************************************/
#define IEC60730_EN           FALSE /** 使能或禁用 Class B 安全检测总功能    */

#define IEC60730_FLASH_EN     TRUE  /** 使能或禁用 Class B Flash 检测功能    */
#define IEC60730_RAM_EN       TRUE  /** 使能或禁用 Class B RAM 检测功能      */
#define IEC60730_REGISTER_EN  TRUE  /** 使能或禁用 Class B 寄存器检测功能    */
#define IEC60730_INT_EN       TRUE  /** 使能或禁用 Class B 中断检测功能      */
#define IEC60730_CLOCK_EN     TRUE  /** 使能或禁用 Class B 时钟检测功能      */


/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
                          
/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/

#endif /* __HW_CFG_H__ */

