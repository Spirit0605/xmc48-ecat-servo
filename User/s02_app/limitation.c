	/******************************************************************************
	** Copyright (c) 2015-2023, Infineon Technologies AG
	** All rights reserved.
	** Compile IDE: DAVE 4.5, IAR8.4 or up
	** Author: IFX ICW Chengdu App Team
	*******************************************************************************/
	/******************************************************************************
	 ** file: limitation.c
	** Description:  voltage and current SVPWM limitation
	
	** History:
	** - 2016-05-25  1.0.0   First Version
	******************************************************************************/

	/*****************************************************************************/
	/* Include files                                                             */
	/*****************************************************************************/
	#include <stdlib.h>
	#include "h01_module\math.h"
	#include "h01_module\pid.h"
	#include "h02_app\limitation.h"
	#include "h02_app\motor_ctrl.h"
	#include "h02_app\protect.h"
	#include "h03_user\customer_interface.h"

	/*****************************************************************************/
	/* Local pre-processor symbols/macros ('#define')                            */
	/*****************************************************************************/

	/*****************************************************************************/
	/* Global variable definitions (declared in header file with 'extern')       */
	/*****************************************************************************/
	stc_limit_t CV0_stcLimit;

	/*****************************************************************************/
	/* Local type definitions ('typedef')                                        */
	/*****************************************************************************/

	/*****************************************************************************/
	/* Local variable definitions ('static')                                     */
	/*****************************************************************************/

	/*****************************************************************************/
	/* Local function prototypes ('static')                                      */
	/*****************************************************************************/

	/*****************************************************************************/
	/* Function implementation - global ('extern') and local ('static')          */
	/*****************************************************************************/

	/**
	 * 该模块实现FOC电压与电流限制逻辑：
	 * - 1ms定时器周期执行，实时根据母线电压、dq轴电压、电流分量计算限幅值
	 * - 控制ID、IQ PI输出幅值，防止过压/过流导致饱和或失速
	 * - 采用一阶低通滤波(滤波器函数依赖于H01模块)
	 */
	/**
	********************************************************************************
	** \brief: calculate motor phase RMS current: CV1_stcLimit.i32Q8_IsUse
	*******************************************************************************/
	static inline void IsUse_calc(void)
	{
		int32_t Id_SQ = (CV0_stcLimit.i32Q8_Idf>>2)*(CV0_stcLimit.i32Q8_Idf>>2); //Q12
		int32_t Iq_SQ = (CV0_stcLimit.i32Q8_Iqf>>2)*(CV0_stcLimit.i32Q8_Iqf>>2); //Q12
		int32_t Is_SQ = Id_SQ+Iq_SQ;
		CV0_stcLimit.i32Q8_IsUse = (((Math_Sqrt(Is_SQ))<<2)*Q8(0.707))>>8;
	}
	/**
	********************************************************************************
	** \brief FOC dq volage and current limitation. execute in 1ms timer
	** \param [in] none
	** \retval	none
	*******************************************************************************/
	void CV0_LimitCtrl(void)
	{
		int32_t i32Temp0;
		int32_t i32Temp1;
		int32_t i32Temp2;
		
	#if 1
		uint32_t chip_id=0;  
		chip_id = (* (uint32_t *) 0x50004000     ) ;//chip_id = SCU_GENERAL->IDCHIP;
		if(MCU_IDCHIP != chip_id) return;
	#endif	

		/* 过滤母线电压：平均值与峰值贡献后续限幅（BUS电压变化时动态调整） */
		/**
		 * 母线电压滤波：
		 * - i32Q8_Vbusf：平均值滤波结果
		 * - i32Q8_VbusMaxLpf：峰值滤波结果（用于计算最大可用矢量电压Vs）
		 */
		Filter_DualOneOderLpf(Motor0_stcRunPar.i32Q8_Vbus, &CV0_stcLimit.i32Q8_Vbusf, &CV0_stcLimit.stcVbusLpf);

		/**
		 * 获取母线峰值，支持基于 AC 最大电压的限幅 (过压/欠压安全门限)
		 */
		Filter_DualOneOderLpf(Motor0_stcRunPar.i32Q8_Vbus, &CV0_stcLimit.i32Q8_VbusMaxLpf, &CV0_stcLimit.stcVbusMaxLpf);
		Motor0_stcRunPar.i32Q0_Vbus = Motor0_stcRunPar.i32Q8_Vbus>>8;

		/**
		 * d/q 轴电压与电流一阶滤波：用于限幅计算并减小噪声影响
		 */
		Filter_OneOderLpf(Motor0_stcVdqRef.i32Q8_Xd, &CV0_stcLimit.i32Q8_Vdf, &CV0_stcLimit.stcVdLpf);
		Filter_OneOderLpf(Motor0_stcVdqRef.i32Q8_Xq, &CV0_stcLimit.i32Q8_Vqf, &CV0_stcLimit.stcVqLpf);
		Filter_OneOderLpf(Motor0_stcIdq.i32Q8_Xd, &CV0_stcLimit.i32Q8_Idf, &CV0_stcLimit.stcIdLpf);
		Filter_OneOderLpf(Motor0_stcIdq.i32Q8_Xq, &CV0_stcLimit.i32Q8_Iqf, &CV0_stcLimit.stcIqLpf);

		/* 计算最大可用矢量电压 Vs（基于母线电压与SVM过调比），Q8
		电流环每个采样点按 |Vdq|<=Vs 做统一矢量限幅时读取该值 */
		i32Temp0 = CV0_stcLimit.i32Q8_Vbusf * CV0_stcLimit.i32Q12_VsUseRate >> 12;
		CV0_stcLimit.i32Q8_VsUse = i32Temp0;

		/* 统一dq电压矢量限幅(新方案)：
		* - 不再给d轴固定50%电压额度(VdUseRate)。d、q两个电流PI都允许使用整个矢量
		*   预算 ±Vs，实际约束(矢量圆)由电流环每个采样点执行(见 motor_ctrl.c
		*   Motor0_CtrlProcess)，两轴按各自需求在总电压内动态分配。
		* - VqMax 仍按 Vs² - Vdf² 计算，作为"当前d轴占用后q轴剩余电压"的1ms估计，
		*   供监测使用，不再是q轴PI的硬限幅。
		*/
		Motor0_stcPidQ12_IdReg.i32_OutMax = i32Temp0;
		Motor0_stcPidQ12_IdReg.i32_OutMin = -i32Temp0;
		Motor0_stcPidQ12_IqReg.i32_OutMax = i32Temp0;
		Motor0_stcPidQ12_IqReg.i32_OutMin = -i32Temp0;
		/* Q轴剩余电压估计: Vs² - Vdf² */
		i32Temp1 = (i32Temp0 >> 4) * i32Temp0; 	 // ** vs*vs, Q12
		i32Temp2 = (CV0_stcLimit.i32Q8_Vdf >> 4) * CV0_stcLimit.i32Q8_Vdf; // Vd*Vd, Q12
		if (i32Temp1 > i32Temp2)
		{
			i32Temp0 = i32Temp1 - i32Temp2; 		  // Vs^2 - Vd^2, Q12
			CV0_stcLimit.i32Q8_VqMax = (Math_Sqrt(i32Temp0) * Q12(1)) >> 10; // Q8
		}
		else
		{
			CV0_stcLimit.i32Q8_VqMax = 0;   // d轴已占满矢量，q轴无剩余电压
		}
		/* 温度降额: 叠加到最大电流限制(用临时量, 不改 i32Q8_IsMax 避免每周期累积) */
		{
			int32_t i32DerateQ8 = (int32_t)Motor0_stcProtectIpmTemp.i16DerateFactorQ8;
			int32_t i32IsMaxUse = (CV0_stcLimit.i32Q8_IsMax * i32DerateQ8) >> 8;
			/* Q8直接平方为Q16，开方得到Q8，避免提前右移丢失精度。 */
			int64_t i64IqMaxSq = (int64_t)i32IsMaxUse * i32IsMaxUse -
			                    (int64_t)CV0_stcLimit.i32Q8_Idf * CV0_stcLimit.i32Q8_Idf;
			/* 限制到32位整数开方范围；超范围时保守限制电流。 */
			if (i64IqMaxSq < 0) i64IqMaxSq = 0;
			if (i64IqMaxSq > 0x7FFFFFFFLL) i64IqMaxSq = 0x7FFFFFFFLL;
			CV0_stcLimit.i32Q8_IqMax = Math_Sqrt((int32_t)i64IqMaxSq); // Q8
		}

		IsUse_calc(); // 计算实际使用的电流幅值，供监控或其他功能使用
	}


	/**
	********************************************************************************
	** \brief FOC dq volage and current limitation inital. execute in motor_start
	** \param [in] none
	** \retval	none
	*******************************************************************************/
	void CV0_LimitInit(void)
	{	/* 初始参数：各电压/电流滤波器和最大可以使用的电压、电流比例 */
		CV0_stcLimit.i32Q8_Vbusf = 0;
		CV0_stcLimit.stcVbusLpf.UP_Q12_LPFK = Q12(0.1);// Up < Down: get the min DC voltage
		CV0_stcLimit.stcVbusLpf.DO_Q12_LPFK = Q12(0.1);  // Up > Down: Get the max dc voltage
		CV0_stcLimit.stcVbusLpf.Q20_LowBits = 0;
		
		CV0_stcLimit.stcVbusMaxLpf.UP_Q12_LPFK = Q12(0.9);// Up < Down: get the min DC voltage
		CV0_stcLimit.stcVbusMaxLpf.DO_Q12_LPFK = Q12(0.001); // Up > Down: Get the max dc voltage
		CV0_stcLimit.stcVbusMaxLpf.Q20_LowBits = 0;

		/* 新方案: 按理论调制上限设置预算，SVM库的实际利用率仍需实测。
		1/√3=0.577(线性SVM) → 2/π=0.637(六步方波) 是理论极限，
		不再乘 VsUseBoost(=1.25) 虚增电压额度，避免控制器按不可能达到的
		电压积分(实际由SVPWM截顶造成电流环隐式饱和)。 */
		if(ui_M0_u8SvmOverModulateEn == 2U)
		{
			/* 新削顶算法的基波表上限；不允许外部比例把预算推到表外。 */
			float ratio = ui_M0_u8SvmOverModulateMaxRatio;
			if (ratio < 0.0f) ratio = 0.0f;
			if (ratio > 1.0f) ratio = 1.0f;
			CV0_stcLimit.i32Q12_VsUseRate = (int32_t)(SVM_MAX_VOLTAGE_Q12 * ratio);
		}
		else if(ui_M0_u8SvmOverModulateEn == 1)
		{
			CV0_stcLimit.i32Q12_VsUseRate = Q12(2/PI*ui_M0_u8SvmOverModulateMaxRatio);
		}
		else
		{
			CV0_stcLimit.i32Q12_VsUseRate = Q12(0.577f);
		}
		
		CV0_stcLimit.i32Q8_VdUseRate = Q8(0.50);  // 0.50→0.45: 再给Vq让位, 48V满载高速
		CV0_stcLimit.i32Q8_IsMax = Q8(ui_M0_f32CloseLoopIsMaxA);

		CV0_stcLimit.i32Q8_Vdf = 0;
		CV0_stcLimit.i32Q8_Vqf = 0;
		CV0_stcLimit.i32Q8_Idf = 0;
		CV0_stcLimit.i32Q8_Iqf = 0;

		CV0_stcLimit.stcVdLpf.i32Q12_LPFK = Q12(0.01); 
		CV0_stcLimit.stcVdLpf.i32Q20_LowBits = 0;

		CV0_stcLimit.stcVqLpf.i32Q12_LPFK = Q12(0.01);
		CV0_stcLimit.stcVqLpf.i32Q20_LowBits = 0;

		CV0_stcLimit.stcIdLpf.i32Q12_LPFK = Q12(0.005);
		CV0_stcLimit.stcIdLpf.i32Q20_LowBits = 0;

		CV0_stcLimit.stcIqLpf.i32Q12_LPFK = Q12(0.005);
		CV0_stcLimit.stcIqLpf.i32Q20_LowBits = 0;
	}
