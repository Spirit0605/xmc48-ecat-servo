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

/* T0-20 CAN 试运行状态，直接写入 rcCanT0Status。 */
typedef enum
{
    RC_CAN_STATUS_INIT         = 0U, /* 初始化/未取得 CAN 控制权。 */
    RC_CAN_STATUS_WAIT_PARAM   = 1U, /* 参数检查。 */
    RC_CAN_STATUS_WAIT_ENABLE  = 2U, /* 参数有效，等待 ENABLE。 */
    RC_CAN_STATUS_ENABLING     = 3U, /* 已请求底层进入 PV，等待真实使能。 */
    RC_CAN_STATUS_WAIT_MOTION  = 4U, /* 已使能，等待点动方向。 */
    RC_CAN_STATUS_JOG_RUNNING  = 5U, /* PV 点动运行。 */
    RC_CAN_STATUS_PTP_RUNNING  = 6U, /* PTP 目标运行或到位等待。 */
    RC_CAN_STATUS_STOPPING     = 7U, /* 正在减速停止或关闭伺服。 */
    RC_CAN_STATUS_FAULT        = 8U  /* 电机故障或使能失败。 */
} RC_CAN_STATUS_E;

/* T0-24 CAN 试运行错误；错误 5 表示使能后的通信租期超时。 */
typedef enum
{
    RC_CAN_ERROR_NONE            = 0U,
    RC_CAN_ERROR_NO_AUTHORITY    = 1U,
    RC_CAN_ERROR_MODE_INVALID    = 2U,
    RC_CAN_ERROR_COMMAND_INVALID = 3U,
    RC_CAN_ERROR_DIRECTION       = 4U,
    RC_CAN_ERROR_HEARTBEAT       = 5U,
    RC_CAN_ERROR_MOTOR_FAULT     = 6U,
    RC_CAN_ERROR_ENABLE_TIMEOUT  = 7U,
    RC_CAN_ERROR_PARAMETER       = 8U
} RC_CAN_ERROR_E;

/* CAN 试运行内部命令执行结果（当前未映射功能码）。 */
typedef enum
{
    RC_CAN_COMMAND_RESULT_OK       = 0U,
    RC_CAN_COMMAND_RESULT_REJECTED = 1U,
    RC_CAN_COMMAND_RESULT_PENDING  = 2U
} RC_CAN_COMMAND_RESULT_E;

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
/* T0-19：0->1 进入编码器校准模式，1->0 退出。 */
extern volatile uint16_t rcCanT0EncoderCalibrationMode;
/* T0-1A：仅在编码器校准模式内，0->1 接管 SPI，1->0 释放 SPI。 */
extern volatile uint16_t rcCanT0EncoderSpiEnable;
/* T0-1B~T0-1F：编码器校准模式内的受控 VF 拖动参数、命令和实际状态。 */
extern volatile int32_t rcCanT0VfUd;
extern volatile float rcCanT0VfFrequency;
extern volatile int32_t rcCanT0VfUq;
extern volatile uint16_t rcCanT0VfCommand;
extern volatile uint16_t rcCanT0VfActual;

/* CAN 控制命令分派；命令处理后自动恢复为 NOP，避免重复执行。 */
void RC_CAN_ControlCommandTemplate(void);

/* CAN 协议层在 T0-03 写入成功后调用；相同值重复写入也算新事件。 */
void RC_CAN_NotifyHeartbeatWrite(void);

/* 1 ms 周期调用：执行 CAN PV 点动、PP 点到点及通信租期检查。 */
void RC_CAN_ControlTask1ms(void);

#endif /* RC_CAN_CTRL_H */
