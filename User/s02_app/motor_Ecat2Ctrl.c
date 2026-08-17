#include "h02_app\motor_Ecat2Ctrl.h"
#include "SSC\Src\cia402appl.h"
#include "SSC\Src\union402appl.h"
#include "h03_user\rv_motor_bridge.h"

uint8_t g_u8PpTargetReached = 0;  // PP到位, motor_SetRunMode置位
extern uint8_t g_u8FaultRecoveryCnt;  // 全局故障恢复计数, 定义在protect.c

/////////////////////////////////////////////////////////////////////////////////////////
/**YQY.030035——260403
 \brief    CiA402_RealMotionControl
 \brief this functions provides an simple feedback functionality
*////////////////////////////////////////////////////////////////////////////////////////
void CiA402_RealMotionControl(TCiA402Axis *axis)
{

    if (RV_MotorBridge_EthercatControlAllowed(
            (axis->i16State == STATE_OPERATION_ENABLED) ? 1u : 0u) == 0u)
    {
        /* CAN currently owns Set_CtrlMode/Set_Spd/Set_Iq/Set_MechPos. */
        return;
    }

    
    if (axis->Objects.objModesOfOperationDisplay != axis->Objects.objModesOfOperation)
    {
        /* 这里就是 0x6060 模式切换后，只执行一次的地方 */
       
        /* 做模式切换初始化、清目标、复位控制器等 */
        if( Motor_CommandStop())//停机完成
        {
            axis->Objects.objModesOfOperationDisplay = axis->Objects.objModesOfOperation;
            axis->Objects.objTargetPosition = axis->Objects.objPositionActualValue;
            axis->Objects.objTargetVelocity = axis->Objects.objVelocityActualValue;
        }
        else
        {
            /*停机还没有完成，保持旧的模式，等待停机完成后再切换到新的模式*/
            axis->Objects.objModesOfOperationDisplay = axis->Objects.objModesOfOperationDisplay;
             /*clear "Drive follows the command value" flag if the target values from the master overwritten by the local application*/
             return ;//不执行后续的控制代码，在停机模式下等待
        }
    }

    //需改成切换模式时先停机复位初始化后再传回当前模式，目前直接传回设置的模式

    int32_t Iq_offset;
    //还没有抱闸，先放着
    // Motor_SetBrake(axis->bBrakeApplied);
    // Motor_SetPowerStage(axis->bHighLevelPowerApplied);

    if (axis->bAxisFunctionEnabled&&    
        axis->bLowLevelPowerApplied &&
        axis->bHighLevelPowerApplied &&
        !axis->bBrakeApplied&&
        Motor0_stcRunPar.u8Status <= MOTOR_RUNNING )
    {        
        switch(axis->Objects.objModesOfOperationDisplay)
        {        
//        case NO_MODE:
//          Motor_CommandStop();
//            break;

        case PROFILE_POSITION_MODE:
        {
            static int32_t s32NudgeOrigTarget = 0;
            static uint8_t s8NudgeActive = 0;
            int32_t target = axis->Objects.objTargetPosition;
            int32_t pos_err = target - Motor_GetPosition();
            if (pos_err < 0) pos_err = -pos_err;

            /* 主站换目标 → 取消nudge */
            if (s8NudgeActive && target != s32NudgeOrigTarget)
                s8NudgeActive = 0;

            /* 到位或误差<500 → 取消nudge */
            if (s8NudgeActive && (g_u8PpTargetReached || pos_err < 500))
                s8NudgeActive = 0;

            /* 500<误差<3000 且未到位 → 启动nudge */
            if (!s8NudgeActive && !g_u8PpTargetReached && pos_err > 500 && pos_err < 3000)
            {
                s32NudgeOrigTarget = target;
                s8NudgeActive = 1;
            }

            /* nudge活跃 → 每周期用原始值±1, 不受PDI覆盖影响 */
            if (s8NudgeActive)
            {
                int32_t dir = (s32NudgeOrigTarget >= Motor_GetPosition()) ? 1 : -1;
                target = s32NudgeOrigTarget + dir;
            }

            Motor_SetPpTarget1
              (target, 
                axis->Objects.objProfileVelocity, 
                axis->Objects.objProfileAcceleration, 
                axis->Objects.objProfileDeceleration);
            break;
        }

        // case VELOCITY_MODE:
        //     Motor_SetVlTarget(axis->Objects.objTargetVelocity);
        //     break;    

        case PROFILE_VELOCITY_MODE:
             Motor_SetPvTarget(axis->Objects.objTargetVelocity,
                 axis->Objects.objProfileAcceleration,
                 axis->Objects.objProfileDeceleration);
            break;

        // case PROFILE_TORQUE_MODE:
        //     Motor_SetTqTarget(axis->Objects.objTargetTorqueValue);
        //     break;        
            
        case CYCLIC_SYNC_POSITION_MODE:
            Motor_SetCspTarget(axis->Objects.objTargetPosition);
            break;

        case CYCLIC_SYNC_VELOCITY_MODE:
            Motor_SetCsvTarget(axis->Objects.objTargetVelocity);
            break;

        case CYCLIC_SYNC_TORQUE_MODE:
           /* CiA402 per-mille → Iq Q8: ‰ × RatedTorque / 1000 / Iq2Torque */;
           int32_t RatedTorqueQ8 = Q8(ui_M0_f32RatedTorqueNm);
           int32_t Iq_target = ((int64_t)axis->Objects.objTargetTorqueValue * RatedTorqueQ8)
                             / (1000 * Iq2Torque_Factor);
           int32_t Iq_max    = ((int64_t)axis->Objects.objMaxTorque * RatedTorqueQ8)
                             / (1000 * Iq2Torque_Factor);
           //判断补偿极性（没搞好）
           Iq_offset = (Iq_target > 0)? axis->Objects.objTorqueOffset : -axis->Objects.objTorqueOffset;
           Iq_offset /= Iq2Torque_Factor;
           Iq_offset = (abs(Iq_target) > abs(Iq_offset))? Iq_offset : 0; //当目标转矩小于补偿值时，不进行补偿，防止过度补偿反向
           //判断补偿死区（没搞好）
           Iq_target += Iq_offset;

           // 限幅处理: MaxTorque → IqMax Q8
           ui_M0_f32CloseLoopIpeakMaxA = (float)(Iq_max) / 256.0f;
           Motor0_stcPidQ12_IqReg.i32_E0Max = Iq_max;
           Motor0_stcPidQ12_IqReg.i32_E0Min = -Iq_max;

           /* 温度降额: 在 CST 限幅基础上叠加温度降额系数 */
           {
               int32_t i32DerateQ8 = (int32_t)Motor0_stcProtectIpmTemp.i16DerateFactorQ8;
               if (i32DerateQ8 > 0 && i32DerateQ8 < Q8(1.0f))
               {
                   Motor0_stcPidQ12_IqReg.i32_E0Max = (Motor0_stcPidQ12_IqReg.i32_E0Max * i32DerateQ8) >> 8;
                   Motor0_stcPidQ12_IqReg.i32_E0Min = (Motor0_stcPidQ12_IqReg.i32_E0Min * i32DerateQ8) >> 8;
               }
           }
            
           Iq_target = (Iq_target > Motor0_stcPidQ12_IqReg.i32_E0Max)? Motor0_stcPidQ12_IqReg.i32_E0Max: Iq_target;
           Iq_target = (Iq_target < Motor0_stcPidQ12_IqReg.i32_E0Min)? Motor0_stcPidQ12_IqReg.i32_E0Min: Iq_target;

           /* 纯转矩模式: 直接输出给定转矩(不限速) */
           Motor_SetCstTarget(Iq_target);
            break;
            
        default:
            Motor_CommandStop();
            break;
        }
    }
    else
    {
        Motor_CommandStop();
    }


    // PP到位: PP0/PP1各自维护target_reached, Motor_IsTargetReached统一判断
    // 7.30C: FAULT状态下不清除/设置bit10(TargetReached),由CiA402_StateMachine统一管理
    if (axis->i16State != STATE_FAULT && axis->i16State != STATE_FAULT_REACTION_ACTIVE)
    {
        if (Motor_IsTargetReached())
            axis->Objects.objStatusWord |= STATUSWORD_TARGET_REACHED;
        else
            axis->Objects.objStatusWord &= ~STATUSWORD_TARGET_REACHED;
    }

}


uint8_t Motor_IsTargetReached(void)
{
    if (Set_CtrlMode == FOC_POS)
        return g_u8PpTargetReached;
    return 1;
}


void CiA402_RealMotionFeedBack(TCiA402Axis *axis)
{
      axis->Objects.objPositionActualValue = Motor_GetPosition();
    axis->Objects.objVelocityActualValue = Motor_GetVelocity();
    axis->Objects.objTorqueActualValue   = (INT16)(((int64_t)Motor_GetTorque() * 1000 / 256) / Q0(ui_M0_f32RatedTorqueNm)); // Nm→‰, /256修正Q8
    axis->Objects.objCurrentActualValue  = Motor_GetCurrent();
  
    /* 同步更新厂商自定义诊断对象 */
    ManufacturerObj_Update();

    /* QXZ.030079: 0x2016 Fault Count 计数 —— 新故障上升沿 sFaultCount++ (每周期检测) */
    {
        static UINT8 sPrevHasFault = 0;
        UINT8 curHasFault = (UINT8)(Motor0_stcRunPar.u32ErrorType != 0);
        if (curHasFault && !sPrevHasFault)
        {
            sFaultCount++;
        }
        sPrevHasFault = curHasFault;
    }

    if (Motor_HasFault())
    {
        CiA402_LocalError(Motor_MapFaultToCia402());
    }
    else
    {
        /* QXZ.030079: 故障恢复后清零 0x603F */
        axis->Objects.objErrorCode = 0;
    }

    /* 温度降额激活(电流<100%)或过温警告 → StatusWord bit11 置位 */
    if (Motor0_stcProtectIpmTemp.cTempWarn ||
        Motor0_stcProtectIpmTemp.i16DerateFactorQ8 < Q8(1.0f))
        axis->Objects.objStatusWord |= 0x0800;
    else
        axis->Objects.objStatusWord &= ~0x0800;

    {
        int32_t pos_err = axis->Objects.objTargetPosition - axis->Objects.objPositionActualValue;
        if (pos_err < 0) pos_err = -pos_err;
        if (pos_err <= 100)  // 100 Q19 ≈ 0.07°
            axis->Objects.objStatusWord |= STATUSWORD_TARGET_REACHED;
        else
            axis->Objects.objStatusWord &= ~STATUSWORD_TARGET_REACHED;
    }
    
}

// typedef struct OBJ_STRUCT_PACKED_START
// {
//     TOBJ1600 sRxPDOMap0; /**< \brief csv/csp RxPDO (0x1600)*/
//     TOBJ1601 sRxPDOMap1; /**< \brief csp RxPDO (0x1601)*/
//     TOBJ1602 sRxPDOMap2; /**< \brief csv RxPDO (0x1602)*/
//     TOBJ1A00 sTxPDOMap0; /**< \brief csv/csp TxPDO (0x1A00)*/
//     TOBJ1A01 sTxPDOMap1; /**< \brief csp TxPDO (0x1A01)*/
//     TOBJ1A02 sTxPDOMap2; /**< \brief csv TxPDO (0x1A02)*/

//     UINT16 objErrorCode; /**< \brief Error Code (0x603F)*/
//     UINT16 objControlWord; /**< \brief Control Word (0x6040)*/
//     UINT16 objStatusWord; /**< \brief Status Word (0x6041)*/
//     INT16 objQuickStopOptionCode; /**< \brief Quick Stop Option Code (0x605A)*/
//     INT16 objShutdownOptionCode; /**< \brief Shutdown Option Code (0x605B)*/
//     INT16 objDisableOperationOptionCode; /**< \brief Disable Operation Option Code (0x605C)*/
//     INT16 objFaultReactionCode; /**< \brief Fault Reaction Code (0x605E)*/
//     INT16 objModesOfOperation; /**< \brief Modes of Operation (0x6060)*/
//     INT16 objModesOfOperationDisplay; /**< \brief Mode of Operation Display (0x6061)*/
//     INT32 objPositionActualValue; /**< \brief Position Actual Value (0x6064)*/
//     INT32 objVelocityActualValue; /**< \brief Actual Velocity Value (0x606C)*/
//     INT16 objTargetTorqueValue; /**< \brief Target Torque Value (0x6071)*/
//     UINT16 objMaxTorque;            /**< \brief Max Torque (0x6072)*/
//     INT16 objTorqueActualValue; /**< \brief Torque Actual Value (0x6077)*/
//     INT16 objCurrentActualValue; /**< \brief Current Actual Value (0x6078)*/
//     INT32 objTargetPosition; /**< \brief Target Position (0x607A)*/
//     TOBJ607D objSoftwarePositionLimit; /**< \brief Software Position limit (0x607D)*/
//     UINT32 objProfileVelocity;      /**< \brief Profile Velocity (0x6081)*/
//     UINT32 objProfileAcceleration;      /**< \brief Profile Acceleration (0x6083)*/
//     UINT32 objProfileDeceleration;      /**< \brief Profile Deceleration (0x6084)*/
//     UINT32 objQuickStopDeclaration; /**< \brief Quick Stop Declaration (0x6085)*/
//     INT8   objHomingMethod;         /**< \brief Homing Method (0x6098)*/
//     INT16  objTorqueOffset;         /**< \brief Torque Offset (0x60B2)*/
//     TOBJ60C2 objInterpolationTimePeriod; /**< \brief Interpolation Time Period (0x60C2)*/
//     INT32 objTargetVelocity; /**< \brief Target Velocity (0x60FF)*/
//     UINT32 objSupportedDriveModes; /**< \brief Supported Drive Modes (0x6502)*/
// }OBJ_STRUCT_PACKED_END
// CiA402Objects;


//基于EtherCat CIA402协议的参数返回对应故障码，具体映射关系需要根据实际错误类型进行定义
UINT32 errorType  ;//放在外面方便观察
UINT16 cia402ErrorCode = 0x0000; //默认无错误
UINT16 Motor_MapFaultToCia402(){
  errorType = Motor0_stcRunPar.u32ErrorType;
  errorType = errorType & (~errorType + 1);   /* 提取最右侧第一个置位的bit */

  /* 反复故障锁存: 任何可恢复故障自动恢复超5次后报专门的重复故障码 */
  if(g_u8FaultRecoveryCnt >= 5)
  {
      return 0xFF03;  // Repeated Recoverable Fault
  }

    //根据实际错误类型进行映射，以下是示例映射关系
    switch (errorType)
    {
      case ERROR_NONE:
          cia402ErrorCode = ERROR_NONE;
          break;

      case ERROR_LOCK:
          cia402ErrorCode = ERROR_MOTOR_BLOCKED;
          break;

      case ERROR_LOSE:
          cia402ErrorCode = ERROR_PHASE_FAILURE;
          break;

      case ERROR_SWOC:
          cia402ErrorCode = ERROR_OVER_CURRENT_IN_RAMP_FUNCTION;
          break;

      case ERROR_HWOC:
          cia402ErrorCode = ERROR_SHORT_CIRCUIT_DEVICE_INTERNAL;
          break;

      case ERROR_ADOFFSET:
          cia402ErrorCode = ERROR_CONTROL_MEASUREMENT_CIRCUIT;
          break;

      case ERROR_DCOVER:
          cia402ErrorCode = ERROR_DC_LINK_OVER_VOLTAGE;
          break;

      case ERROR_DCUNDER:
          cia402ErrorCode = ERROR_DC_LINK_UNDER_VOLTAGE;
          break;

      case ERROR_IPM_TEMP_OVER:
          cia402ErrorCode = ERROR_EXCESS_TEMPERATURE_DRIVE;
          break;

      case ERROR_COM_LOSE:
          cia402ErrorCode = ERROR_COMMUNICATION;
          break;

      case ERROR_POWER_OVER:
          cia402ErrorCode = ERROR_POWER_ERROR;
          break;

      case ERROR_MOTORTEMP_OVER:
          cia402ErrorCode = ERROR_EXCESS_TEMPERATURE_DEVICE;
          break;

      case ERROR_VAC_UNDER:
          cia402ErrorCode = ERROR_MAINS_UNDER_VOLTAGE;
          break;

      case ERROR_CLASSB_ERROR:
          cia402ErrorCode = ERROR_COMPUTATION_CIRCUIT;
          break;

      case ERROR_AVER_SWOC:
          cia402ErrorCode = ERROR_CONTINUOUS_OVER_CURRENT;
          break;

      case ERROR_OVER_SPEED:
          cia402ErrorCode = ERROR_SPEED;
          break;

      case ERROR_ANGLE_SENSOR:
          cia402ErrorCode = ERROR_SENSOR_ERROR;
          break;

      default:
          cia402ErrorCode = ERROR_POWER_ERROR;
          break;
    }

    return cia402ErrorCode;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**QXZ.030079——260629
 \brief    将电机实时数据同步到厂商自定义 SDO 对象 (0x2001~0x2023)
 \note     当前仅填充诊断类和 FOC 调试类对象。
           自检类对象 (0x2001~0x2004) 由 Motor0_SelfCheck() 状态机负责更新。
           配置类对象 (0x2010~0x2015) 由 SDO 写入自动更新（RW 权限已配）。
           0x2014/0x2015 电压阈值在下方的同步逻辑中实时更新到保护结构体。
*////////////////////////////////////////////////////////////////////////////////////////
void ManufacturerObj_Update(void)
{
    /* ---- 配置类 SDO → 保护结构体同步 (0x2014~0x2015) ---- */
    Motor0_stcProtectDc.u16MaxV    = sOverVoltageThr;
    Motor0_stcProtectDc.u16MaxEmgV = sOverVoltageThr;  // 紧急=正常, SDO控制过压点
    Motor0_stcProtectDc.u16MinV    = sUnderVoltageThr;
    Motor0_stcProtectDc.u16MinEmgV = sUnderVoltageThr;  // 紧急=正常, SDO控制欠压点

    /* ---- 诊断数据 (0x2008~0x200D) ---- */
    sEncoderRaw      = (UINT32)Motor0_stcAngleSensor.i32PosAngleValue;
    sMultiTurnRounds = Motor0_stcAngleSensor.i32PosRound;
    sBoardTemp       = Motor0_stcProtectIpmTemp.i16Temperature;
    sDCBusVoltage    = (UINT16)Motor0_stcRunPar.i32Q0_Vbus;
    sMotorPower      = Motor0_stcPowerPar.i32PowerLpf;

    sMotorTemp = Motor0_stcProtectMotorTemp.i16Temperature;

    /* ---- FOC 调试数据 (0x2020~0x2023) ---- */
    sElecAngle = Motor0_stcRunPar.i32Q22_ElecAngle;
    sIqRef     = Motor0_stcIdqRef.i32Q8_Xq;
    sIdRef     = Motor0_stcIdqRef.i32Q8_Xd;
    sSpeedHz   = Motor0_stcRunPar.i32Q8_EstimWmHzf;

    /* ---- 0x2025 速度环输出 (速度PI输出, Q8=Iq参考) ---- */
    sSpdLoopOut = Motor0_stcPidQ15_SpdReg.i32_Out;

    /* ---- PID 监控 (0x2030~0x2039) Q15/Q12 原始值 ---- */
    sSpdKpMon      = Motor0_stcPidQ15_SpdReg.i32QN_Kp;
    sSpdKiMon      = Motor0_stcPidQ15_SpdReg.i32QN_Ki;
    sSpdKpStartMon = Q15(ui_M0_f32spdKp_start);
    sSpdKiStartMon = Q15(ui_M0_f32spdKi_start);
    sPosKpMon      = Motor0_stcPidQ15_PosReg.i32QN_Kp;
    sPosKiMon      = Motor0_stcPidQ15_PosReg.i32QN_Ki;
    sPosKp2Mon     = Q15(ui_M0_f32PosKp2);
    sPosKi2Mon     = Q15(ui_M0_f32PosKi2);
    sIqKpMon       = Motor0_stcPidQ12_IqReg.i32QN_Kp;
    sIqKiMon       = Motor0_stcPidQ12_IqReg.i32QN_Ki;

    /* 位置环输出 (Q0 rpm) */
    sPosOutRpm     = Motor0_stcPidQ15_PosReg.i32_Out;

    /* 电流环输出Vq (Q8) */
    sVqOut         = Motor0_stcPidQ12_IqReg.i32_Out;
    sI2tAccum      = Motor0_stcProtectOverload.i32Accum;
}

