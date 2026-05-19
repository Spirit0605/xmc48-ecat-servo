/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: main.c
 ** Description: 
 **            (1) Project power on inital
 **            (2) watch dog and systick timer handler
 **            (3) TSE calibration in 100ms timer event in while loop
 **            (4) power on relay and motor control start or stop control in while loop
 **            (5) motor speed set in while loop:  Motor0_stcRunPar.i32CmdSpdRpm
 **            (6) communication data handler in while loop
 **            (7) ADC back ground channle read in while loop
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/******************************************************************************/
/* Include files                                                              */
/******************************************************************************/
#define CIA402

#ifdef CIA402
#include "SSC/Src/cia402appl.h"
#else
#include "SSC/Src/UNTECObjects.h"
#endif


#include "define.h"
#include "DAVE.h"
//#include "xmc_math.h"
#include "h02_app\adc_sample.h"
#include "h02_app\Timer_Event.h"
#include "h02_app\motor_ctrl.h"
#include "h02_app\Motor_ctrlInit.h"
#include "h02_app\speed_set.h"
#include "h03_user\isr.h"
#include "h03_user\chip_init.h"
#include "h03_user\hardware_config.h"
#include "h03_user\customer_interface.h"
//#include "h03_user\tse_calibration.h"
#include "h02_app\position_set.h"


//#include "ecat_def.h"
//#include "ecatappl.h"
#if defined (__ICCARM__)
#if(IEC60730_EN == TRUE)
#include "IEC60730_XMC_Pro.h"
volatile uint8_t ClassB_ErrorFlag = FALSE;
volatile uint8_t sClassBFlashDoingCount = 0;
volatile uint8_t classb_error; // for debug watch
#endif
#endif
#if(uCPROBE_GUI_OSCILLOSCOPE == TRUE)
#include "ProbeScope\probe_scope.h"
#else
#include "ProbeScope\Vofa.h"
#endif
/******************************************************************************/
/* Local pre-processor symbols/macros('define')                               */
/******************************************************************************/
#define SYSTIC_TIMER_1MS    1000  // configure systick timer cycle at 1000us

/******************************************************************************/
/* Global variable definitions (declared in header file with ('extern')       */
/******************************************************************************/

/******************************************************************************/
/* Local type definitions ('typedef')                                         */
/******************************************************************************/

/******************************************************************************/
/* Local variable definitions ('static')                                      */
/******************************************************************************/
static uint8_t Systick1msFlag = 0; // systick 1ms timer cycle flag
static uint8_t Systick100msCnt = 0; // systick 100ms timer cycle flag
static uint8_t WDT_TimerFlag = 0; // watch dog timer cycle flag

/******************************************************************************/
/* Local function prototypes ('static')                                       */
/******************************************************************************/
#define P_R_LED P4_4
#define P_G_LED P4_5
#define P_B_LED P4_6
#define MAP2LEVEL(x) ((x==0)?XMC_GPIO_OUTPUT_LEVEL_HIGH:XMC_GPIO_OUTPUT_LEVEL_LOW)

//#define MT_SINGLE_RW_BUF_LEN 2
//#define MT_MULTI_RW_BUF_LEN 4//3
//
//uint8_t MT_tx_buffer[MT_MULTI_RW_BUF_LEN] = {0x83,0x00,0x00,0x00};
//uint8_t MT_rx_buffer[MT_MULTI_RW_BUF_LEN];


/**************BLDC****************/

void Init_ECAT_Adapt_LED ()
{
  /* Set mode of all LED ports to push-pull and output level to low*/
  XMC_GPIO_SetMode(P_R_LED, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
  XMC_GPIO_SetOutputHigh(P_R_LED);
  XMC_GPIO_SetMode(P_G_LED, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
  XMC_GPIO_SetOutputHigh(P_G_LED);
  XMC_GPIO_SetMode(P_B_LED, XMC_GPIO_MODE_OUTPUT_PUSH_PULL);
  XMC_GPIO_SetOutputHigh(P_B_LED);
}


#ifndef CIA402
volatile uint8_t bit8=0;
int32_t i32Test=0;int16_t i16Test=0;int8_t i8Test=0;
void process_app(TOBJ7000 *OUT_GENERIC, TOBJ6000 *IN_GENERIC)
{
  // static uint16_t out_state_old;
  // uint16_t out_state;
  // int32_t in_status;

  /* OUTPUT PROCESSING */
  /* Map bitfield OUT_GEN_Bit1..3 which is set by master to RGB LED */
//  XMC_GPIO_SetOutputLevel(P_R_LED, MAP2LEVEL(OUT_GENERIC->OUT_GEN_Bit1));
//  XMC_GPIO_SetOutputLevel(P_G_LED, MAP2LEVEL(OUT_GENERIC->OUT_GEN_Bit2));
//  XMC_GPIO_SetOutputLevel(P_B_LED, MAP2LEVEL(OUT_GENERIC->OUT_GEN_Bit3));

  /* Map OUT_GEN_INT1 which is set by master to ISOFACE output 0-6
   * Map bit8 variable which is toggled by PWM APP to ISOFACE output 7 */
  // out_state = bit8|(OUT_GENERIC->OUT_GEN_INT1&0x7f);
  // if (out_state_old!=out_state)
  // {
	//   Set_ISOout(out_state);
	//   out_state_old=out_state;
  // }

  /* INPUT PROCESSING */
  /* Read ISOFACE input 0-6 and map to IN_GEN_INT1
   * Read ISOFACE input 7 and map to IN_GEN_Bit1
   */
  // in_status=Get_ISOinStat();
  // IN_GENERIC->IN_GEN_INT1=Get_ISOin()&0x7f;
  // IN_GENERIC->IN_GEN_Bit1=(Get_ISOin()&0x80)>>7;

		//user_command_code = OUT_GENERIC->OUT_GEN_Bit1;
		//Motor0_BLDC_SCALAR_SpeedControl.user_speed_set = OUT_GENERIC->OUT_GEN_INT1;

  /*测试ETG收发通信*/
//    	IN_GENERIC->IN_GEN_INT1 = 0xFF;
  //	XMC_DEBUG("OUT_GENERIC->OUT_GEN_INT1 = %x\n",OUT_GENERIC->OUT_GEN_INT1);
//	user_command_code = OUT_GENERIC->OUT_GEN_Bit1;
//	 Motor0_BLDC_SCALAR_SpeedControl.user_speed_set = OUT_GENERIC->OUT_GEN_INT1;  
  IN_GENERIC->IN_GEN_INT1 = OUT_GENERIC->OUT_GEN_INT1;
   IN_GENERIC->IN_GEN_INT2 =OUT_GENERIC->OUT_GEN_INT2;
   IN_GENERIC->IN_GEN_INT3 =OUT_GENERIC->OUT_GEN_INT3;
   IN_GENERIC->IN_GEN_INT4 =OUT_GENERIC->OUT_GEN_INT4;
   
  IN_GENERIC->IN_GEN_Bit1 =OUT_GENERIC->OUT_GEN_Bit1;
  IN_GENERIC->IN_GEN_Bit2 =OUT_GENERIC->OUT_GEN_Bit2;
  IN_GENERIC->IN_GEN_Bit3 =OUT_GENERIC->OUT_GEN_Bit4;
  IN_GENERIC->IN_GEN_Bit4 =OUT_GENERIC->OUT_GEN_Bit3;

}

void process_app_1(TOBJ7001 *RX_GENERIC, TOBJ6001 *TX_GENERIC)
{
//  TX_GENERIC->Byte0 =RX_GENERIC->Byte0;
//  TX_GENERIC->Byte1 =RX_GENERIC->Byte1;
//  TX_GENERIC->Byte2 =RX_GENERIC->Byte2;
//  TX_GENERIC->Byte3 =RX_GENERIC->Byte3;
//  TX_GENERIC->Byte4 =RX_GENERIC->Byte4;
//  TX_GENERIC->Byte5 =RX_GENERIC->Byte5;
}
#endif

/******************************************************************************/
/* Function implementation - global ('extern') and local ('static')           */
/******************************************************************************/

/**
********************************************************************************
** \brief systic timer interrupt function
**        1. generate 1ms timer flag and 
**        2. trigger 1ms and 5ms timer cycle for low priority foc timer handler
** \param [in] none
** \retval	 none
*******************************************************************************/
void SysTickTimer_Handler(void *args) //systick timer interrupt
{
	Systick1msFlag = 1;  // generate 1ms timer flag
	Timer_Trigger();     // call timer 1ms and 5ms trigger function
}

/**
********************************************************************************
** \brief watch dog pre-warning interrupt. 32Khz clock 
**        1. clear watch dog interrupt flag
**        2. set pre-warning period timer flag
** \param [in] none
** \retval	 none
*******************************************************************************/
/*void Watchdog_Handler(void) 
{
	WATCHDOG_ClearAlarm(); // Clear the alarm event
	WDT_TimerFlag = 1;     // generate 1/2 WATCH_DOG_TIME_MS flag
}*/

/**
 * @brief main() - Application entry point
 *
 * <b>Details of function</b><br>
 * This routine is the application entry point. It is invoked by the device startup code. It is responsible for
 * invoking the APP initialization dispatcher routine - DAVE_Init() and hosting the place-holder for user application
 * code.
 */ 

int main(void) // XMC4800-2048   
{
  DAVE_STATUS_t status;

  status = DAVE_Init();           /* Initialization of DAVE APPs  */
  
#ifdef CIA402
  CiA402_Init();
#endif
  APPL_GenerateMapping(&nPdInputSize, &nPdOutputSize);

  if (status != DAVE_STATUS_SUCCESS)
  {
    /* Placeholder for error handler code. The while loop below can be replaced with an user error handler. */
    XMC_DEBUG("DAVE APPs initialization failed\n");

    while(1U) 
    {

    }
  }
  __disable_irq();
  //XMC_MATH_Enable();    //clock enable
 // MATH->GLBCON = 0x00U; //no MATH result chaining is selected
  
  PWM_M0_TimerInit();
  Motor0_InitPar();
  
  INTERRUPT_Enable(&INTERRUPT_M0_Ctrl); //enable PWM interrupt
  #if(MOTOR0_TRAP_EN == TRUE)
  	INTERRUPT_Enable(&INTERRUPT_M0_Trap); //enable Trap interrupt
  #endif
  //INTERRUPT_Enable(&INTERRUPT_UART);
  __enable_irq();
  
  //XMC_UART_CH_Start(UART_CONFIG_0.channel);
  //TSE_Calibration_Init();
  
  #if defined (__ICCARM__)
  #if (IEC60730_EN == TRUE)
    #if (IEC60730_INT_EN == TRUE)
    IEC60730_IntTestInit((uint16_t)ui_M0_i32CurrentCarryFreq);  //16000 is the timer's frequency
    #endif
    
    #if (IEC60730_FLASH_EN == TRUE)
    IEC60730_Flash_Init();
    #endif
  #endif
  #endif
  
  /* systick timer: generate 1ms timer flag */
  uint32_t TimerId = SYSTIMER_CreateTimer(SYSTIC_TIMER_1MS,SYSTIMER_MODE_PERIODIC,SysTickTimer_Handler, NULL);
  SYSTIMER_StartTimer(TimerId); // initial 1m timer, this timer's clock is the same with CPU clock, XMC1302 is 32Mhz, XMC14 is 64Mhz
  //WATCHDOG_Start();    // watch dog enable
  PWM_M0_TimerStart(); // start CCU8 PWM timer slice
  /* Placeholder for user application code. The while loop below can be replaced with user application code. */
  //MU150_WriteCommd_Act
  
  AngleSensorMU200_Init();
  AngleSensorMU128_Init();
  
  
#if(uCPROBE_GUI_OSCILLOSCOPE == TRUE)
  ProbeScope_Init(ui_M0_i32CurrentCarryFreq);
#else 
//  Uart_Init();
#endif


  while(1U)
  {
    MainLoop();
	/* watch dog feed */
    /*fixed 100ms prewarning interval to feed*/
#if 0
	if(WDT_TimerFlag != 0)
	{
	   WDT_TimerFlag = 0;       
       WATCHDOG_Service(); 
	   
	   /* check interrupt */
	   #if defined (__ICCARM__)
	   #if ((IEC60730_EN == TRUE) && (IEC60730_INT_EN == TRUE))
            if(ClassB_ErrorFlag == FALSE) 
			{
                 ClassB_ErrorFlag = IEC60730_IntTest();
                 if(ClassB_ErrorFlag != 0) classb_error = 1;  //for debug
            }
	    #endif
		
		/* check clock */
		#if ((IEC60730_EN == TRUE) && (IEC60730_CLOCK_EN == TRUE)) 
			if(ClassB_ErrorFlag == FALSE) 
		    {
				ClassB_ErrorFlag = IEC60730_ClockTest();
				if(ClassB_ErrorFlag != 0) classb_error = 2;  //for debug
		    }
		#endif
		#endif
	}
#endif	
	/* 1ms systick timer event */
	if(Systick1msFlag == 1) 
	{
		Systick1msFlag = 0;
		
		/* class B clcok 1ms counter */
		#if defined (__ICCARM__)
		#if (IEC60730_EN == TRUE && IEC60730_CLOCK_EN == TRUE)
	  	 	  IEC60730_Clock1msCounter();
		#endif
		#endif
		
		/* user 100ms cycle event */
		if(++Systick100msCnt  >= 100)
		{
			Systick100msCnt = 0;
       
			/* TSE clock correct */
			//TSE_DCO_Calibration();
		
			/* user other 100ms cycle event */
			
			/* user 100ms cycle event end */
		}
	}
	
	/* uart communication */
	//Uart_Communicate();
	
	/* read background ADC channel value */
	ADC_M0_ReadBackGroundChannel();

	/* 1ms systick timer event for low priority foc function */
	Timer0_Event();
	
	/* user set speed command variable: Motor0_stcRunPar.i32CmdSpdRpm */
  
    Motor0_PosSetCmd();
    Motor0_SpdSetCmd(); // 

	/* motor start and stop state machine */
    if(Motor0_stcRunPar.u8Status == MOTOR_INIT) 
    {
       Motor0_Start();
    }
    else if(Motor0_stcRunPar.u8Status == MOTOR_STOPPING) 
    {
       Motor0_Stop();
    }
    
    Motor0_SetRunMode();
    // Solve_Cmd();
	#if defined (__ICCARM__)
    #if (IEC60730_EN == TRUE) /*flash test*/  
		if(ClassB_ErrorFlag == FALSE)
		{  
           #if (IEC60730_FLASH_EN == TRUE) 
			if(sClassBFlashDoingCount++ > 5)
			{
				sClassBFlashDoingCount = 0;
				ClassB_ErrorFlag = IEC60730_Flash_test();
				if(ClassB_ErrorFlag != 0) classb_error = 3; //for debug
			}
           #endif
		}
		else
		{
			Motor0_stcRunPar.u32ErrorType |= ERROR_CLASSB_ERROR;
		}
    #endif
	#endif
  }
}

/**

 * @brief SYNC0IRQHandler() - EtherCAT Interrupt Routine for SYNC0
 *
 * <b>Details of function</b><br>
 * This routine is handling the SYNC0 Interrupts and need to call the SSC Stack
 */
void SYNC0IRQHandler (void)
{
	Sync0_Isr();
}

/**

 * @brief SYNC1IRQHandler() - EtherCAT Interrupt Routine for SYNC1
 *
 * <b>Details of function</b><br>
 * This routine is handling the SYNC1 Interrupts and need to call the SSC Stack
 */
void SYNC1IRQHandler (void)
{
	Sync1_Isr();
}

/**

 * @brief ISO_out_toggle() - Toggles output of ISOFACE
 *
 * <b>Details of function</b><br>
 * This routine is handling the PWM8 event and toggles
 */
//void ISO_out_toggle (void)
//{
//	bit8^=0x80;
//	return;
//}

