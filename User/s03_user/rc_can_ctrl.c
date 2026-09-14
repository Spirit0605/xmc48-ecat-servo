#include "h02_app/motor_SetRunMode.h"
#include "h02_app/Motor_ctrlInit.h"
#include "h03_user/rc_can_ctrl.h"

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

/* A2-00：1 表示 CAN 拥有控制权；由功能码参数模块定义。 */
extern volatile uint16_t fc_controlAuthority;

#define RC_CAN_ENABLE_TIMEOUT_MS (3000U)

static RC_CAN_STATUS_E s_rcCanCtrlState = RC_CAN_STATUS_INIT;
static uint16_t s_rcCanEnableElapsedMs = 0U;
static uint8_t s_rcCanDisablePending = 0U;
static int16_t s_rcCanRunningDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;

static uint8_t RC_CAN_HasControlAuthority(void)
{
    return (fc_controlAuthority == 1U) ? 1U : 0U;
}

static uint8_t RC_CAN_IsSupportedMode(void)
{
    return ((rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_JOG) ||
            (rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_PTP)) ? 1U : 0U;
}

static uint8_t RC_CAN_ParametersReady(void)
{
    /* 这些值同时是换算除数或速度限幅，必须在请求使能前有效。 */
    return ((rcCanT0JogMaxSpeed > 0U) &&
            (rcCanT0JogAccelerationTime > 0U) &&
            (rcCanT0JogDecelerationTime > 0U)) ? 1U : 0U;
}

static uint8_t RC_CAN_IsMotorEnabled(void)
{
    return ((Motor0_stcRunPar.u8Status == MOTOR_RUNNING) &&
            (Motor0_stcRunPar.u8ControlDoingFlag != 0U) &&
            (Motor0_stcRunPar.u32ErrorType == 0U)) ? 1U : 0U;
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
    /* DISABLE/控制权丢失：持续调用到底层确认 MOTOR_STOP。 */
    s_rcCanDisablePending = 1U;
    s_rcCanRunningDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
    rcCanT0JogDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
    s_rcCanCtrlState = RC_CAN_STATUS_STOPPING;
}

static void RC_CAN_StopKeepEnabled(void)
{
    /* 目标置零只减速停车，不调用 Motor_CommandStop，PWM 保持使能。 */
    s_rcCanDisablePending = 0U;
    rcCanT0JogDirection = (int16_t)RC_CAN_JOG_DIRECTION_STOP;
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
        /* START 属于 PTP；本次只实现 PV 点动，明确拒绝而不误动作。 */
        rcCanT0Error = (uint16_t)RC_CAN_ERROR_COMMAND_INVALID;
        rcCanT0CommandResult = (uint16_t)RC_CAN_COMMAND_RESULT_REJECTED;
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

    /* 心跳超时按当前要求禁用，不会再产生错误 5。 */
    if ((RC_CAN_HasControlAuthority() == 0U) ||
        (RC_CAN_IsSupportedMode() == 0U))
    {
        if ((RC_CAN_IsMotorEnabled() != 0U) ||
            (s_rcCanCtrlState == RC_CAN_STATUS_ENABLING) ||
            (s_rcCanDisablePending != 0U))
        {
            RC_CAN_StartDisable();
            if (Motor_CommandStop() != 0U)
            {
                s_rcCanDisablePending = 0U;
                s_rcCanCtrlState = RC_CAN_STATUS_INIT;
            }
        }
        else
        {
            s_rcCanCtrlState = RC_CAN_STATUS_INIT;
        }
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

    if ((s_rcCanCtrlState == RC_CAN_STATUS_WAIT_MOTION) ||
        (s_rcCanCtrlState == RC_CAN_STATUS_JOG_RUNNING) ||
        (s_rcCanCtrlState == RC_CAN_STATUS_STOPPING))
    {
        if (RC_CAN_IsMotorEnabled() != 0U)
        {
            if (rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_JOG)
            {
                RC_CAN_RunJog();
            }
        }
        else
        {
            s_rcCanCtrlState = RC_CAN_STATUS_WAIT_ENABLE;
        }
    }

    RC_CAN_UpdateFeedback();
}
