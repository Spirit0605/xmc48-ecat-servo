#ifndef _MOTOR_ECAT2CTRL_H_
#define _MOTOR_ECAT2CTRL_H_


/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"
#include "h02_app\motor_SetRunMode.h"
#include "SSC\Src\cia402appl.h"

#include "h03_user\hardware_config.h"
#include "h03_user\customer_interface.h"
#include "h03_user\chip_init.h"
#include "h02_app\adc_sample.h"
#include "h02_app\limitation.h"
#include "h02_app\Motor_startup.h"
#include "h02_app\speed_set.h"
#include "h02_app\position_set.h"
#include "h02_app\protect.h"
#include "h02_app\Timer_Event.h"
#include "h03_user\isr.h"
#include "h02_app\angle_sensor.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/
#define Motor_GetPosition() (Motor0_stcAngleSensor.i32MechAngleValue)   //获取机械位置
#define Motor_GetVelocity() (Motor0_stcRunPar.i32SpdRpmLpf) //rpm直发
#define Motor_GetTorque() (Motor0_stcIdq.i32Q8_Xq * 1) //Iq还需要根据电机转矩常数等参数进行物理量的换算
#define Motor_GetCurrent() (CV0_stcLimit.i32Q8_IsUse ) //电流有效值Q8格式
#define Motor_IsTargetReached() (1)   //需要根据实际的误差值百分比，情况进行判断
#define Motor_HasFault() (Motor0_stcRunPar.u32ErrorType != 0)   

#define Motor_MapFaultToCia402() (Motor0_stcRunPar.u32ErrorType) //需要根据实际错误类型进行映射
/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/

void CiA402_RealMotionControl(TCiA402Axis *axis);

#endif // _MOTOR_ECAT2CTRL_H_
