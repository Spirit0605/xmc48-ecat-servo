/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: math.c
 ** Description: software math function for sin, cosine, arctan, sqrt
 ** 
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/


/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include "define.h"

/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/
const uint16_t i16Q12_SinTb[] = { 0x0000,//0
      0x0019, 0x0032, 0x004B, 0x0065, 0x007E, 0x0097, 0x00B0, 0x00C9, 0x00E2, 0x00FB, //10
      0x0114, 0x012D, 0x0146, 0x015F, 0x0178, 0x0191, 0x01AA, 0x01C3, 0x01DC, 0x01F5, //20
      0x020E, 0x0227, 0x0240, 0x0259, 0x0272, 0x028B, 0x02A3, 0x02BC, 0x02D5, 0x02EE, //30
      0x0306, 0x031F, 0x0338, 0x0350, 0x0369, 0x0381, 0x039A, 0x03B2, 0x03CB, 0x03E3, //40
      0x03FC, 0x0414, 0x042C, 0x0444, 0x045D, 0x0475, 0x048D, 0x04A5, 0x04BD, 0x04D5, //50
      0x04ED, 0x0505, 0x051D, 0x0534, 0x054C, 0x0564, 0x057C, 0x0593, 0x05AB, 0x05C2, //60
      0x05DA, 0x05F1, 0x0608, 0x061F, 0x0637, 0x064E, 0x0665, 0x067C, 0x0693, 0x06AA, //70
      0x06C1, 0x06D7, 0x06EE, 0x0705, 0x071B, 0x0732, 0x0748, 0x075E, 0x0775, 0x078B, //80
      0x07A1, 0x07B7, 0x07CD, 0x07E3, 0x07F9, 0x080E, 0x0824, 0x083A, 0x084F, 0x0865, //90
      0x087A, 0x088F, 0x08A5, 0x08BA, 0x08CF, 0x08E4, 0x08F8, 0x090D, 0x0922, 0x0937, //100
      0x094B, 0x095F, 0x0974, 0x0988, 0x099C, 0x09B0, 0x09C4, 0x09D8, 0x09EC, 0x09FF, //110
      0x0A13, 0x0A26, 0x0A3A, 0x0A4D, 0x0A60, 0x0A73, 0x0A86, 0x0A99, 0x0AAC, 0x0ABF, //120
      0x0AD1, 0x0AE4, 0x0AF6, 0x0B08, 0x0B1B, 0x0B2D, 0x0B3E, 0x0B50, 0x0B62, 0x0B74, //130
      0x0B85, 0x0B97, 0x0BA8, 0x0BB9, 0x0BCA, 0x0BDB, 0x0BEC, 0x0BFC, 0x0C0D, 0x0C1E, //140
      0x0C2E, 0x0C3E, 0x0C4E, 0x0C5E, 0x0C6E, 0x0C7E, 0x0C8E, 0x0C9D, 0x0CAC, 0x0CBC, //150
      0x0CCB, 0x0CDA, 0x0CE9, 0x0CF8, 0x0D06, 0x0D15, 0x0D23, 0x0D32, 0x0D40, 0x0D4E, //160
      0x0D5C, 0x0D69, 0x0D77, 0x0D85, 0x0D92, 0x0D9F, 0x0DAC, 0x0DB9, 0x0DC6, 0x0DD3, //170
      0x0DDF, 0x0DEC, 0x0DF8, 0x0E04, 0x0E10, 0x0E1C, 0x0E28, 0x0E34, 0x0E3F, 0x0E4B, //180
      0x0E56, 0x0E61, 0x0E6C, 0x0E77, 0x0E81, 0x0E8C, 0x0E96, 0x0EA1, 0x0EAB, 0x0EB5, //190
      0x0EBF, 0x0EC8, 0x0ED2, 0x0EDB, 0x0EE4, 0x0EEE, 0x0EF7, 0x0EFF, 0x0F08, 0x0F11, //200
      0x0F19, 0x0F21, 0x0F29, 0x0F31, 0x0F39, 0x0F41, 0x0F48, 0x0F50, 0x0F57, 0x0F5E, //210
      0x0F65, 0x0F6C, 0x0F72, 0x0F79, 0x0F7F, 0x0F85, 0x0F8B, 0x0F91, 0x0F97, 0x0F9C, //220
      0x0FA2, 0x0FA7, 0x0FAC, 0x0FB1, 0x0FB6, 0x0FBB, 0x0FBF, 0x0FC4, 0x0FC8, 0x0FCC, //230
      0x0FD0, 0x0FD4, 0x0FD7, 0x0FDB, 0x0FDE, 0x0FE1, 0x0FE4, 0x0FE7, 0x0FEA, 0x0FEC, //240
      0x0FEF, 0x0FF1, 0x0FF3, 0x0FF5, 0x0FF7, 0x0FF8, 0x0FFA, 0x0FFB, 0x0FFC, 0x0FFD, //250
      0x0FFE, 0x0FFF, 0x0FFF, 0x1000, 0x1000, 0x1000                                  //256
}; 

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

/**
 ******************************************************************************
 ** \brief logial shift
 **
 ** \param [in] i3Data: intput value
 ** \param [in] i32ShiftBits: shift bit
 **
 ** \retval     the logical shift value
 ******************************************************************************/
int32_t Math_RightShift(int32_t i3Data, uint32_t i32ShiftBits)
{
    uint32_t u32Temp0;
    uint32_t u32Temp1;
    uint32_t u32Temp2;

    u32Temp0 = i3Data >> 31;
    u32Temp1 = ((uint32_t) (i3Data)) >> 31;
    u32Temp2 = (uint32_t) (i3Data) - u32Temp1;
    u32Temp2 ^= u32Temp0;
    u32Temp2 >>= i32ShiftBits;
    u32Temp2 ^= u32Temp0;
    u32Temp2 += u32Temp1;
    return ((int32_t) (u32Temp2));
}

/**
 ******************************************************************************
 ** \brief sine function by look-up table
 **
 ** \param [in] i32Angle: Q22 format P.U. angle
 **
 ** \retval     Q12-sin(angle)
 ******************************************************************************/
int32_t Math_Sin(int32_t i32Angle)
{
    uint32_t i32AngleTemp;
    int32_t i32Q12_SineValue;

    i32AngleTemp = i32Angle & 0x03FF; //0~1024
    if (i32AngleTemp <= 256)
    {
        i32Q12_SineValue = i16Q12_SinTb[i32AngleTemp];
    }
    else if (i32AngleTemp <= 512)
    {
        i32AngleTemp = 512 - i32AngleTemp;
        i32Q12_SineValue = i16Q12_SinTb[i32AngleTemp];
    }
    else if (i32AngleTemp <= 768)
    {
        i32AngleTemp -= 512;
        i32Q12_SineValue = -i16Q12_SinTb[i32AngleTemp];
    }
    else
    {
        i32AngleTemp = 1024 - i32AngleTemp;
        i32Q12_SineValue = -i16Q12_SinTb[i32AngleTemp];
    }
    return (i32Q12_SineValue);
}

/**
 ******************************************************************************
 ** \brief cosine function by look-up table
 **
 ** \param [in] i32Angle: Q22 format P.U. angle
 **
 ** \retval     Q12-cosine(angle)
 ******************************************************************************/
int32_t Math_Cos(int32_t i32Angle)
{
    return (Math_Sin(i32Angle + 0x100));
}

/**
 ******************************************************************************
 ** \brief Math_Sqrt(i32_x) function
 **
 ** \param [in] integer between 0x0000_0000 ~ 0x7FFF_FFFF
 **
 ** \retval     square root of i32_x
 ******************************************************************************/
int32_t Math_Sqrt(int32_t i32QN_Root)
{
	if(i32QN_Root <= 0) return 0;
	
    int32_t i32Qm_Sqrt = 0;
    int32_t SqrtTemp;
	
	SqrtTemp = i32Qm_Sqrt + (1 << 30);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 30);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 28);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 28);
    }

	
	SqrtTemp = i32Qm_Sqrt + (1 << 26);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 26);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 24);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 24);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 22);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 22);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 20);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 20);
    }

	
	SqrtTemp = i32Qm_Sqrt + (1 << 18);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 18);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 16);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 16);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 14);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 14);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 12);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 12);
    }

	
	SqrtTemp = i32Qm_Sqrt + (1 << 10);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 10);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 8);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 8);
    }
	
	SqrtTemp = i32Qm_Sqrt + (1 << 6);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 6);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 4);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 4);
    }

	
	SqrtTemp = i32Qm_Sqrt + (1 << 2);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 2);
    }

	SqrtTemp = i32Qm_Sqrt + (1 << 0);
    i32Qm_Sqrt >>= 1;
    if (SqrtTemp <= i32QN_Root)
    {
        i32QN_Root -= SqrtTemp;
        i32Qm_Sqrt += (1 << 0);
    }

	return (i32Qm_Sqrt);
}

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
int32_t Math_Atan2(int32_t i32_x, int32_t i32_y)
{
	int32_t i32Q24_angle = 0;
    int32_t i32Q22_angle = 0;
    int32_t i32Q16_Tan = 0;

    /** special case handling *************************************************/
    if(0 == i32_x)
    {
        if(i32_y > 0)
        {
            i32Q22_angle = 0x100000;        // 90 degree
        }
        else if(i32_y < 0)
        {
            i32Q22_angle = 0x300000;        // 270 degree
        }
        else
        {
            i32Q22_angle = 0;               // 0 degree
        }

        return i32Q22_angle;
    }
    if(0 == i32_y)
    {
        if(i32_x > 0)
        {
            i32Q22_angle = 0;            // 0 degree
        }
        else
        {
            i32Q22_angle = 0x200000;     // 180 degree
        }

        return i32Q22_angle;
    }

    /** atan(a) = a/8 + [0.2731*a* (1-|a|)]/(2*pi), in PU, with -1<a<1 ********/
    if(abs(i32_x) >= abs(i32_y))
    {
        i32Q24_angle = ((Q30_BASE/i32_x) * i32_y)>>9;   // a/8
        i32Q16_Tan = i32Q22_angle>>5;
        i32Q16_Tan = (i32Q16_Tan * (Q16_BASE - abs(i32Q16_Tan)))>>16;// <0.25
        i32Q24_angle += (i32Q16_Tan * 11394)>>10;    // 11394 = Q18(0.2731/2pi)
        i32Q22_angle = i32Q24_angle>>2;
        if(i32_x > 0)
        {
            i32Q22_angle &= 0x3FFFFF;
        }
        else
        {
            i32Q22_angle += 0x200000;
        }
    }
    else
    {
        i32Q24_angle = ((Q30_BASE/i32_y) * i32_x)>>9;   // a/8
        i32Q16_Tan = i32Q24_angle>>5;
        i32Q16_Tan = (i32Q16_Tan * (Q16_BASE - abs(i32Q16_Tan)))>>16;    //<0.25
        i32Q24_angle += (i32Q16_Tan * 11394)>>10;    // 11394 = Q18(0.2731/2pi)
		i32Q22_angle = i32Q24_angle>>2;
        if(i32_y > 0)
        {
            i32Q22_angle = 0x100000 - i32Q22_angle;
        }
        else
        {
            i32Q22_angle = 0x300000 - i32Q22_angle;
        }
    }
    return i32Q22_angle;
}


