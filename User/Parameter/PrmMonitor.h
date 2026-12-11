/* 模组监控V1：主循环只读采集，输出固定72字节逻辑数据区。 */
#ifndef PRM_MONITOR_H
#define PRM_MONITOR_H

#include <stdint.h>

#define PRM_MONITOR_VERSION       1U
#define PRM_MONITOR_BYTES        72U
#define PRM_MONITOR_VALID_MASK    0x00FFFFFFUL
#define PRM_MONITOR_OVERFLOW      1U

/* 毫秒节拍只递增计数；采集不修改中断状态，不推进电机状态机。 */
void PrmMonitorTick1ms(void);
/* 由主循环串行调用；容量不足或空指针返回0，不写入不完整数据。 */
uint8_t PrmMonitorRead(uint8_t *Data, uint16_t Capacity);

#endif
