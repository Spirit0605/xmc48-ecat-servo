/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: math.h
 ** Description: software math function for sin, cosine, arctan, sqrt declaration
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __MATH_H__
#define __MATH_H__

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"

/*****************************************************************************/
/* Global pre-processor symbols/macros ('#define')                           */
/*****************************************************************************/

/*****************************************************************************/
/* Global type definitions ('typedef')                                       */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/

/**
 ******************************************************************************
 ** \brief logial shift
 **
 ** \param [in] i3Data: intput value
 ** \param [in] i32ShiftBits: shift bit
 **
 ** \retval     the logical shift value
 **
 ** eg: 
 ** int32_t x = -256;
 ** int32_t y = Math_RightShift(x, 4); the calculated result: y = -16;
 ******************************************************************************/
extern int32_t Math_RightShift(int32_t i32Data, uint32_t i32ShiftBits);

/**
 ******************************************************************************
 ** \brief sine function by look-up table
 **
 ** \param [in] i32Angle: Q22 format P.U. angle
 **
 ** \retval     Q12-sin(angle)

 ** eg: 
 ** int32_t x = Q22(90.0f/360); //90 degree
 ** int32_t y = Math_Sin(x); the calculated result: y = Q12(1.0f);
 ******************************************************************************/
extern int32_t Math_Sin(int32_t i32Angle);

/**
 ******************************************************************************
 ** \brief sine function by look-up table
 **
 ** \param [in] i32Angle: Q22 format P.U. angle
 **
 ** \retval     Q12-cosine(angle)

 ** eg: 
 ** int32_t x = Q22(90.0f/360); //90 degree
 ** int32_t y = Math_Cos(x); the calculated result: y = Q12(0.0f);
 ******************************************************************************/
extern int32_t Math_Cos(int32_t i32Angle);

/**
 ******************************************************************************
 ** \brief Math_Sqrt(i32_x) function
 **
 ** \param [in] integer between 0x0000_0000 ~ 0x7FFF_FFFF
 **
 ** \retval     square root of i32_x
 ** eg: 
 ** int32_t x = 100; 
 ** int32_t y = Math_Sqrt(x); the calculated result: y = 10;
 ******************************************************************************/
extern int32_t Math_Sqrt(int32_t i32QN_Root);

/**
 ******************************************************************************
 ** \brief Math_Atan2(x, y) function
 **         1. the input x, and y should have the same Q-format
 **         2. both x and y should less than 2^24, otherwise precision degrades
 **
 ** \param [in] i32_x: x-axis value, < 2^24
 ** \param [in] i32_y: y-axis value, < 2^24
 **
 ** \retval     int32_t i32Q22_angle: Q22 format P.U. angle
 ******************************************************************************/
extern int32_t Math_Atan2(int32_t i32_x, int32_t i32_y);

#endif