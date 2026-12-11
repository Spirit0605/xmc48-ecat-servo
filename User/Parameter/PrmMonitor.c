/* 状态帧的字段、偏移和倍率见 usb-protocol-draft.html 的V1定义。
 * 本文件只采集和编码，不调用运动反馈更新、保护判定或参数写入。
 */
#include "PrmMonitor.h"
#include "cia402appl.h"
#include "ecatslv.h"
#include "h02_app/BrakeControl.h"
#include "h02_app/motor_Ecat2Ctrl.h"
#include "h02_app/motor_ctrlInit.h"
#include <math.h>
#include <string.h>

static volatile uint32_t MonitorMilliseconds;
static uint32_t MonitorSequence;

typedef struct
{
    uint8_t *Data;
    uint32_t Valid;
    uint16_t Flags;
} MONITOR_OUTPUT;

static void monitorPut16(uint8_t *Data, uint16_t Value)
{
    Data[0] = (uint8_t)Value;
    Data[1] = (uint8_t)(Value >> 8);
}

static void monitorPut32(uint8_t *Data, uint32_t Value)
{
    uint8_t Byte;
    for (Byte = 0U; Byte < 4U; ++Byte)
        Data[Byte] = (uint8_t)(Value >> (Byte * 8U));
}

/* 超出编码范围时按上下界限幅，保留有效位，并用Flags提示本帧存在限幅。 */
static void monitorInteger(MONITOR_OUTPUT *Output, uint8_t Offset,
    uint8_t Bit, int64_t Value, int64_t Minimum, int64_t Maximum, uint8_t Bytes)
{
    if (Value < Minimum || Value > Maximum)
    {
        Output->Flags |= PRM_MONITOR_OVERFLOW;
        Value = Value < Minimum ? Minimum : Maximum;
    }
    if (Bytes == 1U) Output->Data[Offset] = (uint8_t)Value;
    else if (Bytes == 2U) monitorPut16(Output->Data + Offset, (uint16_t)Value);
    else monitorPut32(Output->Data + Offset, (uint32_t)Value);
    Output->Valid |= UINT32_C(1) << Bit;
}

static void monitorTenths(MONITOR_OUTPUT *Output, uint8_t Offset,
    uint8_t Bit, double Value, int32_t Minimum, int32_t Maximum, uint8_t Bytes)
{
    double Scaled;
    double Rounded;
    if (!isfinite(Value)) return; /* NaN或无穷大：无有效测量，不转整数。 */
    Scaled = Value * 10.0;
    Rounded = Scaled < 0.0 ? ceil(Scaled - 0.5) : floor(Scaled + 0.5);
    if (Rounded < (double)Minimum || Rounded > (double)Maximum)
    {
        Output->Flags |= PRM_MONITOR_OVERFLOW;
        Rounded = Rounded < (double)Minimum ? (double)Minimum : (double)Maximum;
    }
    monitorInteger(Output, Offset, Bit, (int64_t)Rounded, Minimum, Maximum, Bytes);
}

static uint8_t monitorDriveState(uint16_t Statusword)
{
    switch (Statusword & STATUSWORD_STATE_MASK)
    {
    case 0x0000: return 0U;
    case 0x0040: return 1U;
    case 0x0021: return 2U;
    case 0x0023: return 3U;
    case 0x0027: return 4U;
    case 0x0007: return 5U;
    case 0x000F: return 6U;
    case 0x0008: return 7U;
    default: return 255U;
    }
}

void PrmMonitorTick1ms(void)
{
    ++MonitorMilliseconds;
}

uint8_t PrmMonitorRead(uint8_t *Data, uint16_t Capacity)
{
    MONITOR_OUTPUT Output;
    int32_t Position, Demand;
    int64_t Velocity;
    uint16_t Statusword;
    uint8_t TorqueSource;
    float TorqueNm;
    if (Data == NULL || Capacity < PRM_MONITOR_BYTES) return 0U;
    memset(Data, 0, PRM_MONITOR_BYTES);
    Output.Data = Data; Output.Valid = 0U; Output.Flags = 0U;
    Data[1] = PRM_MONITOR_VERSION;
    monitorPut32(Data + 4U, ++MonitorSequence);
    monitorPut32(Data + 8U, MonitorMilliseconds);

    /* 先复制状态；后续转换使用这一批本地值，不回写对象字典。 */
    Statusword = Statusword0x6041;
    monitorInteger(&Output, 16U, 0U, nAlStatus, 0, 255, 1U);
    monitorInteger(&Output, 17U, 1U, monitorDriveState(Statusword), 0, 255, 1U);
    monitorInteger(&Output, 18U, 2U, Set_RunMode, 0, 255, 1U);
    monitorInteger(&Output, 19U, 3U, Motor0_stcRunPar.u8Status, 0, 255, 1U);
    monitorInteger(&Output, 20U, 4U, ControlAuthority0x5000, 0, 255, 1U);
    monitorInteger(&Output, 21U, 5U, ModesOfOperationDisplay0x6061, -128, 127, 1U);
    monitorInteger(&Output, 22U, 6U, Motor0_u8EthercatBrakeControl, 0, 1, 1U);
#if (BK_HARDWRAD_ENABLE != 0U)
    monitorInteger(&Output, 23U, 7U, Motor_BrakeIsEngaged() ? 1 :
        Motor_BrakeIsReleased() ? 2 : 3, 0, 3, 1U);
#endif
    monitorInteger(&Output, 24U, 8U, ControlWord0x6040, 0, 65535, 2U);
    monitorInteger(&Output, 26U, 9U, Statusword, 0, 65535, 2U);
    monitorInteger(&Output, 28U, 10U, ErrorCode0x603F, 0, 65535, 2U);
    Motor_ReadMonitorTorque(&TorqueNm, &TorqueSource);
    if (!isfinite(TorqueNm)) TorqueSource = 0U;
    monitorInteger(&Output, 30U, 11U, TorqueSource, 0, 2, 1U);
    if (TorqueSource != 0U) monitorTenths(&Output, 40U, 16U, TorqueNm, -32768, 32767, 2U);
    monitorTenths(&Output, 32U, 12U, Motor0_stcRunPar.i32Q0_Vbus, 0, 65535, 2U);
    /* 现有温度结构没有独立有效位；ADC未建立或在量程端点时不报温度。 */
    if (Motor0_stcProtectIpmTemp.i32TempAdLpf > 0 && Motor0_stcProtectIpmTemp.i32TempAdLpf < 4095)
        monitorTenths(&Output, 34U, 13U, Motor0_stcProtectIpmTemp.i16Temperature, -32768, 32767, 2U);
    if (Motor0_stcProtectMotorTemp.i32TempAdLpf > 0 && Motor0_stcProtectMotorTemp.i32TempAdLpf < 4095)
        monitorTenths(&Output, 36U, 14U, Motor0_stcProtectMotorTemp.i16Temperature, -32768, 32767, 2U);
    monitorTenths(&Output, 38U, 15U, (double)Motor_GetCurrent() / 256.0, 0, 32767, 2U);
    monitorTenths(&Output, 44U, 17U, Motor_GetVelocity(), INT32_MIN, INT32_MAX, 4U);
    // 以下的运行参数获取待解决
    Position = Motor_ReadMonitorPosition();
    Demand = Motor0_stcPosSet.i32PosCtrlEn == 1 ?
        Motor0_MechZeroRawToUser(Motor0_stcPosSet.i32PosAngleTargetValue) : Position;
    Velocity = (int64_t)Motor0_stcRunPar.i32Q8_EstimWmHzf * CIA402_POSITION_COUNTS_PER_REV /
        (256LL * OVelo2Ivelo_Factor);
    monitorInteger(&Output, 48U, 18U, Position, INT32_MIN, INT32_MAX, 4U);
    monitorInteger(&Output, 52U, 19U, Velocity, INT32_MIN, INT32_MAX, 4U);
    monitorInteger(&Output, 56U, 20U, TargetPosition0x607A, INT32_MIN, INT32_MAX, 4U);
    monitorInteger(&Output, 60U, 21U, Demand, INT32_MIN, INT32_MAX, 4U);
    monitorInteger(&Output, 64U, 22U, (int64_t)Demand - Position, INT32_MIN, INT32_MAX, 4U);
    monitorInteger(&Output, 68U, 23U, Motor0_stcRunPar.u32ErrorType, 0, UINT32_MAX, 4U);
    monitorPut16(Data + 2U, Output.Flags);
    monitorPut32(Data + 12U, Output.Valid);
    return 1U;
}
