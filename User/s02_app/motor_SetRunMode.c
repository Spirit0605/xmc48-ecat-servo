

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/

#include "h03_user\hardware_config.h"
#include "h03_user\customer_interface.h"
#include "h03_user\chip_init.h"
#include "h02_app\adc_sample.h"
#include "h02_app\motor_SetRunMode.h"
#include "h02_app\limitation.h"
#include "h02_app\Motor_startup.h"
#include "h02_app\motor_ctrl.h"
#include "h02_app\f_funcCode.h"
#include "h02_app\speed_set.h"
#include "h02_app\position_set.h"
#include "h02_app\protect.h"
#include "h02_app\Timer_Event.h"
#include "h03_user\isr.h"
#include "h02_app\angle_sensor.h"

#include "h02_app\motor_Ecat2Ctrl.h"
#include "SSC\Src\cia402appl.h"
#include "E_EEPROM_XMC4/e_eeprom_xmc4.h"
#include <math.h>

#define PP_ARRIVE_THRESHOLD  50  // 到位阈值 Q19, 50≈0.034°
#define CSP_HOLD_TARGET_WINDOW  64   /* Ignore small cyclic target dither. */
#define CSP_HOLD_ERROR_WINDOW   500  /* Q19 output position counts. */
#define CSP_HOLD_CONFIRM_CYCLES 100U
#define CSP_HOLD_SPEED_RPM      6
#define CSP_HOLD_RELEASE_COUNTS_PER_RPM 8
#define CSP_HOLD_LIMIT_STEP_RPM 2
#define BRAKE_MAGNETIZE_TIME_MS       50U
#define BRAKE_RELEASE_DELAY_MS       100U
#define BRAKE_ENGAGE_HOLD_TIME_MS    150U
#define BRAKE_STOP_DIAG_TIME_MS      500U
#define BRAKE_LOW_SPEED_CONFIRM_MS    50U
#define BRAKE_ENGAGE_SPEED_RPM        30
#define ELEC_OFFSET_EEPROM_ADDR        0x0800U
#define ELEC_OFFSET_EEPROM_SIZE        4U

/*****************************************************************************/
/* 文件内部类型定义                                                          */
/*****************************************************************************/
enum { PP2_CRUISE = 3, PP2_FINISHED = 7 };

typedef struct
{
  uint8_t active;
  uint8_t target_reached;
  uint8_t braking;                  /* 换目标时先制动，停稳后再规划。 */
  uint8_t phase;                    /* 0~2加速，3匀速，4~6减速，7结束。 */
  int32_t target_position;
  double profile_velocity;          /* 电机rpm，保留count/s换算后的小数。 */
  double profile_acc;
  double profile_dec;
  double phase_time_s[PP2_FINISHED]; /* 各段持续时间，单位s。 */
  double phase_jerk[PP2_FINISHED];   /* 各段加加速度，单位rpm/s²。 */
  double remaining_s;
  double position_q19;              /* 保留小数，避免低速逐周期取整丢失位移。 */
  double speed_rpm;
  double acceleration_rpm_s;
  double peak_speed_rpm;
} motor_pp2_plan_t;

typedef enum
{
  MOTOR_BRAKE_ENGAGED = 0,
  MOTOR_BRAKE_MAGNETIZING,
  MOTOR_BRAKE_RELEASING,
  MOTOR_BRAKE_RELEASED,
  MOTOR_BRAKE_STOPPING,
  MOTOR_BRAKE_ENGAGING
} MOTOR_BRAKE_STATE_ENUM;

/*****************************************************************************/
/* 文件内部状态变量                                                          */
/*****************************************************************************/
static motor_pp2_plan_t Motor0_stcPpPlan2 = {0};
static MOTOR_BRAKE_STATE_ENUM Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
volatile uint8_t Motor0_u8EthercatBrakeControl = 1U;
#if (BK_HARDWRAD_ENABLE == 1U)
static uint16_t Motor0_u16BrakeTimerMs = 0;
static uint16_t Motor0_u16BrakeLowSpeedMs = 0;
static int32_t Motor0_i32BrakeHoldPosition = 0;
static uint8_t Motor0_u8EthercatBrakeActive = 0;
static uint8_t Motor0_u8EthercatBrakeRelease = 0;
#endif

CONTROL_MOTOR_TYPE_ENUM Set_CtrlMode = NONE_MODE;
extern uint8_t g_u8PpTargetReached;  // 定义在motor_Ecat2Ctrl.c

//stc_motor_ctrl_t Motor0_stcCtrlPar = {0};

int32_t Set_Ud = 0,Set_Uq = 0;
float Set_F = 0,Set_Pos = 0;//freq of ele (HZ)

int32_t Set_Id = 0,Set_Iq = 0;//Q8格式1A为256

float Set_Spd = 0.0f; //电机RPM；小数保留到内部Q8换算。
static uint8_t Motor0_u8SpeedRampRequest = 1U; /* PV/Debug用斜坡，CSV直接跟随。 */

/* Hz/s转1ms步进Q22：转换前检查范围，避免大加速度溢出成负数。 */
static int32_t Motor_AccelerationToQ22(float acceleration_hz_s)
{
  if (!(acceleration_hz_s > 0.0f)) return 0;
  if (acceleration_hz_s >= 512000.0f) return INT32_MAX;
  return Q22(acceleration_hz_s / 1000.0f);
}

/* 写后读回验证: 校准写Flash(0x800)后读回, IAR watch 看是否与偏移一致且非0 */
int32_t sVerifyOffset = 0;
static uint8_t Motor0_u8ElecOffsetSavePending = 0U;

static uint8_t Motor0_u8PosModeTargetValid = 0;
static uint8_t Motor0_u8PosModeEnabledLast = 0;
static void Motor_Pp2Reset(void);

float Set_MechPos = 0;//Q19格式一圈为2^19 = 524288

#if (BK_HARDWRAD_ENABLE == 1U)
static void Motor0_ResetPositionPidState(void);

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

static void Motor_BrakeSetPositionHold(int32_t target_position)
{
  Motor_Pp2Reset();
  Motor0_SetPositionSpeedPiProgress(1.0f);
  if (Set_CtrlMode != FOC_POS)
    Motor0_ResetPositionPidState();

  /* 保留零速控制建立的速度PI积分，实现无扰切入位置保持。 */
  Set_CtrlMode = FOC_POS;
  Set_MechPos = (float)target_position / 524288.0f;
  Motor0_u8PosModeTargetValid = 1U;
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
  return Motor_BrakeIsReleased();
}

uint8_t Motor_BrakeNeedsTorqueHold(void)
{
#if (BK_HARDWRAD_ENABLE == 1U)
  return ((Motor0_eBrakeState != MOTOR_BRAKE_ENGAGED) &&
          (Motor0_stcRunPar.u32ErrorType == ERROR_NONE)) ? 1U : 0U;
#else
  return 0U;
#endif
}

void Motor_BrakeManager1ms(void)
{
#if (BK_HARDWRAD_ENABLE == 0U)
  /* 无抱闸硬件时不操作BK引脚，也不执行松闸延时和锁闸流程。 */
  Motor0_eBrakeState = MOTOR_BRAKE_RELEASED;
  return;
#else
  uint8_t release_request;
  int32_t speed_rpm = (Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz * 60) >> 8;

  if (Set_RunMode == ZERO_ALIGN_MODE)
    release_request = 1U;
  else if (Motor0_u8EthercatBrakeActive != 0U)
    release_request = Motor0_u8EthercatBrakeRelease;
  else
    release_request = ((sBrakeCtrl != 0U) || (g_u8BkCtrl != 0U)) ? 1U : 0U;

  if (Motor0_stcRunPar.u32ErrorType != ERROR_NONE)
    release_request = 0U;

  /* SDO只取消释放请求，减速、保持、低速确认和落闸仍走原状态机。 */
  if ((Motor0_u8EthercatBrakeActive != 0U) && (Motor0_u8EthercatBrakeControl == 0U))
    release_request = 0U;

  switch (Motor0_eBrakeState)
  {
    case MOTOR_BRAKE_ENGAGED:
      DIGITAL_IO_SetOutputLow(&BK_IO);
      if (release_request != 0U)
      {
        Motor0_u16BrakeTimerMs = BRAKE_MAGNETIZE_TIME_MS;
        Motor0_eBrakeState = MOTOR_BRAKE_MAGNETIZING;
      }
      break;

    case MOTOR_BRAKE_MAGNETIZING:
      DIGITAL_IO_SetOutputLow(&BK_IO);
      if (release_request == 0U)
        Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
      else if ((Set_RunMode != ZERO_ALIGN_MODE) &&
               (Motor0_u8EthercatBrakeActive != 0U) &&
               ((Set_CtrlMode != FOC_POS) ||
                (Motor0_stcPosSet.i32PosCtrlEn == 0) ||
                (Motor0_stcRunPar.u8ControlDoingFlag == 0)))
      {
        /* 功率级或位置环未接管时保持锁紧，并重新要求连续50 ms励磁。 */
        Motor0_u16BrakeTimerMs = BRAKE_MAGNETIZE_TIME_MS;
      }
      else if ((Motor0_u16BrakeTimerMs == 0U) || (--Motor0_u16BrakeTimerMs == 0U))
      {
        DIGITAL_IO_SetOutputHigh(&BK_IO);
        Motor0_u16BrakeTimerMs = BRAKE_RELEASE_DELAY_MS;
        Motor0_eBrakeState = MOTOR_BRAKE_RELEASING;
      }
      break;

    case MOTOR_BRAKE_RELEASING:
      DIGITAL_IO_SetOutputHigh(&BK_IO);
      if (release_request == 0U)
      {
        Motor_BrakeStartStopping();
      }
      else if ((Motor0_u16BrakeTimerMs == 0U) || (--Motor0_u16BrakeTimerMs == 0U))
        Motor0_eBrakeState = MOTOR_BRAKE_RELEASED;
      break;

    case MOTOR_BRAKE_RELEASED:
      DIGITAL_IO_SetOutputHigh(&BK_IO);
      if (release_request == 0U)
      {
        Motor_BrakeStartStopping();
      }
      break;

    case MOTOR_BRAKE_STOPPING:
      DIGITAL_IO_SetOutputHigh(&BK_IO);

      if (release_request != 0U)
      {
        /* 机械抱闸尚未动作，重新使能时可直接取消合闸。 */
        Motor0_u16BrakeLowSpeedMs = 0U;
        Motor0_eBrakeState = MOTOR_BRAKE_RELEASED;
        break;
      }

      /* 正常停机保留电流环并主动减速；故障时不强行建立保持力矩。 */
      if (Motor0_stcRunPar.u32ErrorType == ERROR_NONE)
        Motor_SetPvTarget(0, 0U, 0U);
      else
        Motor_CommandStop();

      if (Motor0_u16BrakeTimerMs != 0U)
        Motor0_u16BrakeTimerMs--;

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
        if (Motor0_stcRunPar.u32ErrorType == ERROR_NONE)
          Motor_BrakeSetPositionHold(Motor0_i32BrakeHoldPosition);
        DIGITAL_IO_SetOutputLow(&BK_IO);
        Motor0_u16BrakeTimerMs = BRAKE_ENGAGE_HOLD_TIME_MS;
        Motor0_u16BrakeLowSpeedMs = 0U;
        Motor0_eBrakeState = MOTOR_BRAKE_ENGAGING;
      }
      break;

    case MOTOR_BRAKE_ENGAGING:
      DIGITAL_IO_SetOutputLow(&BK_IO);
      if (Motor0_stcRunPar.u32ErrorType == ERROR_NONE)
        Motor_BrakeSetPositionHold(Motor0_i32BrakeHoldPosition);
      else
        Motor_CommandStop();
      if ((Motor0_u16BrakeTimerMs == 0U) || (--Motor0_u16BrakeTimerMs == 0U))
      {
        Motor_CommandStop();
        Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
      }
      break;

    default:
      DIGITAL_IO_SetOutputLow(&BK_IO);
      Motor0_u16BrakeLowSpeedMs = 0U;
      Motor0_eBrakeState = MOTOR_BRAKE_ENGAGED;
      break;
  }
#endif
}

static void Motor0_ResetPositionPidState(void)
{
  Motor0_stcPidQ15_PosReg.i32_Pout = 0;
  Motor0_stcPidQ15_PosReg.i32_Iout = 0;
  Motor0_stcPidQ15_PosReg.i32_Out = 0;
  Motor0_stcPidQ15_PosReg.i32_OutPre = 0;
  Motor0_stcPidQ15_PosReg.i32QN_Iout = 0;
  Motor0_stcRunPar.i32CmdSpdRpm = 0;
}

void Motor_ResetPositionModeState(void)
{
  Motor_Pp2Reset();
  Motor0_SetPositionSpeedPiProgress(1.0f);
  Motor0_u8PosModeTargetValid = 0;
  Motor0_u8PosModeEnabledLast = 0;
  Motor0_stcPosSet.i32PosCtrlEn = 0;
  Motor0_stcPosSet.i32PosAngleTargetValue = 0;
  Motor0_ResetPositionPidState();
}

static void Motor_PreparePositionModeEntry(void)
{
  if(Set_CtrlMode != FOC_POS)
  {
    Motor0_ResetPositionPidState();
    Motor0_ResetSpeedPidState();
  }
}
/******************************************************************************/
/* Global variable definitions (declared in header file with ('extern')       */
/* definitions                                                                */
/******************************************************************************/

/////////////////////////////////////////////////////////////////////////////////////////
/**YQY.030035——260403
 \brief    Motor0_SetCtrlMode
 \brief this functions provides an simple feedback functionality
*////////////////////////////////////////////////////////////////////////////////////////
void Motor0_SetCtrlMode()
{
  //和ethercat切换模式冲突了先注释掉
  // static uint8_t Last_CtrlMode = 0,CtrlModeChangedFlag = 0;
  // //当模式切换时，先停机复位初始化后再传回当前模式，目前直接传回设置的模式
  // //①判断模式切换，NONE_MODE与其他模式互相切换不判定为模式切换，其他模式之间切换才判定为模式切换
  // if( Set_CtrlMode != NONE_MODE && Set_CtrlMode != Last_CtrlMode )
  // {
  //   Last_CtrlMode = Set_CtrlMode;
  //   CtrlModeChangedFlag = 1;
  // }
  // else
  // {
  //   CtrlModeChangedFlag = 0;
  // }
  // //②若模式切换了，先停机复位初始化
  // if(CtrlModeChangedFlag)
  // {
  //   Motor_CommandStop();
  // }
  // else 
  // {
  //   //模式没有切换，j记录上次模式
  //   Last_CtrlMode = Set_CtrlMode;
  
  // }
  // //③判断停机完成后再传回当前模式
  // if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
  // {
  //   //停机完成，传回当前模式
  //   Set_CtrlMode = Last_CtrlMode;
  // }


  //故障停机处理
  if(Motor0_stcRunPar.u32ErrorType != 0 )
//     ||(LocalAxes[0].i16State != STATE_OPERATION_ENABLED))
    Set_CtrlMode = NONE_MODE;

#if (MOTOR_ENCODER_SPI_ENABLE == 0U)
  if(1)
#else
  if((Motor0_u8EncoderSpiActive == 0U) ||
     (Motor0_u8EncoderSpiSyncPending != 0U))
#endif
  /* Without encoder SPI feedback, closed-loop modes must never use stale data. */
  {
  if((Set_CtrlMode == Vcl) ||
     (Set_CtrlMode == FOC_TORQUE) ||
     (Set_CtrlMode == FOC_SPEED) ||
     (Set_CtrlMode == FOC_POS))
  {
    Set_CtrlMode = NONE_MODE;
    Motor0_stcRunPar.u8CloseLoopFlag = 0U;
    Motor0_stcRunPar.u8SpeedPiEn = 0U;
    Motor0_stcVdqRef.i32Q8_Xd = 0;
    Motor0_stcVdqRef.i32Q8_Xq = 0;
    Motor0_stcIdqRef.i32Q8_Xd = 0;
    Motor0_stcIdqRef.i32Q8_Xq = 0;
  }
  }
  
  if(Set_CtrlMode != FOC_POS)
  {
    Motor_Pp2Reset();
    Motor0_SetPositionSpeedPiProgress(1.0f);
    Motor0_stcPosSet.i32PosCtrlEn = 0;
    Motor0_u8PosModeEnabledLast = 0;
    Motor0_u8PosModeTargetValid = 0; /* Debug再次进入位置模式时不得追赶旧目标。 */
  }
  if(Set_CtrlMode != FOC_SPEED)
    Motor0_u8SpeedRampRequest = 1U;

  if(Set_CtrlMode != NONE_MODE )
  {	
    if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
    {
      Motor0_stcRunPar.u8Status = MOTOR_INIT;
    } 
  }

  switch(Set_CtrlMode)
  {
    case NONE_MODE:
//      Motor0_stcRunPar.u8StopFlag = (Motor0_stcRunPar.u8StopFlag && Motor0_stcRunPar.u32ErrorType == 0)?0:1;
      break;
    case VF:
      Motor0_stcStartup.u8IpdDoingFlag = 1; //关电流环
      Motor0_stcRunPar.u8CloseLoopFlag = 0; //电角度不取自传感器
      Motor0_stcRunPar.u8SpeedPiEn = 0;     //关速度环
      Motor0_stcAngleSensor.i32PosCtrlEn = 0;//位置环禁止

      Motor0_stcRunPar.i32Q22_DeltaThetaTs = Set_F * Motor0_stcRunPar.i32Q22_DeltaThetaKTs;//电角度增量=频率*Ts即20Khz*(Set_F/Q22(1) ) = r/s in elefrequency
      Motor0_stcVdqRef.i32Q8_Xq = Set_Uq;//电压值=设定值*电压基准/2^8
      Motor0_stcVdqRef.i32Q8_Xd = Set_Ud;//电压值=设定值*电压基准/2^8

      break;
    case VPos:
      Motor0_stcStartup.u8IpdDoingFlag = 1; //关电流环
      Motor0_stcRunPar.u8CloseLoopFlag = 0; //电角度不取自传感器
      Motor0_stcRunPar.u8SpeedPiEn = 0;     //关速度环
      Motor0_stcAngleSensor.i32PosCtrlEn = 0;//位置环禁止
      
      Motor0_stcRunPar.i32Q22_DeltaThetaTs = 0;
      Motor0_stcVdqRef.i32Q8_Xq = Set_Uq;//电压值=设定值*电压基准/2^8
      Motor0_stcVdqRef.i32Q8_Xd = Set_Ud;//电压值=设定值*电压基准/2^8
      Motor0_stcRunPar.i32Q22_ElecAngle = Q22(Set_Pos) ;//电角度=位置*电角度基准即20Khz/2pi(约等于Q22(1) )*Set_Pos

      break;
    case Vcl:
      Motor0_stcStartup.u8IpdDoingFlag = 1; //关电流环
      Motor0_stcRunPar.u8CloseLoopFlag = 1; //电角度取自传感器
      Motor0_stcRunPar.u8SpeedPiEn = 0;     //关速度环
      Motor0_stcAngleSensor.i32PosCtrlEn = 0;//位置环禁止
      
      Motor0_stcVdqRef.i32Q8_Xq = Set_Uq;//电压值=设定值*电压基准/2^8
      Motor0_stcVdqRef.i32Q8_Xd = Set_Ud;//电压值=设定值*电压基准/2^8

      break;
    case FOC_TORQUE:
      Motor0_stcStartup.u8IpdDoingFlag = 0; //开电流环
      Motor0_stcRunPar.u8CloseLoopFlag = 1; //电角度取自传感器
      Motor0_stcRunPar.u8SpeedPiEn = 0;     //关速度环
      Motor0_stcAngleSensor.i32PosCtrlEn = 0;//位置环禁止
      
      Motor0_stcIdqRef.i32Q8_Xd = Set_Id;
      Motor0_stcIdqRef.i32Q8_Xq = Set_Iq;
      if (Motor0_stcIdqRef.i32Q8_Xq > Motor0_stcRunPar.i32Q8CmdIqRefMax)
        Motor0_stcIdqRef.i32Q8_Xq = Motor0_stcRunPar.i32Q8CmdIqRefMax;
      else if (Motor0_stcIdqRef.i32Q8_Xq < -Motor0_stcRunPar.i32Q8CmdIqRefMax)
        Motor0_stcIdqRef.i32Q8_Xq = -Motor0_stcRunPar.i32Q8CmdIqRefMax;

      break;
    case FOC_SPEED:
      Motor0_stcStartup.u8IpdDoingFlag = 0; //开电流环
      Motor0_stcRunPar.u8CloseLoopFlag = 1; //电角度取自传感器
      Motor0_stcRunPar.u8SpeedPiEn = 1;     //开速度环
      Motor0_stcRunPar.u8ChangeSpeedEn = Motor0_u8SpeedRampRequest;
      /* PP会缩小公共速度上限；纯速度模式必须恢复电机配置上限。 */
      Motor0_stcRunPar.i32CmdSpdRpmMax = ui_M0_i32SpdRpmMax;
      Motor0_stcAngleSensor.i32PosCtrlEn = 0;//位置环禁止

      /* 先按现有速度上限钳位，再转Q8；负速度用乘法，避免负数左移。 */
      if (Set_Spd != Set_Spd)
        Motor0_stcRunPar.i32CmdSpdRpm = 0; /* Debug浮点NaN不能转成运动指令。 */
      else if (Set_Spd > Motor0_stcRunPar.i32CmdSpdRpmMax / 256)
        Motor0_stcRunPar.i32CmdSpdRpm = Motor0_stcRunPar.i32CmdSpdRpmMax;
      else if (Set_Spd < -(Motor0_stcRunPar.i32CmdSpdRpmMax / 256))
        Motor0_stcRunPar.i32CmdSpdRpm = -Motor0_stcRunPar.i32CmdSpdRpmMax;
      else
        Motor0_stcRunPar.i32CmdSpdRpm = (int32_t)(Set_Spd * 256.0f);

      break;
    case FOC_POS:
      Motor0_stcStartup.u8IpdDoingFlag = 0;
      Motor0_stcRunPar.u8CloseLoopFlag = 1;
      Motor0_stcRunPar.u8SpeedPiEn = 1;

      if(Motor0_u8PosModeEnabledLast == 0)
      {
        Motor0_ResetPositionPidState();
        if(Motor0_u8PosModeTargetValid == 0)
        {
          Motor0_stcPosSet.i32PosAngleTargetValue = Motor0_stcAngleSensor.i32MechAngleValue;
          /* 首次进入先保持当前点，随后仍允许Debug修改Set_MechPos。 */
          Set_MechPos = (float)Motor0_stcPosSet.i32PosAngleTargetValue / 524288.0f;
          Motor0_u8PosModeTargetValid = 1U;
        }
      }

      if(Motor0_u8PosModeTargetValid != 0)
      {
        Motor0_stcPosSet.i32PosAngleTargetValue = Q19(Set_MechPos);
      }

      Motor0_stcPosSet.i32PosCtrlEn = 1;
      Motor0_u8PosModeEnabledLast = 1;

      break;
    default:

      break;
  }
  
}
extern uint16_t CIA402_Debug_Close;
void EleAngle_Zero_Align(void);
static void EleAngle_ResetProgress(void);

RUN_MOTOR_TYPE_ENUM Set_RunMode = 1;//设为1上电校0
volatile uint8_t Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_UNCALIBRATED;
static uint16_t s_u16AlignAuthority = MOTOR_CONTROL_AUTHORITY_NONE;
static uint8_t s_u8RuntimeAlignActive = 0U;
static uint16_t s_u16AlignDebugClose = 0U;
static int32_t s_i32AlignOldOffset = 0;

uint8_t Motor_CanRequestElecAngleCalibration(void)
{
#if (MOTOR_ENCODER_SPI_ENABLE == 0U)
  return 0U;
#else
  int32_t speed_q8_hz = Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz;

  return ((Motor0_u8EncoderSpiActive != 0U) &&
          (Motor0_u8EncoderSpiSyncPending == 0U) &&
          (fc_controlAuthority == MOTOR_CONTROL_AUTHORITY_CAN ||
           fc_controlAuthority == MOTOR_CONTROL_AUTHORITY_ETHERCAT) &&
          Set_RunMode == RUN_MODE &&
          Set_CtrlMode == NONE_MODE &&
          Motor0_stcRunPar.u8Status == MOTOR_STOP &&
          Motor0_stcRunPar.u8ControlDoingFlag == 0U &&
          Motor0_stcRunPar.u32ErrorType == ERROR_NONE &&
          LocalAxes[0].i16State != STATE_OPERATION_ENABLED &&
          LocalAxes[0].bAxisFunctionEnabled == FALSE &&
          (LocalAxes[0].Objects.objControlWord & 0x0008U) == 0U &&
          Motor0_u8ElecAlignState != MOTOR_ELEC_ALIGN_RUNNING &&
          Motor0_u8EthercatBrakeControl != 0U &&
          Motor_BrakeIsEngaged() != 0U &&
          speed_q8_hz >= -5 && speed_q8_hz <= 5) ? 1U : 0U;
#endif
}

uint8_t Motor_RequestElecAngleCalibration(void)
{
  if ((sElecCalib != 0U) ||
      (Motor0_u8ElecAlignState == MOTOR_ELEC_ALIGN_RUNNING) ||
      (Motor_CanRequestElecAngleCalibration() == 0U))
    return 0U;

  s_u16AlignAuthority = fc_controlAuthority;
  Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_REQUESTED;
  sElecCalib = 1U;
  return 1U;
}

//RUN IN 1ms TimerEvent
void Motor0_SetRunMode()
{
#if (MOTOR_ENCODER_SPI_ENABLE == 0U)
  if (Set_RunMode == ZERO_ALIGN_MODE)
#else
  if (((Motor0_u8EncoderSpiActive == 0U) ||
       (Motor0_u8EncoderSpiSyncPending != 0U)) &&
      (Set_RunMode == ZERO_ALIGN_MODE))
#endif
  /* Never enter alignment with a disabled encoder SPI interface. */
  {
      EleAngle_ResetProgress();
      Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_FAILED;
      sElecCalib = 0;
      Set_RunMode = RUN_MODE;
      Set_CtrlMode = NONE_MODE;
      Set_Ud = 0;
      Set_Uq = 0;
      return;
  }

  if ((Set_RunMode == ZERO_ALIGN_MODE) &&
      (Motor0_stcRunPar.u32ErrorType != ERROR_NONE) &&
      (s_u8RuntimeAlignActive == 0U))
  {
      EleAngle_ResetProgress();
      Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_FAILED;
      Set_Ud = 0;
      Set_Uq = 0;
      Set_CtrlMode = NONE_MODE;
      Set_RunMode = STOP_MODE;
      Motor0_stcRunPar.u8StopFlag = 1U;
  }

  /* 主站触发电角度校准: EtherCAT 0x2018 或 CAN 请求写1 → 执行校准 */
  if (sElecCalib == 1U)
  {
      if ((Motor_CanRequestElecAngleCalibration() == 0U) ||
          ((Motor0_u8ElecAlignState == MOTOR_ELEC_ALIGN_REQUESTED) &&
           (fc_controlAuthority != s_u16AlignAuthority)))
      {
          sElecCalib = 0U;
          Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_FAILED;
      }
      else
      {
          EleAngle_ResetProgress();
          s_u16AlignAuthority = fc_controlAuthority;
          s_u8RuntimeAlignActive = 1U;
          s_u16AlignDebugClose = CIA402_Debug_Close;
          s_i32AlignOldOffset = ui_M0_i32AngleSenOffsetAngleCW;
          CIA402_Debug_Close = 0;
          Set_RunMode = ZERO_ALIGN_MODE;
          Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_RUNNING;
          sElecCalib = 2U;
      }
  }
  if ((s_u8RuntimeAlignActive != 0U) &&
      ((sElecCalib != 2U) ||
       (Motor0_stcRunPar.u32ErrorType != ERROR_NONE) ||
       (fc_controlAuthority != s_u16AlignAuthority) ||
       (LocalAxes[0].i16State == STATE_OPERATION_ENABLED) ||
       (LocalAxes[0].bAxisFunctionEnabled != FALSE) ||
       ((LocalAxes[0].Objects.objControlWord & 0x0008U) != 0U) ||
       (Motor0_u8EthercatBrakeControl == 0U)))
  {
      s_u8RuntimeAlignActive = 0U;
      sElecCalib = 0U;
      Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_FAILED;
      EleAngle_ResetProgress();
      Motor0_u8ElecOffsetSavePending = 0U;
      ui_M0_i32AngleSenOffsetAngleCW = s_i32AlignOldOffset;
      Motor0_stcAngleFactor.i32Q22_OffsetElecAngleCW = s_i32AlignOldOffset;
      Motor0_stcAngleFactor.i32Q22_OffsetElecAngle = s_i32AlignOldOffset;
      Set_Ud = 0;
      Set_Uq = 0;
      Set_CtrlMode = NONE_MODE;
      Set_RunMode = STOP_MODE;
      Motor0_stcRunPar.u8StopFlag = 1U;
      CIA402_Debug_Close = s_u16AlignDebugClose;
  }
  else if ((sElecCalib == 2U) && (Set_RunMode == RUN_MODE) &&
           (Motor0_stcRunPar.u8Status == MOTOR_STOP))
  {
      sElecCalib = 0;  // 校准结束且停机完成 → 空闲
      s_u8RuntimeAlignActive = 0U;
  }

  switch(Set_RunMode)
  {
    case 0:


      break;
    case  1://对齐电角度，触发式
      CIA402_Debug_Close = 0;
      Set_CtrlMode = VPos;
      Set_Ud = 622;
      Set_Uq = 0; //寻相只允许d轴电压，避免遗留q轴电压产生额外转矩

      break;
    case 2://停机 ，触发式 
      if(Motor0_stcRunPar.u8Status == MOTOR_RUNNING)
      {
          Motor0_stcRunPar.u8StopFlag = 1;
          Set_CtrlMode = 0;
      }
      else if(Motor0_stcRunPar.u8Status == MOTOR_STOP)
      {
          if (Motor0_u8ElecOffsetSavePending != 0U)
          {
              E_EEPROM_XMC4_STATUS_t flash_status;

              /* Program Flash only after the motor and PWM have stopped. */
              (void)E_EEPROM_XMC4_WriteArray(
                  ELEC_OFFSET_EEPROM_ADDR,
                  (uint8_t*)&ui_M0_i32AngleSenOffsetAngleCW,
                  ELEC_OFFSET_EEPROM_SIZE);
              flash_status = E_EEPROM_XMC4_UpdateFlashContents();

              /* ReadArray verifies the EEPROM RAM buffer, not physical Flash. */
              sVerifyOffset = 0;
              E_EEPROM_XMC4_ReadArray(
                  ELEC_OFFSET_EEPROM_ADDR,
                  (uint8_t*)&sVerifyOffset,
                  ELEC_OFFSET_EEPROM_SIZE);

              if ((flash_status == E_EEPROM_XMC4_STATUS_OK) &&
                  (sVerifyOffset == ui_M0_i32AngleSenOffsetAngleCW))
              {
                  Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_VALID;
                  CIA402_Debug_Close = 1;
              }
              else
              {
                  Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_FAILED;
              }

              Motor0_u8ElecOffsetSavePending = 0U;
          }

          Motor0_stcRunPar.u8StopFlag = 0;
          Set_RunMode = 0;//调试方便，停机后回到初始模式，正常可以关掉，这个状态由CIA402状态机控制即可
      }

      break;
    default:
      break;
  }
}
/* Electrical-angle calibration working data. */
static int32_t zero_offset[5] = {0};
static int32_t avg_offset_level = 0;
static int32_t sum_offst = 0;
static int32_t average_offst = 0;
static uint8_t status_zero_align = 0;
static uint16_t align_time_count = 0;
static uint8_t offset_num = 0;

static void EleAngle_ResetProgress(void)
{
  uint8_t i;

  status_zero_align = 0;
  align_time_count = 0;
  offset_num = 0;
  avg_offset_level = 0;
  sum_offst = 0;
  average_offst = 0;
  Set_Pos = 0.0f;

  for(i = 0; i < 5U; i++)
    zero_offset[i] = 0;
}

/* Convert a cyclic electrical-angle difference to [-0.5, 0.5) revolution. */
static int32_t EleAngle_NormalizeSignedQ22(int32_t angle_q22)
{
  const int32_t cycle_q22 = Q22(1);
  const int32_t half_cycle_q22 = Q22(0.5f);

  while(angle_q22 >= half_cycle_q22)
    angle_q22 -= cycle_q22;
  while(angle_q22 < -half_cycle_q22)
    angle_q22 += cycle_q22;

  return angle_q22;
}

/* Encoder electrical zero offset is stored in [0, 1) revolution. */
static int32_t EleAngle_NormalizeUnsignedQ22(int32_t angle_q22)
{
  const int32_t cycle_q22 = Q22(1);

  while(angle_q22 >= cycle_q22)
    angle_q22 -= cycle_q22;
  while(angle_q22 < 0)
    angle_q22 += cycle_q22;

  return angle_q22;
}

void EleAngle_Zero_Align(void)
{
  if(Set_RunMode != ZERO_ALIGN_MODE || Motor_BrakeIsMotionAllowed() == 0U) return ;
  Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_RUNNING;
  
  if(align_time_count++ >= 400)//1ms task: wait 400ms at each alignment position
  {
    zero_offset[offset_num] = EleAngle_NormalizeSignedQ22(
        Motor0_stcAngleSensor.i32Q22_ElecAngleCal - Q22(Set_Pos));
    offset_num++;

    align_time_count = 0;
    status_zero_align++;  
  }

  switch (status_zero_align)
  {
      case 0:	//未启动或完成
          /* code */
          Set_Pos = 0;//强拖到0°电角度
          break;
      case 1:
          /* code */
          Set_Pos = 0.1;//强拖到36°电角度
          break;
      case 2:
          /* code */
          Set_Pos = 0;//强拖到0°电角度（+36°与-36°之间新增校准点）
          break;
      case 3:
          /* code */
          Set_Pos = 0.9;//强拖到-36°电角度
          break;
      case 4:
          /* code */
          Set_Pos = 0;//强拖到0°电角度
          break;
      case 5:
          /* code */
          //取平均值
          sum_offst = 0;
          avg_offset_level = 0;
          for(uint8_t i=0;i<offset_num;i++)
          {
              sum_offst += zero_offset[i];
          }
          average_offst = sum_offst / offset_num;

          //计算平均绝对偏差防止有数据和平均值偏差太大
          for(uint8_t i = 0;i<offset_num;i++)
          {
              avg_offset_level += abs(EleAngle_NormalizeSignedQ22(
                  zero_offset[i] - average_offst));
          }
          
          if(avg_offset_level < (104858 * 5)) //9°平均容差 
          {
              //偏差值在允许范围内，修正编码器零位
              ui_M0_i32AngleSenOffsetAngleCW = EleAngle_NormalizeUnsignedQ22(
                  ui_M0_i32AngleSenOffsetAngleCW + average_offst);

              /* Apply the new offset immediately; do not wait for Motor0_InitPar(). */
              Motor0_stcAngleFactor.i32Q22_OffsetElecAngleCW =
                  ui_M0_i32AngleSenOffsetAngleCW;
              Motor0_stcAngleFactor.i32Q22_OffsetElecAngle =
                  ui_M0_i32AngleSenOffsetAngleCW;
              
              /* 校准通过，待电机完全停止后再写入 Flash。 */
              Motor0_u8ElecOffsetSavePending = 1U;
          }
          else
          {
              //偏差值过大，保持原零位不变
              //此处应添加判断矫正失败与不用矫正的情况，前者还需要报个错
              Motor0_u8ElecAlignState = MOTOR_ELEC_ALIGN_FAILED;
              Motor0_u8ElecOffsetSavePending = 0U;
          }
          
          EleAngle_ResetProgress();
          Set_RunMode = 2; //回到停机模式
          Set_CtrlMode = NONE_MODE; //回到默认模式
          Set_Ud = 0; 

          Motor0_stcRunPar.u8StopFlag = 1;
          //初始化各个标志位
          
          break;
      default://完成四段强拖，计算平均偏差，修正编码器零位，重新初始化相关变量,并退出当前模式
          
          break;
  }

}



void Motor_SetPpTarget(int32_t TargetPosition, uint32_t ProfileVelocity, uint32_t acc, uint32_t dec)
{
  Motor_Pp2Reset();
  Motor0_SetPositionSpeedPiProgress(1.0f);
  Motor_PreparePositionModeEntry();
  Set_CtrlMode = FOC_POS;
  Motor0_stcRunPar.u8ChangeSpeedEn = 1;
  Set_MechPos =  (float)(TargetPosition)/524288.0f;
  Motor0_u8PosModeTargetValid = 1;//Q19转float，即0~1为0~2pi或0~360的物理位置

  // 下面三项要按你底层 position_set / speed_set 的真实变量名替换
  // 目标：让位置环输出速度时，受 6081/6083/6084 限制

  // 2.1 位置模式最大轮廓速度（rpm）设置
  Motor0_stcRunPar.i32CmdSpdRpmMax = ProfileVelocity << 8; // Q0→Q8
  Motor0_stcPidQ15_PosReg.i32_OutMax = ProfileVelocity;    // PID 保持 Q0
  Motor0_stcPidQ15_PosReg.i32_OutMin = -ProfileVelocity;

  // 2.2 加速度（rpm/s -> r/s²）
       // rpm/s -> Hz/s(rps/s)
    // ui_M0_f32SpdAccHz = (float)acc / 60.0f;//下次别把初始化变量改了
    // ui_M0_f32SpdDecHz = (float)dec / 60.0f;
    float SpdAccHz = (float)acc / 60.0f;
    float SpdDecHz = (float)dec / 60.0f;

  Motor0_stcRunPar.i32Q22_TargetWmIncTs = Motor_AccelerationToQ22(SpdAccHz);
  Motor0_stcRunPar.i32Q22_TargetWmDecTs = Motor_AccelerationToQ22(SpdDecHz);

}

typedef struct
{
  uint8_t active;
  uint8_t target_reached;
  int32_t target_position;
  int32_t start_position;
  int32_t total_distance;
  uint32_t profile_velocity;
  uint32_t profile_acc;
  uint32_t profile_dec;
} motor_pp0_plan_t;

typedef struct
{
  uint8_t active;
  uint8_t target_reached;
  int32_t target_position;
  int32_t start_position;
  int32_t total_distance;
  int32_t direction;
  uint32_t profile_velocity;
  uint32_t profile_acc;
  uint32_t profile_dec;
  float plan_speed_rpm;
  float peak_speed_rpm;
  uint8_t startup_accel; /* 只在本段初次加速使用启动增益，制动后不重入。 */
  uint8_t reversing;
  int32_t reverse_direction;
  float reverse_speed_rpm;
} motor_pp1_plan_t;

static motor_pp0_plan_t Motor0_stcPpPlan0 = {0};
static motor_pp1_plan_t Motor0_stcPpPlan1 = {0};

static int32_t Motor_PpAbsDiffI32(int32_t a, int32_t b)
{
  int64_t diff = (int64_t)a - (int64_t)b;
  diff = (diff >= 0) ? diff : -diff;

  return (diff > 2147483647LL) ? 2147483647 : (int32_t)diff;
}

static float Motor_PpSqrtF(float value)
{
  /* 固定6次牛顿迭代对大输入未收敛，会高估制动速度；使用标准单精度平方根。 */
  return value > 0.0f ? sqrtf(value) : 0.0f;
}

static int32_t Motor_PpLimitProfileVelocity(uint32_t profile_velocity)
{
  int32_t motor_speed_limit_rpm = ui_M0_i32SpdRpmMax >> 8; /* Q8 -> Q0 rpm */

  if (motor_speed_limit_rpm <= 0)
    return 0;
  if (profile_velocity > (uint32_t)motor_speed_limit_rpm)
    return motor_speed_limit_rpm;

  return (int32_t)profile_velocity;
}

static int32_t Motor_PpSpeedLimitByDistance(uint32_t acc_rpm_s, int32_t distance_q19)
{
  /* MU128是输出轴Q19位置，规划速度/加速度是电机侧，先换成电机圈数。 */
  float distance_rev = (float)distance_q19 * (float)OVelo2Ivelo_Factor / 524288.0f;
  float rpm = Motor_PpSqrtF(120.0f * (float)acc_rpm_s * distance_rev);

  return (int32_t)rpm;
}

static int32_t Motor_PpMinI32(int32_t a, int32_t b)
{
  return (a < b) ? a : b;
}

static float Motor_PpCalcPeakSpeedRpm(int32_t distance_q19, int32_t profile_limit_rpm,
                                      uint32_t acc_rpm_s, uint32_t dec_rpm_s)
{
  float distance_rev;
  float profile_speed;
  float full_speed_distance_rev;
  float peak_speed;

  if((distance_q19 <= 0) || (profile_limit_rpm <= 0) || (acc_rpm_s == 0) || (dec_rpm_s == 0))
  {
    return 0.0f;
  }

  /* 与电机侧rpm、rpm/s保持同一轴侧，复用现有减速比。 */
  distance_rev = (float)distance_q19 * (float)OVelo2Ivelo_Factor / 524288.0f;
  profile_speed = (float)profile_limit_rpm;
  full_speed_distance_rev =
    (profile_speed * profile_speed) / (120.0f * (float)acc_rpm_s) +
    (profile_speed * profile_speed) / (120.0f * (float)dec_rpm_s);

  if(distance_rev > full_speed_distance_rev)
  {
    return profile_speed;
  }

  peak_speed = Motor_PpSqrtF(distance_rev * 120.0f *
               (float)acc_rpm_s * (float)dec_rpm_s /
               ((float)acc_rpm_s + (float)dec_rpm_s));

  return (peak_speed > profile_speed) ? profile_speed : peak_speed;
}

static void Motor_ApplyPositionSpeedLimit(int32_t speed_limit_rpm)
{
  Motor0_stcRunPar.i32CmdSpdRpmMax = speed_limit_rpm << 8; // Q0→Q8
  Motor0_stcPidQ15_PosReg.i32_OutMax = speed_limit_rpm;     // PID 保持 Q0
  Motor0_stcPidQ15_PosReg.i32_OutMin = -speed_limit_rpm;
  Motor0_stcPidQ15_PosReg.i32_IOutMax = speed_limit_rpm;
  Motor0_stcPidQ15_PosReg.i32_IOutMin = -speed_limit_rpm;
}

static int32_t Motor_PpCalcSpeedLimit(int32_t actual_position)
{
  int32_t profile_limit = Motor_PpLimitProfileVelocity(Motor0_stcPpPlan0.profile_velocity);
  int32_t remain_distance = Motor_PpAbsDiffI32(Motor0_stcPpPlan0.target_position, actual_position);
  int32_t travel_distance = Motor_PpAbsDiffI32(actual_position, Motor0_stcPpPlan0.start_position);
  int32_t acc_limit;
  int32_t dec_limit;
  int32_t speed_limit;
  int32_t min_start_limit;

  if((profile_limit == 0) || (Motor0_stcPpPlan0.profile_acc == 0) || (Motor0_stcPpPlan0.profile_dec == 0))
  {
    return profile_limit;
  }

  if(travel_distance > Motor0_stcPpPlan0.total_distance)
  {
    travel_distance = Motor0_stcPpPlan0.total_distance;
  }

  acc_limit = Motor_PpSpeedLimitByDistance(Motor0_stcPpPlan0.profile_acc, travel_distance);
  dec_limit = Motor_PpSpeedLimitByDistance(Motor0_stcPpPlan0.profile_dec, remain_distance);
  speed_limit = Motor_PpMinI32(profile_limit, Motor_PpMinI32(acc_limit, dec_limit));

  min_start_limit = (int32_t)(Motor0_stcPpPlan0.profile_acc / 1000U);
  if(min_start_limit < 1)
  {
    min_start_limit = 1;
  }

  if((remain_distance > 500) && (speed_limit < min_start_limit))
  {
    speed_limit = min_start_limit;
  }

  return speed_limit;
}

static void Motor_PpResetPositionPid(void)
{
  Motor0_stcPidQ15_PosReg.i32_Pout = 0;
  Motor0_stcPidQ15_PosReg.i32_Iout = 0;
  Motor0_stcPidQ15_PosReg.i32_Out = 0;
  Motor0_stcPidQ15_PosReg.i32_OutPre = 0;
  Motor0_stcPidQ15_PosReg.i32QN_Iout = 0;
}

static void Motor_Pp1UpdateSpeed(int32_t actual_position)
{
  int32_t remain_distance = Motor_PpAbsDiffI32(Motor0_stcPpPlan1.target_position, actual_position);
  float speed_limit_rpm;
  float acc_step_rpm;
  float dec_step_rpm;

  if(remain_distance <= PP_ARRIVE_THRESHOLD)
  {
    Motor0_stcPpPlan1.plan_speed_rpm = 0.0f;
    Motor0_stcPpPlan1.startup_accel = 0U;
    Motor0_SetPositionSpeedPiProgress(1.0f);
    return;
  }

  /* 按剩余距离连续计算制动速度，不再用固定500码提前量减到零。
   * 输出轴距离先换成电机侧；仍按6083/6084逐周期加减速。 */
  speed_limit_rpm = Motor_PpSqrtF((float)remain_distance *
                    (float)OVelo2Ivelo_Factor * 120.0f *
                    (float)Motor0_stcPpPlan1.profile_dec / 524288.0f);
  if(speed_limit_rpm > Motor0_stcPpPlan1.peak_speed_rpm)
    speed_limit_rpm = Motor0_stcPpPlan1.peak_speed_rpm;

  acc_step_rpm = (float)Motor0_stcPpPlan1.profile_acc / 1000.0f;
  dec_step_rpm = (float)Motor0_stcPpPlan1.profile_dec / 1000.0f;

  if(Motor0_stcPpPlan1.plan_speed_rpm > speed_limit_rpm)
  {
    Motor0_stcPpPlan1.startup_accel = 0U;
    Motor0_stcPpPlan1.plan_speed_rpm -= dec_step_rpm;
    if(Motor0_stcPpPlan1.plan_speed_rpm < speed_limit_rpm)
      Motor0_stcPpPlan1.plan_speed_rpm = speed_limit_rpm;
  }
  else
  {
    Motor0_stcPpPlan1.plan_speed_rpm += acc_step_rpm;
    if(Motor0_stcPpPlan1.plan_speed_rpm > speed_limit_rpm)
      Motor0_stcPpPlan1.plan_speed_rpm = speed_limit_rpm;
  }

  if(Motor0_stcPpPlan1.plan_speed_rpm > Motor0_stcPpPlan1.peak_speed_rpm)
  {
    Motor0_stcPpPlan1.plan_speed_rpm = Motor0_stcPpPlan1.peak_speed_rpm;
  }
  else if(Motor0_stcPpPlan1.plan_speed_rpm < 0.0f)
  {
    Motor0_stcPpPlan1.plan_speed_rpm = 0.0f;
  }

  if (Motor0_stcPpPlan1.plan_speed_rpm >= speed_limit_rpm)
    Motor0_stcPpPlan1.startup_accel = 0U;
  /* 用规划速度而非实际速度调度，避免测速波动反复切换增益。 */
  Motor0_SetPositionSpeedPiProgress(Motor0_stcPpPlan1.startup_accel ?
    Motor0_stcPpPlan1.plan_speed_rpm / Motor0_stcPpPlan1.peak_speed_rpm : 1.0f);
}

static int32_t Motor_Pp1CalcVirtualTarget(int32_t actual_position)
{
  float speed_cmd_rpm = (float)Motor0_stcPpPlan1.direction * Motor0_stcPpPlan1.plan_speed_rpm;
  int32_t kp = Motor0_stcPidQ15_PosReg.i32QN_Kp;
  int64_t pos_error_q19;
  int64_t virtual_target;

  if((Motor0_stcPpPlan1.plan_speed_rpm <= 0.0f) || (kp <= 0))
  {
    return Motor0_stcPpPlan1.target_position;
  }

  /* 位置PI输出=P+I，反推P时扣除已有积分，避免积分抵消纠偏或推高速度。
   * 先换成Q19误差再取整，保留不足1 rpm的规划精度。 */
  pos_error_q19 = (int64_t)((speed_cmd_rpm -
                   (float)Motor0_stcPidQ15_PosReg.i32_Iout) * 131072.0f / (float)kp);
  virtual_target = (int64_t)actual_position + pos_error_q19;

  if(Motor0_stcPpPlan1.direction > 0)
  {
    if(virtual_target > Motor0_stcPpPlan1.target_position)
    {
      virtual_target = Motor0_stcPpPlan1.target_position;
    }
  }
  else
  {
    if(virtual_target < Motor0_stcPpPlan1.target_position)
    {
      virtual_target = Motor0_stcPpPlan1.target_position;
    }
  }

  /* 保留最终目标侧的限幅；允许P项反向抵消同向积分，不能钳回实际位置。 */
  if(virtual_target > INT32_MAX) virtual_target = INT32_MAX;
  if(virtual_target < INT32_MIN) virtual_target = INT32_MIN;
  return (int32_t)virtual_target;
}

// PP模式实验版：目标位置直接给位置环，按6081/6083/6084动态限制位置环输出速度
void Motor_SetPpTarget0(int32_t TargetPosition, uint32_t ProfileVelocity, uint32_t acc, uint32_t dec)
{
  uint8_t new_plan =
    (Motor0_stcPpPlan0.active == 0) ||
    (Set_CtrlMode != FOC_POS) ||
    (Motor0_stcPpPlan0.target_position != TargetPosition) ||
    (Motor0_stcPpPlan0.profile_velocity != ProfileVelocity) ||
    (Motor0_stcPpPlan0.profile_acc != acc) ||
    (Motor0_stcPpPlan0.profile_dec != dec);

  Motor_Pp2Reset();
  Motor0_SetPositionSpeedPiProgress(1.0f);
  Motor_PreparePositionModeEntry();
  Set_CtrlMode = FOC_POS;
  Motor0_stcRunPar.u8ChangeSpeedEn = 1;
  Set_MechPos = (float)TargetPosition / 524288.0f;
  Motor0_u8PosModeTargetValid = 1;

  if(new_plan)
  {
    Motor0_stcPpPlan0.active = 1;
    Motor0_stcPpPlan0.target_reached = 0;
    g_u8PpTargetReached = 0;
    Motor0_stcPpPlan0.target_position = TargetPosition;
    Motor0_stcPpPlan0.start_position = Motor0_stcAngleSensor.i32MechAngleValue;
    Motor0_stcPpPlan0.total_distance = Motor_PpAbsDiffI32(TargetPosition, Motor0_stcPpPlan0.start_position);
    Motor0_stcPpPlan0.profile_velocity = ProfileVelocity;
    Motor0_stcPpPlan0.profile_acc = acc;
    Motor0_stcPpPlan0.profile_dec = dec;
    Motor_PpResetPositionPid();
  }

  if(Motor_PpAbsDiffI32(TargetPosition, Motor0_stcAngleSensor.i32MechAngleValue) <= PP_ARRIVE_THRESHOLD)
  {
    Motor0_stcPpPlan0.target_reached = 1;
    g_u8PpTargetReached = 1;
  }
  else
  {
    Motor0_stcPpPlan0.target_reached = 0;
    g_u8PpTargetReached = 0;
  }

  Motor_ApplyPositionSpeedLimit(Motor_PpCalcSpeedLimit(Motor0_stcAngleSensor.i32MechAngleValue));
  Motor0_stcRunPar.i32Q22_TargetWmIncTs = Motor_AccelerationToQ22((float)acc / 60.0f);
  Motor0_stcRunPar.i32Q22_TargetWmDecTs = Motor_AccelerationToQ22((float)dec / 60.0f);
}

uint8_t Motor_PpTargetReached0(void)
{
  return Motor0_stcPpPlan0.target_reached || Motor0_stcPpPlan1.target_reached;
}

uint8_t Motor_PpTargetReached1(void)
{
  return Motor0_stcPpPlan1.target_reached;
}

static uint8_t Motor_PpTargetReachedN(int n)
{
  if (n == 0)
    return Motor0_stcPpPlan0.target_reached;
  else
    return Motor0_stcPpPlan1.target_reached;
}

// PP模式实验版1：规划速度，再反推位置环虚拟目标位置，使位置环输出接近规划速度
void Motor_SetPpTarget1(int32_t TargetPosition, uint32_t ProfileVelocity, uint32_t acc, uint32_t dec)
{
  int32_t actual_position = Motor0_stcAngleSensor.i32MechAngleValue;
  int32_t profile_velocity_limit = Motor_PpLimitProfileVelocity(ProfileVelocity);
  int32_t virtual_target;
  /* 越过目标且离开到位窗口后，按剩余误差重新规划方向。
   * 正在反向减速时先完成原流程，避免每周期重置制动速度。 */
  uint8_t direction_changed =
    (Motor0_stcPpPlan1.reversing == 0U) &&
    (Motor_PpAbsDiffI32(TargetPosition, actual_position) > PP_ARRIVE_THRESHOLD) &&
    (Motor0_stcPpPlan1.direction != ((TargetPosition > actual_position) ? 1 : -1));
  uint8_t new_plan =
    direction_changed ||
    (Motor0_stcPpPlan1.active == 0) ||
    (Set_CtrlMode != FOC_POS) ||
    /* ±1/±2分档最多变化4码，只更新终点，不重启轨迹和清积分。 */
    (Motor_PpAbsDiffI32(Motor0_stcPpPlan1.target_position, TargetPosition) > 4) ||
    (Motor0_stcPpPlan1.profile_velocity != ProfileVelocity) ||
    (Motor0_stcPpPlan1.profile_acc != acc) ||
    (Motor0_stcPpPlan1.profile_dec != dec);

  Motor_Pp2Reset();
  Motor_PreparePositionModeEntry();
  Set_CtrlMode = FOC_POS;
  Motor0_u8PosModeTargetValid = 1;
  Set_Spd = 0;
  Motor0_stcRunPar.u8ChangeSpeedEn = 0;
  Motor0_stcRunPar.i32Q22_TargetWmIncTs = Motor_AccelerationToQ22((float)acc / 60.0f);
  Motor0_stcRunPar.i32Q22_TargetWmDecTs = Motor_AccelerationToQ22((float)dec / 60.0f);
  Motor_ApplyPositionSpeedLimit(profile_velocity_limit);

  /*
   * 轨迹速度、加速度或减速度为0时无法生成有效轨迹。该情况不能按
   * “已经到位”处理，否则大位置偏差会在恢复全速限幅后把位置环输出
   * 推到最大值。此处取消轨迹、锁定当前反馈位置并立即清零速度给定。
   */
  if((profile_velocity_limit == 0) || (acc == 0) || (dec == 0))
  {
    Motor0_SetPositionSpeedPiProgress(1.0f);
    Motor0_stcPpPlan1.active = 0;
    Motor0_stcPpPlan1.plan_speed_rpm = 0.0f;
    Motor0_stcPpPlan1.peak_speed_rpm = 0.0f;
    Motor0_stcPpPlan1.startup_accel = 0U;
    Set_MechPos = (float)actual_position / 524288.0f;
    Motor0_u8PosModeTargetValid = 1;
    Motor_ApplyPositionSpeedLimit(0);
    Motor0_stcRunPar.i32Q22_TargetWmIncTs = 0;
    Motor0_stcRunPar.i32Q22_TargetWmDecTs = 0;
    Motor_PpResetPositionPid();
    Motor0_stcRunPar.i32CmdSpdRpm = 0;
    Motor0_stcRunPar.u32CmdSpdRpm = 0;
    Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
    Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = 0;
    Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = 0;
    Motor0_stcRunPar.i32TargetSpdRpm = 0;
    return;
  }

  if(new_plan)
  {
    uint8_t pos_changed = (Motor0_stcPpPlan1.target_position != TargetPosition);
    int32_t new_direction = (TargetPosition >= actual_position) ? 1 : -1;
    int32_t actual_speed_rpm = Motor0_stcRunPar.i32SpdRpmLpf;
    Motor0_stcPpPlan1.active = 1;
    Motor0_stcPpPlan1.target_reached = 0;
    g_u8PpTargetReached = 0;
    Motor0_stcPpPlan1.target_position = TargetPosition;
    Motor0_stcPpPlan1.start_position = actual_position;
    Motor0_stcPpPlan1.total_distance = Motor_PpAbsDiffI32(TargetPosition, actual_position);
    Motor0_stcPpPlan1.direction = new_direction;
    Motor0_stcPpPlan1.profile_velocity = ProfileVelocity;
    Motor0_stcPpPlan1.profile_acc = acc;
    Motor0_stcPpPlan1.profile_dec = dec;
    Motor0_stcPpPlan1.plan_speed_rpm = 0.0f;
    Motor0_stcPpPlan1.startup_accel = 1U;
    Motor0_stcPpPlan1.reversing =
      (((actual_speed_rpm > 5) && (new_direction < 0)) ||
       ((actual_speed_rpm < -5) && (new_direction > 0))) ? 1U : 0U;
    Motor0_stcPpPlan1.reverse_direction = (actual_speed_rpm >= 0) ? 1 : -1;
    Motor0_stcPpPlan1.reverse_speed_rpm =
      (actual_speed_rpm >= 0) ? (float)actual_speed_rpm : (float)(-actual_speed_rpm);
    Motor0_stcPpPlan1.peak_speed_rpm =
      Motor_PpCalcPeakSpeedRpm(Motor0_stcPpPlan1.total_distance, profile_velocity_limit, acc, dec);
    /* 方向修正时清位置积分，避免旧方向积分抵消新的纠偏速度。
     * 速度环状态仍沿用原流程，保留带载保持电流。 */
    if (pos_changed || direction_changed)
      Motor_PpResetPositionPid();
  }

  /* 微调终点同样立即生效，但不改变当前规划速度。 */
  Motor0_stcPpPlan1.target_position = TargetPosition;

  if(Motor_PpAbsDiffI32(TargetPosition, actual_position) <= PP_ARRIVE_THRESHOLD)
  {
    /* 首次切到最终位置时去掉规划阶段的积分速度，避免零误差仍继续前冲。
     * 只清位置积分；速度PI保留带载保持电流，到位保持期间允许重新积分。 */
    if(Motor0_stcPpPlan1.target_reached == 0U)
    {
      Motor0_stcPidQ15_PosReg.i32_Iout = 0;
      Motor0_stcPidQ15_PosReg.i32QN_Iout = 0;
    }
    Motor0_stcPpPlan1.target_reached = 1;
    g_u8PpTargetReached = 1;
    Motor0_stcPpPlan1.plan_speed_rpm = 0.0f;
    Motor0_stcPpPlan1.startup_accel = 0U;
    Set_MechPos = (float)TargetPosition / 524288.0f;
    Motor0_SetPositionSpeedPiProgress(1.0f);
    Motor0_u8PosModeTargetValid = 1;
    Motor_ApplyPositionSpeedLimit(profile_velocity_limit);
    /* 到位后继续闭环保持，不反复清位置积分。 */
    return;
  }

  Motor0_stcPpPlan1.target_reached = 0;
  g_u8PpTargetReached = 0;

  /* A new target on the opposite side must not flip the speed command while
     the rotor is still moving in the old direction.  Ramp the old-direction
     command to zero with 0x6084, wait for measured speed to settle, then let
     the normal planner accelerate toward the new target with 0x6083. */
  if(Motor0_stcPpPlan1.reversing)
  {
    float dec_step_rpm = (float)Motor0_stcPpPlan1.profile_dec / 1000.0f;
    int32_t measured_speed_rpm = Motor0_stcRunPar.i32SpdRpmLpf;
    int32_t kp = Motor0_stcPidQ15_PosReg.i32QN_Kp;
    int32_t reverse_cmd_rpm;
    int64_t reverse_error_q15;

    Motor0_SetPositionSpeedPiProgress(1.0f);
    if(Motor0_stcPpPlan1.reverse_speed_rpm > dec_step_rpm)
      Motor0_stcPpPlan1.reverse_speed_rpm -= dec_step_rpm;
    else
      Motor0_stcPpPlan1.reverse_speed_rpm = 0.0f;

    reverse_cmd_rpm = (int32_t)((float)Motor0_stcPpPlan1.reverse_direction *
                                Motor0_stcPpPlan1.reverse_speed_rpm);
    if(kp > 0)
    {
      /* 制动阶段同样按P+I反推，零速指令不能叠加遗留位置积分。 */
      reverse_error_q15 = (((int64_t)reverse_cmd_rpm -
                           (int64_t)Motor0_stcPidQ15_PosReg.i32_Iout) * 32768LL) / (int64_t)kp;
      virtual_target = (int32_t)((int64_t)actual_position + reverse_error_q15 * 4LL);
    }
    else
    {
      virtual_target = actual_position;
    }

    Set_MechPos = (float)virtual_target / 524288.0f;
    Motor0_u8PosModeTargetValid = 1;

    if(Motor0_stcPpPlan1.reverse_speed_rpm <= 0.0f &&
       measured_speed_rpm <= 5 && measured_speed_rpm >= -5)
    {
      Motor0_stcPpPlan1.reversing = 0U;
      Motor_PpResetPositionPid();
      /* 只复位位置规划状态；保留零速时抵抗负载的速度PI电流。 */
    }
    return;
  }

  Motor_Pp1UpdateSpeed(actual_position);
  virtual_target = Motor_Pp1CalcVirtualTarget(actual_position);

  Set_MechPos = (float)virtual_target / 524288.0f;
  /* 不清积分: 让I项自然累积消除稳态误差, CSP模式准就是因为没清 */
}

/* PP2：七段S型位置规划，爬升时间在motor_SetRunMode.h中配置。
 * 6081限制电机rpm，6083/6084限制电机rpm/s；位置仍为输出轴Q19。
 * 短行程会缩短恒加速度/匀速段，并自动降低峰值速度。 */
static void Motor_Pp2Reset(void)
{
  Motor0_stcPpPlan2.active = 0U;
  Motor0_stcPpPlan2.target_reached = 0U;
  Motor0_SetPositionSpeedFeedforward(0);
}

/* 加速/减速段总时间；低速无恒加速度段，高速达到加速度上限。 */
static double Motor_Pp2RampTime(double speed, double acceleration)
{
  double time_to_speed = speed / (double)acceleration;
  if (time_to_speed < PP2_JERK_TIME_S)
    return 2.0 * sqrt(time_to_speed * PP2_JERK_TIME_S);
  return time_to_speed + PP2_JERK_TIME_S;
}

/* 加速/减速的平均速度均为峰值的一半，rpm除60换成电机圈数。 */
static double Motor_Pp2RampDistance(double speed, double acc, double dec)
{
  return speed * (Motor_Pp2RampTime(speed, acc) +
                  Motor_Pp2RampTime(speed, dec)) / 120.0;
}

static void Motor_Pp2StartPlan(double speed_limit_rpm)
{
  motor_pp2_plan_t *plan = &Motor0_stcPpPlan2;
  double distance = fabs((double)plan->target_position - plan->position_q19) *
                    (double)OVelo2Ivelo_Factor / 524288.0;
  double low = 0.0, high = (double)speed_limit_rpm;
  double acc_time, dec_time;
  double direction = ((double)plan->target_position >= plan->position_q19) ? 1.0 : -1.0;
  uint8_t i;

  plan->braking = 0U;
  plan->speed_rpm = 0.0;
  plan->acceleration_rpm_s = 0.0;
  plan->phase = PP2_FINISHED;
  if (distance == 0.0)
    return;

  /* 短行程无匀速段：二分求能在当前距离内完成加减速的峰值。 */
  if (Motor_Pp2RampDistance(high, plan->profile_acc, plan->profile_dec) > distance)
  {
    for (i = 0U; i < 24U; ++i)
    {
      double middle = (low + high) * 0.5;
      if (Motor_Pp2RampDistance(middle, plan->profile_acc, plan->profile_dec) > distance)
        high = middle;
      else
        low = middle;
    }
    high = low;
  }
  plan->peak_speed_rpm = high;
  acc_time = Motor_Pp2RampTime(high, plan->profile_acc);
  dec_time = Motor_Pp2RampTime(high, plan->profile_dec);
  /* 加速：爬升/恒加速/收回；减速对称分三段。低速时中间段为0。 */
  plan->phase_time_s[0] = plan->phase_time_s[2] = fmin(PP2_JERK_TIME_S, acc_time * 0.5);
  plan->phase_time_s[1] = fmax(0.0, acc_time - 2.0 * plan->phase_time_s[0]);
  plan->phase_time_s[PP2_CRUISE] = fmax(0.0, (distance - Motor_Pp2RampDistance(
      high, plan->profile_acc, plan->profile_dec)) * 60.0 / high);
  plan->phase_time_s[4] = plan->phase_time_s[6] = fmin(PP2_JERK_TIME_S, dec_time * 0.5);
  plan->phase_time_s[5] = fmax(0.0, dec_time - 2.0 * plan->phase_time_s[4]);
  plan->phase_jerk[0] = direction * (double)plan->profile_acc / PP2_JERK_TIME_S;
  plan->phase_jerk[1] = plan->phase_jerk[PP2_CRUISE] = plan->phase_jerk[5] = 0.0;
  plan->phase_jerk[2] = -plan->phase_jerk[0];
  plan->phase_jerk[4] = -direction * (double)plan->profile_dec / PP2_JERK_TIME_S;
  plan->phase_jerk[6] = -plan->phase_jerk[4];
  plan->phase = 0U;
  plan->remaining_s = plan->phase_time_s[0];
}

/* 三段制动：增加减速度 → 恒减速（可为0）→ 减速度回到0。
 * 从已有速度/加速度连续接入，不翻转速度或清掉承载电流。
 * 使用旧段的制动限制；新参数在停稳后的新轨迹生效。 */
static void Motor_Pp2StartBrake(double dec)
{
  motor_pp2_plan_t *plan = &Motor0_stcPpPlan2;
  double direction = (plan->speed_rpm >= 0.0) ? 1.0 : -1.0;
  double speed = fabs(plan->speed_rpm);
  double acceleration = direction * plan->acceleration_rpm_s; /* >0仍加速，<0已减速。 */
  double jerk = fmax((double)dec / PP2_JERK_TIME_S,
                    fmax(fabs(plan->phase_jerk[0]), fabs(plan->phase_jerk[4])));
  double peak_dec, constant_time = 0.0;
  double dec_limit = fmax((double)dec, -acceleration);
  uint8_t i;

  /* 已在减速末段时，保证收回加速度前不会把速度积分成反向。 */
  if (acceleration < 0.0)
    jerk = fmax(jerk, acceleration * acceleration / (2.0 * speed));
  peak_dec = sqrt(jerk * speed + 0.5 * acceleration * acceleration);
  /* 两个变加速度段不足以刹停时，才增加中间的恒减速段。 */
  if (peak_dec > dec_limit)
  {
    peak_dec = dec_limit;
    constant_time = (speed + (acceleration * acceleration -
                     2.0 * peak_dec * peak_dec) / (2.0 * jerk)) / peak_dec;
  }
  for (i = 0U; i < PP2_FINISHED; ++i)
    plan->phase_time_s[i] = plan->phase_jerk[i] = 0.0;
  plan->phase_time_s[0] = fmax(0.0, (acceleration + peak_dec) / jerk);
  plan->phase_time_s[1] = fmax(0.0, constant_time);
  plan->phase_time_s[2] = peak_dec / jerk;
  plan->phase_jerk[0] = -direction * jerk;
  plan->phase_jerk[2] = direction * jerk;
  plan->braking = 1U;
  plan->phase = 0U;
  plan->remaining_s = plan->phase_time_s[0];
}

/* 每次按真实调用周期积分；一次调用可跨越多个短段，不丢剩余时间。
 * 使用段内解析式，避免简单欧拉积分导致终点误差和加速度跳变。 */
static void Motor_Pp2Step(double cycle_s)
{
  motor_pp2_plan_t *plan = &Motor0_stcPpPlan2;
  while (cycle_s > 0.0 && plan->phase < PP2_FINISHED)
  {
    double step = fmin(cycle_s, plan->remaining_s);
    double jerk = plan->phase_jerk[plan->phase];
    double displacement = plan->speed_rpm * step +
        plan->acceleration_rpm_s * step * step * 0.5 + jerk * step * step * step / 6.0;
    plan->position_q19 += displacement * 524288.0 / (60.0 * (double)OVelo2Ivelo_Factor);
    plan->speed_rpm += plan->acceleration_rpm_s * step + jerk * step * step * 0.5;
    plan->acceleration_rpm_s += jerk * step;
    cycle_s -= step;
    plan->remaining_s -= step;
    if (plan->remaining_s <= 0.0)
    {
      ++plan->phase;
      if (plan->phase == PP2_CRUISE)
      {
        plan->acceleration_rpm_s = 0.0; /* 匀速段不积累浮点加速度尾差。 */
        if (plan->braking != 0U)
          plan->phase = PP2_FINISHED;
        else
          plan->speed_rpm = (plan->phase_jerk[0] > 0.0) ?
              plan->peak_speed_rpm : -plan->peak_speed_rpm;
      }
      if (plan->phase < PP2_FINISHED)
        plan->remaining_s = plan->phase_time_s[plan->phase];
    }
  }
  if (plan->phase == PP2_FINISHED)
  {
    plan->speed_rpm = 0.0;
    plan->acceleration_rpm_s = 0.0;
    if (plan->braking == 0U)
      plan->position_q19 = (double)plan->target_position; /* 消除浮点尾差。 */
  }
}

uint8_t Motor_PpTargetReached2(void)
{
  return Motor0_stcPpPlan2.target_reached;
}

/* 无效轮廓：取消规划并锁定当前位置；不清速度PI的承载电流。 */
static void Motor_Pp2CancelAtPosition(int32_t position)
{
  Motor_Pp2Reset();
  g_u8PpTargetReached = 0U;
  Motor0_SetPositionSpeedPiProgress(1.0f);
  Set_MechPos = (float)position / 524288.0f;
  Motor_ApplyPositionSpeedLimit(0);
  Motor_PpResetPositionPid();
  Motor0_stcRunPar.i32CmdSpdRpm = 0;
  Motor0_stcRunPar.u32CmdSpdRpm = 0U;
  Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
  Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = 0;
  Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = 0;
  Motor0_stcRunPar.i32TargetSpdRpm = 0;
}

/* 下发规划位置并判断实际到位；曲线结束不等于电机已到位。 */
static void Motor_Pp2ApplyPosition(int32_t actual_position)
{
  motor_pp2_plan_t *plan = &Motor0_stcPpPlan2;
  uint8_t reached = (plan->braking == 0U && plan->phase == PP2_FINISHED &&
      Motor_PpAbsDiffI32(plan->target_position, actual_position) <= PP_ARRIVE_THRESHOLD);

  Motor0_SetPositionSpeedPiProgress((plan->braking == 0U && plan->phase < PP2_CRUISE) ?
      (float)(fabs(plan->speed_rpm) / plan->peak_speed_rpm) : 1.0f);
  if (plan->position_q19 > INT32_MAX) plan->position_q19 = INT32_MAX;
  if (plan->position_q19 < INT32_MIN) plan->position_q19 = INT32_MIN;
  Set_MechPos = (float)(plan->position_q19 / 524288.0);
  Motor0_SetPositionSpeedFeedforward((Motor0_stcRunPar.u8StartupCompleteFlag == 1U) ?
                                    Q8(plan->speed_rpm) : 0);
  if (reached != 0U && plan->target_reached == 0U)
  {
    Motor0_stcPidQ15_PosReg.i32_Iout = 0;
    Motor0_stcPidQ15_PosReg.i32QN_Iout = 0;
  }
  plan->target_reached = reached;
  g_u8PpTargetReached = reached;
}

/* PP2入口：接收目标 → 推进S曲线 → 下发位置及速度前馈。
 * EtherCAT传实际DC周期us；CAN仍调用原PP1。 */
void Motor_SetPpTarget2(int32_t TargetPosition, double ProfileVelocity,
                      double acc, double dec, uint32_t cycle_time_us)
{
  motor_pp2_plan_t *plan = &Motor0_stcPpPlan2;
  int32_t actual_position = Motor0_stcAngleSensor.i32MechAngleValue;
  double speed_limit = fmin(ProfileVelocity, (double)(ui_M0_i32SpdRpmMax >> 8));
  uint8_t new_plan = (plan->active == 0U) || (Set_CtrlMode != FOC_POS) ||
      (Motor_PpAbsDiffI32(plan->target_position, TargetPosition) > 4) ||
      (plan->profile_velocity != ProfileVelocity) ||
      (plan->profile_acc != acc) || (plan->profile_dec != dec);

  if (plan->active == 0U || Set_CtrlMode != FOC_POS)
  {
    plan->position_q19 = (double)actual_position;
    plan->speed_rpm = (double)Motor0_stcRunPar.i32SpdRpmLpf;
    if (fabs(plan->speed_rpm) <= 5.0) plan->speed_rpm = 0.0;
    plan->acceleration_rpm_s = 0.0;
    plan->phase_jerk[0] = plan->phase_jerk[4] = 0.0;
  }
  Motor_PreparePositionModeEntry();
  Set_CtrlMode = FOC_POS;
  Set_Spd = 0;
  Motor0_u8PosModeTargetValid = 1U;
  Motor0_stcPpPlan1.active = 0U;
  Motor0_stcRunPar.u8ChangeSpeedEn = 0U;
  Motor_ApplyPositionSpeedLimit((int32_t)ceil(fmax(0.0, speed_limit)));

  /* 无效参数锁定当前位置，禁止把零速度/零加减速当成到位。 */
  if (!(speed_limit > 0.0) || !(acc > 0.0) || !(dec > 0.0))
  {
    Motor_Pp2CancelAtPosition(actual_position);
    return;
  }
  if (new_plan)
  {
    double brake_dec = (plan->active != 0U) ? plan->profile_dec : dec;
    plan->active = 1U;
    plan->target_reached = 0U;
    plan->target_position = TargetPosition;
    plan->profile_velocity = ProfileVelocity;
    plan->profile_acc = acc;
    plan->profile_dec = dec;
    if (fabs(plan->speed_rpm) > 0.0)
      Motor_Pp2StartBrake(brake_dec);
    else if (Motor0_stcRunPar.i32SpdRpmLpf < -5 || Motor0_stcRunPar.i32SpdRpmLpf > 5)
    {
      /* 规划已结束但电机未停稳：先保持旧终点，不直接起反向曲线。 */
      plan->braking = 1U;
      plan->phase = PP2_FINISHED;
    }
    else
      Motor_Pp2StartPlan(speed_limit);
  }
  plan->target_position = TargetPosition; /* ±1/±2微调终点不重启曲线。 */
  /* 底层启动未完成时不推进曲线，防止使能延时吞掉S型起步段。 */
  if (Motor0_stcRunPar.u8StartupCompleteFlag == 1U)
    Motor_Pp2Step((double)((cycle_time_us != 0U) ? cycle_time_us : 1000U) / 1000000.0);

  if (plan->braking != 0U && plan->phase == PP2_FINISHED &&
      Motor0_stcRunPar.i32SpdRpmLpf >= -5 && Motor0_stcRunPar.i32SpdRpmLpf <= 5)
    Motor_Pp2StartPlan(speed_limit); /* 保留制动终点，位置需求连续。 */

  Motor_Pp2ApplyPosition(actual_position);
}

//PV模式下输入目标速度，单位rpm，正反转由正负号控制,输入加速度和减速度，单位rpm/s
void Motor_SetPvTarget(float TargetVelocity,float acc,float dec)
{
  Motor_Pp2Reset();
  Set_CtrlMode = FOC_SPEED;
  Motor0_u8SpeedRampRequest = 1U;
   Motor0_stcRunPar.u8ChangeSpeedEn = 1;

       // rpm/s -> Hz/s(rps/s)
    // 0x6083/0x6084 未设置(=0)时用默认加速度，避免斜坡步进为0导致Target直接阶跃
    float SpdAccHz = (float)acc / 60.0f;
    float SpdDecHz = (float)dec / 60.0f;
    if (SpdAccHz <= 0.0f) SpdAccHz = ui_M0_f32SpdAccHz;
    if (SpdDecHz <= 0.0f) SpdDecHz = ui_M0_f32SpdDecHz;

    // 1ms周期速度斜坡步进，单位 Q22 Hz/tick(rps/ms)
    Motor0_stcRunPar.i32Q22_TargetWmIncTs = Motor_AccelerationToQ22(SpdAccHz);
    Motor0_stcRunPar.i32Q22_TargetWmDecTs = Motor_AccelerationToQ22(SpdDecHz);

  Set_Spd = TargetVelocity;
}
void Motor_SetPtTarget(int32_t TargetTorque)
{
  Motor_Pp2Reset();
  Set_CtrlMode = FOC_TORQUE;
  Set_Iq = TargetTorque;
}
void Motor_SetCspTarget(int32_t TargetPosition, uint32_t max_speed_rpm)
{
  static int32_t hold_target;
  static uint16_t stable_cycles;
  /* CSP 不用 PP 轮廓速度；取 0x6080 与内部上限，保留最小纠偏速度。 */
  int32_t speed_limit_rpm = ui_M0_i32SpdRpmMax / 256;

  Motor0_SetPositionSpeedPiProgress(1.0f);
  if ((Set_CtrlMode != FOC_POS) ||
      (Motor_PpAbsDiffI32(TargetPosition, hold_target) > CSP_HOLD_TARGET_WINDOW))
  {
    hold_target = TargetPosition;
    stable_cycles = 0U;
  }
  else if (stable_cycles < CSP_HOLD_CONFIRM_CYCLES)
  {
    ++stable_cycles;
  }

  if (speed_limit_rpm < 1)
    speed_limit_rpm = 1;
  if (max_speed_rpm < (uint32_t)speed_limit_rpm)
    speed_limit_rpm = (max_speed_rpm == 0U) ? 1 : (int32_t)max_speed_rpm;

  /* At a stationary target, ease into a low correction speed. Larger
     following error opens the limit continuously, without a 500-count jump. */
  if (stable_cycles >= CSP_HOLD_CONFIRM_CYCLES)
  {
    int32_t error = Motor_PpAbsDiffI32(
        TargetPosition, Motor0_stcAngleSensor.i32MechAngleValue);
    int32_t hold_limit = CSP_HOLD_SPEED_RPM;
    int32_t previous_output = Motor_PpAbsDiffI32(
        Motor0_stcPidQ15_PosReg.i32_Out, 0);

    if (error > CSP_HOLD_ERROR_WINDOW)
      hold_limit += (error - CSP_HOLD_ERROR_WINDOW) /
                    CSP_HOLD_RELEASE_COUNTS_PER_RPM;
    if (previous_output > hold_limit + CSP_HOLD_LIMIT_STEP_RPM)
      hold_limit = previous_output - CSP_HOLD_LIMIT_STEP_RPM;
    if (speed_limit_rpm > hold_limit)
      speed_limit_rpm = hold_limit;
  }

  /* 直接位置保持/跟随不使用PP轨迹；下次PP指令必须重新规划。 */
  Motor_Pp2Reset();
  Motor0_stcPpPlan1.active = 0U;
  Motor_PreparePositionModeEntry();
  Set_CtrlMode = FOC_POS;
  Motor0_stcRunPar.u8ChangeSpeedEn = 0U;
  Motor_ApplyPositionSpeedLimit(speed_limit_rpm);
  Set_MechPos =  (float)(TargetPosition)/524288.0f;
  Motor0_u8PosModeTargetValid = 1;//Q19转float，即0~1为0~2pi或0~360的物理位置
  g_u8PpTargetReached = 1;        // CSP始终跟随指令, 视为到位
}
void Motor_SetCsvTarget(float TargetVelocity)
{
  Motor_Pp2Reset();
   Set_CtrlMode = FOC_SPEED;
  Motor0_u8SpeedRampRequest = 0U;
  Motor0_stcRunPar.u8ChangeSpeedEn = 0;
  Set_Spd = TargetVelocity;

  /* CSV 使用 customer_interface 默认加减速，避免继承旧模式斜坡值 */
  Motor0_stcRunPar.i32Q22_TargetWmIncTs = Motor_AccelerationToQ22(ui_M0_f32SpdAccHz);
  Motor0_stcRunPar.i32Q22_TargetWmDecTs = Motor_AccelerationToQ22(ui_M0_f32SpdDecHz);
}
/* 从实际转速和当前转矩无扰接管，再按0x6085斜坡减速到零。 */
void Motor_StartQuickStop(float deceleration_rpm_s)
{
  int32_t speed_hz_q8 = Motor0_stcRunPar.i32Q8_EstimWmHzf;

  if (Motor0_stcRunPar.u8SpeedPiEn == 0U)
  {
    int32_t iq_q8 = Motor0_stcIdqRef.i32Q8_Xq;
    Motor0_ResetSpeedPidState();
    Motor0_stcPidQ15_SpdReg.i32_Out = iq_q8;
    Motor0_stcPidQ15_SpdReg.i32_OutPre = iq_q8;
  }

  Motor0_stcRunPar.i32Q8_TargetSpeedWmHz = speed_hz_q8;
  Motor0_stcRunPar.i32Q22_TargetSpeedWmHz = speed_hz_q8 * 16384;
  Motor0_stcRunPar.i32TargetSpdRpm = (speed_hz_q8 * 60) >> 8;
  Motor0_stcRunPar.i32CmdSpdRpm = 0;
  Motor0_stcRunPar.u32CmdSpdRpm = 0U;
  Motor0_stcRunPar.i32Q8_CmdSpdHz = 0;
  Motor_SetPvTarget(0, deceleration_rpm_s, deceleration_rpm_s);
}

void Motor_SetCstTarget(int32_t TargetTorque)
{  
  Motor_Pp2Reset();
  Set_CtrlMode = FOC_TORQUE;
  Set_Iq = TargetTorque;
}

uint8_t Motor_CommandStop()
{
  Motor_Pp2Reset();
  if(Motor0_stcRunPar.u8Status == MOTOR_RUNNING)
  {
      Set_RunMode = 2;//进入停机模式(自由停机)
  }
      Set_CtrlMode = NONE_MODE;
  return Motor0_stcRunPar.u8Status == MOTOR_STOP;
}

void Motor_ResetControlCommandState(void)
{
  int32_t actual_position = Motor0_stcAngleSensor.i32MechAngleValue;

  (void)Motor_CommandStop();
  Set_RunMode = STOP_MODE;
  Set_CtrlMode = NONE_MODE;
  Motor0_stcRunPar.u8StopFlag = 1U;
  Set_Ud = 0;
  Set_Uq = 0;
  Set_Id = 0;
  Set_Iq = 0;
  Set_Spd = 0;
  Set_F = 0.0f;
  Set_Pos = 0.0f;

  Motor0_stcPpPlan0.active = 0U;
  Motor0_stcPpPlan0.target_reached = 0U;
  Motor0_stcPpPlan1.active = 0U;
  Motor0_stcPpPlan1.target_reached = 0U;
  Motor0_stcPpPlan1.reversing = 0U;
  g_u8PpTargetReached = 0U;

  Motor_ResetPositionModeState();
  Set_MechPos = (float)actual_position / 524288.0f;
  Motor0_stcPosSet.i32PosAngleTargetValue = actual_position;
  Motor0_ResetSpeedPidState();
  Motor0_SetCstSpeedIqLimit(0U, 0);
  Motor0_stcIdqRef.i32Q8_Xd = 0;
  Motor0_stcIdqRef.i32Q8_Xq = 0;
  Motor0_stcVdqRef.i32Q8_Xd = 0;
  Motor0_stcVdqRef.i32Q8_Xq = 0;
}


