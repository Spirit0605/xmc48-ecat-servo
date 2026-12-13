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
#include "PrmUsbVcom.h"
#include "PrmControl.h"
#include "PrmTrial.h"
#include "PrmCan.h"
#include "PrmStore.h"
#include "h02_app/motor_SetRunMode.h"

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
static volatile uint8_t Systick1msFlag = 0; // ISR置位，主循环读取
static uint8_t Systick100msCnt = 0; // systick 100ms timer cycle flag
static uint8_t WDT_TimerFlag = 0; // watch dog timer cycle flag
static uint8_t s_u8EcatEepromDirty = 0U;
volatile uint16_t g_u16EcatEepromStoreStatus = E_EEPROM_XMC4_STATUS_OK;

/******************************************************************************/
/* Local function prototypes ('static')                                       */
/******************************************************************************/
static void FirmwareUpdate_ResetToBootloader(void);
static UINT16 EcatEeprom_WriteRam(UINT32 word_address);
static void EcatEeprom_Store(void);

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
	PrmUsbVcomTick1ms();
	PrmCanTick1ms();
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

/* EtherCAT逐Word写入只更新RAM；由SSC在最后一次访问1秒后统一提交Flash。 */
static UINT16 EcatEeprom_WriteRam(UINT32 word_address)
{
  UINT32 word_count = (UINT32)ESC_EEPROM_SIZE / sizeof(UINT16);

  if (word_address >= word_count)
    return 1U;

  HW_EscRead((MEM_ADDR *)&((UINT16 *)(void *)aEepromData)[word_address],
             ESC_EEPROM_DATA_OFFSET, EEPROM_WRITE_SIZE);
  s_u8EcatEepromDirty = 1U;
  return 0U;
}

static void EcatEeprom_Store(void)
{
  uint32_t primask;

  if (s_u8EcatEepromDirty == 0U)
    return;

  if (E_EEPROM_XMC4_WriteArray(0U, aEepromData,
                               (uint16_t)ESC_EEPROM_SIZE) == false)
  {
    s_u8EcatEepromDirty = 0U;
    g_u16EcatEepromStoreStatus = E_EEPROM_XMC4_STATUS_OK;
    return;
  }

  primask = __get_PRIMASK();
  __disable_irq();
  g_u16EcatEepromStoreStatus =
      (uint16_t)E_EEPROM_XMC4_UpdateFlashContents();
  __set_PRIMASK(primask);

  if (g_u16EcatEepromStoreStatus == E_EEPROM_XMC4_STATUS_OK)
    s_u8EcatEepromDirty = 0U;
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
    PrmCanReceiveIrq(); /* 只收帧入队，参数与运动任务在主循环执行。 */
}

int main(void) // XMC4800-2048   
{
  DAVE_STATUS_t status;

  status = DAVE_Init();           /* Initialization of DAVE APPs  */
  NVIC_DisableIRQ(INTERRUPT_CAN.node);
  NVIC_ClearPendingIRQ(INTERRUPT_CAN.node);

  /* 覆盖DAVE同步擦Flash回调，避免TwinCAT连续烧写时因阻塞而重试超限。 */
  pAPPL_EEPROM_Write = EcatEeprom_WriteRam;
  pAPPL_EEPROM_Store = EcatEeprom_Store;

#ifdef CIA402
  CiA402_Init();
#endif
  APPL_GenerateMapping(&nPdInputSize, &nPdOutputSize);//计算PDO输入输出大小

  if (status != DAVE_STATUS_SUCCESS)
  {
    /* Placeholder for error handler code. The while loop below can be replaced with an user error handler. */
    XMC_DEBUG("DAVE APPs initialization failed\n");

    while(1U) 
    {

    }
  }

  __disable_irq();

  XMC_GPIO_SetOutputLevel(XMC_GPIO_PORT0,15U,XMC_GPIO_OUTPUT_LEVEL_LOW);
  //XMC_MATH_Enable();    //clock enable
 // MATH->GLBCON = 0x00U; //no MATH result chaining is selected
  
  PWM_M0_TimerInit();// 初始化电机定时器和参数
  Motor0_InitPar();
#if (MOTOR_ENCODER_SPI_ENABLE != 0U)
  /* Activation polls raw DMA flags with a bound while IRQs are masked. */
  if (EncoderSpi_DmaInit() == 0U)
  {
    (void)EncoderSpi_BusRelease();
    Motor0_stcRunPar.u32ErrorType |= ERROR_ANGLE_SENSOR;
    Motor0_stcRunPar.u32ErrorTypeBack = ERROR_ANGLE_SENSOR;
  }
#endif
  TorqueSensor_Init();
  XMC_VADC_GROUP_BackgroundEnableArbitrationSlot(VADC2_GROUP_PTR);  // DAVE生成漏掉: BackgroundDisable后未重新Enable
  /* 在全部默认初始化完成后、开放控制中断前恢复持久参数。 */
  /* 保留现有电机校准加载；普通参数只从独立记录恢复，不触碰校准区域。 */
  (void)PrmStoreInitialize(NULL);
  if (PrmStoreGetState() == PRM_STORE_FAULT &&
      PrmStoreGetError() == PRM_STORE_ERROR_RESTORE)
  {
    /* 整组恢复失败时不自动交给外部控制源；存储状态仍可通过 USB 读取。 */
    ControlAuthority0x5000 = MOTOR_CONTROL_AUTHORITY_NONE;
  }
  PrmTrial_Initialize(); /* 清除动作请求，配置参数保留恢复后的字典值。 */
  PrmCanInitialize(); /* 参数恢复后读取节点地址，按V3配置扩展帧。 */
  INTERRUPT_Enable(&INTERRUPT_M0_Ctrl); //enable PWM interrupt
  #if(MOTOR0_TRAP_EN == TRUE)   
  	INTERRUPT_Enable(&INTERRUPT_M0_Trap); //enable Trap interrupt
  #endif
  //INTERRUPT_Enable(&INTERRUPT_UART);
  __enable_irq(); //开总中断
  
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

  if (USBD_VCOM_Connect() != USBD_VCOM_STATUS_SUCCESS)
  {
    XMC_DEBUG("USB VCOM connection failed\n");
  }


  while(1U)
  {
        /* 通信读取之前同步电机校准状态，不在参数读取函数中推进状态。 */
        ElectricalAlignmentState0x5010 = Motor0_u8ElecAlignState;
        ElectricalAngleOffset0x5011 = ui_M0_i32AngleSenOffsetAngleCW;
        PrmUsbVcomTask();
        PrmCanTask();
        PrmStoreTask();

    CiA402_HandleControlAuthorityChange();
    MainLoop();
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
		PrmTrial_ControlTask1ms(); /* 先消费命令、下发目标，再更新CiA402轴状态。 */
		CiA402_LocalControlCycle();
		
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
	ADC_M0_ReadBackGroundChannel();   //读ADC采样值

	/* 1ms systick timer event for low priority foc function */
	Timer0_Event();//1ms、5ms、50ms定时器事件，轮询调用
	TorqueSensor_FlashTask();
	
	/* user set speed command variable: Motor0_stcRunPar.i32CmdSpdRpm */
  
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

