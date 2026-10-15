/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/

/******************************************************************************
 ** file: define.h
 ** Description:
 ** 
 ** History:
 ** - 2012-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef _Define_H_
#define _Define_H_

/******************************************************************************/
/* Include files                                                              */
/******************************************************************************/
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

/******************************************************************************/
/* Global type definitions ('typedef')                                        */
/******************************************************************************/
/** char type for logical flag (8 bit) */
typedef char                char_t;

/** logical data type (only values are TRUE and FALSE) */
typedef unsigned char       boolean_t;

/** ASCCI character for string generation (4 byte) */
typedef float               float32_t;

/** double precision floating point number (8 byte) */
typedef double              float64_t;

/** function pointer type to void/void function */
typedef void                (*func_ptr_t)(void);

/** function pointer type to void/uint8_t function */
typedef void                (*func_ptr_arg1_t)(uint8_t);

/******************************************************************************/
/* Global pre-processor symbols/macros ('#define')                            */
/******************************************************************************/
#define MCU_IDCHIP 0x0090C000
#define MOTOR_TYPE_75NM  1
#define MOTOR_TYPE_30NM  2
#define MOTOR_TYPE_28NM  3
#define MOTOR_TYPE_45NM  4
#define MOTOR_TYPE  MOTOR_TYPE_30NM   // 1：75 Nm，2：30 Nm，3：28 Nm，4：45 Nm

/* 28/45 Nm的PI暂用30 Nm初值；额定Iq、限流及保护等参数补齐后再开放运行。 */
#if (MOTOR_TYPE == MOTOR_TYPE_28NM) || (MOTOR_TYPE == MOTOR_TYPE_45NM)
#error Configure 28/45 Nm rated current, limits and torque scaling before selecting MOTOR_TYPE
#elif (MOTOR_TYPE != MOTOR_TYPE_75NM) && (MOTOR_TYPE != MOTOR_TYPE_30NM)
#error Unsupported MOTOR_TYPE
#endif

#define BK_HARDWRAD_ENABLE 0U  // 0：无抱闸硬件，1：有抱闸硬件
#define TorqueSensorEnable 0U  // 0：不使用力矩传感器，1：使用力矩传感器
/** basic motor type *****************************************/
#define MOTOR_FAN           0x00
#define MOTOR_BLDC          0x01
#define MOTOR_PUMP          0x02
#define MOTOR_COMPRESSOR    0x03
#define MOTOR_POWERTOOL     0x04

/** basic motor status *****************************************/
#define MOTOR_STOP          0x00
#define MOTOR_RUNNING       0x01
#define MOTOR_INIT          0x02 
#define MOTOR_STOPPING      0x03

/** basic motor stop free down or brake down *******************/

#define MOTOR_STOP_FreeDown  0x00
#define MOTOR_STOP_BRAKE     0x01

/** basic motor startup run level ******************************/
#define MOTOR_START_BSCCharge          0
#define MOTOR_START_SHORTtest          1
#define MOTOR_START_PREORIENT          2
#define MOTOR_START_ORIENT             3
#define MOTOR_START_FORCE      		   4
#define MOTOR_START_CLOSELOOP          5
#define MOTOR_START_CHANGESPEED        6

/* HW test mode */
#define HW_TEST_VOLTAGE                 0
#define HW_TEST_CURRENT          		1
#define HW_TEST_ZERO_VECTOR_NOISE       2

/** define vector clockwise direction *****************************************/
#ifndef CW
#define CW      (0)
#endif

/** define vector counterclockwise direction *********************************/
#ifndef CCW
#define CCW     (1)
#endif

/** define bidirectional for angle position ctrl*******************************/
#ifndef BIDI
#define BIDI    (2)
#endif

/** define bool true **********************************************************/
#ifndef TRUE
#define TRUE    (1)
#endif

/** define bool false *********************************************************/
#ifndef FALSE
#define FALSE   (0)
#endif

#ifndef false
#define false   (0)
#endif

/** define float pi ***********************************************************/
#ifndef PI
#define PI      (3.1415926f)
#endif

/** define constant calculation ************************************************/
#define Q12_SQRT3          0x1BB6
#define Q12_INVSQRT3       0x093C
#define Q12_2INVSQRT3      0x1279

#define Q12_SQUARE3 		0x1BB6
#define Q12_SQRT3_DIV_3 	0x093C
#define Q12_1_DIV_3 		0x0555 
#define Q12_3_DIV_2 		0x1800 

/** return Q22 format Angle. Angle: 0~360 *************************************/
#define DEGREE_Q22(Angle) ((int32_t)((0x3FFFFF/360.0f)*Angle))

/** Q format transfer **********************************************************/
#define Qn_Qm(Qn, n, m) (((n) > (m)) ? ((int32_t)(Qn) >> ((n) - (m))) : ((int32_t)(Qn) << ((m) - (n))))

/** define sign() function ****************************************************/
#define SIGN(X)  (((X)>0) ? (1):((X)<0 ? (-1):(0)))

/** return the abs value ******************************************************/
#define ABS(x)    (((x) >= 0) ? (x) : (-x))

/** returns the minimum value out of two values *******************************/
#define MIN( X, Y )  ((X) < (Y) ? (X) : (Y))

/** returns the maximum value out of two values *******************************/
#define MAX( X, Y )  ((X) > (Y) ? (X) : (Y))

/** returns the dimension of an array *****************************************/
#define ARRAY_SIZE( X )  (sizeof(X) / sizeof(X[0]))

/** returns the dimension of an array *****************************************/
#define LIMIT_VAL_TO_SCOPE(Var,Max,Min) (Var = ((Var) > (Max) ? (Max) : ((Var) < (Min) ? Min : Var)))

/* Qn math base value */
#define Q0_BASE  1L
#define Q1_BASE  2L
#define Q2_BASE  4L
#define Q3_BASE  8L
#define Q4_BASE  16L
#define Q5_BASE  32L
#define Q6_BASE  64L
#define Q7_BASE  128L
#define Q8_BASE  256L
#define Q9_BASE  512L
#define Q10_BASE 1024L
#define Q11_BASE 2048L
#define Q12_BASE 4096L
#define Q13_BASE 8192L
#define Q14_BASE 16384L
#define Q15_BASE 32768L
#define Q16_BASE 65536L
#define Q17_BASE 131072L
#define Q18_BASE 262144L
#define Q19_BASE 524288L
#define Q20_BASE 1048576L
#define Q21_BASE 2097152L
#define Q22_BASE 4194304L
#define Q23_BASE 8388608L
#define Q24_BASE 16777216L
#define Q25_BASE 33554432L
#define Q26_BASE 67108864L
#define Q27_BASE 134217728L
#define Q28_BASE 268435456L
#define Q29_BASE 536870912L
#define Q30_BASE 1073741824L
#define Q31_BASE 2147483648L

#define  Q0(value)  (int32_t)((value) * 0x00000001)
#define  Q1(value)  (int32_t)((value) * 0x00000002)
#define  Q2(value)  (int32_t)((value) * 0x00000004)
#define  Q3(value)  (int32_t)((value) * 0x00000008)
#define  Q4(value)  (int32_t)((value) * 0x00000010)
#define  Q5(value)  (int32_t)((value) * 0x00000020)
#define  Q6(value)  (int32_t)((value) * 0x00000040)
#define  Q7(value)  (int32_t)((value) * 0x00000080)
#define  Q8(value)  (int32_t)((value) * 0x00000100)
#define  Q9(value)  (int32_t)((value) * 0x00000200)
#define Q10(value)  (int32_t)((value) * 0x00000400)
#define Q11(value)  (int32_t)((value) * 0x00000800)
#define Q12(value)  (int32_t)((value) * 0x00001000)
#define Q13(value)  (int32_t)((value) * 0x00002000)
#define Q14(value)  (int32_t)((value) * 0x00004000)
#define Q15(value)  (int32_t)((value) * 0x00008000)
#define Q16(value)  (int32_t)((value) * 0x00010000)
#define Q17(value)  (int32_t)((value) * 0x00020000)
#define Q18(value)  (int32_t)((value) * 0x00040000)
#define Q19(value)  (int32_t)((value) * 0x00080000)
#define Q20(value)  (int32_t)((value) * 0x00100000)
#define Q21(value)  (int32_t)((value) * 0x00200000)
#define Q22(value)  (int32_t)((value) * 0x00400000)
#define Q23(value)  (int32_t)((value) * 0x00800000)
#define Q24(value)  (int32_t)((value) * 0x01000000)
#define Q25(value)  (int32_t)((value) * 0x02000000)
#define Q26(value)  (int32_t)((value) * 0x04000000)
#define Q27(value)  (int32_t)((value) * 0x08000000)
#define Q28(value)  (int32_t)((value) * 0x10000000)
#define Q29(value)  (int32_t)((value) * 0x20000000)
#define Q30(value)  (int32_t)((value) * 0x40000000)

#define Q0mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>0))
#define Q1mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>1))
#define Q2mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>2))
#define Q3mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>3))
#define Q4mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>4))
#define Q5mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>5))
#define Q6mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>6))
#define Q7mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>7))
#define Q8mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>8))
#define Q9mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>9))
#define Q10mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>10))
#define Q11mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>11))
#define Q12mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>12))
#define Q13mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>13))
#define Q14mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>14))
#define Q15mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>15))
#define Q16mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>16))
#define Q17mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>17))
#define Q18mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>18))
#define Q19mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>19))
#define Q20mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>20))
#define Q21mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>21))
#define Q22mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>22))
#define Q23mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>23))
#define Q24mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>24))
#define Q25mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>25))
#define Q26mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>26))
#define Q27mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>27))
#define Q28mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>28))
#define Q29mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>29))
#define Q30mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>30))
#define Q31mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>31))
#define Q32mpy(A,B) ((int32_t)((((int64_t)(A)) * ((int64_t)(B)))>>32))

/* motor control mode */
#define MODE_SPEED_CTRL  1      /** speed control mode  */
#define MODE_POWER_CTRL  2      /** power control mode  */
#define MODE_TORQU_CTRL  3      /** torque control mode */

/* PWM Trap Mode */
#define PWM_KILL_ByTrapSignal 1 /** PWM killed off automatic by kill signal */
#define PWM_KILL_ByGPIOIsr    2 /** PWM killed off by GPIO interrupt event  */

#define POWER_LIMIT_BY_SPEED_DOWN	    0   // power PI output max speed
#define POWER_LIMIT_BY_CURRENT_DOWN     1   // power PI output max current, power speed limit PI output the max output current of FOC speed PI regulator

#define BRAKE_MODE_Current		0
#define BRAKE_MODE_Observer		1
#define BRAKE_MODE_HW		    2

/* 抱闸请求: 1=释放 / 0=锁紧；实际GPIO仅由Motor_BrakeManager1ms控制 */
extern uint8_t sBrakeCtrl;
extern uint8_t g_u8BkCtrl;  /* 保留兼容: IAR watch 窗口调试用 */

#if !defined(__RAM_FUNC)
#if defined ( __CC_ARM )
// http://www.keil.com/support/docs/3723.htm
#define __RAM_FUNC __attribute__((section("RAMCODESECTION")))
#elif defined (__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
#define __RAM_FUNC __attribute__((section("RAMCODESECTION")))
#elif defined ( __ICCARM__ )
// https://www.iar.com/support/tech-notes/linker/controlling-placement-of-the-section-where-__ramfunc-functions-reside-ewarm-5.x--6.x/
#define __RAM_FUNC __ramfunc
#elif defined ( __GNUC__ )
#define __RAM_FUNC __attribute__((section(".ram_code"), long_call))
#elif defined ( __TASKING__ )
#define __RAM_FUNC __attribute__((section(".ram_code")))
#endif
#endif

/******************************************************************************/
/* Global variable declarations ('extern', definition in C source)            */
/******************************************************************************/

/******************************************************************************/
/* Global function prototypes ('extern', definition in C source)              */
/******************************************************************************/

#endif
