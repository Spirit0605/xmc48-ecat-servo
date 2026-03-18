/*
 * Vofa.c
 *
 *  Created on: Mar 17, 2026
 *      Author: ZZK-030038
 */

#include "define.h"
#include "DAVE.h"

#include "ProbeScope\Vofa.h"


void Uart_Init()
{
    uint8_t Rec_Data[50]; 
    UART_EnableEvent(&UART_0,XMC_UART_CH_EVENT_STANDARD_RECEIVE);
    UART_Receive(&UART_0,Rec_Data,1);
}

void uart_rx_callback(void)
{
    UART_STATUS_t ret;
uint8_t _ReceiveData = 0;

    ret = UART_Receive(&UART_0,&_ReceiveData,1);
    
    if(ret == UART_STATUS_SUCCESS)
    {
        // UART_Transmit(&UART_0,&_ReceiveData,3);
        UART_StartTransmitDMA(&UART_0,&_ReceiveData,1);

    }
}

#define DATA_LENGTH_MAX 50
uint8_t Uart_SendDbCommBuf[DATA_LENGTH_MAX]; // receive data
uint8_t Uart_RecDbCommBuf[DATA_LENGTH_MAX]; // send data
/*******************************************************************************
* Function Name: UART_Transmit
********************************************************************************
*  \note
* Vofa_SendFloat function, executed in UART interrupt
* data defined in main source,. Call in 1ms timer events
*******************************************************************************/
void Vofa_SendFloat(BSP_FLOAT_UNION* data,uint8_t len)
{
	uint8_t i,j,buf_cnt = 0;
	    for(i = 0;i < len;i++)
	    {
	        for(j = 0;j < 2;j++)//32位浮点分4个uint8发送
	        {
	        	Uart_SendDbCommBuf[buf_cnt++] = ((data+i)->DataUint16[j])&0x00ff;
	        	Uart_SendDbCommBuf[buf_cnt++] = (((data+i)->DataUint16[j])>>8)&0x00ff;
	        }
	    }
	    /* 数据帧尾 */
	    Uart_SendDbCommBuf[buf_cnt++] =(0x00);
	    Uart_SendDbCommBuf[buf_cnt++] =(0x00);
	    Uart_SendDbCommBuf[buf_cnt++] =(0x80);
	    Uart_SendDbCommBuf[buf_cnt++] =(0x7f);

        // UART_Transmit(&UART_0,Uart_SendDbCommBuf,buf_cnt);
		 UART_StartTransmitDMA(&UART_0,Uart_SendDbCommBuf,buf_cnt);

}

#include "h02_app\motor_ctrlInit.h"
extern int32_t MU200,MU128;
uint8_t debug_graph = 5;
//run in lms timer_event
void Vofa_Sendgraph()
{
      BSP_FLOAT_UNION DataSend[8];
    
  
      switch(debug_graph)
      {
      case 0:   //uvw+角度
//        DataSend[0].DataFloat = Motor0_stcIuvwLpf.i32Q8_Xu;
//        DataSend[1].DataFloat = Motor0_stcIuvwLpf.i32Q8_Xv;
//        DataSend[2].DataFloat = Motor0_stcIuvwLpf.i32Q8_Xw;
        DataSend[0].DataFloat = Motor0_stcIuvw.i32Q8_Xu;
        DataSend[1].DataFloat = Motor0_stcIuvw.i32Q8_Xv;
        DataSend[2].DataFloat = Motor0_stcIuvw.i32Q8_Xw;
        DataSend[3].DataFloat = Motor0_stcAngleSensor.i32AngleSensorValue;
        DataSend[4].DataFloat = Motor0_stcRunPar.i32Q22_ElecAngle ;
        DataSend[5].DataFloat = Motor0_stcAngleSensor.i32Q22_ElecAngleCal ;
        break;
      case 1:   //转速加机械角度加角度
        DataSend[0].DataFloat = Motor0_stcRunPar.i32SpdRpmLpf;
//        DataSend[1].DataFloat = Motor0_stcRunPar.i32PosRound;
        DataSend[2].DataFloat = Motor0_stcAngleSensor.i32MechAngleValue;
        DataSend[3].DataFloat = MU200 ;
        DataSend[4].DataFloat = Motor0_stcRunPar.i32Q22_ElecAngle ;
        DataSend[5].DataFloat = MU128;
          break;
      case 2:   //q电流环调试1,输入反馈输出
		DataSend[0].DataFloat = Motor0_stcIdqRef.i32Q8_Xq;
		DataSend[1].DataFloat = Motor0_stcIdq.i32Q8_Xq;
		DataSend[2].DataFloat = Motor0_stcVdqRef.i32Q8_Xq;
		DataSend[3].DataFloat = Motor0_stcPidQ12_IqReg.i32_Pout;
		DataSend[4].DataFloat = Motor0_stcPidQ12_IqReg.i32_Iout;
		DataSend[5].DataFloat = Motor0_stcPidQ12_IqReg.i32_Iout;
          break;
      case 3:   //d电流环调试2，pid参数
		DataSend[0].DataFloat = Motor0_stcIdqRef.i32Q8_Xd;
		DataSend[1].DataFloat = Motor0_stcIdq.i32Q8_Xd;
		DataSend[2].DataFloat = Motor0_stcVdqRef.i32Q8_Xd;
		DataSend[3].DataFloat = Motor0_stcPidQ12_IdReg.i32_Pout;
		DataSend[4].DataFloat = Motor0_stcPidQ12_IdReg.i32_Iout;
		DataSend[5].DataFloat = Motor0_stcPidQ12_IdReg.i32_Iout;
		break;
      case 4:   //dq一起看
		DataSend[0].DataFloat = Motor0_stcIdqRef.i32Q8_Xd;
		DataSend[1].DataFloat = Motor0_stcIdqRef.i32Q8_Xq;
		DataSend[2].DataFloat = Motor0_stcIdq.i32Q8_Xd;
		DataSend[3].DataFloat = Motor0_stcIdq.i32Q8_Xq;
		DataSend[4].DataFloat = Motor0_stcVdqRef.i32Q8_Xd;
		DataSend[5].DataFloat = Motor0_stcVdqRef.i32Q8_Xq;
		break;
	  case 5:   //转速环调试
		DataSend[0].DataFloat = Motor0_stcRunPar.i32SpdRpmLpf ;
		DataSend[1].DataFloat = Motor0_stcRunPar.i32Q8_EstimWmHz;
		DataSend[2].DataFloat = Motor0_stcPidQ15_SpdReg.i32_Pout;
		DataSend[3].DataFloat = Motor0_stcPidQ15_SpdReg.i32_Iout;
		DataSend[4].DataFloat = Motor0_stcPidQ15_SpdReg.i32_Out;
		DataSend[5].DataFloat = Motor0_stcRunPar.i32CmdSpdRpm;
        break;
	  case 6:   //角度环调试
		DataSend[0].DataFloat = Motor0_stcAngleSensor.i32MechAngleValue ;
//		DataSend[1].DataFloat = Motor0_stcRunPar.i32PosRound;
//		DataSend[2].DataFloat = Motor0_stcPidQ15_PosReg.i32_Pout;
//		DataSend[3].DataFloat = Motor0_stcPidQ15_PosReg.i32_Iout;
		DataSend[2].DataFloat = Motor0_stcPidQ15_PosReg.i32_Pout;
		DataSend[3].DataFloat = Motor0_stcPidQ15_PosReg.i32_Iout;
		DataSend[4].DataFloat = Motor0_stcRunPar.i32CmdSpdRpm;
//		DataSend[5].DataFloat = Motor0_stcRunPar.i32CmdPosTarget;
        break;
	  case 7:   //转速环调试
            DataSend[0].DataFloat = Motor0_stcProtectIpmTemp.i16Temperature;
//            DataSend[0].DataFloat = Motor0_stcIuvw.i32Q8_Xu;
            DataSend[1].DataFloat = Motor0_stcRunPar.u32ErrorTypeBack;
            DataSend[2].DataFloat = Motor0_stcIuvw.i32Q8_Xw;
            DataSend[3].DataFloat = Motor0_stcIdq.i32Q8_Xq;
            DataSend[4].DataFloat = Motor0_stcRunPar.i32SpdRpmLpf ;
//            DataSend[5].DataFloat = Motor0_stcRunPar.i32Q0_Vbus ;
            DataSend[5].DataFloat = Motor0_stcPowerPar.i32PowerLpf;
        break;
	  case 8:   //杜撰调试
            DataSend[0].DataFloat = Motor0_stcProtectIpmTemp.i16Temperature;
//            DataSend[0].DataFloat = Motor0_stcIuvw.i32Q8_Xu;
            DataSend[1].DataFloat = Motor0_stcRunPar.u32ErrorTypeBack;
            DataSend[2].DataFloat = Motor0_stcIdq.i32Q8_Xd;
            DataSend[3].DataFloat = Motor0_stcIdq.i32Q8_Xq;
//            DataSend[4].DataFloat = Motor0_stcSvmGen.i32Aon;

//            DataSend[5].DataFloat = Motor0_stcRunPar.i32Q0_Vbus ;
//            DataSend[5].DataFloat = Motor0_stcSvmGen.i32Bon;
            
        break;
      }
        
        
		Vofa_SendFloat(DataSend,6);
}


