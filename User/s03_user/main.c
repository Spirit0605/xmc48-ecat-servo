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
#include "SSC/Bootloader/firmwareupdate_SSC.h"
#include "xmc_scu.h"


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
static void FirmwareUpdate_ResetToBootloader(void);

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
** \brief bootloader reset function
**        1. clear reset reason
**        2. set normal boot mode
**        3. trigger system reset to enter bootloader
** \param [in] none
** \retval	 none
*******************************************************************************/
static void FirmwareUpdate_ResetToBootloader(void)
{
	XMC_SCU_RESET_ClearDeviceResetReason();
	XMC_SCU_SetBootMode(XMC_SCU_BOOTMODE_NORMAL);
	PPB->AIRCR = (1UL << PPB_AIRCR_SYSRESETREQ_Pos)
			   | (0x5FAUL << PPB_AIRCR_VECTKEY_Pos)
			   | (0x1UL << PPB_AIRCR_PRIGROUP_Pos);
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


void CAN_node_IRQHandler(void)
{
    uint32_t status;
    uint32_t response_data[2];

    /* LMO_04 接收事件 */
    status = CAN_NODE_MO_GetStatus(&CAN_NODE_0_LMO_04_Config);

    if ((status & XMC_CAN_MO_STATUS_RX_PENDING) != 0U)
    {
        CAN_NODE_MO_ClearStatus(
            &CAN_NODE_0_LMO_04_Config,
            XMC_CAN_MO_RESET_STATUS_RX_PENDING);

        if (XMC_CAN_MO_Receive(CAN_NODE_0_LMO_04_Config.mo_ptr)
            == XMC_CAN_STATUS_SUCCESS)
        {
            /* Build the response from the received 8-byte payload. */
            response_data[0] = CAN_NODE_0_LMO_04_Config.mo_ptr->can_data[0];
            response_data[1] = CAN_NODE_0_LMO_04_Config.mo_ptr->can_data[1];

            /* Example dynamic change: increment byte 0 only. */
            response_data[0] =
                (response_data[0] & 0xffffff00U) |
                ((response_data[0] + 1U) & 0xffU);

            if (CAN_NODE_MO_UpdateData(
                    &CAN_NODE_0_LMO_02_Config,
                    (uint8_t *)response_data) == CAN_NODE_STATUS_SUCCESS)
            {
                CAN_NODE_MO_Transmit(&CAN_NODE_0_LMO_02_Config);
            }
        }
    }

    /* LMO_02 发送完成事件 */
    status = CAN_NODE_MO_GetStatus(&CAN_NODE_0_LMO_02_Config);

    if ((status & XMC_CAN_MO_STATUS_TX_PENDING) != 0U)
    {
        CAN_NODE_MO_ClearStatus(
            &CAN_NODE_0_LMO_02_Config,
            XMC_CAN_MO_RESET_STATUS_TX_PENDING);
    }

    /* Node Alert 事件 */
    status = CAN_NODE_GetStatus(&CAN_NODE_0);

    if ((status & XMC_CAN_NODE_STATUS_ALERT_WARNING) != 0U)
    {
        CAN_NODE_ClearStatus(
            &CAN_NODE_0,
            XMC_CAN_NODE_STATUS_ALERT_WARNING);
    }
}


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

  XMC_GPIO_SetOutputLevel(XMC_GPIO_PORT0,15U,XMC_GPIO_OUTPUT_LEVEL_LOW);

  CAN_NODE_MO_Transmit(&CAN_NODE_0_LMO_02_Config);
  __disable_irq();
  //XMC_MATH_Enable();    //clock enable
 // MATH->GLBCON = 0x00U; //no MATH result chaining is selected
  
  PWM_M0_TimerInit();
  Motor0_InitPar();
  AngleSensorMU200_Init();
  AngleSensorMU128_Init();
  	TorqueSensor_Init();
  XMC_VADC_GROUP_BackgroundEnableArbitrationSlot(VADC2_GROUP_PTR);  // DAVE生成漏掉: BackgroundDisable后未重新Enable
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
  
#if(uCPROBE_GUI_OSCILLOSCOPE == TRUE)
  ProbeScope_Init(ui_M0_i32CurrentCarryFreq);
#else 
//  Uart_Init();
#endif


  while(1U)
  {
    MainLoop();
    BK_CTRL();   // debug brake control: IAR watch window set g_u8BkCtrl=1/0
	if(FWUPDATE_GetDownloadFinished() == 1U)
	{
		FirmwareUpdate_ResetToBootloader();
	}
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

