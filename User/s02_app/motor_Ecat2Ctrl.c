#include "h02_app\motor_Ecat2Ctrl.h"
#include "SSC\Src\cia402appl.h"

/////////////////////////////////////////////////////////////////////////////////////////
/**YQY.030035——260403
 \brief    CiA402_RealMotionControl
 \brief this functions provides an simple feedback functionality
*////////////////////////////////////////////////////////////////////////////////////////
void CiA402_RealMotionControl(TCiA402Axis *axis)
{
    //需改成切换模式时先停机复位初始化后再传回当前模式，目前直接传回设置的模式
    axis->Objects.objModesOfOperationDisplay = axis->Objects.objModesOfOperation;

    int32_t Iq_offset;
    //还没有抱闸，先放着
    // Motor_SetBrake(axis->bBrakeApplied);
    // Motor_SetPowerStage(axis->bHighLevelPowerApplied);

    if (axis->bAxisFunctionEnabled&&    
        axis->bLowLevelPowerApplied &&
        axis->bHighLevelPowerApplied &&
        !axis->bBrakeApplied)
    {        
        switch(axis->Objects.objModesOfOperationDisplay)
        {        
        case NO_MODE:
          Motor_CommandStop();
            break;

        case PROFILE_POSITION_MODE:
            Motor_SetPpTarget(axis->Objects.objTargetPosition, 
                axis->Objects.objProfileVelocity, 
                axis->Objects.objProfileAcceleration, 
                axis->Objects.objProfileDeceleration);
            break;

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
            int32_t Iq_target = (axis->Objects.objTargetTorqueValue/ Iq2Torque_Factor) ;
            //判断补偿极性
            Iq_offset = (Iq_target > 0)? axis->Objects.objTorqueOffset : -axis->Objects.objTorqueOffset;
            Iq_offset /= Iq2Torque_Factor;
            Iq_offset = (abs(Iq_target) > abs(Iq_offset))? Iq_offset : 0; //当目标转矩小于补偿值时，不进行补偿，防止过度补偿反向
            //判断补偿死区
            Iq_target += Iq_offset;

            // ui_M0_f32CloseLoopIpeakMaxA = Qn_Qm(axis->Objects.objMaxTorque / Iq2Torque_Factor,8,0);
            ui_M0_f32CloseLoopIpeakMaxA = (float)(axis->Objects.objMaxTorque / Iq2Torque_Factor)/256.0f;//Q8转float
            Motor0_stcPidQ12_IqReg.i32_E0Max = Q8(ui_M0_f32CloseLoopIpeakMaxA);
            Motor0_stcPidQ12_IqReg.i32_E0Min = Q8(-ui_M0_f32CloseLoopIpeakMaxA);
            
            Iq_target = (Iq_target > Motor0_stcPidQ12_IqReg.i32_E0Max)? Motor0_stcPidQ12_IqReg.i32_E0Max: Iq_target;
            Iq_target = (Iq_target < Motor0_stcPidQ12_IqReg.i32_E0Min)? Motor0_stcPidQ12_IqReg.i32_E0Min: Iq_target;
            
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

    axis->Objects.objPositionActualValue = Motor_GetPosition();
    axis->Objects.objVelocityActualValue = Motor_GetVelocity();
    axis->Objects.objTorqueActualValue   = Motor_GetTorque();
    axis->Objects.objCurrentActualValue  = Motor_GetCurrent();

    if (Motor_IsTargetReached())
        axis->Objects.objStatusWord |= STATUSWORD_TARGET_REACHED;
    else
        axis->Objects.objStatusWord &= ~STATUSWORD_TARGET_REACHED;

    if (Motor_HasFault())
        CiA402_LocalError(Motor_MapFaultToCia402());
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
//     INT16 objTorqueActualValue; /**< \brief Torque Actual Value (0x6077)*/
//     INT32 objTargetPosition; /**< \brief Target Position (0x607A)*/
//     TOBJ607D objSoftwarePositionLimit; /**< \brief Software Position limit (0x607D)*/
//     UINT32 objQuickStopDeclaration; /**< \brief Quick Stop Declaration (0x6085)*/
//     TOBJ60C2 objInterpolationTimePeriod; /**< \brief Interpolation Time Period (0x60C2)*/
//     INT32 objTargetVelocity; /**< \brief Target Velocity (0x60FF)*/
//     UINT32 objSupportedDriveModes; /**< \brief Supported Drive Modes (0x6502)*/
// }OBJ_STRUCT_PACKED_END
// CiA402Objects;

//基于EtherCat CIA402协议的参数返回函数
// 索引对象	名称	名词解释	单位	位宽
// 0x6041	状态字	针对于CiA402 状态切换	16进制	16
// 0x6064	位置实际值	反馈当前位置	 pulse	32
// 0x606C	速度实际值	反映电机端实际速度反馈值	pulse/s	32
// 0x6077	转矩实际值	显示伺服内部转矩反馈。	千分之一额定转矩	16
// 0x3107	电机温度	反馈电机温度	摄氏度	16
// 0x3109	负载端编码器反馈值	负载端计算的位置值（减速机输出端位置）	 pulse	32
// 0x310B	负载转矩反馈值	反馈负载转矩	十万分之一额定转矩	32
// 0X603F	故障代码	反映电机或者驱动的故障和告警	16进制	16
void Motor0_ECAT_Send_PARA()
{
  //故障码、实际位置、实际速度、实际转矩、电机温度、编码器反馈值等参数通过PDO发送给主站
  // LocalAxes[0].Objects.objStatusWord = ;
  // LocalAxes[0].Objects.objErrorCode = Motor0_stcRunPar.u32ErrorType; 
  // LocalAxes[0].Objects.objPositionActualValue = Motor0_stcAngleSensor.i32MechAngleValue;
  // LocalAxes[0].Objects.objVelocityActualValue = Motor0_stcRunPar.i32Q8_EstimWmHz;
  // LocalAxes[0].Objects.objTorqueActualValue = Motor0_stcRunPar.i16Torque;
  // LocalAxes[0].Objects.objEncoderFeedback = Motor0_stcAngleSensor.i32PosAngleValue;
  
}

//不需要了，cia402自带状态机已有仅需判断0x6040是否为0x0F即可
//表1-CiA402 状态切换			控制字6040h	状态字6041h
// 序号	条件	动作		bit0~bit9
// 0	上电后或复位后自动执行	驱动器自检和初始化	自然过度，无需控制指令	0x0040
// 1	驱动器自检和初始化正确完成	激活通讯功能	自然过度，无需控制指令	0x0040
// 2	接收到Shutdown指令	无	0x06	0x0231
// 3	接收到Switch On指令且交流接触器已经闭合	待直流母线充电完成后，闭合预充电继电器开关	0x07	0x0233
// 4	接收到Enable Operation指令且预充电继电器已经闭合	使能电机出力	0x0F	0x0233
// 5	接收到Disable Operation指令且0x605C=0	禁止电机出力	0x07	0x0233
// 5'	接收到Disable Operation指令且0x605C=1	选择受控停机方式并执行受控停机	0x07	0x0233
// 5"	受控停机完成	禁止电机出力	自然过度，无需控制指令	0x0040
// 6	接收到Shutdown 指令	断开预充电继电器开关	0x06	0x0231
// 7	接收到Quick Stop或Disable voltage指令	无	0x00或0x02	0x0260
// 8	接收到Shutdown指令且0x605B=0	禁止电机出力，断开预充电继电器开关	0x06	0x0231
// 8'	接收到Shutdown指令且0x605B=1	选择受控停机方式并执行受控停机	0x06	0x0337
// 8"	受控停机完成	禁止电机出力，断开预充电继电器开关	自然过度，无需控制指令	0x0021
// 9	接收到Disable voltage指令	禁止电机出力，断开预充电继电器开关	0x00	0x0240
// 10	接收到Quick Stop或Disable voltage指令	断开预充电继电器开关	0x00或0x02	0x0260
// 11	接收到Quick Stop 指令且0x605A = 0	选择受控停机方式并执行受控停机	0x02	0x0317
// 11'	接收到Quick Stop 指令且0x605A = 0	禁止电机出力，断开预充电继电器开关	0x02	0x0240
// 12	受控停机完成且0x605A= 0, 或者接收到Disable Voltage指令	禁止电机出力，断开预充电继电器开关	0x00	0x0240
// 13	发生故障	选择停机方式，并记录历史故障	自然过度，无需控制指令	0x0040
// 14	停机完成	禁止电机出力	自然过度，无需控制指令	0x023F
// 15	接收到Fault Reset 指令	断开预充电继电器开关，如果故障原因已消除，则清除故障标志	0x80	0x0238
void Motor0_CIA402_Status_Judge()
{
  //判断控制模式为CSP/CSV/CST
  //根据状态字6040h的值判断当前状态，执行相应的控制指令（如Shutdown、Switch On、Enable Operation等），并根据状态切换表更新状态字的值
  //如状态字为0x0233，表示已使能电机出力

  // switch(LocalAxes[0].Objects.objControlWord)
  // {
  //   case 0x0233:
  //     Set_CtrlMode = CSP_MODE; //使能电机出力，进入闭环位置控制模式
  //     break;
  //   case 0x0231:
  //     Set_CtrlMode = NONE_MODE; //禁止电机出力，进入无控制模式
  //     break;
  //   case 0x0260:
  //     Set_CtrlMode = NONE_MODE; //禁止电机出力，进入无控制模式
  //     break;
  //   case 0x0337:
  //     Set_CtrlMode = NONE_MODE; //受控停机完成，禁止电机出力，进入无控制模式
  //     break;
  //   default:
  //     Set_CtrlMode = NONE_MODE; //其他状态下禁止电机出力，进入无控制模式
  //     break;
  // }

}

//基于EtherCat CIA402协议的电机控制接口函数
// 索引对象	名称	名词解释	单位	位宽
// 0x6040 控制字	参考左边控制设置	16进制	16
// 0x607A 位置目标值	设置单轴运动的目标位置	pulse	32
// 0x6060 设置从站控制模式 	设置驱动工作模式	16进制	8
// 0x310A	负载转矩目标值	设置电机负载转矩值	十万分之一	32
// 0X60B2	转矩偏移值	显示伺服内部转矩反馈	千分之一额定转矩	16
void Motor0_ECAT_Get_CMD()
{


  
}

