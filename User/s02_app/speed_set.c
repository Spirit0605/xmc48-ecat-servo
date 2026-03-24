/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: speed_set.c
 ** Description: 处理用户速度指令（rpm），并转换成控制器内部运行参数。
 **       - 读取 Motor0_stcRunPar.i32CmdSpdRpm
 **       - 校验方向、范围、停止/启动状态
 **       - 设置运行状态 Motor0_stcRunPar.u8Status
 **       - 处理停止、制动、逆向和位置控制相关流程
 **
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

/**
 * Motor0_SpdSetCmd
 *
 * 功能：主速度命令处理入口
 * 1. 仅当继电器On时生效。
 * 2. 如果出现故障，强制清零速度相关寄存器，并设置停止状态。
 * 3. 兼容单方向电机（压缩机、电动工具、水泵）处理，禁止负转。
 * 4. 处理停止标志、速度命令变更、减速/反向逻辑、速度范围约束。
 */
void Motor0_SpdSetCmd(void)
{
	/* 继电器未闭合时不执行控制 */
	if(Timer_stcTrigger.cRelayOn == 0) return;
	
	/* 故障复位：全部速度命令置0，并进入停止阶段 */
	if(Motor0_stcRunPar.u32ErrorType != ERROR_NONE)
	{
		Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
		Motor0_stcRunPar.u32CmdSpdRpm = 0;
		Motor0_stcSpdSet.i32CmdSpd = 0;
		Motor0_stcSpdSet.cSpdStopBrakeFlag = 0;
		Motor0_stcSpdSet.cSpdStopInvDirFlag = 0;
		Motor0_stcSpdSet.i32CommandNotZeroSpdPre = 0;
		Motor0_stcRunPar.u8StopFlag = 1; //10.29：进入停止标志
		if(Motor0_stcRunPar.u8Status != MOTOR_STOP)
		{
			Motor0_stcRunPar.u8Status = MOTOR_STOPPING;
		}
		return;
	}
	
	/* 对于只允许正向旋转的电机类型，禁止负转指令 */
	#if((MOTOR0_TYPE == MOTOR_COMPRESSOR) || (MOTOR0_TYPE == MOTOR_POWERTOOL) || (MOTOR0_TYPE == MOTOR_PUMP))
		if(Motor0_stcRunPar.i32CmdSpdRpm < 0) 
		{
			Motor0_stcRunPar.i32CmdSpdRpm = 0;
		}
		/* 当电机处于停车过程时，忽略任何新启动命令 */
		if(Motor0_stcRunPar.u8Status == MOTOR_STOPPING)
		{
			return;
		}
	#endif
		/** stop motor **/
	/* 主停止信号
	 * 1）u8StopFlag=1: 发起停止过程。
	 * 2）停止过程内，速度指令全部清零，定向制动标志恢复正常。
	 * 3）状态切换为 MOTOR_STOPPING，等待下一个周期状态更新成 MOTOR_STOP。
	 */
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
	/* 若当前保存的执行速度与新命令速度不同，则进入更新流程 */
	if(Motor0_stcSpdSet.i32CmdSpd != Motor0_stcRunPar.i32CmdSpdRpm)
	{
		/* 依然处于停止命令条件时，强制清零并标记停止 */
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
			/**
			 * 停车阶段的风向处理：
			 * - 当处于 MOTOR_STOPPING 时，先判断当前是否已进入反向制动状态
			 * - if u8StopStage==1：根据新的速度命令判断“反风（反转）”还是“随风（同向）”。
			 *   - 反风：设置反向制动标志 cSpdStopInvDirFlag=1；保持停止过程。
			 *   - 随风：退出停止阶段，恢复运行。
			 */
			if(Motor0_stcRunPar.u8Status == MOTOR_STOPPING)
			{
				if(Motor0_stcSpdSet.cSpdStopInvDirFlag == 1) return;
				if(Motor0_stcRunPar.u8StopStage == 1)
				{
					/* 反风: 旧方向与新命令方向相反 */
					if(Motor0_stcSpdSet.i32CommandNotZeroSpdPre * Motor0_stcRunPar.i32CmdSpdRpm < 0)
					{
						Motor0_stcSpdSet.cSpdStopBrakeFlag = ui_M0_u8StopInvDir;
						Motor0_stcSpdSet.cSpdStopInvDirFlag = 1;
						return;
					}
					else /* 同向风：恢复运行接口 */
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
			
			/**
			 * 反向修正命令（当前运行方向与目标命令方向冲突）的处理：
			 * - 清零目标速度，停止转换。
			 * - 直到估算转速降到阈值（debug_reverseHz）后，才允许新的有效速度命令。
			 */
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
					Motor0_stcSpdSet.i32CmdSpd = 0; // 进入“停机-待反向”阶段
				}
			} /* receive normal speed: start motor */
			else
			{
				/* 正常速度更新流程（非反向制动状态） */
				if(Motor0_stcSpdSet.cSpdStopInvDirFlag == 0)
				{
					/* 速度限幅：大于最大限值则截断，小于最小限值则提升 */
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
					/* 方向设置：正负转区分 */
					if(Motor0_stcRunPar.i32CmdSpdRpm > 0)
					{
						Motor0_stcRunPar.u8RunDir = ui_M0_u8RunDir;
					}
					else if(Motor0_stcRunPar.i32CmdSpdRpm < 0)
					{
						Motor0_stcRunPar.u8RunDir = !ui_M0_u8RunDir;
					}
					/* 更新内部无符号目标转速 */
					Motor0_stcRunPar.u32CmdSpdRpm = ABS(Motor0_stcRunPar.i32CmdSpdRpm);
					//Motor0_stcSpdSet.i32CmdSpd = Motor0_stcRunPar.i32CmdSpdRpm;
					Motor0_stcSpdSet.i32CommandNotZeroSpdPre = Motor0_stcRunPar.i32CmdSpdRpm;
					Motor0_stcRunPar.i32Q8_CmdSpdHz = (u32Temp<<8)/60; // RPM->Hz(带Q8)
					if(Motor0_stcRunPar.i32CmdSpdRpm == 0)
					{
						/* 仍在低速回转/停机时，不立刻赋给执行速度，等待再降低 */
						if(Motor0_stcRunPar.i32Q8_EstimWmHzf < debug_reverseHz)
						{
							Motor0_stcSpdSet.i32CmdSpd = 0;//Motor0_stcRunPar.i32CmdSpdRpm;
						}
					}
					else
					{
						Motor0_stcSpdSet.i32CmdSpd = Motor0_stcRunPar.i32CmdSpdRpm;
						Motor0_stcAngleSensor.u8PosStopFlag = 0;// if speed !=0, clear the u8PosStopFlag
					}
					/* stop->init: 启动时进入初始化状态 */
					if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
					{
						Motor0_stcRunPar.u8Status = MOTOR_INIT;
					} 
				}
			}
		}
	}
}

// debug demo变量用于快速验证速度/位置控制流程
// Demo_start_M0 使能
// DemoStep_M0 记录状态机，按序执行两个速度、位置过程
// Demo_start_pos 触发一次位置命令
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
	
	// 位置控制触发：只在 Demo_start_pos 被置为 1 时执行一次位置命令。
	if(Demo_start_pos == 1)
	{
		Demo_start_pos = 0;
		Motor0_stcRunPar.i32CmdSpdRpm = DemoSpeed;
		Motor0_stcAngleSensor.i32PosAngleValue = DemoAngle;
		Motor0_stcRunPar.i32Q8CmdIqRefMax = DemoIqRefMax; // max torque
		Motor0_stcAngleSensor.i32PosCtrlEn = 1;
	}
}
/* [] END OF FILE */
