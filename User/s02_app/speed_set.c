/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: speed_set.c
 ** Description: receive user command speed(rpm) Motor0_stcRunPar.i32CmdSpdRpm
 **              (1) check motor speed run direction, speed range
 **              (2) set motor run status: Motor0_stcRunPar.u8Status
 **              (3) select motor stop mode
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"
#include "h02_app\speed_set.h"
#include "h02_app\motor_ctrlInit.h"
#include "h02_app\Timer_Event.h"
#include "h02_app\angle_sensor.h"


/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/
stc_spdSet_t Motor0_stcSpdSet;

/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/

/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/
int32_t debug_reverseHz = 128;
void Motor0_SpdSetCmd(void)
{
	if(Timer_stcTrigger.cRelayOn == 0) return;
	
	/** incase fault happen: reset speed cmd **/
	if(Motor0_stcRunPar.u32ErrorType != ERROR_NONE)
	{
		Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
		Motor0_stcRunPar.u32CmdSpdRpm = 0;
		Motor0_stcSpdSet.i32CmdSpd = 0;
		Motor0_stcSpdSet.cSpdStopBrakeFlag = 0;
		Motor0_stcSpdSet.cSpdStopInvDirFlag = 0;
		Motor0_stcSpdSet.i32CommandNotZeroSpdPre = 0;
		Motor0_stcRunPar.u8StopFlag = 1;//10.29
		if(Motor0_stcRunPar.u8Status != MOTOR_STOP)
		{
			Motor0_stcRunPar.u8Status = MOTOR_STOPPING;
		}
		return;
	}
	
	#if((MOTOR0_TYPE == MOTOR_COMPRESSOR) || (MOTOR0_TYPE == MOTOR_POWERTOOL) || (MOTOR0_TYPE == MOTOR_PUMP))
		if(Motor0_stcRunPar.i32CmdSpdRpm < 0) 
		{
			Motor0_stcRunPar.i32CmdSpdRpm = 0;
		}
		/* when motor in stoppong process, don't start motor */
		if(Motor0_stcRunPar.u8Status == MOTOR_STOPPING)
		{
			return;
		}
	#endif
		/** stop motor **/
	if(Motor0_stcRunPar.u8StopFlag == 1)//10.29
	{
		Motor0_stcRunPar.i32CmdSpdRpm = 0;
		Motor0_stcRunPar.u32CmdSpdRpm = 0;
		Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
		Motor0_stcSpdSet.i32CmdSpd = 0;
		Motor0_stcSpdSet.cSpdStopBrakeFlag = ui_M0_u8StopNormalMode;
		Motor0_stcSpdSet.cSpdStopInvDirFlag = 0;
		if(Motor0_stcRunPar.u8Status != MOTOR_STOP)
		{
			Motor0_stcRunPar.u8Status = MOTOR_STOPPING;
			return;
		}
	}
	/* receive speed command: Motor0_stcRunPar.i32CmdSpdRpm */
	if(Motor0_stcSpdSet.i32CmdSpd != Motor0_stcRunPar.i32CmdSpdRpm)
	{
		/** stop motor **/
		if(Motor0_stcRunPar.u8StopFlag == 1)//10.29
		{
			Motor0_stcRunPar.i32CmdSpdRpm = 0;
			Motor0_stcRunPar.u32CmdSpdRpm = 0;
			Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
			Motor0_stcSpdSet.i32CmdSpd = 0;
			Motor0_stcSpdSet.cSpdStopBrakeFlag = ui_M0_u8StopNormalMode;
			Motor0_stcSpdSet.cSpdStopInvDirFlag = 0;
			if(Motor0_stcRunPar.u8Status != MOTOR_STOP)
			{
				Motor0_stcRunPar.u8Status = MOTOR_STOPPING;
				return;
			}
		}
		else
		{
			/** when motor is in stopping down speed process and get new speed again: follow wind or anti-wind check **/
			if(Motor0_stcRunPar.u8Status == MOTOR_STOPPING)
			{
				if(Motor0_stcSpdSet.cSpdStopInvDirFlag == 1) return;
				if(Motor0_stcRunPar.u8StopStage == 1)
				{
					/* receive anti-wind speed cmd: set invdir flag*/
					if(Motor0_stcSpdSet.i32CommandNotZeroSpdPre * Motor0_stcRunPar.i32CmdSpdRpm < 0)
					{
						Motor0_stcSpdSet.cSpdStopBrakeFlag = ui_M0_u8StopInvDir;
						Motor0_stcSpdSet.cSpdStopInvDirFlag = 1;
						return;
					}
					else /* receive follow wind speed cmd: exict stopping status*/
					{
						Motor0_stcRunPar.u8StopStage = 0;
						Motor0_stcRunPar.u32BrakeTime = 0;
						if(Motor0_stcRunPar.u32ErrorType == ERROR_NONE)
						{
							Motor0_stcRunPar.u8Status = MOTOR_RUNNING;
						}
					}
				}
				else
				{
					return;
				}
			}
			
			/** when receive revise speed cmd: stop motor **/
			if(Motor0_stcSpdSet.i32CmdSpd*Motor0_stcRunPar.i32CmdSpdRpm < 0)
			{
				//Motor0_stcSpdSet.i32CmdSpd = 0;
				Motor0_stcRunPar.u32CmdSpdRpm = 0;
				Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
				/*Motor0_stcSpdSet.cSpdStopBrakeFlag = ui_M0_u8StopInvDir;
				Motor0_stcSpdSet.cSpdStopInvDirFlag = 1;
				Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
				if(Motor0_stcRunPar.u8Status != MOTOR_STOP)
				{
					Motor0_stcRunPar.u8Status = MOTOR_STOPPING;
					return;
				}*/
				if(abs(Motor0_stcRunPar.i32Q8_EstimWmHzf) < debug_reverseHz)//reverse speed after speed down
				{
					Motor0_stcSpdSet.i32CmdSpd = 0;//Motor0_stcRunPar.i32CmdSpdRpm;
				}
			} /* receive normal speed: start motor */
			else
			{
				if(Motor0_stcSpdSet.cSpdStopInvDirFlag == 0)
				{
					uint32_t u32Temp = ABS(Motor0_stcRunPar.i32CmdSpdRpm);
					if(u32Temp > ui_M0_i32SpdRpmMax) 
					{
						u32Temp = ui_M0_i32SpdRpmMax;
						if(Motor0_stcRunPar.i32CmdSpdRpm > 0)
						{
							Motor0_stcRunPar.i32CmdSpdRpm = ui_M0_i32SpdRpmMax;
						}
						else if(Motor0_stcRunPar.i32CmdSpdRpm < 0)
						{
							Motor0_stcRunPar.i32CmdSpdRpm = -ui_M0_i32SpdRpmMax;
						}
					}
					else if(u32Temp < ui_M0_i32SpdRpmMin) 
					{
						u32Temp = ui_M0_i32SpdRpmMin;
						if(Motor0_stcRunPar.i32CmdSpdRpm > 0)
						{
							Motor0_stcRunPar.i32CmdSpdRpm = u32Temp;
						}
						else if(Motor0_stcRunPar.i32CmdSpdRpm < 0)
						{
							Motor0_stcRunPar.i32CmdSpdRpm = -u32Temp;
						}
					}
					if(Motor0_stcRunPar.i32CmdSpdRpm > 0)
					{
						Motor0_stcRunPar.u8RunDir = ui_M0_u8RunDir;
					}
					else if(Motor0_stcRunPar.i32CmdSpdRpm < 0)
					{
						Motor0_stcRunPar.u8RunDir = !ui_M0_u8RunDir;
					}
					Motor0_stcRunPar.u32CmdSpdRpm = ABS(Motor0_stcRunPar.i32CmdSpdRpm);
					//Motor0_stcSpdSet.i32CmdSpd = Motor0_stcRunPar.i32CmdSpdRpm;
					Motor0_stcSpdSet.i32CommandNotZeroSpdPre = Motor0_stcRunPar.i32CmdSpdRpm;
					Motor0_stcRunPar.i32Q8_CmdSpdHz = (u32Temp<<8)/60;
					if(Motor0_stcRunPar.i32CmdSpdRpm == 0)
					{
						if(Motor0_stcRunPar.i32Q8_EstimWmHzf < debug_reverseHz)//wait until speed down
						{
							Motor0_stcSpdSet.i32CmdSpd = 0;//Motor0_stcRunPar.i32CmdSpdRpm;
						}
					}
					else
					{
						Motor0_stcSpdSet.i32CmdSpd = Motor0_stcRunPar.i32CmdSpdRpm;
						Motor0_stcAngleSensor.u8PosStopFlag = 0;// if speed !=0, clear the u8PosStopFlag
					}
					if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
					{
						Motor0_stcRunPar.u8Status = MOTOR_INIT;
					} 
				}
			}
		}
	}
}

//debug demo
uint8_t Demo_start_M0 = FALSE;
uint32_t DemoPowernOnDelayTemp_M0 = 1*1000/50; //demo start run after 1 seconds
uint8_t DemoStep_M0 = 0;
uint32_t DemoRunSpdTime_M0 = 0;
int32_t  DemoSpeed = 100;
int32_t  DemoSpeed1 = 50;
int32_t  DemoSpeed2 = 100;

int32_t DemoAngle = 262143;
int32_t DemoAngle1 = 262143;
int32_t DemoAngle2 = 200000*10;
int32_t DemoReadAngle1;
int32_t DemoReadAngle2;
uint8_t Demo_start_pos = FALSE;
int32_t DemoIqRefMax = Q8(5);//5A max value
void DemoRun(void)
{
	if(Demo_start_M0 == TRUE)
	{
		if(DemoPowernOnDelayTemp_M0 != 0)
		{
			DemoPowernOnDelayTemp_M0--;
		}
		else
		{
			if(DemoStep_M0 == 0)
			{
				Motor0_stcRunPar.i32CmdSpdRpm = DemoSpeed1;
				Motor0_stcAngleSensor.i32PosAngleValue = DemoAngle1;
				Motor0_stcAngleSensor.i32PosCtrlEn = 1;
				DemoRunSpdTime_M0 = 2*1000/50; //run 10 seconds
				DemoStep_M0 = 1;
			}
			else if(DemoStep_M0 == 1)
			{	
				DemoRunSpdTime_M0--;
				if(DemoRunSpdTime_M0 < 1)
				{
					Motor0_stcRunPar.i32CmdSpdRpm = DemoSpeed2;  
					Motor0_stcAngleSensor.i32PosAngleValue = DemoAngle2;
					Motor0_stcAngleSensor.i32PosCtrlEn = 1;
					DemoRunSpdTime_M0 = 20*1000/50; //stop 5 seconds
					DemoStep_M0 = 2;
					DemoReadAngle1 = Motor0_stcAngleSensor.i32AngleSensorValue;
				}
			}
			else if(DemoStep_M0 == 2)
			{
				DemoRunSpdTime_M0--;
				DemoReadAngle2 = Motor0_stcAngleSensor.i32AngleSensorValue;
				if(DemoRunSpdTime_M0 < 10)
				{
					DemoRunSpdTime_M0 = 0;
					DemoStep_M0 = 0;
					
				}
			}
		}
	}
	if(Demo_start_pos == 1)
	{
		Demo_start_pos = 0;
		Motor0_stcRunPar.i32CmdSpdRpm = DemoSpeed;
		Motor0_stcAngleSensor.i32PosAngleValue = DemoAngle;
		Motor0_stcRunPar.i32Q8CmdIqRefMax = DemoIqRefMax;//max torque
		Motor0_stcAngleSensor.i32PosCtrlEn = 1;		
	}
}
/* [] END OF FILE */
