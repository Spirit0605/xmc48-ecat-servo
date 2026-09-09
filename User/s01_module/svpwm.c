#include "h01_module\svpwm.h"
#include "define.h"
#include <math.h>
#include "h01_module\math.h"

/* 倒增益表：基波幅值从线性上限到六步端点，均匀取33点。
 * 使用1/增益(Q16)，端点为0，避免六步处增益趋于无穷造成溢出。
 * 中间点由三相削顶的整周基波积分求得；不是实机标定。 */
static const uint32_t inverse_gain[33] = {
        65536, 65511, 65459, 65386, 65291, 65175, 65035, 64871,
        64680, 64458, 64202, 63905, 63560, 63155, 62670, 62075,
        61306, 60180, 58450, 56605, 54660, 52603, 50421, 48097,
        45608, 42925, 40009, 36804, 33227, 29139, 24283, 18049,
        0
};

/* 对单相做增益补偿和母线削顶；inv=0由调用方单独处理。 */
static int32_t Svm_ClipPhase(int32_t phase, int32_t half_bus, int32_t inv)
{
    int64_t requested = (int64_t)phase * 65536;
    int64_t limit = (int64_t)half_bus * inv;
    if (requested >= limit) return half_bus;
    if (requested <= -limit) return -half_bus;
    return (int32_t)(requested / inv);
}

/* 原SVM仍负责扇区和PWM。这里仅生成线性、渐进削顶或六步的电压指令。
 * 过调制一区/二区采用同一连续削顶公式，不堆叠两套扇区状态机。 */
__RAM_FUNC void Svm_Overmodulate(stc_svm_calc_t *obj)
{
    const int32_t linear_end = 18919; /* 1/sqrt(3)，Q15 */
    /* 与Q12预算一致；留8个Q15码容纳模长及坐标变换的取整误差。 */
    const int32_t six_step = SVM_MAX_VOLTAGE_Q12 * 8 - 8;
    int32_t bus = (int32_t)((int64_t)obj->i32QN_VdcIn * obj->i32Q12_DutyK0 / 4096);
    uint64_t square = (uint64_t)((int64_t)obj->i32QN_VaIn * obj->i32QN_VaIn) +
                      (uint64_t)((int64_t)obj->i32QN_VbIn * obj->i32QN_VbIn);
    int32_t modulation, position, index, remainder, inv;
    int32_t phase[3], zero, half_bus;
    uint8_t i;

    if (bus <= 0 || square == 0 || square > 0x7FFFFFFFLL) return;
    modulation = (int32_t)((int64_t)Math_Sqrt((int32_t)square) * 32768 / bus);
    if (modulation <= linear_end) return; /* 线性区完全不改 */

    /* 渐进区插值；到达端点后inv=0，明确进入六步，不再表外外推。 */
    inv = 0;
    if (modulation < six_step)
    {
        position = (modulation - linear_end) * 32;
        index = position / (six_step - linear_end);
        remainder = position % (six_step - linear_end);
        inv = (int32_t)inverse_gain[index] +
              (int32_t)((int64_t)((int32_t)inverse_gain[index + 1] -
                                  (int32_t)inverse_gain[index]) * remainder /
                        (six_step - linear_end));
    }

    phase[0] = obj->i32QN_VaIn;
    phase[1] = -phase[0] / 2 + (int32_t)((int64_t)obj->i32QN_VbIn * 3547 / 4096);
    phase[2] = -phase[0] / 2 - (int32_t)((int64_t)obj->i32QN_VbIn * 3547 / 4096);
    zero = -(MAX(phase[0], MAX(phase[1], phase[2])) +
             MIN(phase[0], MIN(phase[1], phase[2]))) / 2;
    half_bus = bus / 2;
    for (i = 0; i < 3; ++i)
    {
        phase[i] += zero;
        if (inv > 0)
            phase[i] = Svm_ClipPhase(phase[i], half_bus, inv);
        else
        {
            /* 六步：每相只取正/负母线电平；换相边界选择确定的一侧。 */
            int32_t sign = phase[i];
            if (sign == 0) sign = (obj->i32QN_VaIn != 0) ?
                                   obj->i32QN_VaIn : obj->i32QN_VbIn;
            phase[i] = (sign > 0) ? half_bus : -half_bus;
        }
    }
    obj->i32QN_VaIn = (2 * phase[0] - phase[1] - phase[2]) / 3;
    obj->i32QN_VbIn = (int32_t)((int64_t)(phase[1] - phase[2]) * 2365 / 4096);
}

__RAM_FUNC void SVPWM(stc_svm_calc_t *SvmCalc)
{
    int32_t rtb_Min;
    int32_t Vc;
        int32_t Uon,Von,Won;

    // Q8 定点系数
    const int32_t NEG_HALF_Q8    = -128; // -0.5
    const int32_t SQRT3_OVER2_Q8 = 222;  // 0.866025

    // 1、定点计算 α-β 到三相电压
    rtb_Min = (SvmCalc->i32QN_VaIn * NEG_HALF_Q8) >> 8;
	SvmCalc->i32QN_VaReal = SvmCalc->i32QN_VaIn;
    SvmCalc->i32QN_VbReal = rtb_Min + ((SvmCalc->i32QN_VbIn * SQRT3_OVER2_Q8) >> 8);
    Vc = rtb_Min - ((SvmCalc->i32QN_VbIn * SQRT3_OVER2_Q8) >> 8);

    // 2、计算最小值和最大值
    int32_t min_val = MIN(MIN(SvmCalc->i32QN_VaReal, SvmCalc->i32QN_VbReal), Vc);
    int32_t max_val = MAX(MAX(SvmCalc->i32QN_VaReal, SvmCalc->i32QN_VbReal), Vc);

    // 3️、计算零序分量
    rtb_Min = ((min_val + max_val) * NEG_HALF_Q8) >> 8;

    // 4、输出三相定点电压 (Q8)
    Uon = SvmCalc->i32QN_VaReal + rtb_Min;
    Von = SvmCalc->i32QN_VbReal + rtb_Min;
    Won = Vc + rtb_Min; // 如果需要功率计算

    // 5、输出比较值
    SvmCalc->u16Uon = ((Uon * SvmCalc->u16Cylce) / (-SvmCalc->i32QN_VdcIn)) + SvmCalc->u16Cylce / 2;
    SvmCalc->u16Von = ((Von * SvmCalc->u16Cylce) / (-SvmCalc->i32QN_VdcIn)) + SvmCalc->u16Cylce / 2;
    SvmCalc->u16Won = ((Won * SvmCalc->u16Cylce) / (-SvmCalc->i32QN_VdcIn)) + SvmCalc->u16Cylce / 2;
}
