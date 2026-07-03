/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: position_set.c
 ** Description: 处理用户位置指令（脉冲），并转换成控制器内部运行参数。
 **       - 读取 Motor0_stcRunPar.i32CmdPosTarget
 **
 ** History:
 ** - 2016-05-25  1.0.0   First Version
 ******************************************************************************/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "h03_user\customer_interface.h"
#include "h03_user\hardware_config.h"
#include "h02_app\position_set.h"
#include "h02_app\motor_ctrlInit.h"
#include "h02_app\Timer_Event.h"
#include "h02_app\angle_sensor.h"


/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/
//round_threshold圈数溢出阈值，即单圈内位置跳变超过该值则认为发生了圈数累加或累减，单位与位置值相同，这里是Q19格式，
//所以20000约等于3.6度，根据实际编码器分辨率和最大转速调整该值可以提高位置跟踪的稳定性和准确性
//如假设最大转速4200rpm，可得每ms位置变化约为4200/60/1000= 0.7 rpms ,按照中断周期50us(20khz)
//计算每次位置变化约为0.7*2^19 /20 = 367001.6 /20 = 18350，可得直驱电机最大转速下每次中断变化这么多(末端的再乘减速比就行)
//设置20000的阈值可以有效避免高速运动时位置跳变引起的圈数误判，同时又能保证正常运动时位置跟踪的稳定性。
#define ROUND_THRESHOLD 20000 
#define Q_ROUND  524288//Qn_Qm(1,0,19)//Q19(1) // 524288,每圈的bit数，单位与位置值相同，这里是Q19格式
/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/ 
stc_posSet_t Motor0_stcPosSet;

/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/

/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/


//读取bit_num bit多圈角度，输出22bit机械角度
static int32_t s_i32MultiRoundLastValue = 0;
static uint8_t s_u8MultiRoundInited = 0;

void Read_MultiRound_Angle_Reset(void)
{
    s_i32MultiRoundLastValue = 0;
    s_u8MultiRoundInited = 0;
}

int32_t Read_MultiRound_Angle(int32_t value,int32_t *pos_round)
{
    int32_t mult_round_angle;

    if(s_u8MultiRoundInited == 0)
    {
        s_i32MultiRoundLastValue = value;
        s_u8MultiRoundInited = 1;
        return value + Q19(*pos_round);
    }

    if(value > Q_ROUND - ROUND_THRESHOLD && s_i32MultiRoundLastValue < ROUND_THRESHOLD)
    {
        *pos_round -= 1;
    }
    else if(value < ROUND_THRESHOLD && s_i32MultiRoundLastValue > Q_ROUND - ROUND_THRESHOLD)
    {
        *pos_round += 1;
    }

    mult_round_angle = value + Q19(*pos_round);
    s_i32MultiRoundLastValue = value;

    return mult_round_angle;
}



/**
 * Motor0_PosSetCmd
 *
 * 功能：主位置命令处理入口
 */
void Motor0_PosSetCmd(void)
{
  ;
}
/* [] END OF FILE */
