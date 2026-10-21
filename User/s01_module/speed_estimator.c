#include "h01_module\speed_estimator.h"
#include <string.h>

/* 软件M/T：固定时间测位移 + 固定位移测时间，不是AB脉冲硬件捕获。 */
#define SPEED_EST_COUNTS_PER_REV  524288L
#define SPEED_EST_WINDOW_US       1000U   /* M法和融合结果约每1ms更新。 */
#define SPEED_EST_T_COUNTS        32L     /* T法累计位移门槛，单位为电机编码器count。 */
#define SPEED_EST_STOP_US         100000U /* 100ms无T法事件，低速结果归零。 */
#define SPEED_EST_MAX_GAP_US      2000U   /* 采样中断超过2ms，重新建立基准。 */
#define SPEED_EST_M_LOW_Q8        32L     /* 约1337末端count/s（7.5电机rpm）以下优先T法。 */
#define SPEED_EST_M_HIGH_Q8       128L    /* 约5350末端count/s（30电机rpm）以上使用M法。 */

static int32_t SpeedEstimator_Calculate(int32_t delta, uint32_t ticks, uint32_t timer_hz)
{
    /* Hz×256 = count×timer_hz / (ticks×524288/256)。 */
    int64_t divisor = (int64_t)ticks * 2048;
    int64_t speed = (int64_t)delta * timer_hz;
    /* 正负对称四舍五入，避免多次截断产生系统性偏小。 */
    speed = (speed + ((speed >= 0) ? divisor / 2 : -divisor / 2)) / divisor;
    if (speed > INT32_MAX) speed = INT32_MAX;
    if (speed < INT32_MIN) speed = INT32_MIN;
    return (int32_t)speed;
}

void SpeedEstimator_Init(stc_SpeedEstimator_t *obj, uint32_t timer_hz)
{
    if (obj == NULL) return;
    memset(obj, 0, sizeof(*obj));
    /* 当前接入CPU周期计数器；限制频率以保证时间换算不溢出。 */
    if (timer_hz < 1000000U || timer_hz > 200000000U)
    {
        obj->u8Status = SPEED_EST_INVALID;
        return;
    }
    obj->u32TimerHz = timer_hz;
    obj->u32WindowTicks = (uint32_t)((uint64_t)timer_hz * SPEED_EST_WINDOW_US / 1000000U);
    obj->u32StopTicks = (uint32_t)((uint64_t)timer_hz * SPEED_EST_STOP_US / 1000000U);
    obj->u32MaxGapTicks = (uint32_t)((uint64_t)timer_hz * SPEED_EST_MAX_GAP_US / 1000000U);
}

void SpeedEstimator_Reset(stc_SpeedEstimator_t *obj)
{
    if (obj != NULL) SpeedEstimator_Init(obj, obj->u32TimerHz);
}

static void SpeedEstimator_Invalidate(stc_SpeedEstimator_t *obj)
{
    uint32_t count = obj->u32InvalidCount;
    SpeedEstimator_Reset(obj);
    obj->u32InvalidCount = (count < UINT32_MAX) ? count + 1U : count;
    obj->u8Status = SPEED_EST_INVALID;
}

void SpeedEstimator_Update(stc_SpeedEstimator_t *obj, int32_t angle, uint32_t tick)
{
    int32_t delta;
    int32_t magnitude;
    uint32_t elapsed;
    uint32_t t_age;

    if (obj == NULL || obj->u32TimerHz == 0U) return;
    if (angle < 0 || angle >= SPEED_EST_COUNTS_PER_REV)
    {
        SpeedEstimator_Invalidate(obj);
        return;
    }
    if (obj->u8Initialized == 0U)
    {
        obj->i32PrevAngle = angle;
        obj->u32PrevTick = tick;
        obj->u32MStartTick = tick;
        obj->u32TStartTick = tick;
        obj->u8Initialized = 1U;
        return;
    }

    elapsed = tick - obj->u32PrevTick;
    if (elapsed == 0U || elapsed > obj->u32MaxGapTicks)
    {
        SpeedEstimator_Invalidate(obj);
        return;
    }
    delta = angle - obj->i32PrevAngle;
    if (delta > SPEED_EST_COUNTS_PER_REV / 2) delta -= SPEED_EST_COUNTS_PER_REV;
    if (delta < -SPEED_EST_COUNTS_PER_REV / 2) delta += SPEED_EST_COUNTS_PER_REV;
    /* 半圈跳变方向不明确；此检查不能代替SPI帧校验。 */
    if (delta == SPEED_EST_COUNTS_PER_REV / 2 || delta == -SPEED_EST_COUNTS_PER_REV / 2)
    {
        SpeedEstimator_Invalidate(obj);
        return;
    }
    obj->i32PrevAngle = angle;
    obj->u32PrevTick = tick;
    obj->i32MDelta += delta;
    obj->i32TDelta += delta;
    /* 一个M窗口内超过一圈属于异常，不将其作为真实高速输出。 */
    if (obj->i32MDelta > SPEED_EST_COUNTS_PER_REV || obj->i32MDelta < -SPEED_EST_COUNTS_PER_REV)
    {
        SpeedEstimator_Invalidate(obj);
        return;
    }

    if (obj->i32TDelta >= SPEED_EST_T_COUNTS || obj->i32TDelta <= -SPEED_EST_T_COUNTS)
    {
        int8_t direction = (int8_t)((obj->i32TDelta > 0) ? 1 : -1);
        /* 反向首个事件可能包含前一次运动，丢弃它，等待新的同向事件。 */
        obj->u8TValid = (uint8_t)((obj->i8TDirection == 0 || direction == obj->i8TDirection) ? 1U : 0U);
        obj->i8TDirection = direction;
        obj->i32TEventDelta = obj->i32TDelta; /* 保留越过门槛的实际位移。 */
        obj->u32TPeriodTicks = tick - obj->u32TStartTick;
        obj->u32TStartTick = tick;
        obj->i32TDelta = 0;
    }
    else if (obj->u8TValid == 0U && obj->i32TDelta == 0)
    {
        /* 静止等待不计入下一次起步的T法测量时间。 */
        obj->u32TStartTick = tick;
    }

    t_age = tick - obj->u32TStartTick;
    if (t_age >= obj->u32StopTicks)
    {
        obj->u8TValid = 0U;
        obj->i8TDirection = 0;
        obj->i32TDelta = 0;
        obj->u32TStartTick = tick;
    }
    elapsed = tick - obj->u32MStartTick;
    if (elapsed < obj->u32WindowTicks) return;

    obj->i32Q8_SpeedM = SpeedEstimator_Calculate(obj->i32MDelta, elapsed, obj->u32TimerHz);
    obj->i32MDelta = 0;
    obj->u32MStartTick = tick;
    obj->i32Q8_SpeedT = 0;
    if (obj->u8TValid != 0U)
    {
        /* 等待下一事件时逐渐衰减，避免停转后一直保留旧速度。 */
        uint32_t period = obj->u32TPeriodTicks;
        if (t_age > period) period = t_age;
        obj->i32Q8_SpeedT = SpeedEstimator_Calculate(obj->i32TEventDelta, period, obj->u32TimerHz);
    }

    magnitude = (obj->i32Q8_SpeedM < 0) ? -obj->i32Q8_SpeedM : obj->i32Q8_SpeedM;
    if (magnitude <= SPEED_EST_M_LOW_Q8) obj->u16MWeightQ8 = 0U;
    else if (magnitude >= SPEED_EST_M_HIGH_Q8) obj->u16MWeightQ8 = 256U;
    else obj->u16MWeightQ8 = (uint16_t)((magnitude - SPEED_EST_M_LOW_Q8) * 256 /
                                      (SPEED_EST_M_HIGH_Q8 - SPEED_EST_M_LOW_Q8));

    if (obj->u8TValid == 0U)
    {
        /* 低速尚无有效事件时不放大单count噪声；高速仍允许M法输出。 */
        obj->i32Q8_Speed = (obj->u16MWeightQ8 != 0U) ? obj->i32Q8_SpeedM : 0;
    }
    else if ((obj->i32Q8_SpeedM > 0 && obj->i32Q8_SpeedT < 0) ||
             (obj->i32Q8_SpeedM < 0 && obj->i32Q8_SpeedT > 0))
    {
        /* 两路方向相反时不混合旧方向速度。 */
        obj->i32Q8_Speed = obj->i32Q8_SpeedM;
    }
    else
    {
        int64_t mixed = (int64_t)obj->i32Q8_SpeedM * obj->u16MWeightQ8 +
                        (int64_t)obj->i32Q8_SpeedT * (256U - obj->u16MWeightQ8);
        obj->i32Q8_Speed = (int32_t)((mixed + ((mixed >= 0) ? 128 : -128)) / 256);
    }
    obj->u8Status = (obj->u8TValid == 0U && obj->u16MWeightQ8 == 0U) ?
                    SPEED_EST_STOPPED : SPEED_EST_VALID;
}
