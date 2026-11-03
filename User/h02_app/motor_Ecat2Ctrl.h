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
#define Motor_GetPosition() (Motor0_stcAngleSensor.i32MechAngleValue)   //获取机械位置Q19格式
#define OVelo2Ivelo_Factor  CIA402_GEAR_RATIO //减速比，输出转速转输入转速的系数
#define Motor_GetVelocity() (Motor0_stcRunPar.i32SpdRpmLpf ) //电机端rpm
//Iq*转矩常数，实际转矩=交轴电流有效值*转矩常数*减速比，当前转矩常数约为0.14Nm/A
#if (MOTOR_TYPE == MOTOR_TYPE_75NM)
#define Iq2Torque_Factor  3.086f  /* 75Nm torque-bench calibration: 75Nm / 24.3A */
#elif (MOTOR_TYPE == MOTOR_TYPE_30NM)
#define Iq2Torque_Factor  2.9255f /* 30Nm torque-bench calibration */
#elif (MOTOR_TYPE == MOTOR_TYPE_28NM)
#define Iq2Torque_Factor  2.9255f /* 28 Nm：暂用30 Nm系数，反馈转矩未经本型号标定。 */
#elif (MOTOR_TYPE == MOTOR_TYPE_45NM)
#define Iq2Torque_Factor  2.9255f /* 45 Nm：暂用30 Nm系数，反馈转矩未经本型号标定。 */
#endif
// per-mille基准来自 customer_interface.c: ui_M0_f32RatedTorqueNm (MOTOR_TYPE切换)
// //减速比为49,iq可视为为峰值电流，pp转rms需除以sqrt(2)，故整个系数为0.14*49/sqrt(2)约等于5，当前为了简化直接乘以5
#define Motor_GetTorque() (CV0_stcLimit.i32Q8_Iqf * Iq2Torque_Factor) // 末端转矩，带256倍率；除256后为N·m
#define Motor_GetCurrent() (CV0_stcLimit.i32Q8_IsUse) //电流有效值Q8格式
#define Motor_HasFault() (Motor0_stcRunPar.u32ErrorType != 0)   

uint8_t Motor_IsTargetReached(void);
UINT16 Motor_MapFaultToCia402(); //需要根据实际错误类型进行映射
/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern uint8_t Motor0_u8TorqueSensorControlActive;
extern int32_t Motor0_i32Q8TorqueSensorCorrectionIq;

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/

void CiA402_RealMotionControl(TCiA402Axis *axis);

uint8_t Motor_IsPositionLimitExceeded(void);
void Motor_CheckPositionLimit(void); /* 1ms保护任务：实际越界锁存故障。 */

/* 协议count/s或count/s²转电机rpm或rpm/s，保留小数。 */
double Motor_OutputRateToMotor(uint32_t output_rate);
int32_t Motor_GetOutputVelocity(void); /* 末端count/s，使用滤波Q8 Hz反馈。 */
/* 只读取反馈，不推进CiA402、保护或转矩控制状态。Source: 1估算、2传感器。 */
int32_t Motor_ReadMonitorPosition(void);
void Motor_ReadMonitorTorque(float *TorqueNm, uint8_t *Source);

/* EtherCAT CST、CAN转矩和MIT共用的转矩控制入口。 */
void Motor_ApplyTorqueControl(int32_t iq_target, int32_t iq_max,
                              uint32_t max_speed_rpm);
void Motor_ResetTorqueControl(void);

uint8_t CiA402_IsMotionMode(int16_t mode);

void CiA402_RealMotionFeedBack(TCiA402Axis *axis);

void ManufacturerObj_Update(void);  // QXZ.030079, 2026-06-29

#endif // _MOTOR_ECAT2CTRL_H_
