#ifndef BRAKE_CONTROL_H
#define BRAKE_CONTROL_H

#include <stdint.h>

/* EtherCAT手动控制：0=请求停机合闸，1=自动管理。 */
extern volatile uint8_t Motor0_u8EthercatBrakeControl;

/* 每1 ms调用，处理请求、故障和开关闸状态机。 */
void Motor_BrakeManager1ms(void);
/* 设置EtherCAT通道有效标志及松闸请求，release：1=松闸，0=锁闸。 */
void Motor_BrakeSetEthercatRequest(uint8_t active, uint8_t release);
/* 以下状态由软件时序判断，不是机械反馈。 */
uint8_t Motor_BrakeIsReleased(void);
uint8_t Motor_BrakeIsEngaged(void);
uint8_t Motor_BrakeIsMotionAllowed(void);
uint8_t Motor_BrakeNeedsTorqueHold(void);
/* 返回1时，target_position为抱闸锁存的位置保持目标。 */
uint8_t Motor_BrakeGetPositionHold(int32_t *target_position);

#endif
