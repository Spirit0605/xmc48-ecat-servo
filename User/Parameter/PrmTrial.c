/*
 * 历史试运行流程迁移稿。
 * 底稿：6ee45df / User/s03_user/rc_can_ctrl.c。
 * 沿用顺序：参数检查 -> 命令处理 -> PTP初始化 -> 心跳 -> JOG -> PTP -> 1ms总入口。
 * 无控制权和模式0的处理，采用后续历史版本bce1dc6的边界。
 *
 * 参数直接使用当前对象字典，不另建参数副本，不增加通用读写或反馈包装层。
 * 已接入PrmControl、主循环1ms事件及IAR工程。
 * CiA402使能/失能、抱闸、PP用户坐标换算和联合到位条件尚待接入。
 * 本阶段拒绝ENABLE、START及非零方向，不开放历史直接启动路径。
 */
#include "PrmTrial.h"
#include "h02_app/motor_SetRunMode.h"
#include "h02_app/Motor_ctrlInit.h"
#include "SSC/Src/cia402appl.h"
#include <string.h>

#define PRM_TRIAL_ENABLE_TIMEOUT_MS (3000U)
#define PRM_TRIAL_HEARTBEAT_TIMEOUT_MS (1000U)

static PRM_TRIAL_STATUS_E s_trialCtrlState = PRM_TRIAL_STATUS_INIT;
static uint16_t s_trialEnableElapsedMs = 0U;
static uint8_t s_trialDisablePending = 0U;
static int16_t s_trialRunningDirection = (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
static volatile uint16_t s_trialHeartbeatWriteCount = 0U;
static uint16_t s_trialLastHeartbeatWriteCount = 0U;
static uint16_t s_trialHeartbeatElapsedMs = 0U;

/* 试运行点到点任务的内部运行上下文。 */
typedef struct
{
    uint8_t active;          /* 1：START 已接受，任务尚未完成。 */
    uint8_t returnToP1;      /* 1：当前 P1 是从 P2 返回的循环终点。 */
    uint16_t waitElapsedMs;  /* Motor_PpTargetReached1() 后的等待计时。 */
} PRM_TRIAL_PTP_CONTEXT_T;

static PRM_TRIAL_PTP_CONTEXT_T s_trialPtp = {0U, 0U, 0U};

/* 试运行心跳监控的内部状态。 */
typedef enum
{
    PRM_TRIAL_HEARTBEAT_STOPPED = 0U, /* 未监控：试运行尚未使能或监控已复位。 */
    PRM_TRIAL_HEARTBEAT_MONITORING,   /* 监控中：按 1 ms 周期累计通信租期。 */
    PRM_TRIAL_HEARTBEAT_TIMED_OUT     /* 已超时：锁存错误并持续保持 PV 零速。 */
} PRM_TRIAL_HEARTBEAT_STATE_E;

/* 传递给心跳状态机的触发事件。 */
typedef enum
{
    PRM_TRIAL_HEARTBEAT_EVENT_TICK = 0U, /* 1 ms 周期事件：刷新或累计租期。 */
    PRM_TRIAL_HEARTBEAT_EVENT_RESET,     /* 复位事件：停止监控并清零计时。 */
    PRM_TRIAL_HEARTBEAT_EVENT_ENABLE_CONFIRMED /* 真实使能确认：开始心跳监控。 */
} PRM_TRIAL_HEARTBEAT_EVENT_E;

static PRM_TRIAL_HEARTBEAT_STATE_E s_trialHeartbeatState =
    PRM_TRIAL_HEARTBEAT_STOPPED;
static uint8_t PrmTrial_HeartbeatStateMachine1ms(
    PRM_TRIAL_HEARTBEAT_EVENT_E event);
static void PrmTrial_ResetPtpTask(void);
static void PrmTrial_StartPtpTask(void);

static uint8_t PrmTrial_HasControlAuthority(void)
{
    return ((ControlAuthority0x5000 == (uint16_t)PRM_TRIAL_AUTHORITY_CAN) ||
            (ControlAuthority0x5000 == (uint16_t)PRM_TRIAL_AUTHORITY_USB)) ? 1U : 0U;
}

static uint8_t PrmTrial_IsSupportedMode(void)
{
    return ((TrialMode0x5100 == (uint16_t)PRM_TRIAL_MODE_JOG) ||
            (TrialMode0x5100 == (uint16_t)PRM_TRIAL_MODE_PTP)) ? 1U : 0U;
}

static uint8_t PrmTrial_ParametersReady(void)
{
    if (TrialMode0x5100 == (uint16_t)PRM_TRIAL_MODE_JOG)
    {
        /* 这些值同时是换算除数或速度限幅，必须在请求使能前有效。 */
        return ((TrialJogMaxSpeed0x5108 > 0U) &&
                (TrialJogAccelerationTime0x5106 > 0U) &&
                (TrialJogDecelerationTime0x5107 > 0U)) ? 1U : 0U;
    }

    /* PP 底层接口要求速度、加速度和减速度均非零。 */
    return ((TrialPtpSpeed0x5109 > 0U) &&
            (TrialPtpAccelerationTime0x510A > 0U) &&
            (TrialPtpDecelerationTime0x510B > 0U) &&
            (TrialPtpTaskType0x5110 <= 1U)) ? 1U : 0U;
}

static uint8_t PrmTrial_IsMotorEnabled(void)
{
    /* 沿用历史的底层判据；接CiA402时还需加入轴使能和抱闸运动许可。 */
    return ((Motor0_stcRunPar.u8Status == MOTOR_RUNNING) &&
            (Motor0_stcRunPar.u8ControlDoingFlag != 0U) &&
            (Motor0_stcRunPar.u32ErrorType == 0U)) ? 1U : 0U;
}

static uint8_t PrmTrial_IsStopped(void)
{
    int32_t speedRpm = Motor0_stcRunPar.i32SpdRpmLpf;
    uint32_t absoluteSpeed = (speedRpm < 0) ? (uint32_t)(-(int64_t)speedRpm) :
                                             (uint32_t)speedRpm;
    return (absoluteSpeed <= (uint32_t)TrialVelocityWindow0x5113) ? 1U : 0U;
}

static uint16_t PrmTrial_LimitJogSpeed(void)
{
    uint16_t speed = TrialJogTargetSpeed0x5105;
    if (speed > TrialJogMaxSpeed0x5108)
    {
        speed = TrialJogMaxSpeed0x5108;
    }
    return speed;
}

/* 协议为斜坡时间(ms)，底层 PV 接口为 rpm/s。 */
static int32_t PrmTrial_RampTimeToRpmPerSecond(uint16_t timeMs)
{
    uint32_t referenceSpeed = (uint32_t)TrialJogMaxSpeed0x5108;
    uint32_t ramp;

    if (referenceSpeed == 0U)
    {
        referenceSpeed = (uint32_t)PrmTrial_LimitJogSpeed();
    }
    if (timeMs == 0U)
    {
        timeMs = 1U;
    }
    ramp = (referenceSpeed * 1000U) / (uint32_t)timeMs;
    return (ramp == 0U) ? 1 : (int32_t)ramp;
}

static void PrmTrial_SetPvTarget(int32_t targetSpeedRpm)
{
    int32_t acceleration = PrmTrial_RampTimeToRpmPerSecond(
        TrialJogAccelerationTime0x5106);
    int32_t deceleration = PrmTrial_RampTimeToRpmPerSecond(
        TrialJogDecelerationTime0x5107);
    Motor_SetPvTarget(targetSpeedRpm, acceleration, deceleration);
}

static void PrmTrial_UpdateFeedback(void)
{
    TrialActualEnable0x5115 = (uint16_t)PrmTrial_IsMotorEnabled();
    TrialStatus0x5114 = (uint16_t)s_trialCtrlState;
}

static void PrmTrial_StartDisable(void)
{
    /* DISABLE：持续调用到底层确认MOTOR_STOP；控制权丢失由统一入口处理。 */
    s_trialDisablePending = 1U;
    (void)PrmTrial_HeartbeatStateMachine1ms(PRM_TRIAL_HEARTBEAT_EVENT_RESET);
    s_trialRunningDirection = (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
    TrialJogDirection0x5102 = (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
    PrmTrial_ResetPtpTask();
    s_trialCtrlState = PRM_TRIAL_STATUS_STOPPING;
}

static void PrmTrial_StopKeepEnabled(void)
{
    /* 目标置零只减速停车，不调用 Motor_CommandStop，PWM 保持使能。 */
    s_trialDisablePending = 0U;
    TrialJogDirection0x5102 = (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
    PrmTrial_ResetPtpTask();
    PrmTrial_SetPvTarget(0);
    s_trialCtrlState = PRM_TRIAL_STATUS_STOPPING;
}

PRM_ACCESS_STATUS PrmTrial_CheckWrite(uint16_t Index, const void *Value, uint16_t Length)
{
    uint16_t raw;
    if (Value == NULL) return PRM_ACCESS_ARGUMENT;
    if (Index >= 0x5105U && Index <= 0x5113U && Index != 0x5110U)
        return PRM_ACCESS_OK; /* 单项类型、长度和范围已由PrmAccess检查。 */
    if (Index != 0x5100U && Index != 0x5101U && Index != 0x5102U &&
        Index != 0x5103U && Index != 0x5110U)
        return PRM_ACCESS_UNSUPPORTED;
    if (Length != sizeof(raw)) return PRM_ACCESS_LENGTH;
    memcpy(&raw, Value, sizeof(raw));
    switch (Index)
    {
    case 0x5100:
        return raw <= PRM_TRIAL_MODE_PTP ? PRM_ACCESS_OK : PRM_ACCESS_RANGE;
    case 0x5110:
        return raw <= 1U ? PRM_ACCESS_OK : PRM_ACCESS_RANGE;
    case 0x5101:
        if (raw > PRM_TRIAL_COMMAND_STOP) return PRM_ACCESS_RANGE;
        if (raw == PRM_TRIAL_COMMAND_ENABLE || raw == PRM_TRIAL_COMMAND_START)
            return PRM_ACCESS_UNSUPPORTED;
        return PRM_ACCESS_OK;
    case 0x5102:
        if ((int16_t)raw < -1 || (int16_t)raw > 1) return PRM_ACCESS_RANGE;
        return raw == 0U ? PRM_ACCESS_OK : PRM_ACCESS_UNSUPPORTED;
    default: /* 0x5103：每次成功写入都通知心跳，不比较数值。 */
        return PRM_ACCESS_OK;
    }
}

void PrmTrial_ControlCommand(void)
{
    PRM_TRIAL_COMMAND_E command = (PRM_TRIAL_COMMAND_E)TrialControlCommand0x5101;

    if (command == PRM_TRIAL_COMMAND_NONE)
    {
        return;
    }

    /* 周期入口也检查，防止直接改RAM绕过尚未接入的运动功能限制。 */
    if (PrmTrial_CheckWrite(0x5101U, &TrialControlCommand0x5101,
                            sizeof(TrialControlCommand0x5101)) != PRM_ACCESS_OK)
    {
        TrialError0x5118 = command == PRM_TRIAL_COMMAND_ENABLE || command == PRM_TRIAL_COMMAND_START ?
            PRM_TRIAL_ERROR_NOT_IMPLEMENTED : PRM_TRIAL_ERROR_COMMAND_INVALID;
        TrialControlCommand0x5101 = PRM_TRIAL_COMMAND_NONE;
        return;
    }

    switch (command)
    {
    case PRM_TRIAL_COMMAND_APPLY:
        /* 可选的整组参数检查；ENABLE也会检查，不要求先写APPLY。 */
        if (PrmTrial_ParametersReady() != 0U)
        {
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_NONE;
        }
        else
        {
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_PARAMETER;
        }
        break;

    case PRM_TRIAL_COMMAND_ENABLE:
        if (PrmTrial_ParametersReady() == 0U)
        {
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_PARAMETER;
        }
        else if (Motor0_stcRunPar.u32ErrorType != 0U)
        {
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_MOTOR_FAULT;

            s_trialCtrlState = PRM_TRIAL_STATUS_FAULT;
        }
        else
        {
            /*
             * CiA402待接入①：这里保留历史的PV零速启动。
             * 后续应改为请求6040的6->7->15并等待实际状态，不在此直接置使能位。
             * 历史底层执行
             * MOTOR_STOP -> MOTOR_INIT -> Motor0_Start()；实际使能只能反馈，
             * 不能在此直接置 1。
             */
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_NONE;
            s_trialDisablePending = 0U;
            s_trialEnableElapsedMs = 0U;
            (void)PrmTrial_HeartbeatStateMachine1ms(
                PRM_TRIAL_HEARTBEAT_EVENT_RESET);
            PrmTrial_ResetPtpTask();
            PrmTrial_SetPvTarget(0);
            s_trialCtrlState = PRM_TRIAL_STATUS_ENABLING;
        }
        break;

    case PRM_TRIAL_COMMAND_DISABLE:
        PrmTrial_StartDisable();
        break;

    case PRM_TRIAL_COMMAND_START:
        if ((TrialMode0x5100 != (uint16_t)PRM_TRIAL_MODE_PTP) ||
            (PrmTrial_IsMotorEnabled() == 0U) ||
            (PrmTrial_ParametersReady() == 0U))
        {
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_COMMAND_INVALID;
        }
        else
        {
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_NONE;
            PrmTrial_StartPtpTask();
        }
        break;

    case PRM_TRIAL_COMMAND_STOP:
        if (PrmTrial_IsMotorEnabled() != 0U)
        {
            PrmTrial_StopKeepEnabled();
        }
        else
        {
            s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_ENABLE;
        }
        break;

    default:
        TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_COMMAND_INVALID;
        break;
    }

    /* 命令是事件；否则保持 ENABLE=2 会每毫秒把点动目标覆盖为 0。 */

    TrialControlCommand0x5101 = (uint16_t)PRM_TRIAL_COMMAND_NONE;
}

static void PrmTrial_ResetPtpTask(void)
{
    s_trialPtp.active = 0U;
    s_trialPtp.returnToP1 = 0U;
    s_trialPtp.waitElapsedMs = 0U;
    TrialCurrentTarget0x5116 = 0U;
    TrialRemainingCycles0x5117 = 0U;
}

/* 协议为从 0 到 PTP 速度的斜坡时间(ms)，PP 接口为 rpm/s。 */
static uint32_t PrmTrial_PtpRampTimeToRpmPerSecond(uint16_t timeMs)
{
    uint32_t ramp;

    if (timeMs == 0U)
    {
        timeMs = 1U;
    }
    ramp = ((uint32_t)TrialPtpSpeed0x5109 * 1000U) / (uint32_t)timeMs;
    return (ramp == 0U) ? 1U : ramp;
}

static int32_t PrmTrial_GetPtpTargetPosition(void)
{
    return (TrialCurrentTarget0x5116 == 2U) ? TrialPositionTarget20x510E :
                                         TrialPositionTarget10x510D;
}

static void PrmTrial_StartPtpTask(void)
{
    /* 沿用历史方式：0x5111会覆盖共享的0x6067位置窗口。 */
    SubIndex0000x6067 = TrialPositionWindow0x5111;
    s_trialPtp.active = 1U;
    s_trialPtp.returnToP1 = 0U;
    s_trialPtp.waitElapsedMs = 0U;
    TrialCurrentTarget0x5116 = 1U;
    TrialRemainingCycles0x5117 = TrialCycleCount0x510F;
    s_trialCtrlState = PRM_TRIAL_STATUS_PTP_RUNNING;
}

/**
 * @brief 通知控制状态机已经成功收到一次 0x5103 写入事件。
 *
 * 由 参数协议层在 0x5103 写请求成功后调用。使用事件计数而不是比较参数值，
 * 因此上位机重复写入相同数值也能够刷新通信租期。
 * 本函数只记录事件，不执行超时判断或电机控制。
 */
void PrmTrial_NotifyHeartbeatWrite(void)
{
    /* 调用方还需核对实际通信来源；仅看0x5000不能识别报文来自USB还是CAN。 */
    if (PrmTrial_HasControlAuthority() != 0U)
    {
        ++s_trialHeartbeatWriteCount;
    }
}

/**
 * @brief 试运行心跳状态机，每 1 ms 或发生控制事件时调用。
 *
 * RESET 停止监控并清零计时；ENABLE_CONFIRMED 在真实使能成功后开始监控；
 * TICK 检查 0x5103 写入事件并累计租期。超时后状态锁存，立即把 PV 目标
 * 速度设为 0 并持续保持零速，重新收到 ENABLE 才解除锁存。
 *
 * @return 0U 表示未超时，1U 表示已进入并保持超时状态。
 */
static uint8_t PrmTrial_HeartbeatStateMachine1ms(
    PRM_TRIAL_HEARTBEAT_EVENT_E event)
{
    switch (event)
    {
    case PRM_TRIAL_HEARTBEAT_EVENT_RESET:
        s_trialHeartbeatState = PRM_TRIAL_HEARTBEAT_STOPPED;
        s_trialLastHeartbeatWriteCount = s_trialHeartbeatWriteCount;
        s_trialHeartbeatElapsedMs = 0U;
        return 0U;

    case PRM_TRIAL_HEARTBEAT_EVENT_ENABLE_CONFIRMED:
        s_trialHeartbeatState = PRM_TRIAL_HEARTBEAT_MONITORING;
        s_trialLastHeartbeatWriteCount = s_trialHeartbeatWriteCount;
        s_trialHeartbeatElapsedMs = 0U;
        return 0U;

    case PRM_TRIAL_HEARTBEAT_EVENT_TICK:
    default:
        break;
    }

    if (s_trialHeartbeatState == PRM_TRIAL_HEARTBEAT_MONITORING)
    {
        if (s_trialHeartbeatWriteCount != s_trialLastHeartbeatWriteCount)
        {
            s_trialLastHeartbeatWriteCount = s_trialHeartbeatWriteCount;
            s_trialHeartbeatElapsedMs = 0U;
        }
        else
        {
            if (s_trialHeartbeatElapsedMs < PRM_TRIAL_HEARTBEAT_TIMEOUT_MS)
            {
                ++s_trialHeartbeatElapsedMs;
            }
            if (s_trialHeartbeatElapsedMs >= PRM_TRIAL_HEARTBEAT_TIMEOUT_MS)
            {
                s_trialHeartbeatState = PRM_TRIAL_HEARTBEAT_TIMED_OUT;
                s_trialRunningDirection =
                    (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
                TrialJogDirection0x5102 =
                    (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
                TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_HEARTBEAT;
            }
        }
    }

    if (s_trialHeartbeatState == PRM_TRIAL_HEARTBEAT_TIMED_OUT)
    {
        /* 超时第一时间将 PV 目标速度设为 0，之后每周期继续保持零速。 */
        PrmTrial_ResetPtpTask();
        PrmTrial_SetPvTarget(0);
        s_trialCtrlState = PRM_TRIAL_STATUS_STOPPING;

        /* TODO：在此接入 试运行专用的抱闸关闭请求。 */
        /* TODO：确认零速/抱闸闭合后，在此接入真实伺服失能请求。 */
        return 1U;
    }

    return 0U;
}

static void PrmTrial_RunJog(void)
{
    int32_t targetSpeed;

    if (TrialJogDirection0x5102 == (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP)
    {
        PrmTrial_SetPvTarget(0);
        if (PrmTrial_IsStopped() != 0U)
        {
            s_trialRunningDirection = (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
            s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_MOTION;
        }
        else
        {
            s_trialCtrlState = PRM_TRIAL_STATUS_STOPPING;
        }
        return;
    }

    /* 正反转切换先降到零速，停稳后的下一周期再按新方向启动。 */
    if ((s_trialRunningDirection != (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP) &&
        (s_trialRunningDirection != TrialJogDirection0x5102))
    {
        PrmTrial_SetPvTarget(0);
        s_trialCtrlState = PRM_TRIAL_STATUS_STOPPING;
        if (PrmTrial_IsStopped() != 0U)
        {
            s_trialRunningDirection = (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
        }
        return;
    }

    targetSpeed = (int32_t)PrmTrial_LimitJogSpeed();
    if (TrialJogDirection0x5102 == (int16_t)PRM_TRIAL_JOG_DIRECTION_REVERSE)
    {
        targetSpeed = -targetSpeed;
    }
    else if (TrialJogDirection0x5102 != (int16_t)PRM_TRIAL_JOG_DIRECTION_FORWARD)
    {
        TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_DIRECTION;
        TrialJogDirection0x5102 = (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
        PrmTrial_SetPvTarget(0);
        s_trialCtrlState = PRM_TRIAL_STATUS_STOPPING;
        return;
    }

    PrmTrial_SetPvTarget(targetSpeed);
    s_trialRunningDirection = TrialJogDirection0x5102;
    s_trialCtrlState = PRM_TRIAL_STATUS_JOG_RUNNING;
}

static void PrmTrial_RunPtp(void)
{
    uint32_t acceleration;
    uint32_t deceleration;

    if (s_trialPtp.active == 0U)
    {
        s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_MOTION;
        return;
    }

    acceleration = PrmTrial_PtpRampTimeToRpmPerSecond(
        TrialPtpAccelerationTime0x510A);
    deceleration = PrmTrial_PtpRampTimeToRpmPerSecond(
        TrialPtpDecelerationTime0x510B);

    /* 0x5111 是实时参数，运行期间的改写也同步到 CiA402 0x6067。 */
    SubIndex0000x6067 = TrialPositionWindow0x5111;

    /* CiA402待接入②：保留历史PP直接调用，每1ms推进一次。
     * 当前P1/P2是用户坐标，历史接口接收原始编码器坐标；接入时需统一零点换算。
     * 0x5112稳定时间和0x5113速度窗口的联合到位检查也在此补齐。
     */
    Motor_SetPpTarget1(PrmTrial_GetPtpTargetPosition(),
                       (uint32_t)TrialPtpSpeed0x5109,
                       acceleration,
                       deceleration);
    s_trialCtrlState = PRM_TRIAL_STATUS_PTP_RUNNING;

    if (Motor_PpTargetReached1() == 0U)
    {
        s_trialPtp.waitElapsedMs = 0U;
        return;
    }

    if ((TrialInPositionWaitTime0x510C != 0U) &&
        (++s_trialPtp.waitElapsedMs < TrialInPositionWaitTime0x510C))
    {
        return;
    }
    s_trialPtp.waitElapsedMs = 0U;

    if (TrialPtpTaskType0x5110 == 0U)
    {
        /* 单点任务到达 P1 后结束，伺服保持位置使能。 */
        PrmTrial_ResetPtpTask();
        s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_MOTION;
        return;
    }

    if (TrialCurrentTarget0x5116 == 2U)
    {
        /* P2 到位后返回 P1；返回 P1 才算完成一整个往返循环。 */
        TrialCurrentTarget0x5116 = 1U;
        s_trialPtp.returnToP1 = 1U;
        return;
    }

    if (s_trialPtp.returnToP1 == 0U)
    {
        /* START 后先确认 P1，再开始第一次 P1 -> P2 -> P1。 */
        TrialCurrentTarget0x5116 = 2U;
        return;
    }

    s_trialPtp.returnToP1 = 0U;
    if (TrialCycleCount0x510F != 0U)
    {
        if (TrialRemainingCycles0x5117 > 0U)
        {
            --TrialRemainingCycles0x5117;
        }
        if (TrialRemainingCycles0x5117 == 0U)
        {
            PrmTrial_ResetPtpTask();
            s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_MOTION;
            return;
        }
    }

    /* 有限循环尚未完成，或 CycleCount=0 的无限循环：再次前往 P2。 */
    TrialCurrentTarget0x5116 = 2U;
}

void PrmTrial_Initialize(void)
{
    /* 普通配置保留字典值；命令、方向和会话不从上次运行中恢复。 */
    s_trialCtrlState = PRM_TRIAL_STATUS_INIT;
    s_trialEnableElapsedMs = 0U;
    s_trialDisablePending = 0U;
    s_trialRunningDirection = PRM_TRIAL_JOG_DIRECTION_STOP;
    s_trialHeartbeatWriteCount = 0U;
    (void)PrmTrial_HeartbeatStateMachine1ms(PRM_TRIAL_HEARTBEAT_EVENT_RESET);
    PrmTrial_ResetPtpTask();
    TrialMode0x5100 = PRM_TRIAL_MODE_NONE;
    TrialControlCommand0x5101 = PRM_TRIAL_COMMAND_NONE;
    TrialJogDirection0x5102 = PRM_TRIAL_JOG_DIRECTION_STOP;
    TrialHeartbeat0x5103 = 0U;
    TrialError0x5118 = PRM_TRIAL_ERROR_NONE;
    PrmTrial_UpdateFeedback();
}

void PrmTrial_ControlTask1ms(void)
{
    PrmTrial_UpdateFeedback();

    if (PrmTrial_HasControlAuthority() == 0U)
    {
        /* 没有试运行控制权时，只清理本任务，不向电机发送停机命令。
         * 控制权切换后的停机仍由CiA402_HandleControlAuthorityChange负责。
         */
        s_trialDisablePending = 0U;
        s_trialEnableElapsedMs = 0U;
        s_trialRunningDirection = (int16_t)PRM_TRIAL_JOG_DIRECTION_STOP;
        (void)PrmTrial_HeartbeatStateMachine1ms(PRM_TRIAL_HEARTBEAT_EVENT_RESET);
        PrmTrial_ResetPtpTask();
        TrialJogDirection0x5102 = 0;
        TrialControlCommand0x5101 = 0U;
        s_trialCtrlState = PRM_TRIAL_STATUS_INIT;
        PrmTrial_UpdateFeedback();
        return;
    }

    if (Motor0_stcRunPar.u32ErrorType != 0U)
    {
        TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_MOTOR_FAULT;
        PrmTrial_StartDisable();
        (void)Motor_CommandStop();
        s_trialCtrlState = PRM_TRIAL_STATUS_FAULT;
        PrmTrial_UpdateFeedback();
        return;
    }

    if (PrmTrial_IsSupportedMode() == 0U)
    {
        /* 模式0是待机；不把它解释成底层停机命令。 */
        s_trialDisablePending = 0U;
        s_trialEnableElapsedMs = 0U;
        (void)PrmTrial_HeartbeatStateMachine1ms(PRM_TRIAL_HEARTBEAT_EVENT_RESET);
        PrmTrial_ResetPtpTask();
        TrialJogDirection0x5102 = 0;
        TrialControlCommand0x5101 = 0U;
        s_trialCtrlState = PRM_TRIAL_STATUS_INIT;
        PrmTrial_UpdateFeedback();
        return;
    }

    if (s_trialCtrlState == PRM_TRIAL_STATUS_INIT)
    {
        TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_NONE;
        s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_PARAM;
    }
    if (s_trialCtrlState == PRM_TRIAL_STATUS_WAIT_PARAM)
    {
        if (PrmTrial_ParametersReady() == 0U)
        {
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_PARAMETER;
            PrmTrial_UpdateFeedback();
            return;
        }
        TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_NONE;
        s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_ENABLE;
    }
    PrmTrial_ControlCommand();

    if (s_trialDisablePending != 0U)
    {
        /* CiA402待接入③：此处换成受控停止、抱闸交接、6040失能及实际完成确认。 */
        if (Motor_CommandStop() != 0U)
        {
            s_trialDisablePending = 0U;
            s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_ENABLE;
        }
        PrmTrial_UpdateFeedback();
        return;
    }

    if (s_trialCtrlState == PRM_TRIAL_STATUS_ENABLING)
    {
        if (PrmTrial_IsMotorEnabled() != 0U)
        {
            s_trialEnableElapsedMs = 0U;
            /* 真实使能成立后，通知心跳状态机开始监视 0x5103 写事件。 */
            (void)PrmTrial_HeartbeatStateMachine1ms(
                PRM_TRIAL_HEARTBEAT_EVENT_ENABLE_CONFIRMED);
            s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_MOTION;
        }
        else if (++s_trialEnableElapsedMs >= PRM_TRIAL_ENABLE_TIMEOUT_MS)
        {
            TrialError0x5118 = (uint16_t)PRM_TRIAL_ERROR_ENABLE_TIMEOUT;

            PrmTrial_StartDisable();
        }
        PrmTrial_UpdateFeedback();
        return;
    }

    if (PrmTrial_HeartbeatStateMachine1ms(
            PRM_TRIAL_HEARTBEAT_EVENT_TICK) != 0U)
    {
        PrmTrial_UpdateFeedback();
        return;
    }

    if ((s_trialCtrlState == PRM_TRIAL_STATUS_WAIT_MOTION) ||
        (s_trialCtrlState == PRM_TRIAL_STATUS_JOG_RUNNING) ||
        (s_trialCtrlState == PRM_TRIAL_STATUS_PTP_RUNNING) ||
        (s_trialCtrlState == PRM_TRIAL_STATUS_STOPPING))
    {
        if (PrmTrial_IsMotorEnabled() != 0U)
        {
            if (TrialMode0x5100 == (uint16_t)PRM_TRIAL_MODE_JOG)
            {
                PrmTrial_RunJog();
            }
            else if (TrialMode0x5100 == (uint16_t)PRM_TRIAL_MODE_PTP)
            {
                PrmTrial_RunPtp();
            }
        }
        else
        {
            s_trialCtrlState = PRM_TRIAL_STATUS_WAIT_ENABLE;
        }
    }

    PrmTrial_UpdateFeedback();
}
