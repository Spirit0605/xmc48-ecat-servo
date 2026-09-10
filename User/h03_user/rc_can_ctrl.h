#ifndef RC_CAN_CTRL_H
#define RC_CAN_CTRL_H

#include <stdint.h>

/* T0-00 CAN 试运行模式。 */
typedef enum
{
    RC_CAN_T0_MODE_NONE = 0U, /* 未选择试运行模式，不执行 CAN 运动控制。 */
    RC_CAN_T0_MODE_JOG  = 1U, /* 点动模式，由点动方向变量控制运行和停止。 */
    RC_CAN_T0_MODE_PTP  = 2U  /* 绝对位置点到点模式，由 START 命令启动。 */
} RC_CAN_T0_MODE_E;

/* T0-01 CAN 试运行控制命令。0 和 1 均为兼容保留的空操作。 */
typedef enum
{
    RC_CAN_CTRL_COMMAND_NOP_0   = 0U, /* 空操作：不改变当前伺服及运动状态。 */
    RC_CAN_CTRL_COMMAND_NOP_1   = 1U, /* 空操作：保留兼容值，不执行控制动作。 */
    RC_CAN_CTRL_COMMAND_ENABLE  = 2U, /* 使能伺服，等待真实使能反馈后才可运行。 */
    RC_CAN_CTRL_COMMAND_DISABLE = 3U, /* 关闭伺服：停止运动并关闭功率级。 */
    RC_CAN_CTRL_COMMAND_START   = 4U, /* 启动位置任务；点动流程不使用此命令。 */
    RC_CAN_CTRL_COMMAND_STOP    = 5U  /* 停止当前运动，但继续保持伺服使能。 */
} RC_CAN_CTRL_COMMAND_E;

/* T0-02 CAN 点动方向。 */
typedef enum
{
    RC_CAN_JOG_DIRECTION_REVERSE = -1, /* 反转点动。 */
    RC_CAN_JOG_DIRECTION_STOP    = 0,  /* 减速停止，停止后保持伺服使能。 */
    RC_CAN_JOG_DIRECTION_FORWARD = 1   /* 正转点动。 */
} RC_CAN_JOG_DIRECTION_E;

/* T0 CAN 试运行参数：独立 RAM 空间，不映射 EtherCAT 6040h/607Ah/60FFh。 */
/* T0-00：试运行模式，取值见 RC_CAN_T0_MODE_E。 */
extern volatile uint16_t rcCanT0Mode;
/* T0-01：上位机写入的控制命令，取值见 RC_CAN_CTRL_COMMAND_E。 */
extern volatile uint16_t rcCanT0ControlCommand;
/* T0-02：点动方向，取值见 RC_CAN_JOG_DIRECTION_E。 */
extern volatile int16_t rcCanT0JogDirection;
extern volatile uint16_t rcCanT0Heartbeat;
extern volatile uint16_t rcCanT0CommandSequence;
extern volatile uint16_t rcCanT0JogTargetSpeed;
extern volatile uint16_t rcCanT0JogAccelerationTime;
extern volatile uint16_t rcCanT0JogDecelerationTime;
extern volatile uint16_t rcCanT0JogMaxSpeed;
extern volatile uint16_t rcCanT0PtpSpeed;
extern volatile uint16_t rcCanT0PtpAccelerationTime;
extern volatile uint16_t rcCanT0PtpDecelerationTime;
extern volatile uint16_t rcCanT0InPositionWaitTime;
extern volatile int32_t rcCanT0PositionTarget1;
extern volatile int32_t rcCanT0PositionTarget2;
extern volatile uint16_t rcCanT0CycleCount;
extern volatile uint16_t rcCanT0PtpTaskType;
extern volatile uint32_t rcCanT0PositionWindow;
extern volatile uint16_t rcCanT0InPositionStableTime;
extern volatile uint16_t rcCanT0VelocityWindow;
extern volatile uint16_t rcCanT0Status;
extern volatile uint16_t rcCanT0ActualEnable;
extern volatile uint16_t rcCanT0CurrentTarget;
extern volatile uint16_t rcCanT0RemainingCycles;
extern volatile uint16_t rcCanT0Error;
extern volatile uint16_t rcCanT0ProcessedCommandSequence;
extern volatile uint16_t rcCanT0CommandResult;
extern volatile uint32_t rcCanT0AppliedConfigVersion;
extern volatile uint16_t rcCanT0LastCommand;

/*
 * CAN 控制命令分派模板。
 * 当前只完成命令识别；实际电机控制接口在函数内以注释标出。
 */
void RC_CAN_ControlCommandTemplate(void);

/* 1 ms 周期调用：执行 CAN 控制权、模式、故障及心跳安全检查。 */
void RC_CAN_ControlTask1ms(void);

#endif /* RC_CAN_CTRL_H */
