/*
 * Vofa.h
 *
 *  Created on: Mar 17, 2026
 *      Author: ZZK-030038
 */

#ifndef PROBESCOPE_VOFA_H_
#define PROBESCOPE_VOFA_H_


/* 共用体定义 */
typedef union
{
    float DataFloat;
    uint16_t DataUint16[2];
}BSP_FLOAT_UNION;

/* 声明指针类型 */
typedef BSP_FLOAT_UNION *BSP_FLOAT_UNION_HANDLE;

extern void Uart_Init();

void Solve_Cmd();

void Vofa_SendFloat(BSP_FLOAT_UNION* data,uint8_t len);
void Vofa_Sendgraph();

extern void Uart_Init();

#endif /* PROBESCOPE_VOFA_H_ */
