#ifndef BRAKE_CONTROL_H
#define BRAKE_CONTROL_H

#include <stdint.h>

/* EtherCAT手动控制：0=请求停机合闸，1=自动管理。 */
extern volatile uint8_t Motor0_u8EthercatBrakeControl;

/* 抱闸设定模式控制
 * 模式：1=自动(默认)，2=手动；其他值按自动处理。
 * 手动值：0=锁闸(BK_IO低)，1=松闸(BK_IO高)。
 * 手动模式仅操作抱闸，不建立位置保持、减速或停机，也不阻断运动目标。
 * 电机仍受原通信使能、调试开关和保护控制；故障锁闸优先。
 * 返回自动后，从最后输出状态继续处理原有自动请求。 */
typedef enum
{
    AUTO_1 = 1,
    MANUAL_2 = 2
} BkMode_t;

typedef enum
{
    LOCK_0 = 0,
    RELEASE_1 = 1
} BkCmd_t;

typedef struct
{
    BkMode_t Mode;    /* 自动/手动。 */
    BkCmd_t Release;  /* 手动设定：锁闸/松闸。 */
} BkCtrl_t;

extern volatile BkCtrl_t g_stBk;

/* 每1 ms调用，处理请求、故障和开关闸状态机。 */
void Motor_BrakeManager1ms(void);
/* 设置EtherCAT通道有效标志及松闸请求，release：1=松闸，0=锁闸。 */
void Motor_BrakeSetEthercatRequest(uint8_t active, uint8_t release);
/* 自动模式按软件时序判断；手动模式反映已应用的输出命令，非机械反馈。 */
uint8_t Motor_BrakeIsReleased(void);
uint8_t Motor_BrakeIsEngaged(void);
uint8_t Motor_BrakeIsMotionAllowed(void);
uint8_t Motor_BrakeNeedsTorqueHold(void);
/* 返回1时，target_position为抱闸锁存的位置保持目标。 */
uint8_t Motor_BrakeGetPositionHold(int32_t *target_position);

#endif
