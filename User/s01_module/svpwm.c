#include "h01_module\svpwm.h"
#include "define.h"
#include <math.h>


int8_t Svpwm_InitCalc(stc_svm_cfg_t *cfg, stc_svm_calc_t *obj)
{
    ;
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