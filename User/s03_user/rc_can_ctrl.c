#include "h02_app/motor_SetRunMode.h"
#include "h02_app/Motor_ctrlInit.h"
#include "h03_user/chip_init.h"
#include "h03_user/rc_can_ctrl.h"
#include "SSC/Src/cia402appl.h"

volatile uint16_t rcCanT0Mode = (uint16_t)RC_CAN_T0_MODE_NONE;
/* T0-01：0/1=NOP，2=ENABLE，3=DISABLE，4=START，5=STOP。 */
volatile uint16_t rcCanT0ControlCommand = (uint16_t)RC_CAN_CTRL_COMMAND_NOP_0;
volatile int16_t rcCanT0JogDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
volatile uint16_t rcCanT0Heartbeat = 0U;
volatile uint16_t rcCanT0CommandSequence = 1U;
volatile uint16_t rcCanT0JogTargetSpeed = 100U;
volatile uint16_t rcCanT0JogAccelerationTime = 100U;
volatile uint16_t rcCanT0JogDecelerationTime = 100U;
volatile uint16_t rcCanT0JogMaxSpeed = 1000U;
volatile uint16_t rcCanT0PtpSpeed = 200U;
volatile uint16_t rcCanT0PtpAccelerationTime = 100U;
volatile uint16_t rcCanT0PtpDecelerationTime = 100U;
volatile uint16_t rcCanT0InPositionWaitTime = 100U;
volatile int32_t rcCanT0PositionTarget1 = 0;
volatile int32_t rcCanT0PositionTarget2 = 1310720;
volatile uint16_t rcCanT0CycleCount = 1U;
volatile uint16_t rcCanT0PtpTaskType = 0U;
volatile uint32_t rcCanT0PositionWindow = 100U;
volatile uint16_t rcCanT0InPositionStableTime = 20U;
volatile uint16_t rcCanT0VelocityWindow = 1U;
volatile uint16_t rcCanT0Status = (uint16_t)RC_CAN_STATUS_INIT;
volatile uint16_t rcCanT0ActualEnable = 0U;
volatile uint16_t rcCanT0CurrentTarget = 0U;
volatile uint16_t rcCanT0RemainingCycles = 0U;
volatile uint16_t rcCanT0Error = (uint16_t)RC_CAN_ERROR_NONE;
volatile uint16_t rcCanT0ProcessedCommandSequence = 0U;
volatile uint16_t rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_OK;
volatile uint32_t rcCanT0AppliedConfigVersion = 0U;
volatile uint16_t rcCanT0LastCommand = 0U;
volatile uint16_t rcCanT0EncoderCalibrationMode = 0U;
volatile uint16_t rcCanT0EncoderSpiEnable = 1U;
volatile int32_t rcCanT0VfUd = 1200;
volatile float rcCanT0VfFrequency = 8.0f;
volatile int32_t rcCanT0VfUq = 0;
volatile uint16_t rcCanT0VfCommand = 0U;
volatile uint16_t rcCanT0VfActual = 0U;

extern volatile uint16_t fc_controlAuthority;
extern uint16_t CIA402_Debug_Close;

/* A2-00：1 表示 CAN 拥有控制权；由功能码参数模块定义。 */
/* A2-02：试运行使能后的通信租期，单位 ms。 */
extern volatile uint16_t fc_canControlTimeoutMs;

#define RC_CAN_ENABLE_TIMEOUT_MS (3000U)

static RC_CAN_STATUS_E s_rcCanCtrlState = RC_CAN_STATUS_INIT;
static uint16_t s_rcCanEnableElapsedMs = 0U;
static uint8_t s_rcCanDisablePending = 0U;
static uint8_t s_rcCanAuthorityActive = 0U;
static int16_t s_rcCanRunningDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
static volatile uint16_t s_rcCanHeartbeatWriteCount = 0U;
static uint16_t s_rcCanLastHeartbeatWriteCount = 0U;
static uint16_t s_rcCanHeartbeatElapsedMs = 0U;
static uint8_t s_rcCanEncoderCalibrationActive = 0U;
static uint16_t s_rcCanEncoderCalibrationLastCommand = 0U;
static uint16_t s_rcCanEncoderSpiLastCommand = 1U;
static uint16_t s_rcCanEncoderCalibrationSavedDebugClose = 1U;
static uint16_t s_rcCanEncoderVfLastCommand = 0U;
static uint8_t s_rcCanEncoderVfStopPending = 0U;

typedef enum
{
    RC_CAN_ENCODER_TRANSITION_NONE = 0U,
    RC_CAN_ENCODER_TRANSITION_ENTER_STOPPING,
    RC_CAN_ENCODER_TRANSITION_EXIT_STOPPING
} RC_CAN_ENCODER_TRANSITION_E;

static RC_CAN_ENCODER_TRANSITION_E s_rcCanEncoderCalibrationTransition =
    RC_CAN_ENCODER_TRANSITION_NONE;

/* CAN 点到点任务的内部运行上下文。 */
typedef struct
{
    uint8_t active;          /* 1：START 已接受，任务尚未完成。 */
    uint8_t returnToP1;      /* 1：当前 P1 是从 P2 返回的循环终点。 */
    uint16_t waitElapsedMs;  /* Motor_PpTargetReached1() 后的等待计时。 */
} RC_CAN_PTP_CONTEXT_T;

static RC_CAN_PTP_CONTEXT_T s_rcCanPtp = {0U, 0U, 0U};

/* CAN 试运行心跳监控的内部状态。 */
typedef enum
{
    RC_CAN_HEARTBEAT_STOPPED = 0U, /* 未监控：试运行尚未使能或监控已复位。 */
    RC_CAN_HEARTBEAT_MONITORING,   /* 监控中：按 1 ms 周期累计通信租期。 */
    RC_CAN_HEARTBEAT_TIMED_OUT     /* 已超时：锁存错误并持续保持 PV 零速。 */
} RC_CAN_HEARTBEAT_STATE_E;

/* 传递给心跳状态机的触发事件。 */
typedef enum
{
    RC_CAN_HEARTBEAT_EVENT_TICK = 0U, /* 1 ms 周期事件：刷新或累计租期。 */
    RC_CAN_HEARTBEAT_EVENT_RESET,     /* 复位事件：停止监控并清零计时。 */
    RC_CAN_HEARTBEAT_EVENT_ENABLE_CONFIRMED /* 真实使能确认：开始心跳监控。 */
} RC_CAN_HEARTBEAT_EVENT_E;

static RC_CAN_HEARTBEAT_STATE_E s_rcCanHeartbeatState =
    RC_CAN_HEARTBEAT_STOPPED;
static uint8_t RC_CAN_HeartbeatStateMachine1ms(
    RC_CAN_HEARTBEAT_EVENT_E event);
static void RC_CAN_ResetPtpTask(void);
static void RC_CAN_StartPtpTask(void);

static uint8_t RC_CAN_HasControlAuthority(void)
{
    return (fc_controlAuthority == MOTOR_CONTROL_AUTHORITY_CAN) ? 1U : 0U;
}

static uint8_t RC_CAN_IsSupportedMode(void)
{
    return ((rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_JOG) ||
            (rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_PTP)) ? 1U : 0U;
}

static uint8_t RC_CAN_ParametersReady(void)
{
    if (rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_JOG)
    {
        /* 这些值同时是换算除数或速度限幅，必须在请求使能前有效。 */
        return ((rcCanT0JogMaxSpeed > 0U) &&
                (rcCanT0JogAccelerationTime > 0U) &&
                (rcCanT0JogDecelerationTime > 0U)) ? 1U : 0U;
    }

    /* PP 底层接口要求速度、加速度和减速度均非零。 */
    return ((rcCanT0PtpSpeed > 0U) &&
            (rcCanT0PtpAccelerationTime > 0U) &&
            (rcCanT0PtpDecelerationTime > 0U) &&
            (rcCanT0PtpTaskType <= 1U)) ? 1U : 0U;
}

static uint8_t RC_CAN_IsMotorEnabled(void)
{
    return ((Motor0_stcRunPar.u8Status == MOTOR_RUNNING) &&
            (Motor0_stcRunPar.u8ControlDoingFlag != 0U) &&
            (Motor0_stcRunPar.u32ErrorType == 0U)) ? 1U : 0U;
}

static uint8_t RC_CAN_EncoderCalibrationCanTakeControl(void)
{
    return ((RC_CAN_HasControlAuthority() != 0U) &&
            (Motor0_stcRunPar.u32ErrorType == 0U) &&
            (Set_RunMode != ZERO_ALIGN_MODE) &&
            (Motor0_u8ElecAlignState != MOTOR_ELEC_ALIGN_REQUESTED) &&
            (Motor0_u8ElecAlignState != MOTOR_ELEC_ALIGN_RUNNING) &&
            (LocalAxes[0].i16State != STATE_OPERATION_ENABLED) &&
            (LocalAxes[0].bAxisFunctionEnabled == FALSE) &&
            ((LocalAxes[0].Objects.objControlWord & 0x0008U) == 0U)) ? 1U : 0U;
}

static uint8_t RC_CAN_EncoderCalibrationIsStopped(void)
{
    return ((Motor0_stcRunPar.u8Status == MOTOR_STOP) &&
            (Motor0_stcRunPar.u8ControlDoingFlag == 0U)) ? 1U : 0U;
}

static void RC_CAN_EncoderCalibrationRequestStop(void)
{
    CIA402_Debug_Close = 1U;
    (void)Motor_CommandStop();
}

static uint8_t RC_CAN_EncoderVfCanStart(void)
{
    return ((s_rcCanEncoderCalibrationActive != 0U) &&
            (s_rcCanEncoderCalibrationTransition ==
             RC_CAN_ENCODER_TRANSITION_NONE) &&
            (Motor0_u8EncoderSpiActive == 0U) &&
            (RC_CAN_EncoderCalibrationCanTakeControl() != 0U) &&
            (RC_CAN_EncoderCalibrationIsStopped() != 0U)) ? 1U : 0U;
}

static void RC_CAN_EncoderVfRequestStop(void)
{
    /* 关闭调试通道并走现有停机状态机；不要清空全部控制命令状态。 */
    CIA402_Debug_Close = 1U;
    (void)Motor_CommandStop();
    s_rcCanEncoderVfStopPending = 1U;
}

static void RC_CAN_EncoderVfTask1ms(void)
{
    uint16_t command = (rcCanT0VfCommand != 0U) ? 1U : 0U;

    if (command != s_rcCanEncoderVfLastCommand)
    {
        if (command != 0U)
        {
            if (RC_CAN_EncoderVfCanStart() != 0U)
            {
                Set_RunMode = RUN_MODE;
                CIA402_Debug_Close = 0U;
                Set_Ud = rcCanT0VfUd;
                Set_F = rcCanT0VfFrequency;
                Set_Uq = rcCanT0VfUq;
                Set_CtrlMode = VF;
                rcCanT0VfActual = 1U;
                s_rcCanEncoderVfStopPending = 0U;
            }
            else
            {
                rcCanT0VfCommand = 0U;
            }
        }
        else if ((rcCanT0VfActual != 0U) ||
                 (s_rcCanEncoderVfStopPending != 0U))
        {
            RC_CAN_EncoderVfRequestStop();
        }
        s_rcCanEncoderVfLastCommand =
            (rcCanT0VfCommand != 0U) ? 1U : 0U;
    }

    if ((rcCanT0VfActual != 0U) &&
        ((s_rcCanEncoderCalibrationActive == 0U) ||
         (Motor0_u8EncoderSpiActive != 0U) ||
         (RC_CAN_EncoderCalibrationCanTakeControl() == 0U) ||
         (Set_CtrlMode != VF)))
    {
        rcCanT0VfCommand = 0U;
        s_rcCanEncoderVfLastCommand = 0U;
        RC_CAN_EncoderVfRequestStop();
    }

    if (s_rcCanEncoderVfStopPending != 0U)
    {
        CIA402_Debug_Close = 1U;
        (void)Motor_CommandStop();
        /*
         * Motor0_SetRunMode() 必须先处理完 STOP_MODE，清除 u8StopFlag 并
         * 回到 RUN_MODE；否则下一次 VF 启动仍会被遗留停机标志拦截。
         */
        if ((RC_CAN_EncoderCalibrationIsStopped() != 0U) &&
            (Set_RunMode == RUN_MODE) &&
            (Motor0_stcRunPar.u8StopFlag == 0U))
        {
            rcCanT0VfActual = 0U;
            s_rcCanEncoderVfStopPending = 0U;
        }
    }
}

/*
 * T0-19/T0-1A 都是电平命令，但动作只在电平变化时执行。
 * 返回 1 表示当前仍在编码器校准模式，调用方不得继续执行普通 JOG/PTP 状态机。
 */
static uint8_t RC_CAN_EncoderCalibrationTask1ms(void)
{
    uint16_t mode_command = (rcCanT0EncoderCalibrationMode != 0U) ? 1U : 0U;
    uint16_t spi_command = (rcCanT0EncoderSpiEnable != 0U) ? 1U : 0U;

    if ((s_rcCanEncoderCalibrationTransition ==
         RC_CAN_ENCODER_TRANSITION_NONE) &&
        (mode_command != s_rcCanEncoderCalibrationLastCommand))
    {
        if (mode_command != 0U)
        {
            if ((s_rcCanEncoderCalibrationActive == 0U) &&
                (RC_CAN_EncoderCalibrationCanTakeControl() != 0U))
            {
                s_rcCanEncoderCalibrationSavedDebugClose = CIA402_Debug_Close;
                rcCanT0Mode = (uint16_t)RC_CAN_T0_MODE_NONE;
                rcCanT0ControlCommand = (uint16_t)RC_CAN_CTRL_COMMAND_NOP_0;
                RC_CAN_EncoderCalibrationRequestStop();
                s_rcCanEncoderCalibrationTransition =
                    RC_CAN_ENCODER_TRANSITION_ENTER_STOPPING;
                /* 读值保持实际状态 0，停稳并完成接管后才切换为 1。 */
                rcCanT0EncoderCalibrationMode = 0U;
            }
            else
            {
                rcCanT0EncoderCalibrationMode = 0U;
            }
        }
        else if ((s_rcCanEncoderCalibrationActive != 0U) &&
                 (Motor0_u8EncoderSpiActive != 0U) &&
                 (Motor0_u8EncoderSpiSyncPending == 0U))
        {
            RC_CAN_EncoderCalibrationRequestStop();
            s_rcCanEncoderCalibrationTransition =
                RC_CAN_ENCODER_TRANSITION_EXIT_STOPPING;
            /* 退出尚未完成，读值继续保持实际状态 1。 */
            rcCanT0EncoderCalibrationMode = 1U;
        }
        else
        {
            /* 必须先恢复、同步编码器 SPI；VF 停机由退出过渡状态自动完成。 */
            rcCanT0EncoderCalibrationMode = 1U;
        }
        s_rcCanEncoderCalibrationLastCommand =
            (rcCanT0EncoderCalibrationMode != 0U) ? 1U : 0U;
    }

    if (s_rcCanEncoderCalibrationTransition ==
        RC_CAN_ENCODER_TRANSITION_ENTER_STOPPING)
    {
        if (RC_CAN_EncoderCalibrationCanTakeControl() == 0U)
        {
            s_rcCanEncoderCalibrationTransition =
                RC_CAN_ENCODER_TRANSITION_NONE;
            rcCanT0EncoderCalibrationMode = 0U;
            s_rcCanEncoderCalibrationLastCommand = 0U;
            CIA402_Debug_Close = s_rcCanEncoderCalibrationSavedDebugClose;
        }
        else
        {
            RC_CAN_EncoderCalibrationRequestStop();
            if (RC_CAN_EncoderCalibrationIsStopped() != 0U)
            {
                Set_RunMode = RUN_MODE;
                Set_CtrlMode = NONE_MODE;
                s_rcCanEncoderCalibrationActive = 1U;
                s_rcCanEncoderCalibrationTransition =
                    RC_CAN_ENCODER_TRANSITION_NONE;
                CIA402_Debug_Close = 0U;
                rcCanT0EncoderCalibrationMode = 1U;
                s_rcCanEncoderCalibrationLastCommand = 1U;
            }
        }
    }
    else if (s_rcCanEncoderCalibrationTransition ==
             RC_CAN_ENCODER_TRANSITION_EXIT_STOPPING)
    {
        RC_CAN_EncoderCalibrationRequestStop();
        if (RC_CAN_EncoderCalibrationIsStopped() != 0U)
        {
            Set_RunMode = RUN_MODE;
            Set_CtrlMode = NONE_MODE;
            s_rcCanEncoderCalibrationActive = 0U;
            s_rcCanEncoderCalibrationTransition =
                RC_CAN_ENCODER_TRANSITION_NONE;
            rcCanT0EncoderCalibrationMode = 0U;
            s_rcCanEncoderCalibrationLastCommand = 0U;
            CIA402_Debug_Close = s_rcCanEncoderCalibrationSavedDebugClose;
        }
    }

    spi_command = (rcCanT0EncoderSpiEnable != 0U) ? 1U : 0U;
    if (spi_command != s_rcCanEncoderSpiLastCommand)
    {
        if ((s_rcCanEncoderCalibrationActive == 0U) ||
            (s_rcCanEncoderCalibrationTransition !=
             RC_CAN_ENCODER_TRANSITION_NONE) ||
            (RC_CAN_EncoderCalibrationIsStopped() == 0U))
        {
            rcCanT0EncoderSpiEnable =
                (Motor0_u8EncoderSpiActive != 0U) ? 1U : 0U;
        }
        else if (spi_command != 0U)
        {
            if (EncoderSpi_BusAcquire() == 0U)
            {
                rcCanT0EncoderSpiEnable = 0U;
            }
        }
        else if (EncoderSpi_BusRelease() == 0U)
        {
            rcCanT0EncoderSpiEnable =
                (Motor0_u8EncoderSpiActive != 0U) ? 1U : 0U;
        }
        s_rcCanEncoderSpiLastCommand =
            (rcCanT0EncoderSpiEnable != 0U) ? 1U : 0U;
    }

    RC_CAN_EncoderVfTask1ms();

    return ((s_rcCanEncoderCalibrationActive != 0U) ||
            (s_rcCanEncoderCalibrationTransition !=
             RC_CAN_ENCODER_TRANSITION_NONE)) ? 1U : 0U;
}

static uint8_t RC_CAN_IsStopped(void)
{
    int32_t speedRpm = Motor0_stcRunPar.i32SpdRpmLpf;
    uint32_t absoluteSpeed = (speedRpm < 0) ? (uint32_t)(-speedRpm) :
                                             (uint32_t)speedRpm;
    return (absoluteSpeed <= (uint32_t)rcCanT0VelocityWindow) ? 1U : 0U;
}

static uint16_t RC_CAN_LimitJogSpeed(void)
{
    uint16_t speed = rcCanT0JogTargetSpeed;
    if (speed > rcCanT0JogMaxSpeed)
    {
        speed = rcCanT0JogMaxSpeed;
    }
    return speed;
}

/* 协议为斜坡时间(ms)，底层 PV 接口为 rpm/s。 */
static int32_t RC_CAN_RampTimeToRpmPerSecond(uint16_t timeMs)
{
    uint32_t referenceSpeed = (uint32_t)rcCanT0JogMaxSpeed;
    uint32_t ramp;

    if (referenceSpeed == 0U)
    {
        referenceSpeed = (uint32_t)RC_CAN_LimitJogSpeed();
    }
    if (timeMs == 0U)
    {
        timeMs = 1U;
    }
    ramp = (referenceSpeed * 1000U) / (uint32_t)timeMs;
    return (ramp == 0U) ? 1 : (int32_t)ramp;
}

static void RC_CAN_SetPvTarget(int32_t targetSpeedRpm)
{
    int32_t acceleration = RC_CAN_RampTimeToRpmPerSecond(
        rcCanT0JogAccelerationTime);
    int32_t deceleration = RC_CAN_RampTimeToRpmPerSecond(
        rcCanT0JogDecelerationTime);
    Motor_SetPvTarget(targetSpeedRpm, acceleration, deceleration);
}

static void RC_CAN_UpdateFeedback(void)
{
    rcCanT0ActualEnable = (uint16_t)RC_CAN_IsMotorEnabled();
    rcCanT0Status = (uint16_t)s_rcCanCtrlState;
}

static void RC_CAN_StartDisable(void)
{
    /* CAN试运行收到DISABLE或发生自身安全退出：持续确认到底层MOTOR_STOP。 */
    s_rcCanDisablePending = 1U;
    (void)RC_CAN_HeartbeatStateMachine1ms(RC_CAN_HEARTBEAT_EVENT_RESET);
    s_rcCanRunningDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
    rcCanT0JogDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
    RC_CAN_ResetPtpTask();
    s_rcCanCtrlState = RC_CAN_STATUS_STOPPING;
}

static void RC_CAN_StopKeepEnabled(void)
{
    /* 目标置零只减速停车，不调用 Motor_CommandStop，PWM 保持使能。 */
    s_rcCanDisablePending = 0U;
    rcCanT0JogDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
    RC_CAN_ResetPtpTask();
    RC_CAN_SetPvTarget(0);
    s_rcCanCtrlState = RC_CAN_STATUS_STOPPING;
}

void RC_CAN_ControlCommandTemplate(void)
{
    RC_CAN_CTRL_COMMAND_E command = (RC_CAN_CTRL_COMMAND_E)rcCanT0ControlCommand;

    if ((command == RC_CAN_CTRL_COMMAND_NOP_0) ||
        (command == RC_CAN_CTRL_COMMAND_NOP_1))
    {
        return;
    }
    rcCanT0LastCommand = (uint16_t)command;
    rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_OK;

    switch (command)
    {
    case RC_CAN_CTRL_COMMAND_ENABLE:
        if (Motor0_stcRunPar.u32ErrorType != 0U)
        {
            rcCanT0Error = (uint16_t)RC_CAN_ERROR_MOTOR_FAULT;
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_REJECTED;
            s_rcCanCtrlState = RC_CAN_STATUS_FAULT;
        }
        else
        {
            /*
             * 0 rpm 建立真实 FOC_SPEED/PV 控制。后续底层执行
             * MOTOR_STOP -> MOTOR_INIT -> Motor0_Start()；实际使能只能反馈，
             * 不能在此直接置 1。
             */
            rcCanT0Error = (uint16_t)RC_CAN_ERROR_NONE;
            s_rcCanDisablePending = 0U;
            s_rcCanEnableElapsedMs = 0U;
            (void)RC_CAN_HeartbeatStateMachine1ms(
                RC_CAN_HEARTBEAT_EVENT_RESET);
            RC_CAN_ResetPtpTask();
            RC_CAN_SetPvTarget(0);
            s_rcCanCtrlState = RC_CAN_STATUS_ENABLING;
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_PENDING;
        }
        break;

    case RC_CAN_CTRL_COMMAND_DISABLE:
        RC_CAN_StartDisable();
        rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_PENDING;
        break;

    case RC_CAN_CTRL_COMMAND_START:
        if ((rcCanT0Mode != (uint16_t)RC_CAN_T0_MODE_PTP) ||
            (RC_CAN_IsMotorEnabled() == 0U) ||
            (RC_CAN_ParametersReady() == 0U))
        {
            rcCanT0Error = (uint16_t)RC_CAN_ERROR_COMMAND_INVALID;
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_REJECTED;
        }
        else
        {
            rcCanT0Error = (uint16_t)RC_CAN_ERROR_NONE;
            RC_CAN_StartPtpTask();
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_PENDING;
        }
        break;

    case RC_CAN_CTRL_COMMAND_STOP:
        if (RC_CAN_IsMotorEnabled() != 0U)
        {
            RC_CAN_StopKeepEnabled();
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_PENDING;
        }
        else
        {
            s_rcCanCtrlState = RC_CAN_STATUS_WAIT_ENABLE;
        }
        break;

    default:
        rcCanT0Error = (uint16_t)RC_CAN_ERROR_COMMAND_INVALID;
        rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_REJECTED;
        break;
    }

    /* 命令是事件；否则保持 ENABLE=2 会每毫秒把点动目标覆盖为 0。 */
    rcCanT0ProcessedCommandSequence = rcCanT0CommandSequence;
    rcCanT0ControlCommand = (uint16_t)RC_CAN_CTRL_COMMAND_NOP_0;
}

static void RC_CAN_ResetPtpTask(void)
{
    s_rcCanPtp.active = 0U;
    s_rcCanPtp.returnToP1 = 0U;
    s_rcCanPtp.waitElapsedMs = 0U;
    rcCanT0CurrentTarget = 0U;
    rcCanT0RemainingCycles = 0U;
}

/* 协议为从 0 到 PTP 速度的斜坡时间(ms)，PP 接口为 rpm/s。 */
static uint32_t RC_CAN_PtpRampTimeToRpmPerSecond(uint16_t timeMs)
{
    uint32_t ramp;

    if (timeMs == 0U)
    {
        timeMs = 1U;
    }
    ramp = ((uint32_t)rcCanT0PtpSpeed * 1000U) / (uint32_t)timeMs;
    return (ramp == 0U) ? 1U : ramp;
}

static int32_t RC_CAN_GetPtpTargetPosition(void)
{
    return (rcCanT0CurrentTarget == 2U) ? rcCanT0PositionTarget2 :
                                         rcCanT0PositionTarget1;
}

static void RC_CAN_StartPtpTask(void)
{
    /* T0-11 与 EtherCAT PP 共用 CiA402 位置窗口对象 0x6067。 */
    LocalAxes[0].Objects.objPositionWindow = rcCanT0PositionWindow;
    s_rcCanPtp.active = 1U;
    s_rcCanPtp.returnToP1 = 0U;
    s_rcCanPtp.waitElapsedMs = 0U;
    rcCanT0CurrentTarget = 1U;
    rcCanT0RemainingCycles = rcCanT0CycleCount;
    s_rcCanCtrlState = RC_CAN_STATUS_PTP_RUNNING;
}

/**
 * @brief 通知控制状态机已经成功收到一次 T0-03 写入事件。
 *
 * 由 CAN 协议层在 T0-03 写请求成功后调用。使用事件计数而不是比较参数值，
 * 因此上位机重复写入相同数值也能够刷新通信租期。
 * 本函数只记录事件，不执行超时判断或电机控制。
 */
void RC_CAN_NotifyHeartbeatWrite(void)
{
    ++s_rcCanHeartbeatWriteCount;
}

/**
 * @brief CAN 试运行心跳状态机，每 1 ms 或发生控制事件时调用。
 *
 * RESET 停止监控并清零计时；ENABLE_CONFIRMED 在真实使能成功后开始监控；
 * TICK 检查 T0-03 写入事件并累计租期。超时后状态锁存，立即把 PV 目标
 * 速度设为 0 并持续保持零速，重新收到 ENABLE 才解除锁存。
 *
 * @return 0U 表示未超时，1U 表示已进入并保持超时状态。
 */
static uint8_t RC_CAN_HeartbeatStateMachine1ms(
    RC_CAN_HEARTBEAT_EVENT_E event)
{
    switch (event)
    {
    case RC_CAN_HEARTBEAT_EVENT_RESET:
        s_rcCanHeartbeatState = RC_CAN_HEARTBEAT_STOPPED;
        s_rcCanLastHeartbeatWriteCount = s_rcCanHeartbeatWriteCount;
        s_rcCanHeartbeatElapsedMs = 0U;
        return 0U;

    case RC_CAN_HEARTBEAT_EVENT_ENABLE_CONFIRMED:
        s_rcCanHeartbeatState = RC_CAN_HEARTBEAT_MONITORING;
        s_rcCanLastHeartbeatWriteCount = s_rcCanHeartbeatWriteCount;
        s_rcCanHeartbeatElapsedMs = 0U;
        return 0U;

    case RC_CAN_HEARTBEAT_EVENT_TICK:
    default:
        break;
    }

    if (s_rcCanHeartbeatState == RC_CAN_HEARTBEAT_MONITORING)
    {
        if (s_rcCanHeartbeatWriteCount != s_rcCanLastHeartbeatWriteCount)
        {
            s_rcCanLastHeartbeatWriteCount = s_rcCanHeartbeatWriteCount;
            s_rcCanHeartbeatElapsedMs = 0U;
        }
        else
        {
            if (s_rcCanHeartbeatElapsedMs < fc_canControlTimeoutMs)
            {
                ++s_rcCanHeartbeatElapsedMs;
            }
            if (s_rcCanHeartbeatElapsedMs >= fc_canControlTimeoutMs)
            {
                s_rcCanHeartbeatState = RC_CAN_HEARTBEAT_TIMED_OUT;
                s_rcCanRunningDirection =
                    (int16_t)RC_CAN_JOG_DIRECTION_STOP;
                rcCanT0JogDirection =
                    (int16_t)RC_CAN_JOG_DIRECTION_STOP;
                rcCanT0Error = (uint16_t)RC_CAN_ERROR_HEARTBEAT;
                rcCanT0CommandResult =
                    (uint16_t)RC_CAN_COMMAND_RESULT_REJECTED;
            }
        }
    }

    if (s_rcCanHeartbeatState == RC_CAN_HEARTBEAT_TIMED_OUT)
    {
        /* 超时第一时间将 PV 目标速度设为 0，之后每周期继续保持零速。 */
        RC_CAN_ResetPtpTask();
        RC_CAN_SetPvTarget(0);
        s_rcCanCtrlState = RC_CAN_STATUS_STOPPING;

        /* TODO：在此接入 CAN 试运行专用的抱闸关闭请求。 */
        /* TODO：确认零速/抱闸闭合后，在此接入真实伺服失能请求。 */
        return 1U;
    }

    return 0U;
}

static void RC_CAN_RunJog(void)
{
    int32_t targetSpeed;

    if (rcCanT0JogDirection == (int16_t)RC_CAN_JOG_DIRECTION_STOP)
    {
        RC_CAN_SetPvTarget(0);
        if (RC_CAN_IsStopped() != 0U)
        {
            s_rcCanRunningDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
            s_rcCanCtrlState = RC_CAN_STATUS_WAIT_MOTION;
            if (rcCanT0CommandResult ==
                (uint16_t)RC_CAN_COMMAND_RESULT_PENDING)
            {
                rcCanT0CommandResult =
                    (uint16_t)RC_CAN_COMMAND_RESULT_OK;
            }
        }
        else
        {
            s_rcCanCtrlState = RC_CAN_STATUS_STOPPING;
        }
        return;
    }

    /* 正反转切换先降到零速，停稳后的下一周期再按新方向启动。 */
    if ((s_rcCanRunningDirection != (int16_t)RC_CAN_JOG_DIRECTION_STOP) &&
        (s_rcCanRunningDirection != rcCanT0JogDirection))
    {
        RC_CAN_SetPvTarget(0);
        s_rcCanCtrlState = RC_CAN_STATUS_STOPPING;
        if (RC_CAN_IsStopped() != 0U)
        {
            s_rcCanRunningDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
        }
        return;
    }

    targetSpeed = (int32_t)RC_CAN_LimitJogSpeed();
    if (rcCanT0JogDirection == (int16_t)RC_CAN_JOG_DIRECTION_REVERSE)
    {
        targetSpeed = -targetSpeed;
    }
    else if (rcCanT0JogDirection != (int16_t)RC_CAN_JOG_DIRECTION_FORWARD)
    {
        rcCanT0Error = (uint16_t)RC_CAN_ERROR_DIRECTION;
        rcCanT0JogDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
        RC_CAN_SetPvTarget(0);
        s_rcCanCtrlState = RC_CAN_STATUS_STOPPING;
        return;
    }

    RC_CAN_SetPvTarget(targetSpeed);
    s_rcCanRunningDirection = rcCanT0JogDirection;
    s_rcCanCtrlState = RC_CAN_STATUS_JOG_RUNNING;
}

static void RC_CAN_RunPtp(void)
{
    uint32_t acceleration;
    uint32_t deceleration;

    if (s_rcCanPtp.active == 0U)
    {
        s_rcCanCtrlState = RC_CAN_STATUS_WAIT_MOTION;
        return;
    }

    acceleration = RC_CAN_PtpRampTimeToRpmPerSecond(
        rcCanT0PtpAccelerationTime);
    deceleration = RC_CAN_PtpRampTimeToRpmPerSecond(
        rcCanT0PtpDecelerationTime);

    /* T0-11 是实时参数，运行期间的改写也同步到 CiA402 0x6067。 */
    LocalAxes[0].Objects.objPositionWindow = rcCanT0PositionWindow;

    /* 与 EtherCAT PP 使用同一实际轨迹规划器；必须每 1 ms 持续推进。 */
    Motor_SetPpTarget1(RC_CAN_GetPtpTargetPosition(),
                       (uint32_t)rcCanT0PtpSpeed,
                       acceleration,
                       deceleration);
    s_rcCanCtrlState = RC_CAN_STATUS_PTP_RUNNING;

    if (Motor_PpTargetReached1() == 0U)
    {
        s_rcCanPtp.waitElapsedMs = 0U;
        return;
    }

    if ((rcCanT0InPositionWaitTime != 0U) &&
        (++s_rcCanPtp.waitElapsedMs < rcCanT0InPositionWaitTime))
    {
        return;
    }
    s_rcCanPtp.waitElapsedMs = 0U;

    if (rcCanT0PtpTaskType == 0U)
    {
        /* 单点任务到达 P1 后结束，伺服保持位置使能。 */
        RC_CAN_ResetPtpTask();
        s_rcCanCtrlState = RC_CAN_STATUS_WAIT_MOTION;
        rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_OK;
        return;
    }

    if (rcCanT0CurrentTarget == 2U)
    {
        /* P2 到位后返回 P1；返回 P1 才算完成一整个往返循环。 */
        rcCanT0CurrentTarget = 1U;
        s_rcCanPtp.returnToP1 = 1U;
        return;
    }

    if (s_rcCanPtp.returnToP1 == 0U)
    {
        /* START 后先确认 P1，再开始第一次 P1 -> P2 -> P1。 */
        rcCanT0CurrentTarget = 2U;
        return;
    }

    s_rcCanPtp.returnToP1 = 0U;
    if (rcCanT0CycleCount != 0U)
    {
        if (rcCanT0RemainingCycles > 0U)
        {
            --rcCanT0RemainingCycles;
        }
        if (rcCanT0RemainingCycles == 0U)
        {
            RC_CAN_ResetPtpTask();
            s_rcCanCtrlState = RC_CAN_STATUS_WAIT_MOTION;
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_OK;
            return;
        }
    }

    /* 有限循环尚未完成，或 CycleCount=0 的无限循环：再次前往 P2。 */
    rcCanT0CurrentTarget = 2U;
}

void RC_CAN_ControlTask1ms(void)
{
    RC_CAN_UpdateFeedback();

    if (Motor0_stcRunPar.u32ErrorType != 0U)
    {
        rcCanT0Error = (uint16_t)RC_CAN_ERROR_MOTOR_FAULT;
        RC_CAN_StartDisable();
        (void)Motor_CommandStop();
        s_rcCanCtrlState = RC_CAN_STATUS_FAULT;
        RC_CAN_UpdateFeedback();
        return;
    }

    if (RC_CAN_EncoderCalibrationTask1ms() != 0U)
    {
        /* 校准模式与普通 CAN JOG/PTP 互斥。 */
        s_rcCanDisablePending = 0U;
        s_rcCanEnableElapsedMs = 0U;
        (void)RC_CAN_HeartbeatStateMachine1ms(RC_CAN_HEARTBEAT_EVENT_RESET);
        RC_CAN_ResetPtpTask();
        s_rcCanCtrlState = RC_CAN_STATUS_INIT;
        RC_CAN_UpdateFeedback();
        return;
    }

    if (RC_CAN_HasControlAuthority() == 0U)
    {
        /*
         * CAN通信仍可读写参数，但CAN试运行没有电机控制权。
         * 此处不得调用Motor_CommandStop()，也不得改写其他控制源的电机状态。
         * 控制权切换所需的停机与交接必须由上层统一管理。
        */
        s_rcCanAuthorityActive = 0U;
        s_rcCanDisablePending = 0U;
        s_rcCanEnableElapsedMs = 0U;
        (void)RC_CAN_HeartbeatStateMachine1ms(RC_CAN_HEARTBEAT_EVENT_RESET);
        s_rcCanRunningDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
        rcCanT0JogDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
        rcCanT0ControlCommand = (uint16_t)RC_CAN_CTRL_COMMAND_NOP_0;
        RC_CAN_ResetPtpTask();
        s_rcCanCtrlState = RC_CAN_STATUS_INIT;
        RC_CAN_UpdateFeedback();
        return;
    }

    if (s_rcCanAuthorityActive == 0U)
    {
        s_rcCanAuthorityActive = 1U;
        rcCanT0ControlCommand = (uint16_t)RC_CAN_CTRL_COMMAND_NOP_0;
        RC_CAN_UpdateFeedback();
        return;
    }

    if (RC_CAN_IsSupportedMode() == 0U)
    {
        /*
         * CAN试运行拥有控制权，但尚未选择JOG/PTP试运行模式。
         * rcCanT0Mode=0是正常待机值，不是停机命令，不能据此调用
         * Motor_CommandStop()。只有明确的DISABLE、故障或CAN自身的
         * 安全退出流程才允许发出底层停机命令。
         */
        s_rcCanDisablePending = 0U;
        s_rcCanEnableElapsedMs = 0U;
        (void)RC_CAN_HeartbeatStateMachine1ms(RC_CAN_HEARTBEAT_EVENT_RESET);
        s_rcCanRunningDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
        rcCanT0JogDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
        RC_CAN_ResetPtpTask();
        s_rcCanCtrlState = RC_CAN_STATUS_INIT;
        RC_CAN_UpdateFeedback();
        return;
    }

    if (s_rcCanCtrlState == RC_CAN_STATUS_INIT)
    {
        rcCanT0Error = (uint16_t)RC_CAN_ERROR_NONE;
        s_rcCanCtrlState = RC_CAN_STATUS_WAIT_PARAM;
    }
    if (s_rcCanCtrlState == RC_CAN_STATUS_WAIT_PARAM)
    {
        if (RC_CAN_ParametersReady() == 0U)
        {
            rcCanT0Error = (uint16_t)RC_CAN_ERROR_PARAMETER;
            RC_CAN_UpdateFeedback();
            return;
        }
        rcCanT0Error = (uint16_t)RC_CAN_ERROR_NONE;
        s_rcCanCtrlState = RC_CAN_STATUS_WAIT_ENABLE;
    }
    RC_CAN_ControlCommandTemplate();

    if (s_rcCanDisablePending != 0U)
    {
        if (Motor_CommandStop() != 0U)
        {
            s_rcCanDisablePending = 0U;
            s_rcCanCtrlState = RC_CAN_STATUS_WAIT_ENABLE;
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_OK;
        }
        RC_CAN_UpdateFeedback();
        return;
    }

    if (s_rcCanCtrlState == RC_CAN_STATUS_ENABLING)
    {
        if (RC_CAN_IsMotorEnabled() != 0U)
        {
            s_rcCanEnableElapsedMs = 0U;
            /* 真实使能成立后，通知心跳状态机开始监视 T0-03 写事件。 */
            (void)RC_CAN_HeartbeatStateMachine1ms(
                RC_CAN_HEARTBEAT_EVENT_ENABLE_CONFIRMED);
            s_rcCanCtrlState = RC_CAN_STATUS_WAIT_MOTION;
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_OK;
        }
        else if (++s_rcCanEnableElapsedMs >= RC_CAN_ENABLE_TIMEOUT_MS)
        {
            rcCanT0Error = (uint16_t)RC_CAN_ERROR_ENABLE_TIMEOUT;
            rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_REJECTED;
            RC_CAN_StartDisable();
        }
        RC_CAN_UpdateFeedback();
        return;
    }

    if (RC_CAN_HeartbeatStateMachine1ms(
            RC_CAN_HEARTBEAT_EVENT_TICK) != 0U)
    {
        RC_CAN_UpdateFeedback();
        return;
    }

    if ((s_rcCanCtrlState == RC_CAN_STATUS_WAIT_MOTION) ||
        (s_rcCanCtrlState == RC_CAN_STATUS_JOG_RUNNING) ||
        (s_rcCanCtrlState == RC_CAN_STATUS_PTP_RUNNING) ||
        (s_rcCanCtrlState == RC_CAN_STATUS_STOPPING))
    {
        if (RC_CAN_IsMotorEnabled() != 0U)
        {
            if (rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_JOG)
            {
                RC_CAN_RunJog();
            }
            else if (rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_PTP)
            {
                RC_CAN_RunPtp();
            }
        }
        else
        {
            s_rcCanCtrlState = RC_CAN_STATUS_WAIT_ENABLE;
        }
    }

    RC_CAN_UpdateFeedback();
}
