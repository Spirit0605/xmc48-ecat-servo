#include "DAVE.h"
#include "h03_user/rc_can_ctrl.h"

volatile uint16_t rcCanT0Mode = (uint16_t)RC_CAN_T0_MODE_NONE;
/* T0-01 控制命令：0/1=NOP，2=ENABLE，3=DISABLE，4=START，5=STOP。 */
volatile uint16_t rcCanT0ControlCommand =
    (uint16_t)RC_CAN_CTRL_COMMAND_NOP_0;
volatile int16_t rcCanT0JogDirection =
    (int16_t)RC_CAN_JOG_DIRECTION_STOP;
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
volatile uint16_t rcCanT0Status = 0U;
volatile uint16_t rcCanT0ActualEnable = 0U;
volatile uint16_t rcCanT0CurrentTarget = 0U;
volatile uint16_t rcCanT0RemainingCycles = 0U;
volatile uint16_t rcCanT0Error = 0U;
volatile uint16_t rcCanT0ProcessedCommandSequence = 0U;
volatile uint16_t rcCanT0CommandResult = 0U;
volatile uint32_t rcCanT0AppliedConfigVersion = 0U;
volatile uint16_t rcCanT0LastCommand = 0U;

/* A2-00：1 表示 CAN 拥有控制权；由功能码参数模块定义。 */
extern volatile uint16_t fc_controlAuthority;
/* A2-02：CAN 控制心跳超时时间，单位 ms；由功能码参数模块定义。 */
extern volatile uint16_t fc_canControlTimeoutMs;

typedef enum
{
    RC_CAN_CTRL_INIT = 0,
    RC_CAN_CTRL_WAIT_PARAM,
    RC_CAN_CTRL_WAIT_ENABLE,
    RC_CAN_CTRL_ENABLING,
    RC_CAN_CTRL_WAIT_MOTION,
    RC_CAN_CTRL_JOG_RUNNING,
    RC_CAN_CTRL_PTP_RUNNING,
    RC_CAN_CTRL_STOP,
    RC_CAN_CTRL_FAULT
} RC_CAN_CTRL_STATE_E;

static RC_CAN_CTRL_STATE_E s_rcCanCtrlState = RC_CAN_CTRL_INIT;
static uint16_t s_rcCanLastHeartbeat = 0U;
static uint16_t s_rcCanHeartbeatElapsedMs = 0U;

static uint8_t RC_CAN_HasControlAuthority(void)
{
    return (fc_controlAuthority == 1U) ? 1U : 0U;
}

static uint8_t RC_CAN_IsSupportedMode(void)
{
    return ((rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_JOG) ||
            (rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_PTP)) ? 1U : 0U;
}

static uint8_t RC_CAN_ControlWasActive(void)
{
    return ((s_rcCanCtrlState == RC_CAN_CTRL_ENABLING) ||
            (s_rcCanCtrlState == RC_CAN_CTRL_WAIT_MOTION) ||
            (s_rcCanCtrlState == RC_CAN_CTRL_JOG_RUNNING) ||
            (s_rcCanCtrlState == RC_CAN_CTRL_PTP_RUNNING)) ? 1U : 0U;
}

static uint8_t RC_CAN_HasFault(void)
{
    /* 正式接入时应改为读取实际电机故障状态，并同步更新 rcCanT0Error。 */
    return (rcCanT0Error != 0U) ? 1U : 0U;
}

static uint8_t RC_CAN_HeartbeatTimedOut(void)
{
    if (rcCanT0Heartbeat != s_rcCanLastHeartbeat)
    {
        s_rcCanLastHeartbeat = rcCanT0Heartbeat;
        s_rcCanHeartbeatElapsedMs = 0U;
        return 0U;
    }

    if (s_rcCanHeartbeatElapsedMs < fc_canControlTimeoutMs)
    {
        ++s_rcCanHeartbeatElapsedMs;
    }

    return (s_rcCanHeartbeatElapsedMs >= fc_canControlTimeoutMs) ? 1U : 0U;
}

static uint8_t RC_CAN_DisableOrStopRequested(void)
{
    return ((rcCanT0ControlCommand ==
             (uint16_t)RC_CAN_CTRL_COMMAND_DISABLE) ||
            (rcCanT0ControlCommand ==
             (uint16_t)RC_CAN_CTRL_COMMAND_STOP)) ? 1U : 0U;
}

static void RC_CAN_RequestStop(void)
{
    /*
     * 实际电机控制：请求当前运动按设定减速度停止。
     * STOP 命令停稳后保持使能；控制权丢失、模式退出、故障或 DISABLE
     * 还应在停稳后继续执行关闭伺服功率级的流程。
     */
}

static void RC_CAN_ResetRuntimeStatus(void)
{
    rcCanT0ActualEnable = 0U;
    rcCanT0CurrentTarget = 0U;
    rcCanT0RemainingCycles = 0U;
    s_rcCanHeartbeatElapsedMs = 0U;
    s_rcCanLastHeartbeat = rcCanT0Heartbeat;
}

/*
 * T0-01 控制命令分派模板。
 *
 * 本函数可由 CAN 控制状态机周期调用，或在 T0-01 写入成功后调用。
 * 真正的电机控制接口尚未接入，下面仅用注释说明每条命令应执行的动作。
 */
void RC_CAN_ControlCommandTemplate(void)
{
    RC_CAN_CTRL_COMMAND_E command =
        (RC_CAN_CTRL_COMMAND_E)rcCanT0ControlCommand;

    rcCanT0LastCommand = (uint16_t)command;

    switch (command)
    {
    case RC_CAN_CTRL_COMMAND_NOP_0:
    case RC_CAN_CTRL_COMMAND_NOP_1:
        /* NOP：不改变伺服使能状态，也不启动或停止运动。 */
        break;

    case RC_CAN_CTRL_COMMAND_ENABLE:
        /*
         * ENABLE：向实际电机控制层提交伺服使能请求。
         * 示例：Motor_RequestEnable();
         * 注意：rcCanT0ActualEnable 应由真实功率级/电机状态反馈更新，
         * 不能在发出使能请求后直接置 1。
         */
        s_rcCanCtrlState = RC_CAN_CTRL_ENABLING;
        break;

    case RC_CAN_CTRL_COMMAND_DISABLE:
        /*
         * DISABLE：停止当前运动并关闭伺服功率级。
         * 示例：Motor_RequestDisable();
         * 停机及功率级关闭完成后，再由实际反馈将 rcCanT0ActualEnable 置 0。
         */
        RC_CAN_RequestStop();
        s_rcCanCtrlState = RC_CAN_CTRL_STOP;
        break;

    case RC_CAN_CTRL_COMMAND_START:
        /*
         * START：启动位置任务，仅供点到点模式使用。
         * 示例：RC_CAN_StartPtp();
         * 点动模式不处理本命令；点动由 rcCanT0JogDirection=-1/1 启动。
         */
        if (rcCanT0Mode == (uint16_t)RC_CAN_T0_MODE_PTP)
        {
            s_rcCanCtrlState = RC_CAN_CTRL_PTP_RUNNING;
        }
        break;

    case RC_CAN_CTRL_COMMAND_STOP:
        /*
         * STOP：按设定减速度停止当前运动，但保持伺服使能。
         * 示例：Motor_RequestMotionStopKeepEnabled();
         * 停稳后 rcCanT0ActualEnable 仍应保持为 1。
         */
        RC_CAN_RequestStop();
        s_rcCanCtrlState = RC_CAN_CTRL_STOP;
        break;

    default:
        /* 未定义命令：不执行电机动作，可在此记录“非法控制命令”结果。 */
        break;
    }
}

void RC_CAN_ControlTask1ms(void)
{
    /* CAN 无控制权或模式不是点动/点到点时，不执行 CAN 运动控制。 */
    if ((RC_CAN_HasControlAuthority() == 0U) ||
        (RC_CAN_IsSupportedMode() == 0U))
    {
        /* 如果 CAN 此前已经开始控制电机，必须先请求安全停机。 */
        if (RC_CAN_ControlWasActive() != 0U)
        {
            RC_CAN_RequestStop();
            s_rcCanCtrlState = RC_CAN_CTRL_STOP;
        }
        else if (s_rcCanCtrlState != RC_CAN_CTRL_STOP)
        {
            RC_CAN_ResetRuntimeStatus();
            s_rcCanCtrlState = RC_CAN_CTRL_INIT;
        }
        return;
    }

    /* 运行期间故障、心跳超时或失能/停止命令统一先进入 STOP。 */
    if (RC_CAN_HasFault() != 0U)
    {
        RC_CAN_RequestStop();
        s_rcCanCtrlState = RC_CAN_CTRL_FAULT;
        return;
    }

    if ((RC_CAN_HeartbeatTimedOut() != 0U) ||
        (RC_CAN_DisableOrStopRequested() != 0U))
    {
        RC_CAN_RequestStop();
        s_rcCanCtrlState = RC_CAN_CTRL_STOP;
        return;
    }

    /* 安全条件通过后，分派本周期的上位机控制命令。 */
    RC_CAN_ControlCommandTemplate();
}

/*
 * CAN 点动/点到点控制任务伪代码（仅描述设计流程，暂不参与编译）
 *
 * 建议由 1 ms 周期任务调用 RC_CAN_ControlTask1ms()。
 * CAN 控制权取值为 1；rcCanT0Mode：0=未选择，1=点动，2=点到点；
 * rcCanT0JogDirection：-1=反转，0=停止，1=正转。
 *
 * 一、所需状态
 * --------------------------------------------------------------------------
 * typedef enum
 * {
 *     RC_CAN_CTRL_INIT = 0,       // 初始化及控制条件检查
 *     RC_CAN_CTRL_WAIT_PARAM,     // 等待上位机完成运行参数设定
 *     RC_CAN_CTRL_WAIT_ENABLE,    // 等待上位机使能请求
 *     RC_CAN_CTRL_ENABLING,       // 已请求使能，等待真实使能成功
 *     RC_CAN_CTRL_WAIT_MOTION,    // 已使能，等待点动方向/点到点启动命令
 *     RC_CAN_CTRL_JOG_RUNNING,    // 点动运行
 *     RC_CAN_CTRL_PTP_RUNNING,    // 点到点运行
 *     RC_CAN_CTRL_STOP,           // 正在执行减速停机流程
 *     RC_CAN_CTRL_FAULT           // 故障状态
 * } RC_CAN_CTRL_STATE_E;
 *
 * static RC_CAN_CTRL_STATE_E s_rcCanCtrlState = RC_CAN_CTRL_INIT;
 *
 * 二、所需底层适配函数（函数名可在正式实现时按现有电机接口替换）
 * --------------------------------------------------------------------------
 * static bool RC_CAN_HasControlAuthority(void);
 *     // return (fc_controlAuthority == 1U);
 *
 * static bool RC_CAN_IsSupportedMode(void);
 *     // return (rcCanT0Mode == 1U || rcCanT0Mode == 2U);
 *
 * static bool RC_CAN_EnableRequested(void);
 *     // 判断是否收到 RC_CAN_CTRL_COMMAND_ENABLE，事件命令应只消费一次。
 *
 * static bool RC_CAN_DisableOrStopRequested(void);
 *     // 判断是否收到 RC_CAN_CTRL_COMMAND_DISABLE/STOP 或其他必须停机条件。
 *
 * static void RC_CAN_RequestEnable(void);
 *     // 向底层提交使能请求，不把“请求已提交”当作“使能已成功”。
 *
 * static bool RC_CAN_IsActuallyEnabled(void);
 *     // 根据真实功率级、电机状态及安全条件判断，并更新 rcCanT0ActualEnable。
 *
 * static void RC_CAN_StartJog(int16_t direction,
 *                             uint16_t targetSpeed,
 *                             uint16_t accelerationTime,
 *                             uint16_t decelerationTime);
 *     // direction 只允许 -1/1；目标速度限制在 rcCanT0JogMaxSpeed 和电机允许值内。
 *
 * static void RC_CAN_StartPtp(void);
 *     // 锁存点到点参数并启动 P1 或 P1/P2 往返状态机。
 *
 * static bool RC_CAN_PtpFinished(void);
 *     // 位置与速度连续满足窗口和稳定时间，并完成等待/循环后返回 true。
 *
 * static void RC_CAN_RequestStop(void);
 *     // 将目标速度置零，使用设定减速时间进入现有 STOP 流程。
 *
 * static bool RC_CAN_StopFinished(void);
 *     // 真实功率级关闭且电机状态为 STOP 时返回 true。
 *
 * static bool RC_CAN_HasFault(void);
 * static bool RC_CAN_HeartbeatTimedOut(void);
 * static void RC_CAN_ResetRuntimeStatus(void);
 * static void RC_CAN_UpdateFeedback(void);
 *
 * 三、1 ms 控制状态机
 * --------------------------------------------------------------------------
 * void RC_CAN_ControlTask1ms(void)
 * {
 *     RC_CAN_UpdateFeedback();
 *
 *     // CAN 无控制权或模式不是点动/点到点：不执行 CAN 控制任务。
 *     // 若此前已经由 CAN 启动电机，则必须先请求安全停机，停稳后再退出。
 *     if (!RC_CAN_HasControlAuthority() || !RC_CAN_IsSupportedMode())
 *     {
 *         if (s_rcCanCtrlState >= RC_CAN_CTRL_ENABLING &&
 *             s_rcCanCtrlState != RC_CAN_CTRL_STOP)
 *         {
 *             RC_CAN_RequestStop();
 *             s_rcCanCtrlState = RC_CAN_CTRL_STOP;
 *         }
 *         else if (s_rcCanCtrlState != RC_CAN_CTRL_STOP)
 *         {
 *             RC_CAN_ResetRuntimeStatus();
 *             s_rcCanCtrlState = RC_CAN_CTRL_INIT;
 *         }
 *         return;
 *     }
 *
 *     // 运行期间故障、通信超时或上位机失能/停止命令统一进入 STOP。
 *     if (RC_CAN_HasFault())
 *     {
 *         RC_CAN_RequestStop();
 *         s_rcCanCtrlState = RC_CAN_CTRL_FAULT;
 *     }
 *     else if (RC_CAN_HeartbeatTimedOut() || RC_CAN_DisableOrStopRequested())
 *     {
 *         RC_CAN_RequestStop();
 *         s_rcCanCtrlState = RC_CAN_CTRL_STOP;
 *     }
 *
 *     switch (s_rcCanCtrlState)
 *     {
 *     case RC_CAN_CTRL_INIT:
 *         RC_CAN_ResetRuntimeStatus();
 *         s_rcCanCtrlState = RC_CAN_CTRL_WAIT_PARAM;
 *         break;
 *
 *     case RC_CAN_CTRL_WAIT_PARAM:
 *         if (RC_CAN_RunParametersReady())
 *             s_rcCanCtrlState = RC_CAN_CTRL_WAIT_ENABLE;
 *         break;
 *
 *     case RC_CAN_CTRL_WAIT_ENABLE:
 *         if (!RC_CAN_RunParametersReady())
 *             s_rcCanCtrlState = RC_CAN_CTRL_WAIT_PARAM;
 *         else if (RC_CAN_EnableRequested())
 *         {
 *             RC_CAN_RequestEnable();
 *             s_rcCanCtrlState = RC_CAN_CTRL_ENABLING;
 *         }
 *         break;
 *
 *     case RC_CAN_CTRL_ENABLING:
 *         if (RC_CAN_IsActuallyEnabled())
 *             s_rcCanCtrlState = RC_CAN_CTRL_WAIT_MOTION;
 *         break;
 *
 *     case RC_CAN_CTRL_WAIT_MOTION:
 *         if (rcCanT0Mode == 1U)
 *         {
 *             if (rcCanT0JogDirection == 1 || rcCanT0JogDirection == -1)
 *             {
 *                 RC_CAN_StartJog(rcCanT0JogDirection,
 *                                 rcCanT0JogTargetSpeed,
 *                                 rcCanT0JogAccelerationTime,
 *                                 rcCanT0JogDecelerationTime);
 *                 s_rcCanCtrlState = RC_CAN_CTRL_JOG_RUNNING;
 *             }
 *         }
 *         else if (rcCanT0Mode == 2U && RC_CAN_PtpStartRequested())
 *         {
 *             // RC_CAN_PtpStartRequested() 仅识别 RC_CAN_CTRL_COMMAND_START；
 *             // 点动模式不使用 START 命令。
 *             RC_CAN_StartPtp();
 *             s_rcCanCtrlState = RC_CAN_CTRL_PTP_RUNNING;
 *         }
 *         break;
 *
 *     case RC_CAN_CTRL_JOG_RUNNING:
 *         if (rcCanT0JogDirection == 0)
 *         {
 *             RC_CAN_RequestStop();
 *             s_rcCanCtrlState = RC_CAN_CTRL_STOP;
 *         }
 *         else if (rcCanT0JogDirection == 1 || rcCanT0JogDirection == -1)
 *         {
 *             // 同方向允许实时更新速度；方向改变时先 STOP，停稳后再反向启动。
 *             if (rcCanT0JogDirection != RC_CAN_GetRunningJogDirection())
 *             {
 *                 RC_CAN_RequestStop();
 *                 s_rcCanCtrlState = RC_CAN_CTRL_STOP;
 *             }
 *             else
 *             {
 *                 RC_CAN_UpdateJogTarget(rcCanT0JogTargetSpeed);
 *             }
 *         }
 *         break;
 *
 *     case RC_CAN_CTRL_PTP_RUNNING:
 *         if (RC_CAN_PtpFinished())
 *         {
 *             RC_CAN_RequestStop();
 *             s_rcCanCtrlState = RC_CAN_CTRL_STOP;
 *         }
 *         break;
 *
 *     case RC_CAN_CTRL_STOP:
 *         if (RC_CAN_StopFinished())
 *         {
 *             rcCanT0ActualEnable = 0U;
 *             // 点动停止后不自动按残留方向重启；上位机需重新置方向/下发启动事件。
 *             rcCanT0JogDirection = 0;
 *             s_rcCanCtrlState = RC_CAN_CTRL_WAIT_ENABLE;
 *         }
 *         break;
 *
 *     case RC_CAN_CTRL_FAULT:
 *         // 保持停止；收到故障复位命令且故障清除后回到初始化状态。
 *         if (RC_CAN_FaultResetRequested() && !RC_CAN_HasFault())
 *             s_rcCanCtrlState = RC_CAN_CTRL_INIT;
 *         break;
 *
 *     default:
 *         RC_CAN_RequestStop();
 *         s_rcCanCtrlState = RC_CAN_CTRL_STOP;
 *         break;
 *     }
 * }
 *
 * 四、主流程摘要
 * --------------------------------------------------------------------------
 * INIT
 *   -> 检查 CAN 控制权
 *   -> 检查模式为点动或点到点（其他模式跳过 CAN 控制任务）
 *   -> 等待运行参数完成
 *   -> 等待使能请求
 *   -> 请求使能并确认真实使能成功
 *   -> 点动：等待方向 -1/1 后运行，方向 0 时进入 STOP
 *   -> 点到点：收到启动事件后执行目标/循环，到位完成后进入 STOP
 *   -> STOP：等待底层停机完成，再返回等待使能
 *
 * 任意运行阶段发生控制权丢失、模式退出、失能/停止命令、心跳超时或故障，
 * 均不得直接清状态退出，必须先进入 STOP；反向命令同样先停稳再反向启动。
 */
