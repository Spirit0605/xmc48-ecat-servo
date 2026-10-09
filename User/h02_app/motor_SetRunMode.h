/******************************************************************************
 ** file: motor_ctrl.h
 ** Description: motor control main function extern 
 
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

#ifndef __MOTOR_SETRUNMODE_H__
#define __MOTOR_SETRUNMODE_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/
#define PP2_JERK_TIME_S  0.020  /* PP2加速度爬升时间，单位s；增大更柔和，必须大于0。 */

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef enum {
    NONE_MODE,          // 无效模式
    VF,                 // 开环控制，控制输出频率及输出电压
    VPos,               // 开环控制，控制输出位置及输出电压,用于对齐0位
    Vcl,                // 开环控制，电角度取自编码器
    FOC_TORQUE,       	// 力矩模式：直接控制输出扭矩
    FOC_SPEED,        	// 转速模式：控制电机转速（闭环）
    FOC_POS,     	// 位置模式：控制机械位置（闭环）
    Reverse
}CONTROL_MOTOR_TYPE_ENUM;

typedef enum {
    RUN_MODE,          // 运行及待机状态
    ZERO_ALIGN_MODE,   // 零位校准状态
    STOP_MODE           // 使能停机状态
}RUN_MOTOR_TYPE_ENUM;

typedef enum {
    MOTOR_CONTROL_AUTHORITY_NONE = 0U,
    MOTOR_CONTROL_AUTHORITY_CAN = 1U,
    MOTOR_CONTROL_AUTHORITY_ETHERCAT = 2U
} MOTOR_CONTROL_AUTHORITY_ENUM;

/* 磁极寻相状态，同时供 EtherCAT/CAN 诊断读取。 */
typedef enum {
    MOTOR_ELEC_ALIGN_UNCALIBRATED = 0,
    MOTOR_ELEC_ALIGN_REQUESTED    = 1,
    MOTOR_ELEC_ALIGN_RUNNING      = 2,
    MOTOR_ELEC_ALIGN_VALID        = 3,
    MOTOR_ELEC_ALIGN_FAILED       = 4
} MOTOR_ELEC_ALIGN_STATE_ENUM;
// typedef struct
// {
// //模式
//     CONTROL_MOTOR_TYPE_ENUM Set_CtrlMode;
// //开环 
//     int32_t Set_Ud ;
//     int32_t Set_Uq ;
//     float Set_F ;//freq of ele (HZ)
//     float Set_Pos;//强拖的角度
// //电流
//     int32_t Set_Id;
//     int32_t Set_Iq ;//Q8格式1A为256
// //转速
//     int32_t Set_Spd ;//RPM
// //位置
//     float Set_MechPos;//Q19格式一圈为2^19 = 524288

// } stc_motor_ctrl_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/
extern CONTROL_MOTOR_TYPE_ENUM Set_CtrlMode;
extern RUN_MOTOR_TYPE_ENUM Set_RunMode;
extern int32_t Set_Ud;
extern int32_t Set_Uq;
extern float Set_F;
extern volatile uint8_t Motor0_u8ElecAlignState;
extern volatile uint8_t Motor0_u8EthercatBrakeControl; /* 0：受控停机合闸，1：自动管理 */
/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
extern void Motor0_SetCtrlMode(void);

extern void Motor0_SetRunMode(void);
extern void Motor_ResetPositionModeState(void);
extern void Motor_ResetControlCommandState(void);
extern void Motor_BrakeManager1ms(void);
extern void Motor_BrakeSetEthercatRequest(uint8_t active, uint8_t release);
extern uint8_t Motor_BrakeIsReleased(void);
extern uint8_t Motor_BrakeIsEngaged(void);
extern uint8_t Motor_BrakeIsMotionAllowed(void);
extern uint8_t Motor_BrakeNeedsTorqueHold(void);
/* 仅排队寻相请求；实际切换由主循环/1 ms 电机状态机完成。 */
extern uint8_t Motor_RequestElecAngleCalibration(void);
extern uint8_t Motor_CanRequestElecAngleCalibration(void);

//ethercat_mode_of_operation(0x6060):pp/vl/pv/tq/./hm/./csp/csv/cst
void Motor_SetPpTarget(int32_t TargetPosition, uint32_t ProfileVelocity, uint32_t acc, uint32_t dec);
void Motor_SetPpTarget0(int32_t TargetPosition, uint32_t ProfileVelocity, uint32_t acc, uint32_t dec);
void Motor_SetPpTarget1(int32_t TargetPosition, uint32_t ProfileVelocity, uint32_t acc, uint32_t dec);
/* 七段S型PP；cycle_time_us为实际调用周期，单位us；CAN仍使用PP1。 */
void Motor_SetPpTarget2(int32_t TargetPosition, uint32_t ProfileVelocity, uint32_t acc,
                      uint32_t dec, uint32_t cycle_time_us);
uint8_t Motor_PpTargetReached0(void);
uint8_t Motor_PpTargetReached1(void);
uint8_t Motor_PpTargetReached2(void);
void Motor_SetVlTarget(int32_t TargetVelocity) ;
void Motor_SetPvTarget(int32_t TargetVelocity,uint32_t acc,uint32_t dec) ;
void Motor_SetPtTarget(int32_t TargetTorque)   ;
void Motor_SetCstTarget(int32_t TargetTorque)  ;
void Motor_SetCsvTarget(int32_t TargetVelocity);
void Motor_SetCspTarget(int32_t TargetPosition, uint32_t max_speed_rpm);
void Motor_StartQuickStop(uint32_t deceleration_rpm_s);

uint8_t Motor_CommandStop();

#endif


