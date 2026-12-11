#ifndef SPEED_ESTIMATOR_H
#define SPEED_ESTIMATOR_H

#include <stdint.h>

enum
{
    SPEED_EST_WAITING = 0, /* 尚未形成完整测速窗口。 */
    SPEED_EST_VALID,       /* 已形成测速结果，不代表SPI帧校验通过。 */
    SPEED_EST_STOPPED,     /* 低速无有效T事件，估计输出为零，不是静止证明。 */
    SPEED_EST_INVALID      /* 输入越界、时间中断或位置增量异常。 */
};

typedef struct
{
    /* 白盒输出：均为电机端机械Hz，Q8；由调用方选择是否接入控制。 */
    int32_t i32Q8_SpeedM;
    int32_t i32Q8_SpeedT;
    int32_t i32Q8_Speed;
    uint16_t u16MWeightQ8; /* 0用T法，256用M法，中间线性融合。 */
    uint8_t u8Status;
    uint8_t u8TValid;
    uint32_t u32InvalidCount;

    /* 算法状态独立保存，不改变预编译库使用的编码器结构。 */
    uint32_t u32TimerHz;
    uint32_t u32WindowTicks;
    uint32_t u32StopTicks;
    uint32_t u32MaxGapTicks;
    uint32_t u32PrevTick;
    uint32_t u32MStartTick;
    uint32_t u32TStartTick;
    uint32_t u32TPeriodTicks;
    int32_t i32PrevAngle;
    int32_t i32MDelta;
    int32_t i32TDelta;
    int32_t i32TEventDelta;
    int8_t i8TDirection;
    uint8_t u8Initialized;
} stc_SpeedEstimator_t;

/* timer_hz为传入时间戳的计数频率；时间戳允许UINT32自然回绕。 */
void SpeedEstimator_Init(stc_SpeedEstimator_t *obj, uint32_t timer_hz);
void SpeedEstimator_Reset(stc_SpeedEstimator_t *obj);
/* angle为方向已对齐的19位单圈角度；tick必须对应本次新采样。 */
void SpeedEstimator_Update(stc_SpeedEstimator_t *obj, int32_t angle, uint32_t tick);

#endif
