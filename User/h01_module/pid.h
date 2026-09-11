/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: pid.h
 ** Description: Positional and incremental PID function declaration
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __PID_H__
#define __PID_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include <stdint.h>
#include "define.h"
/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/
typedef struct
{
    int32_t i32QN_Kp;
    int32_t i32QN_Ki; /* 普通PI为Qn；Pid_IncKiQ24速度环为Q24。 */
    int32_t i32_Pout;
    int32_t i32_Iout;
    int32_t i32_Out;
    int32_t i32_OutPre;
    int32_t i32QN_Iout; /* 增量PI余数与Ki同格式；位置PI沿用原格式。 */
    int32_t i32_OutMax;
    int32_t i32_OutMin;
	int32_t i32_IOutMax;
    int32_t i32_IOutMin;
    int32_t i32_E0;
    int32_t i32_E1;
    int32_t i32_E0Max;
    int32_t i32_E0Min;
}stc_pid_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/

/**
 ******************************************************************************
 ** \brief Positional PI regulator
 **
 ** \param [in] Error: PI input error: reference - feedback 
 ** \param [in] *pstcPid: PI regulator structure
 ** \param [Qn] Qn: Kp, Ki Q format 
 ** \retval   *pstcPid.i32_Out
 ******************************************************************************/
extern __RAM_FUNC void Pid_Pos(int32_t Error, stc_pid_t *pstcPid, uint8_t Qn);

/**
 ******************************************************************************
 ** \brief incremental PI regulator
 **
 ** \param [in] Error: PI input error: reference - feedback 
 ** \param [in] *pstcPid: PI regulator structure
 ** \param [Qn] Qn: Kp, Ki Q format 
 ** \retval   *pstcPid.i32_Out
 ******************************************************************************/
extern __RAM_FUNC void Pid_Inc(int32_t Error, stc_pid_t *pstcPid, uint8_t Qn);
/* 速度环专用：Kp Q15、Ki Q24，输出及限幅单位不变。 */
extern __RAM_FUNC void Pid_IncKiQ24(int32_t Error, stc_pid_t *pstcPid);

#endif
