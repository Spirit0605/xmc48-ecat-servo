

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
#include "h02_app\speed_set.h"
#include "h02_app\protect.h"
#include "h02_app\Timer_Event.h"
#include "h03_user\isr.h"
#include "h02_app\angle_sensor.h"

int32_t Set_Ud = 0,Set_Uq = 0,Set_F = 0;
CONTROL_MOTOR_TYPE_ENUM Set_RunMode = NONE_MODE;

void Motor0_SetRunMode()
{
  if(Motor0_stcRunPar.u32ErrorType != 0)
    Set_RunMode = NONE_MODE;
  
  switch(Set_RunMode)
  {
    case NONE_MODE:
      
      break;
    case VF:
      Motor0_stcRunPar.i32CmdSpdRpm = 1;
      Motor0_stcStartup.u8IpdDoingFlag = 1; //关电流环
      Motor0_stcRunPar.u8CloseLoopFlag = 0; //电角度不取自传感器
      Motor0_stcRunPar.u8SpeedPiEn = 0;     //关速度环

      Motor0_stcRunPar.i32Q22_DeltaThetaTs = Set_F;//电角度增量=频率*Ts即20Khz*(Set_F/Q22(1) ) = r/s in elefrequency
      Motor0_stcVdqRef.i32Q8_Xq = Set_Uq;//电压值=设定值*电压基准/2^8
      Motor0_stcVdqRef.i32Q8_Xd = Set_Ud;//电压值=设定值*电压基准/2^8

      break;
    case VPos:

      break;
    case FOC_TORQUE:

      break;
    case FOC_POS:

      break;
    case FOC_SPEED:

      break;
    default:

      break;
  }
  
  
}











