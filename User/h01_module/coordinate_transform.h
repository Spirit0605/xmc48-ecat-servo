/******************************************************************************
** Copyright (c) 2015-2023, Infineon Technologies AG
** All rights reserved.
** Compile IDE: DAVE 4.5, IAR8.4 or up
** Author: IFX ICW Chengdu App Team
*******************************************************************************/
/******************************************************************************
 ** file: coordinate_transform.h
 ** Description:
 ** clarke, park and its' invert transfer equation function declaration
 **
 ** History:
 ** - 2023-05-25  1.0.0   First Version
 ******************************************************************************/
#ifndef __EQU_TRANSFORM_H__
#define __EQU_TRANSFORM_H__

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
    int32_t i32Q8_Xu;
    int32_t i32Q8_Xv;
    int32_t i32Q8_Xw;
} stc_uvw_t;

typedef struct
{
    int32_t i32Q8_Xa;
    int32_t i32Q8_Xb;
} stc_ab_t;

typedef struct
{
    int32_t i32Q8_Xd;
    int32_t i32Q8_Xq;
    int32_t i32Q12_Cos;
    int32_t i32Q12_Sin;
} stc_dq_t;

/*****************************************************************************/
/* Global variable declarations ('extern', definition in C source)           */
/*****************************************************************************/

/*****************************************************************************/
/* Global function prototypes ('extern', definition in C source)             */
/*****************************************************************************/
static inline void Clark(stc_uvw_t *pstc_uvw, stc_ab_t *pstc_ab)
{
    pstc_ab->i32Q8_Xa = pstc_uvw->i32Q8_Xu;
    pstc_ab->i32Q8_Xb = ((Q12_INVSQRT3 * pstc_uvw->i32Q8_Xu) + (Q12_2INVSQRT3 * pstc_uvw->i32Q8_Xv)) >> 12;
}

static inline void InvClark(stc_ab_t *pstc_ab, stc_uvw_t *pstc_uvw)
{
    int32_t sltemp;
    sltemp = (pstc_ab->i32Q8_Xa * Q12_SQRT3) >> 12;
    pstc_uvw->i32Q8_Xu = pstc_ab->i32Q8_Xb;
    pstc_uvw->i32Q8_Xv = (sltemp - pstc_ab->i32Q8_Xb) >> 1;
    pstc_uvw->i32Q8_Xw = -(sltemp + pstc_ab->i32Q8_Xb) >> 1;
}

static inline void InvClark2(stc_ab_t *pstc_ab, stc_uvw_t *pstc_uvw)
{
    int32_t i32Q8_temp1;
    int32_t i32Q20_temp2;

    pstc_uvw->i32Q8_Xu = pstc_ab->i32Q8_Xa;
    i32Q8_temp1 = -(pstc_ab->i32Q8_Xa >> 1);
    i32Q20_temp2 = (Q12_SQRT3 * pstc_ab->i32Q8_Xb) >> 1;
    pstc_uvw->i32Q8_Xv = i32Q8_temp1 + (i32Q20_temp2 >> 12);
    pstc_uvw->i32Q8_Xw = -(pstc_uvw->i32Q8_Xu + pstc_uvw->i32Q8_Xv);
}

static inline void Park(stc_ab_t *pstc_ab, stc_dq_t *pstc_dq)
{
    int32_t i32Q24_temp1, i32Q24_temp2;
    i32Q24_temp1 = pstc_ab->i32Q8_Xa * pstc_dq->i32Q12_Cos;
    i32Q24_temp2 = pstc_ab->i32Q8_Xb * pstc_dq->i32Q12_Sin;
    pstc_dq->i32Q8_Xd = (i32Q24_temp1 + i32Q24_temp2) >> 12;

    i32Q24_temp1 = pstc_ab->i32Q8_Xb * pstc_dq->i32Q12_Cos;
    i32Q24_temp2 = pstc_ab->i32Q8_Xa * pstc_dq->i32Q12_Sin;
    pstc_dq->i32Q8_Xq = (i32Q24_temp1 - i32Q24_temp2) >> 12;
}

static inline void InvPark(stc_dq_t *pstc_dq, stc_ab_t *pstc_ab)
{
    int32_t i32Q24_temp1, i32Q24_temp2;
    i32Q24_temp1 = pstc_dq->i32Q8_Xd * pstc_dq->i32Q12_Cos;
    i32Q24_temp2 = pstc_dq->i32Q8_Xq * pstc_dq->i32Q12_Sin;
    pstc_ab->i32Q8_Xa = (i32Q24_temp1 - i32Q24_temp2) >> 12;

    i32Q24_temp1 = pstc_dq->i32Q8_Xd * pstc_dq->i32Q12_Sin;
    i32Q24_temp2 = pstc_dq->i32Q8_Xq * pstc_dq->i32Q12_Cos;
    pstc_ab->i32Q8_Xb = (i32Q24_temp1 + i32Q24_temp2) >> 12;
}

#endif
