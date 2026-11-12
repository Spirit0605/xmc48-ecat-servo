/* 抱闸管理：请求仲裁、开关闸时序和位置保持。 */
#include "h02_app\BrakeControl.h"
#include "SSC/Src/cia402appl.h"
#include "h03_user\hardware_config.h"
#include "h03_user\chip_init.h"
#include "h02_app\motor_SetRunMode.h"
#include "h02_app\motor_ctrl.h"
#include "h02_app\angle_sensor.h"
#include "h02_app\position_set.h"

#define BRAKE_MAGNETIZE_TIME_MS       50U  // 开闸前位置保持时间
#define BRAKE_RELEASE_DELAY_MS       100U // 机械松闸等待时间
#define BRAKE_ENGAGE_HOLD_TIME_MS    150U  // 落闸后的电机位置保持时间
#define BRAKE_STOP_DIAG_TIME_MS      500U  // 停车诊断计时，不用于强制落闸
#define BRAKE_LOW_SPEED_CONFIRM_MS    50U  // 连续低速确认时间
#define BRAKE_ENGAGE_SPEED_RPM        30   // 正常落闸的电机轴转速阈值

typedef enum
{
  MOTOR_BRAKE_ENGAGED = 0,  // 已锁紧
  MOTOR_BRAKE_MAGNETIZING,  // 开闸前准备
  MOTOR_BRAKE_RELEASING,    // 等待松闸完成
  MOTOR_BRAKE_RELEASED,     // 已松闸
  MOTOR_BRAKE_STOPPING,     // 减速并确认低速
  MOTOR_BRAKE_ENGAGING      // 落闸期间保持位置
} MOTOR_BRAKE_STATE_ENUM;

static MOTOR_BRAKE_STATE_ENUM Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
volatile uint8_t Motor0_u8EthercatBrakeControl = 1U;
#if (BK_HARDWRAD_ENABLE == 1U)
static uint16_t Motor0_u16BrakeTimerMs = 0;       // 抱闸阶段倒计时，单位ms；
static uint16_t Motor0_u16BrakeLowSpeedMs = 0;   // 连续低速确认时间，单位ms；
static int32_t Motor0_i32BrakeHoldPosition = 0;  // 开闸前或正常落闸前锁存的当前位置
static uint8_t Motor0_u8BrakeCalibrationCycle = 0U; // 本轮开关闸是否用于校准：1=校准，跳过位置保持；0=正常开关闸
static uint8_t Motor0_u8EthercatBrakeActive = 0; // EtherCAT抱闸请求通道是否接管：1=采用EtherCAT请求，0=采用校准或本地调试请求
static uint8_t Motor0_u8EthercatBrakeRelease = 0; // EtherCAT抱闸释放请求：1=请求松闸，0=请求锁闸；表示请求，不代表机械闸实际状态
#endif

#if (BK_HARDWRAD_ENABLE == 1U)

// g_stBk.Mode = 2	抱闸输出由 g_stBk.Release 决定
// g_stBk.Mode = 1  抱闸输出由 原来的校准、通信请求或 BrakeControl0x2013 / g_u8BkCtrl 决定
volatile BkCtrl_t g_stBk = { AUTO_1, LOCK_0 };


//失电抱闸型（断电抱紧、通电释放）

/* 控制抱闸IO抱紧。*/
static inline void Motor_BrakeIoEngage(void)
{
    DIGITAL_IO_SetOutputLow(&BK_IO);
}

/* 控制抱闸IO释放。*/
static inline void Motor_BrakeIoRelease(void)
{
    DIGITAL_IO_SetOutputHigh(&BK_IO);
}



/* 立即让出自动保持，避免Watch改模式后、1ms任务应用前被FOC接管。 */
static uint8_t Motor_BrakeIsManualControl(void)
{
  return ((g_stBk.Mode == MANUAL_2) &&
          (Motor0_stcRunPar.u32ErrorType == ERROR_NONE)) ? 1U : 0U;
}

/* 判断本阶段是否需要接管位置保持，校准和故障除外。 */
static uint8_t Motor_BrakeOwnsPositionHold(void)
{
  return (Motor_BrakeIsManualControl() == 0U &&
          Motor0_u8BrakeCalibrationCycle == 0U &&
          Set_RunMode != ZERO_ALIGN_MODE &&
          Motor0_stcRunPar.u32ErrorType == ERROR_NONE &&
          (Motor0_eBrakeState == MOTOR_BRAKE_MAGNETIZING ||
           Motor0_eBrakeState == MOTOR_BRAKE_RELEASING ||
           Motor0_eBrakeState == MOTOR_BRAKE_ENGAGING)) ? 1U : 0U;
}

/* 从当前转速和承载电流接管，开始正常停车。 */
static void Motor_BrakeStartStopping(void)
{
  int32_t speed_hz_q8;
  int32_t iq_hold_q8;

  Motor0_u16BrakeTimerMs = BRAKE_STOP_DIAG_TIME_MS;
  Motor0_u16BrakeLowSpeedMs = 0U;

  if (Motor0_stcRunPar.u32ErrorType == ERROR_NONE)
  {
    /* 从实际转速和当前Iq无扰接管，避免竖直负载在切换瞬间失去支撑。 */
    speed_hz_q8 = Motor0_stcRunPar.i32Q8_EstimWmHzf;
    iq_hold_q8 = Motor0_stcIdqRef.i32Q8_Xq;
    Motor0_ResetSpeedPidState();
    Motor0_stcPidQ15_SpdReg.i32_Out = iq_hold_q8;
    Motor0_stcPidQ15_SpdReg.i32_OutPre = iq_hold_q8;
    Motor0_stcRunPar.i32CmdSpdRpm = 0;
    Motor0_stcRunPar.u32CmdSpdRpm = 0U;
    Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
    Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = speed_hz_q8;
    Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = speed_hz_q8 * 16384;
    Motor0_stcRunPar.i32TargetSpdRpm = (speed_hz_q8 * 60) >> 8;
    Motor_SetPvTarget(0, 0U, 0U); /* 抱闸减速明确使用默认斜坡。 */
  }
  else
  {
    Motor_CommandStop();
  }

  Motor0_eBrakeState = MOTOR_BRAKE_STOPPING;
}

#endif

void Motor_BrakeSetEthercatRequest(uint8_t active, uint8_t release)
{
#if (BK_HARDWRAD_ENABLE == 1U)
  Motor0_u8EthercatBrakeActive = (active != 0U) ? 1U : 0U;
  Motor0_u8EthercatBrakeRelease = (release != 0U) ? 1U : 0U;
  if (active == 0U)
    Motor0_u8EthercatBrakeControl = 1U; /* 交出控制权后不残留EtherCAT手动请求。 */
#else
  (void)active;
  (void)release;
#endif
}

uint8_t Motor_BrakeIsReleased(void)
{
#if (BK_HARDWRAD_ENABLE == 1U)
  return (Motor0_eBrakeState == MOTOR_BRAKE_RELEASED) ? 1U : 0U;
#else
  return 1U;
#endif
}

uint8_t Motor_BrakeIsEngaged(void)
{
#if (BK_HARDWRAD_ENABLE == 1U)
  return (Motor0_eBrakeState == MOTOR_BRAKE_ENGAGED) ? 1U : 0U;
#else
  /* 无抱闸硬件时，合闸等待条件视为已满足，避免停用流程永久卡住。 */
  (void)Motor0_eBrakeState;
  return 1U;
#endif
}

uint8_t Motor_BrakeIsMotionAllowed(void)
{
#if (BK_HARDWRAD_ENABLE == 1U)
  /* 手动输出不通过抱闸运动联锁暂停目标或切换电机控制模式。 */
  if (Motor_BrakeIsManualControl() != 0U)
    return 1U;
#endif
  return Motor_BrakeIsReleased();
}

uint8_t Motor_BrakeNeedsTorqueHold(void)
{
#if (BK_HARDWRAD_ENABLE == 1U)
  /* 手动模式不请求自动承载；通信撤使能的原停机条件仍然生效。 */
  if (Motor_BrakeIsManualControl() != 0U)
    return 0U;
  return ((Motor0_eBrakeState != MOTOR_BRAKE_ENGAGED) &&
          (Motor0_stcRunPar.u32ErrorType == ERROR_NONE)) ? 1U : 0U;
#else
  return 0U;
#endif
}

#if (BK_HARDWRAD_ENABLE == 1U)
/* 已锁紧：收到松闸请求后锁存位置，进入开闸准备。 */
static void Motor_BrakeStateEngaged(uint8_t release_request)
{
  Motor_BrakeIoEngage();//抱闸控制引脚拉低
  if (release_request != 0U)//检测到松闸
  {
    /* Latch once, never follow a drifting load with the hold target. */
    Motor0_u8BrakeCalibrationCycle =
        (Set_RunMode == ZERO_ALIGN_MODE) ? 1U : 0U;
    Motor0_i32BrakeHoldPosition = Motor0_stcAngleSensor.i32MechAngleValue;
    Motor0_u16BrakeTimerMs = BRAKE_MAGNETIZE_TIME_MS;
    Motor0_eBrakeState = MOTOR_BRAKE_MAGNETIZING;//下周期进入下一个阶段
    if (Motor_BrakeOwnsPositionHold() != 0U)
      Motor_SetBrakePositionHold(Motor0_i32BrakeHoldPosition);
  }
}

/* 开闸准备：保持锁存位置，控制就绪并延时后松闸。 */
static void Motor_BrakeStateMagnetizing(uint8_t release_request)
{
  Motor_BrakeIoEngage();
  if (Motor_BrakeOwnsPositionHold() != 0U)
    Motor_SetBrakePositionHold(Motor0_i32BrakeHoldPosition);
  if (release_request == 0U)
  {
    Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
    Motor_CommandStop();
  }
  else if ((Motor0_u8BrakeCalibrationCycle == 0U) &&
           ((Set_CtrlMode != FOC_POS) ||
            (Motor0_stcPosSet.i32PosCtrlEn == 0) ||
            (Motor0_stcRunPar.u8ControlDoingFlag == 0) ||
            (Motor0_stcRunPar.u8StartupCompleteFlag == 0)))
  {
    /* 功率级或位置环未接管时保持锁紧，并重新要求连续50 ms励磁。 */
    Motor0_u16BrakeTimerMs = BRAKE_MAGNETIZE_TIME_MS;
  }
  else if ((Motor0_u16BrakeTimerMs == 0U) || (--Motor0_u16BrakeTimerMs == 0U))//位置环接管后才开始倒计时50ms
  {
    Motor_BrakeIoRelease();
    Motor0_u16BrakeTimerMs = BRAKE_RELEASE_DELAY_MS;
    Motor0_eBrakeState = MOTOR_BRAKE_RELEASING;
  }
}

/* 正在松闸：继续保持位置，等待机械闸释放完成。 */
static void Motor_BrakeStateReleasing(uint8_t release_request)
{
  Motor_BrakeIoRelease();
  if (Motor_BrakeOwnsPositionHold() != 0U)
    Motor_SetBrakePositionHold(Motor0_i32BrakeHoldPosition);
  if (release_request == 0U)
  {
    Motor_BrakeStartStopping();//出现关闸请求时减速到0再关闸
  }
  else if ((Motor0_u16BrakeTimerMs == 0U) || (--Motor0_u16BrakeTimerMs == 0U))
    Motor0_eBrakeState = MOTOR_BRAKE_RELEASED;
}

/* 已松闸：允许运动，收到锁闸请求后开始减速。 */
static void Motor_BrakeStateReleased(uint8_t release_request)
{
  Motor_BrakeIoRelease();
  if (release_request == 0U)
  {
    Motor_BrakeStartStopping();//有落闸信号时，执行开始停机函数
  }
}

/* 正在减速：连续低速确认后锁存位置并落闸。 */
static void Motor_BrakeStateStopping(uint8_t release_request, int32_t speed_rpm)
{
  Motor_BrakeIoRelease();

  if (release_request != 0U)
  {
    /* 机械抱闸尚未动作，重新使能时可直接取消合闸。 */
    Motor0_u16BrakeLowSpeedMs = 0U;
    Motor0_eBrakeState = MOTOR_BRAKE_RELEASED;
    return;
  }

  /* 正常停机保留电流环并主动减速；故障时不强行建立保持力矩。 */
  if (Motor0_stcRunPar.u32ErrorType == ERROR_NONE)
    Motor_SetPvTarget(0, 0U, 0U);
  else
    Motor_CommandStop();

  if (Motor0_u16BrakeTimerMs != 0U)
    Motor0_u16BrakeTimerMs--;//这里没起作用

  if ((speed_rpm <= BRAKE_ENGAGE_SPEED_RPM) &&
      (speed_rpm >= -BRAKE_ENGAGE_SPEED_RPM))
  {
    if (Motor0_u16BrakeLowSpeedMs < BRAKE_LOW_SPEED_CONFIRM_MS)
      Motor0_u16BrakeLowSpeedMs++;
  }
  else
  {
    Motor0_u16BrakeLowSpeedMs = 0U;
  }

  /* 超时只保留诊断计时；必须连续低速确认后才能落机械抱闸。 */
  if (Motor0_u16BrakeLowSpeedMs >= BRAKE_LOW_SPEED_CONFIRM_MS)
  {
    /* 落闸前锁存当前位置，机械抱闸动作期间继续承载负载。 */
    Motor0_i32BrakeHoldPosition = Motor0_stcAngleSensor.i32MechAngleValue;
    if (Motor0_u8BrakeCalibrationCycle == 0U)
      Motor_SetBrakePositionHold(Motor0_i32BrakeHoldPosition);
    Motor_BrakeIoEngage();
    Motor0_u16BrakeTimerMs = BRAKE_ENGAGE_HOLD_TIME_MS;
    Motor0_u16BrakeLowSpeedMs = 0U;
    Motor0_eBrakeState = MOTOR_BRAKE_ENGAGING;
  }
}

/* 正在落闸：保持位置至延时结束，再停止电机控制。 */
static void Motor_BrakeStateEngaging(void)
{
  Motor_BrakeIoEngage();
  if (Motor_BrakeOwnsPositionHold() != 0U)
    Motor_SetBrakePositionHold(Motor0_i32BrakeHoldPosition);
  else
    Motor_CommandStop();
  if ((Motor0_u16BrakeTimerMs == 0U) || (--Motor0_u16BrakeTimerMs == 0U))
  {
    Motor_CommandStop();
    Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
  }
}

/* 异常状态：输出锁闸电平并恢复锁紧状态。 */
static void Motor_BrakeStateInvalid(void)
{
  Motor_BrakeIoEngage();
  Motor0_u16BrakeLowSpeedMs = 0U;
  Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
}

#endif

void Motor_BrakeManager1ms(void)
{
#if (BK_HARDWRAD_ENABLE == 0U)
  /* 无抱闸硬件时不操作BK引脚，也不执行松闸延时和锁闸流程。 */
  Motor0_eBrakeState = MOTOR_BRAKE_RELEASED;
  return;
#else
  uint8_t release_request;
  int32_t speed_rpm = (Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz * 60) >> 8;

  if (Set_RunMode == ZERO_ALIGN_MODE)             //（1）零位对齐强制松闸
    release_request = 1U;
  else if (Motor0_u8EthercatBrakeActive != 0U)    //（2）EtherCAT接管
    release_request = Motor0_u8EthercatBrakeRelease;
  else
    release_request = ((BrakeControl0x2013 != 0U) || (g_u8BkCtrl != 0U)) ? 1U : 0U; // 这两个会保持力矩

  /* Fault has priority over calibration, speed confirmation and all delays.
   * This commands engagement immediately; mechanical closure still takes time. */
  if (Motor0_stcRunPar.u32ErrorType != ERROR_NONE)//（4）故障强制取消
  {
    Motor_BrakeIoEngage();//故障直接关闸
    Motor0_u16BrakeTimerMs = 0U;
    Motor0_u16BrakeLowSpeedMs = 0U;
    Motor0_u8BrakeCalibrationCycle = 0U;
    Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
    Motor_CommandStop();//清控制模式
    return;
  }

  /* 手动优先于普通自动/校准请求，仅控制IO，不调用任何电机控制接口。
   * 清除自动时序并同步输出状态，返回自动时不续跑旧的过渡阶段。 */
  if (g_stBk.Mode == MANUAL_2)
  {
    Motor0_u16BrakeTimerMs = 0U;
    Motor0_u16BrakeLowSpeedMs = 0U;
    Motor0_u8BrakeCalibrationCycle = 0U;
    if (g_stBk.Release == RELEASE_1)
    {
      Motor_BrakeIoRelease();
      Motor0_eBrakeState = MOTOR_BRAKE_RELEASED;
    }
    else
    {
      Motor_BrakeIoEngage();
      Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
    }
    return;
  }

  /* SDO只取消释放请求，减速、保持、低速确认和落闸仍走原状态机。 */
  if ((Motor0_u8EthercatBrakeActive != 0U) && (Motor0_u8EthercatBrakeControl == 0U))//（5）SDO只取消释放
    release_request = 0U;

  switch (Motor0_eBrakeState)
  {
    case MOTOR_BRAKE_ENGAGED:
      Motor_BrakeStateEngaged(release_request);
      break;
    case MOTOR_BRAKE_MAGNETIZING:
      Motor_BrakeStateMagnetizing(release_request);
      break;
    case MOTOR_BRAKE_RELEASING:
      Motor_BrakeStateReleasing(release_request);
      break;
    case MOTOR_BRAKE_RELEASED:
      Motor_BrakeStateReleased(release_request);
      break;
    case MOTOR_BRAKE_STOPPING:
      Motor_BrakeStateStopping(release_request, speed_rpm);
      break;
    case MOTOR_BRAKE_ENGAGING:
      Motor_BrakeStateEngaging();
      break;
    default:
      Motor_BrakeStateInvalid();
      break;
  }
#endif
}


/* 查询抱闸是否接管位置保持；有效时返回固定目标。 */
uint8_t Motor_BrakeGetPositionHold(int32_t *target_position)
{
#if (BK_HARDWRAD_ENABLE == 1U)
  if (target_position != NULL && Motor_BrakeOwnsPositionHold() != 0U)
  {
    *target_position = Motor0_i32BrakeHoldPosition;
    return 1U;
  }
#else
  (void)target_position;
#endif
  return 0U;
}
