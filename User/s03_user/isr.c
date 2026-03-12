/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: isr.c
 ** Description: interrupt function handler: 
 **              (1) FOC interrupt: ISR_Motor0MainCtrlHandler
 **              (2) over current interrupt: ISR_Motor0OverCurrentHandler
 **              (3) uart receive and transmit interrupt: ISR_Uart

 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"
#include "h02_app\adc_sample.h"
#include "h02_app\Timer_Event.h"
#include "h02_app\motor_ctrl.h"
#include "h02_app\motor_ctrlInit.h"
//#include "h02_app\user_uart.h"
#include "h02_app\protect.h"
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"
#include "h03_user\isr.h"
#include "h03_user\chip_init.h"
#include "DAVE.h"

#if defined (__ICCARM__)
#if(IEC60730_EN == TRUE)
#include "IEC60730_XMC_InterruptTest.h"
#include "IEC60730_XMC_CpuTest.h"
extern volatile uint8_t ClassB_ErrorFlag;
extern volatile uint8_t classb_error;
#endif
#endif
#if(uCPROBE_GUI_OSCILLOSCOPE == TRUE)
#include "ProbeScope\probe_scope.h"
#endif

/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/

/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/

/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/
int16_t FocTimeCost, FocTimeCostTemp;
uint32_t cntSPI;
uint32_t readStatus;//for debug
/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/
int32_t MU200 = 0,MU128 = 0,testspi_send = 1;
__RAM_FUNC void ISR_Motor0MainCtrlHandler(void)
{
	//DIGITAL_IO_SetOutputHigh(&TEST_IO);

	//SPI for MU150
//	if(!SPI_MASTER_1.runtime->tx_busy && !SPI_MASTER_1.runtime->rx_busy) {
//			readStatus = SPI_MASTER_Transfer(&SPI_MASTER_1, MU150_tx_buffer, MU150_rx_buffer, 4);
//        }
        //ADC for Cur
	ADC_M0_ReadCurrentAd(Motor0_stcSvmGen.i8DualShuntEn, Motor0_stcSvmGen.i8SectorPre);

        //get angle of MU200
          if(Motor0_stcRunPar.i32Q0_Vbus > 20&&testspi_send){
            
            MU200 = AngleSensorMU200_Read();
            MU128 = AngleSensorMU128_Read();
//            testspi_send = 0;
          
          }

	Motor0_CtrlProcess();

	 /*class b: interrupt test and cpu register check */
	#if defined (__ICCARM__)
    #if (IEC60730_EN == TRUE)
    if(ClassB_ErrorFlag == FALSE)
    {
        #if (IEC60730_INT_EN == TRUE)
        IEC60730_IntCntPro();
        #endif
        #if (IEC60730_REGISTER_EN == TRUE)
        if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
        {
            ClassB_ErrorFlag = IEC60730_bist_test();
			if(ClassB_ErrorFlag != 0) classb_error = 4;
            
        }
		#endif
    }
    #endif
	#endif
	FocTimeCostTemp = XMC_CCU8_SLICE_GetTimerValue(PWM_CCU8_M0_Trigger.ccu8_slice_ptr);
	if(FocTimeCost < FocTimeCostTemp) FocTimeCost = FocTimeCostTemp;

	#if (uCPROBE_GUI_OSCILLOSCOPE == TRUE)
	ProbeScope_Sampling();
	#endif
	//DIGITAL_IO_SetOutputLow(&TEST_IO);
}

#if(PWM_MOTOR0_KILL_MODE == PWM_KILL_ByTrapSignal)
uint8_t TestTrap;
#endif
#if 1
void ISR_Motor0OverCurrentHandler(void) //Kill PWM output
{
   #if(PWM_MOTOR0_KILL_MODE == PWM_KILL_ByTrapSignal) //when trap happen, PWM auto turn-off
    TestTrap++;  //for debug
    Motor0_stcRunPar.u32ErrorType |= ERROR_HWOC;
	Motor0_stcRunPar.u32ErrorTypeBack = ERROR_HWOC;
	
   #else  // turn off PWM by user application code. Interrupt configure as high priority
    /* delay a time to check KILL IO signal */
    uint8_t hwoverCnt = 0;
	for(hwoverCnt=0; hwoverCnt<= 8;)
	{
		if(MCU_FO_InputRead() == PWM_KILL_ACTIVE) hwoverCnt++;
		else break;
	}
	if(hwoverCnt > 6)
	{
		if(ui_M0_u8StopFaultMode == MOTOR_STOP_BRAKE)
		{
			PWM_M0_OutputBrake();
		}
		else
		{
			PWM_M0_OutputDisable();
		}
		Motor0_stcRunPar.u32ErrorType |= ERROR_HWOC;
	    Motor0_stcRunPar.u32ErrorTypeBack = ERROR_HWOC;
	}
   #endif
}
#endif


