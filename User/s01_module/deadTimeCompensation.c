#include "h01_module\deadTimeCompensation.h"

/* 初始化使用浮点，实时补偿只使用整数，不调用旧预编译补偿函数。 */
#define DTC_Q15_ONE          32768L
#define DTC_Q24_ONE          16777216L
#define DTC_RAMP_TIME_MS     5U
#define DTC_MAX_LIMIT_Q8     46340L /* 与现有电压预算平方的INT32范围一致。 */
#define DTC_INV_SQRT3_Q12    2365L

void DeadtimeComp_Init(const stc_DtComp_cfg_t *cfg, stc_DtComp_t *obj)
{
    uint32_t rise_cycles;
    double duty_loss;

    if (obj == NULL) return;
    memset(obj, 0, sizeof(*obj));
    if (cfg == NULL || cfg->u32PwmPeriodTicks == 0U ||
        cfg->u32UpdateFreqHz == 0U || cfg->u32UpdateFreqHz > 200000U ||
        !(cfg->f32EffectiveDeadTimeTicks > 0.0f &&
          cfg->f32EffectiveDeadTimeTicks <= (float)cfg->u32PwmPeriodTicks / 8.0f) ||
        !(cfg->f32CompRatio > 0.0f && cfg->f32CompRatio <= 1.0f) ||
        !(cfg->f32CurrentWindowA > 0.0f && cfg->f32CurrentWindowA <= 1000.0f))
        return;

    duty_loss = (double)cfg->f32EffectiveDeadTimeTicks * cfg->f32CompRatio /
                cfg->u32PwmPeriodTicks;
    obj->i32Q24_DutyLoss = (int32_t)(duty_loss * DTC_Q24_ONE + 0.5);
    obj->i32Q8_CurrentWindow = (int32_t)(cfg->f32CurrentWindowA * 256.0f + 0.5f);
    if (obj->i32Q8_CurrentWindow < 1) obj->i32Q8_CurrentWindow = 1;
    rise_cycles = (cfg->u32UpdateFreqHz * DTC_RAMP_TIME_MS + 999U) / 1000U;
    obj->i32Q15_RampStep = (int32_t)((DTC_Q15_ONE + rise_cycles - 1U) / rise_cycles);
    obj->u8ConfigValid = (obj->i32Q24_DutyLoss > 0) ? 1U : 0U;
}

__RAM_FUNC void DeadtimeComp_Reset(stc_DtComp_t *obj)
{
    if (obj == NULL) return;
    obj->u8Active = 0U;
    obj->i32Q15_Ramp = 0;
    obj->i32Q15_Headroom = 0;
    obj->stcCompVoltage.i32Q8_Xa = 0;
    obj->stcCompVoltage.i32Q8_Xb = 0;
}

/* 过零采用线性软符号：sat(I/Iwindow)，正反电流对称，零电流零补偿。 */
static int32_t DeadtimeComp_Phase(int32_t current_q8, int32_t amplitude_q8,
                                int32_t window_q8)
{
    if (current_q8 >= window_q8) return amplitude_q8;
    if (current_q8 <= -window_q8) return -amplitude_q8;
    return (int32_t)((int64_t)current_q8 * amplitude_q8 / window_q8);
}

/* |ΔV|不超过2A。用(L²-|V|²)/(4LA)保守分配余量，无需开方。
 * 系数不大于(L-|V|)/(2A)，叠加后仍在原电压圆内。 */
static int32_t DeadtimeComp_Headroom(const stc_ab_t *voltage, int32_t limit_q8,
                                   int32_t amplitude_q8)
{
    uint64_t square = (uint64_t)((int64_t)voltage->i32Q8_Xa * voltage->i32Q8_Xa) +
                      (uint64_t)((int64_t)voltage->i32Q8_Xb * voltage->i32Q8_Xb);
    uint64_t budget = (uint64_t)((int64_t)limit_q8 * limit_q8);
    uint64_t gain;

    if (square >= budget) return 0;
    gain = (budget - square) * DTC_Q15_ONE /
           ((uint64_t)4 * (uint32_t)limit_q8 * (uint32_t)amplitude_q8);
    return (gain >= DTC_Q15_ONE) ? DTC_Q15_ONE : (int32_t)gain;
}

__RAM_FUNC void DeadtimeComp_Apply(stc_ab_t *voltage, const stc_uvw_t *current,
    int32_t bus_q8, int32_t limit_q8, uint8_t enable, stc_DtComp_t *obj)
{
    int32_t amplitude_q8, du, dv, dw;
    int32_t alpha_q8, beta_q8;

    if (obj == NULL) return;
    if (voltage == NULL || current == NULL || obj->u8ConfigValid == 0U ||
        bus_q8 <= 0 || limit_q8 <= 0 || limit_q8 > DTC_MAX_LIMIT_Q8)
    {
        DeadtimeComp_Reset(obj);
        return;
    }

    if (enable != 0U)
    {
        obj->i32Q15_Ramp += obj->i32Q15_RampStep;
        if (obj->i32Q15_Ramp > DTC_Q15_ONE) obj->i32Q15_Ramp = DTC_Q15_ONE;
    }
    else
    {
        obj->i32Q15_Ramp -= obj->i32Q15_RampStep;
        if (obj->i32Q15_Ramp < 0) obj->i32Q15_Ramp = 0;
    }
    obj->u8Active = (obj->i32Q15_Ramp != 0) ? 1U : 0U;
    obj->stcCompVoltage.i32Q8_Xa = 0;
    obj->stcCompVoltage.i32Q8_Xb = 0;
    obj->i32Q15_Headroom = 0;
    if (obj->u8Active == 0U) return;

    /* ΔV = Vbus × 有效死区/完整PWM周期 × 补偿比例。 */
    amplitude_q8 = (int32_t)(((int64_t)bus_q8 * obj->i32Q24_DutyLoss +
                             DTC_Q24_ONE / 2) / DTC_Q24_ONE);
    amplitude_q8 = (int32_t)((int64_t)amplitude_q8 * obj->i32Q15_Ramp / DTC_Q15_ONE);
    if (amplitude_q8 == 0) return;

    du = DeadtimeComp_Phase(current->i32Q8_Xu, amplitude_q8, obj->i32Q8_CurrentWindow);
    dv = DeadtimeComp_Phase(current->i32Q8_Xv, amplitude_q8, obj->i32Q8_CurrentWindow);
    dw = DeadtimeComp_Phase(current->i32Q8_Xw, amplitude_q8, obj->i32Q8_CurrentWindow);
    /* Clarke消除共模补偿，不改变三相零序的分配职责。 */
    alpha_q8 = (int32_t)(((int64_t)2 * du - dv - dw) / 3);
    beta_q8 = (int32_t)(((int64_t)dv - dw) * DTC_INV_SQRT3_Q12 / 4096);
    obj->i32Q15_Headroom = DeadtimeComp_Headroom(voltage, limit_q8, amplitude_q8);
    alpha_q8 = (int32_t)((int64_t)alpha_q8 * obj->i32Q15_Headroom / DTC_Q15_ONE);
    beta_q8 = (int32_t)((int64_t)beta_q8 * obj->i32Q15_Headroom / DTC_Q15_ONE);
    obj->stcCompVoltage.i32Q8_Xa = alpha_q8;
    obj->stcCompVoltage.i32Q8_Xb = beta_q8;
    voltage->i32Q8_Xa += alpha_q8;
    voltage->i32Q8_Xb += beta_q8;
}
