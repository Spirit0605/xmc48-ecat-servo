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



/* ---- 轨迹规划器参数 (Q19 格式) ---- */
/* 最大规划速度: Q19/ms, 4400RPM = 4400*524288/60000 = 38448 */
#define TRAJ_VEL_MAX_DEFAULT    38448
/* 加速度: Q19/ms², 约8ms到最大速度 (激进) */
#define TRAJ_ACC_DEFAULT         5000
/* 减速度: Q19/ms², 约8ms从最大速度停止 */
#define TRAJ_DEC_DEFAULT         5000
/* 最小位置差阈值: 小于此值直接到位，不启动轨迹 (约0.1°) */
#define TRAJ_MIN_DIST              50

/**
 * Motor0_PosTrajInit
 *
 * 功能：复位/初始化轨迹规划器状态
 * 调用时机：位置模式退出时、电机停机时
 */
void Motor0_PosTrajInit(void)
{
    Motor0_stcPosSet.eTrajState       = TRAJ_IDLE;
    Motor0_stcPosSet.i32PosRef        = Motor0_stcAngleSensor.i32MechAngleValue;
    Motor0_stcPosSet.i32TrajStart     = Motor0_stcPosSet.i32PosRef;
    Motor0_stcPosSet.i32TrajTargetPrev= 0;
    Motor0_stcPosSet.i32TrajVel       = 0;
    Motor0_stcPosSet.i32TrajVelMax    = TRAJ_VEL_MAX_DEFAULT;
    Motor0_stcPosSet.i32TrajAcc       = TRAJ_ACC_DEFAULT;
    Motor0_stcPosSet.i32TrajDec       = TRAJ_DEC_DEFAULT;
    Motor0_stcPosSet.i32TrajSign      = 1;
}

/**
 * Motor0_PosSetCmd
 *
 * 功能：梯形轨迹规划器步进函数
 *       - 由 Motor0_PosReg() 在每个位置环周期调用
 *       - 输出 Motor0_stcPosSet.i32PosRef 作为位置环PID的参考输入
 *
 * 轨迹类型：梯形速度曲线（加速→匀速→减速）
 *          短行程自动退化为三角形（加速→减速，无匀速段）
 */
__RAM_FUNC void Motor0_PosSetCmd(void)
{
    int32_t target  = Motor0_stcPosSet.i32PosAngleTargetValue;

    /* CSP 模式：Master 已做轨迹规划，从站直接跟踪 */
    if (Motor0_stcPosSet.u8TrajEn == 0)
    {
        Motor0_stcPosSet.i32PosRef = target;
        return;
    }

    int32_t pos_ref = Motor0_stcPosSet.i32PosRef;
    int32_t vel     = Motor0_stcPosSet.i32TrajVel;
    int32_t vmax    = Motor0_stcPosSet.i32TrajVelMax;
    int32_t acc     = Motor0_stcPosSet.i32TrajAcc;
    int32_t dec     = Motor0_stcPosSet.i32TrajDec;
    int32_t sign;
    int32_t dist_remain;
    int64_t dist_decel;   /* int64 防溢出 */

    /* ---- 检测目标是否更新 ---- */
    if (target != Motor0_stcPosSet.i32TrajTargetPrev)
    {
        Motor0_stcPosSet.i32TrajTargetPrev = target;

        /* 计算总距离和方向 */
        int32_t start_pos = Motor0_stcAngleSensor.i32MechAngleValue;
        int32_t total_dist = target - start_pos;

        if (total_dist < 0)
        {
            sign = -1;
            total_dist = -total_dist;
        }
        else
        {
            sign = 1;
        }

        /* 距离太小：直接到位，不启动轨迹 */
        if (total_dist < TRAJ_MIN_DIST)
        {
            Motor0_stcPosSet.i32PosRef    = target;
            Motor0_stcPosSet.i32TrajStart = target;
            Motor0_stcPosSet.i32TrajVel   = 0;
            Motor0_stcPosSet.i32TrajSign  = sign;
            Motor0_stcPosSet.eTrajState   = TRAJ_DONE;
            return;
        }

        /* 初始化新轨迹 */
        Motor0_stcPosSet.eTrajState   = TRAJ_ACCEL;
        Motor0_stcPosSet.i32PosRef    = start_pos;
        Motor0_stcPosSet.i32TrajStart = start_pos;
        Motor0_stcPosSet.i32TrajVel   = 0;
        Motor0_stcPosSet.i32TrajSign  = sign;

        pos_ref = start_pos;
        vel     = 0;
        sign    = Motor0_stcPosSet.i32TrajSign;
    }
    else
    {
        sign = Motor0_stcPosSet.i32TrajSign;
    }

    /* ---- 轨迹已完成，保持目标位置 ---- */
    if (Motor0_stcPosSet.eTrajState == TRAJ_DONE)
    {
        Motor0_stcPosSet.i32PosRef = target;
        return;
    }

    /* ---- 轨迹步进 ---- */
    switch (Motor0_stcPosSet.eTrajState)
    {
    case TRAJ_ACCEL:
        /* 加速段：速度按加速度递增 */
        vel += acc;
        if (vel >= vmax)
        {
            vel = vmax;
            Motor0_stcPosSet.eTrajState = TRAJ_CONST;
        }
        /* 检查是否该直接进入减速 (三角波情况) */
        dist_remain = (target - pos_ref) * sign;
        if (dist_remain < 0) dist_remain = 0;
        dist_decel = ((int64_t)vel * vel) / (2LL * (int64_t)dec);
        if (dist_remain <= (int32_t)dist_decel)
        {
            Motor0_stcPosSet.eTrajState = TRAJ_DECEL;
        }
        break;

    case TRAJ_CONST:
        /* 匀速段：保持最大速度 */
        vel = vmax;
        dist_remain = (target - pos_ref) * sign;
        if (dist_remain < 0) dist_remain = 0;
        dist_decel = ((int64_t)vel * vel) / (2LL * (int64_t)dec);
        if (dist_remain <= (int32_t)dist_decel)
        {
            Motor0_stcPosSet.eTrajState = TRAJ_DECEL;
        }
        break;

    case TRAJ_DECEL:
        /* 减速段：速度按减速递减 */
        vel -= dec;
        if (vel <= 0)
        {
            vel = 0;
            Motor0_stcPosSet.i32PosRef = target;
            Motor0_stcPosSet.eTrajState = TRAJ_DONE;
            Motor0_stcPosSet.i32TrajVel = 0;
            return;
        }
        break;

    default:
        break;
    }

    /* 更新参考位置 */
    pos_ref += vel * sign;
    Motor0_stcPosSet.i32PosRef  = pos_ref;
    Motor0_stcPosSet.i32TrajVel = vel;

    /* 防止过冲：如果已经越过目标，直接到位 */
    dist_remain = (target - pos_ref) * sign;
    if (dist_remain <= 0 && Motor0_stcPosSet.eTrajState != TRAJ_DONE)
    {
        Motor0_stcPosSet.i32PosRef  = target;
        Motor0_stcPosSet.i32TrajVel = 0;
        Motor0_stcPosSet.eTrajState = TRAJ_DONE;
    }
}
/* [] END OF FILE */
