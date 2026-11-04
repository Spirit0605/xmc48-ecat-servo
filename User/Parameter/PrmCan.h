/* CAN接入：中断只收帧，参数服务与发送只在主循环执行。 */
#ifndef PRM_CAN_H
#define PRM_CAN_H

#include <stdint.h>

/* DAVE初始化、参数恢复后调用；5001为节点地址，沿用DAVE的1Mbit/s。 */
void PrmCanInitialize(void);
/* CAN接收中断入口：读取消息对象并入队，不执行参数回调或电机控制。 */
void PrmCanReceiveIrq(void);
/* SysTick中仅更新时间，供主循环判断分片发送超时。 */
void PrmCanTick1ms(void);
/* 主循环反复调用；每次最多处理一个请求和发送一个分片。 */
void PrmCanTask(void);

#endif /* PRM_CAN_H */
