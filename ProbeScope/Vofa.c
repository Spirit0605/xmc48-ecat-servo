/*
 * Vofa.c
 *
 *  Created on: Mar 17, 2026
 *      Author: ZZK-030038
 */

#include "define.h"
#include "DAVE.h"

#include "h02_app\motor_SetRunMode.h"
#include "h02_app\motor_ctrlInit.h"

#include "ProbeScope\Vofa.h"


uint8_t Rec_Data; 
void Uart_Init()
{
//    UART_EnableEvent(&UART_0,XMC_UART_CH_EVENT_STANDARD_RECEIVE);
//    UART_Receive(&UART_0,&Rec_Data,1);
}


uint8_t Serial_RxPacket[100];				//定义接收数据包数组，数据包格式"@MSG\r\n"
uint8_t pRxPacket = 0;	//定义表示当前接收数据位置的静态变量


uint8_t data_flag = 0,data_case;//数据处理标志位
uint8_t data_buf[100];
float data_recieved;
uint8_t data_recieved_num,numnb;
uint8_t prnum=0xFF; // 0xFF 表示未检测到小数点
int8_t data_sign = 1; // 1 或 -1，表示数值符号（正/负）
//将串口里DATA_BUF转换为FLOAT形式
float Usart_Package_Data2float(void)
{
	int len = pRxPacket + 1; // pRxPacket 指向最后一个数字的索引
	if (len <= 0) return 0.0f;

	float value = 0.0f;

	if (prnum == 0xFF) {
		// 没有小数点，按整数处理
		for (int i = 0; i < len; ++i) {
			value = value * 10.0f + (float)Serial_RxPacket[i];
		}
	} else {
		// 有小数点：prnum 表示小数点前数字的个数（即小数点所在索引）
		int int_len = prnum;
		// 整数部分 
		for (int i = 0; i < int_len; ++i) {
			value = value * 10.0f + (float)Serial_RxPacket[i];
		}
		// 小数部分
		float denom = 10.0f;
		for (int i = int_len; i < len; ++i) {
			value += (float)Serial_RxPacket[i] / denom;
			denom *= 10.0f;
		}
	}

	// 应用符号并清空接收缓冲与小数点标记
	value *= (float)data_sign;
	for (int i = 0; i < len; ++i) Serial_RxPacket[i] = 0;
	prnum = 0xFF;
	data_sign = 1;
	pRxPacket = 0; // 重置索引，准备接收下一个包

	return value;
} 

uint8_t ctrl_flag ;
//串口数据包处理
void Usart_Package_Resolve(uint8_t *Flag , float *Data )
{	
		if(data_flag == 1)
		{
			//根据不同帧头反回不同的值及控制标志
			switch(data_case)
			{
				case '~'://设置模式
					*Data = Usart_Package_Data2float();
					*Flag = data_case;
					break;						
				case '!'://停
					*Data = Usart_Package_Data2float();
					*Flag = data_case;
					break;			
				case '@'://设置目标值（转速）
					*Data = Usart_Package_Data2float();
					*Flag = data_case;					
					break;
				case '#'://设置目标值（Iq）				
					*Data = Usart_Package_Data2float();
					*Flag = data_case;		
					break;
				case '$'://设置电流
					*Data = Usart_Package_Data2float();
					*Flag = data_case;
					break;
				default:
				break;
			}
			data_case = 0;
			data_flag = 0;
		}
}


void Usart_isr_data_get(uint8_t RxData)
{	
	static uint8_t RxState = 0;		//定义表示当前状态机状态的静态变量
	
			/*当前状态为0，接收数据包包头*/
		if (RxState == 0)
		{			
			if ( ( RxData == '~'||RxData == '!' || RxData == '@'|| RxData == '#'|| RxData == '$'||  RxData == '%'|| RxData == '^'||RxData == '&') && data_flag == 0)		//如果数据确实是包头，并且上一个数据包已处理完毕
			{
				data_case = RxData;
				RxState = 1;			//置下一个状态
				pRxPacket = 0;			//数据包的位置归零
			}
		}
		/*当前状态为1，接收数据包数据，同时判断是否接收到了第一个包尾*/
		else if (RxState == 1)
		{			
			if( ('0'<=RxData) && (RxData<='9') )
			{						
				//接收到了正常的数据				
				Serial_RxPacket[pRxPacket] = RxData-'0';		//将数据存入数据包数组的指定位置
				pRxPacket ++;			//数据包的位置自增
				
			}
			else if (RxData == '-')	//检测到负号
			{
				data_sign = -1;
			}
			else if (RxData == '.')	//检测到小数点
			{//记录是第几个数据是小数点
				prnum = pRxPacket;
			}
			else if (RxData == '\r')			//如果收到第一个包尾
			{
				RxState = 2;			//置下一个状态
			}
			else RxState = 0;
		}
		/*当前状态为2，接收数据包第二个包尾*/
		else if (RxState == 2)
		{
			if (RxData == '\n')			//如果收到第二个包尾
			{
				RxState = 0;			//状态归0
				//Serial_RxPacket[pRxPacket] = '\0';			//将收到的字符数据包添加一个字符串结束标志
				data_flag = 1;
				pRxPacket--;//让该值直接指向最后记录的数字
			}
		}
}

extern int32_t Set_Spd,Set_Iq;
extern CONTROL_MOTOR_TYPE_ENUM Set_CtrlMode;
int32_t SETEST_0,SETEST_1;
float SETEST_2;
extern uint8_t Set_RunMode ;
//转换接收的数据run_in_main
void Solve_Cmd(void)
{
    uint8_t cmd_temp;
    float data_temp;
    if(data_flag == 1)
    {
        Usart_Package_Resolve(&cmd_temp, &data_temp);
	switch(cmd_temp)
	{
		case '~'://设置模式
				switch ( (int8_t)data_temp )
				{
				case 0://
						/* code */

						break;
				case 1:
						/* code */
						
						break;
				case 2:
						/* code */
						
						break;

				default:
						break;
				}
		case '!':
				Set_CtrlMode = NONE_MODE;
				Set_RunMode = data_temp;
				break;
		case '@':
				Motor0_stcRunPar.u8StopFlag = 0;				
				Set_CtrlMode = FOC_SPEED;
				Set_Spd = INT32_C(data_temp);
				break;
		case '#':
				Motor0_stcRunPar.u8StopFlag = 0;		
				Set_CtrlMode = FOC_TORQUE;
				Set_Iq = Q8(data_temp);
                                SETEST_2 = data_temp;
//                                SETEST_0= Q8(data_temp);
				break;
		case '$':
				
				break;
		case '%':
				
				break;
		default:
				break;
	}
    }
}


uint8_t _ReceiveData = 0;
void uart_rx_callback(void)
{
//    UART_STATUS_t ret;
//
//    ret = UART_Receive(&UART_0,&Rec_Data,1);
//    
//    if(ret == UART_STATUS_SUCCESS)
//    {
//		Usart_isr_data_get(Rec_Data);
//		                
////		UART_StartTransmitDMA(&UART_0,&Rec_Data,1);
//
//    }
}


//VOFA_SEND~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//VOVOのFA~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
//		 UART_StartTransmitDMA(&UART_0,Uart_SendDbCommBuf,buf_cnt);

}


extern int32_t MU200,MU128;
uint8_t debug_graph = 7;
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

		Motor0_stcAngleSensor.i32PosAngleValue = MU128 ;
		Motor0_stcAngleSensor.i32MechAngleValue = MU200 ;
        break;
	  case 7:   //转速环调试
//            DataSend[0].DataFloat = Motor0_stcProtectIpmTemp.i16Temperature;
//            DataSend[0].DataFloat = Motor0_stcIuvw.i32Q8_Xu;
            DataSend[4].DataFloat = Motor0_stcRunPar.u32ErrorType;
//            DataSend[2].DataFloat = Motor0_stcIdqRef.i32Q8_Xq;
            DataSend[2].DataFloat = SETEST_2;
            DataSend[3].DataFloat = Motor0_stcIdq.i32Q8_Xq;
            DataSend[1].DataFloat = Motor0_stcRunPar.i32SpdRpmLpf ;
            DataSend[0].DataFloat = Motor0_stcRunPar.i32Q0_Vbus ;
            DataSend[5].DataFloat = Motor0_stcPowerPar.i32PowerLpf;
        break;
	  case 8:   //杜撰调试
            DataSend[0].DataFloat = Motor0_stcProtectIpmTemp.i16Temperature;
//            DataSend[0].DataFloat = Motor0_stcIuvw.i32Q8_Xu;
            DataSend[1].DataFloat = Motor0_stcRunPar.u32ErrorType;
            DataSend[2].DataFloat = Motor0_stcIdq.i32Q8_Xd;
            DataSend[3].DataFloat = Motor0_stcIdq.i32Q8_Xq;
//            DataSend[4].DataFloat = Motor0_stcSvmGen.i32Aon;

//            DataSend[5].DataFloat = Motor0_stcRunPar.i32Q0_Vbus ;
//            DataSend[5].DataFloat = Motor0_stcSvmGen.i32Bon;
            
        break;
      }
        
        
		Vofa_SendFloat(DataSend,6);
}


