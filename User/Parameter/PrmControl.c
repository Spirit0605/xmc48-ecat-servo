/*
 * 参数读写入口，供 USB 参数协议和 EtherCAT SDO 调用。
 * 根据 PrmTbl 查找参数，并检查当前固件是否允许修改该参数。
 * 参数类型、数值范围、只读和停机条件由 PrmAccess 继续检查。
 * 读取状态参数前，先更新电机反馈值。
 */
#include "PrmControl.h"
#include "PrmStore.h"
#include "PrmTrial.h"
#include "cia402appl.h"
#include "h02_app/motor_ctrl.h"
#include "h02_app/motor_SetRunMode.h"
#include <string.h>
/* 记录本函数是否正在处理请求，防止回调再次进入。它不能代替中断保护。 */
static BOOL PrmControlBusy = FALSE;

/* 同一处定义停机条件，同时为保存状态字提供可定位的错误原因。 */
static PRM_STORE_ERROR PrmControlStopError(void *Axis)
{
    TCiA402Axis *pAxis = (TCiA402Axis *)Axis;
    if (pAxis == NULL) return PRM_STORE_ERROR_INTERNAL;
    if (pAxis->bAxisFunctionEnabled != FALSE) return PRM_STORE_ERROR_AXIS_ENABLED;
    if (pAxis->u16PendingOptionCode != 0U) return PRM_STORE_ERROR_ACTION_PENDING;
    if (Motor0_stcRunPar.u8Status != MOTOR_STOP) return PRM_STORE_ERROR_MOTOR_NOT_STOPPED;
    if (Motor_BrakeNeedsTorqueHold() != 0U) return PRM_STORE_ERROR_BRAKE_HOLD;
    return PRM_STORE_ERROR_NONE;
}

static BOOL PrmControlIsStopped(void *Axis)
{
    return PrmControlStopError(Axis) == PRM_STORE_ERROR_NONE;
}
/* 检查参数值与当前功能是否相符；这里补充 PrmTbl 数值范围以外的限制。 */
static PRM_ACCESS_STATUS PrmControlValidate(const PRM_ATTR_T *Attribute, const void *Value, void *Axis)
{
    UINT16 UnsignedValue = 0U;
    INT32 LimitValue, OtherValue;
    const PRM_ATTR_T *Other;
    PRM_ACCESS OtherAccess;
    PRM_ACCESS_CONTEXT OtherContext = { Axis, NULL, NULL };
    PRM_ACCESS_STATUS Result;
    if (Attribute->DataLength == 2U)
    {
        memcpy(&UnsignedValue, Value, 2U);
    }
    switch (Attribute->Index)
    {
    case 0x5000:
        /* 0x5000 的 1 表示 CAN 控制；CAN 已停用，因此拒绝切换到这个值。 */
        if (UnsignedValue == MOTOR_CONTROL_AUTHORITY_CAN)
        {
            return PRM_ACCESS_UNSUPPORTED;
        }
        return UnsignedValue <= PRM_TRIAL_AUTHORITY_USB ? PRM_ACCESS_OK : PRM_ACCESS_RANGE;
    case 0x607D:
        /* 修改一端限位时，RAM 中的另一端也必须仍然构成有效区间。 */
        Other = PrmAccessFind(0x607DU, Attribute->SubIndex == 1U ? 2U : 1U);
        if (Other == NULL || Attribute->DataLength != sizeof(LimitValue) ||
            Other->DataLength != sizeof(OtherValue))
        {
            return PRM_ACCESS_TYPE;
        }
        OtherAccess.Attribute = Other;
        OtherAccess.Context = &OtherContext;
        OtherAccess.ExpectedRam = NULL;
        OtherAccess.ArrayIdx = 0U;
        Result = PrmAccessRead(&OtherAccess, &OtherValue, sizeof(OtherValue));
        if (Result != PRM_ACCESS_OK)
        {
            return Result;
        }
        memcpy(&LimitValue, Value, sizeof(LimitValue));
        return ((Attribute->SubIndex == 1U && LimitValue <= OtherValue) ||
                (Attribute->SubIndex == 2U && OtherValue <= LimitValue)) ?
                PRM_ACCESS_OK : PRM_ACCESS_CONDITION;
    default:
        break;
    }
    return PRM_ACCESS_OK;
}

static const PRM_ACCESS_CONTEXT PrmControlContext = { &LocalAxes[0], PrmControlIsStopped, PrmControlValidate };

static BOOL PrmControlHasWriter(UINT16 Index)
{
    /*
     * 普通配置按 PrmTbl 属性开放 RAM 写入，不再限制为两个对象。
     * 下面这些对象是动作请求、实时目标、状态机选项、运行输出，或属于
     * 尚未接入的 CAN/试运行模块；不能将修改它们的 RAM 当作动作已执行。
     */
    if ((Index >= 0x5100U && Index <= 0x511FU) ||
        (Index >= 0x605AU && Index <= 0x605EU))
    {
        return FALSE;
    }
    switch (Index)
    {
    case 0x2010: case 0x2013: case 0x2018:
    case 0x2024: case 0x2025: case 0x2040: case 0x2050:
    case 0x5001: case 0x5002: case 0x5004: case 0x5005:
    case 0x500B:
    case 0x6040: case 0x6060: case 0x6071: case 0x607A: case 0x60FF:
        return FALSE;
    default:
        return TRUE;
    }
}

/* 普通配置的统一写入规则。命令确认不进入这里，不承担电机动作。 */
static PRM_ACCESS_STATUS PrmControlCheckWrite(const PRM_ATTR_T *Attribute,
    const void *Value, PRM_STORE_ERROR *Error)
{
    PRM_ACCESS_STATUS Result;
    *Error = PRM_STORE_ERROR_NONE;
    if (Attribute->ReadOnly || !PrmControlHasWriter(Attribute->Index))
    {
        *Error = PRM_STORE_ERROR_NOT_SAVEABLE;
        return Attribute->ReadOnly ? PRM_ACCESS_READ_ONLY : PRM_ACCESS_UNSUPPORTED;
    }
    Result = PrmAccessCheck(Attribute, Value, Attribute->DataLength);
    if (Result != PRM_ACCESS_OK)
    {
        *Error = Result == PRM_ACCESS_RANGE ? PRM_STORE_ERROR_RANGE : PRM_STORE_ERROR_TYPE;
        return Result;
    }
    if (Attribute->NeedReboot)
    {
        *Error = PRM_STORE_ERROR_NOT_SAVEABLE;
        return PRM_ACCESS_REBOOT_UNSUPPORTED;
    }
    *Error = PrmControlStopError(PrmControlContext.Axis);
    if (*Error != PRM_STORE_ERROR_NONE)
    {
        return PRM_ACCESS_STATE;
    }
    Result = PrmControlValidate(Attribute, Value, PrmControlContext.Axis);
    if (Result != PRM_ACCESS_OK)
    {
        *Error = Result == PRM_ACCESS_CONDITION ? PRM_STORE_ERROR_RAM_LIMIT :
            (Result == PRM_ACCESS_RANGE ? PRM_STORE_ERROR_RANGE : PRM_STORE_ERROR_NOT_SAVEABLE);
    }
    return Result;
}

static PRM_ACCESS_STATUS PrmControlCheckSave(const PRM_ATTR_T *Attribute,
    const void *Value, PRM_STORE_ERROR *Error)
{
    PRM_ACCESS_STATUS Result = PrmControlCheckWrite(Attribute, Value, Error);
    /* 持久记录目前只支持0/2；USB控制权3只在本次上电会话使用。 */
    if (Result == PRM_ACCESS_OK && Attribute->Index == 0x5000U)
    {
        UINT16 Authority;
        memcpy(&Authority, Value, sizeof(Authority));
        if (Authority == PRM_TRIAL_AUTHORITY_USB)
        {
            *Error = PRM_STORE_ERROR_NOT_SAVEABLE;
            return PRM_ACCESS_UNSUPPORTED;
        }
    }
    if (Result == PRM_ACCESS_OK && Attribute->eepromIndex == PRM_EEPROM_INDEX_NONE)
    {
        *Error = PRM_STORE_ERROR_NOT_SAVEABLE;
        return PRM_ACCESS_UNSUPPORTED;
    }
    return Result;
}

/* 试运行的配置与运行请求共用PrmAccess；此处只补来源、功能和配置停机检查。 */
static PRM_ACCESS_STATUS PrmControlWriteTrial(PRM_ACCESS *Access,
    PRM_CONTROL_SOURCE_E Source, const void *Value, UINT16 Length)
{
    UINT16 Index = Access->Attribute->Index;
    UINT16 Command = PRM_TRIAL_COMMAND_NONE;
    PRM_ACCESS_STATUS Result;
    if (Access->Attribute->ReadOnly) return PRM_ACCESS_READ_ONLY;
    Result = PrmAccessCheck(Access->Attribute, Value, Length);
    if (Result != PRM_ACCESS_OK) return Result;
    if (Source != PRM_CONTROL_SOURCE_USB && Source != PRM_CONTROL_SOURCE_CAN)
        return PRM_ACCESS_UNSUPPORTED;
    if ((UINT16)Source != ControlAuthority0x5000) return PRM_ACCESS_CONDITION;
    Result = PrmTrial_CheckWrite(Index, Value, Length);
    if (Result != PRM_ACCESS_OK) return Result;
    if (Index == 0x5101U) memcpy(&Command, Value, sizeof(Command));
    if (Index == 0x5100U || (Index >= 0x5105U && Index <= 0x5113U) ||
        (Index == 0x5101U && Command == PRM_TRIAL_COMMAND_APPLY))
    {
        if (!PrmControlIsStopped(PrmControlContext.Axis)) return PRM_ACCESS_STATE;
    }
    Result = PrmAccessWrite(Access, Value, Length);
    if (Result == PRM_ACCESS_OK && Index == 0x5103U)
        PrmTrial_NotifyHeartbeatWrite();
    return Result;
}

/* 保存期间可读状态，但不接收第二个写请求，保证候选快照不被其他请求覆盖。 */
static PRM_ACCESS_STATUS PrmControlAccess(UINT16 Number, void *Value, UINT16 Length,
    const void *Expected, BOOL Write, BOOL Save, PRM_CONTROL_SOURCE_E Source)
{
    PRM_ACCESS Access;
    PRM_ACCESS_STATUS Result;
    PRM_STORE_ERROR Error;
    UINT32 Control;
    if (PrmControlBusy || (Write && PrmStoreIsBusy()))
    {
        return PRM_ACCESS_STATE;
    }
    Access.Attribute = PrmAccessGetByNo(Number);
    if (Access.Attribute == NULL)
    {
        return PRM_ACCESS_NOT_FOUND;
    }
    Access.Context = &PrmControlContext;
    Access.ExpectedRam = Expected;
    Access.ArrayIdx = 0U;
    PrmControlBusy = TRUE;
    if (!Write)
    {
        SscLegacySnapshot_Update();
        Result = PrmAccessRead(&Access, Value, Length);
    }
    else if (Access.Attribute->Index >= 0x5100U && Access.Attribute->Index <= 0x511FU)
    {
        /* 本阶段仅开放试运行RAM；动作和心跳不进入EEPROM保存路径。 */
        Result = Save ? PRM_ACCESS_UNSUPPORTED : PrmControlWriteTrial(&Access, Source, Value, Length);
    }
    else if (Access.Attribute->Index == 0x500AU)
    {
        /* 拉低和确认只是命令握手；保存触发会对目标快照复用停机检查。 */
        Result = Save ? PRM_ACCESS_UNSUPPORTED : PrmAccessCheck(Access.Attribute, Value, Length);
        if (Result == PRM_ACCESS_OK)
        {
            Result = PrmAccessRead(&Access, &Control, sizeof(Control));
            if (Result == PRM_ACCESS_OK)
            {
                memcpy(&Control, Value, sizeof(Control));
                Result = PrmStoreWriteControl(Control, &PrmControlContext, PrmControlCheckSave);
            }
        }
    }
    else if (Save)
    {
        Result = PrmStoreWriteAndSave(&Access, Value, Length, PrmControlCheckSave);
    }
    else
    {
        /* 先核对外部长度，避免业务检查按声明长度读取过短的输入。 */
        Result = PrmAccessCheck(Access.Attribute, Value, Length);
        if (Result == PRM_ACCESS_OK)
        {
            Result = PrmControlCheckWrite(Access.Attribute, Value, &Error);
        }
        if (Result == PRM_ACCESS_OK)
        {
            Result = PrmAccessWrite(&Access, Value, Length);
        }
    }
    PrmControlBusy = FALSE;
    return Result;
}
PRM_ACCESS_STATUS PrmControlReadByNo(UINT16 Number, void *Value, UINT16 Length, const void *Expected)
{
    return PrmControlAccess(Number, Value, Length, Expected, FALSE, FALSE, PRM_CONTROL_SOURCE_UNSPECIFIED);
}
PRM_ACCESS_STATUS PrmControlWriteByNo(UINT16 Number, const void *Value, UINT16 Length, const void *Expected)
{
    return PrmControlAccess(Number, (void *)Value, Length, Expected, TRUE, FALSE, PRM_CONTROL_SOURCE_UNSPECIFIED);
}
PRM_ACCESS_STATUS PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_E Source, UINT16 Number,
    const void *Value, UINT16 Length, const void *ExpectedRam)
{
    return PrmControlAccess(Number, (void *)Value, Length, ExpectedRam, TRUE, FALSE, Source);
}
PRM_ACCESS_STATUS PrmControlWriteAndSaveByNo(UINT16 Number, const void *Value,
                                           UINT16 Length, const void *Expected)
{
    return PrmControlAccess(Number, (void *)Value, Length, Expected, TRUE, TRUE, PRM_CONTROL_SOURCE_UNSPECIFIED);
}
PRM_ACCESS_STATUS PrmControlRead(UINT16 Index, UINT8 SubIndex, void *Value, UINT16 Length, const void *Expected)
{
    const PRM_ATTR_T *Attribute = PrmAccessFind(Index, SubIndex);
    if (Attribute == NULL)
    {
        return PRM_ACCESS_NOT_FOUND;
    }
    return PrmControlReadByNo(Attribute->ParamNo, Value, Length, Expected);
}
PRM_ACCESS_STATUS PrmControlWrite(UINT16 Index, UINT8 SubIndex, const void *Value, UINT16 Length, const void *Expected)
{
    const PRM_ATTR_T *Attribute = PrmAccessFind(Index, SubIndex);
    if (Attribute == NULL)
    {
        return PRM_ACCESS_NOT_FOUND;
    }
    return PrmControlWriteByNo(Attribute->ParamNo, Value, Length, Expected);
}

PRM_ACCESS_STATUS PrmControlResetByNo(UINT16 Number)
{
    const PRM_ATTR_T *Attribute = PrmAccessGetByNo(Number);
    PRM_ACCESS_VALUE DefaultValue;
    if (Attribute == NULL)
    {
        return PRM_ACCESS_NOT_FOUND;
    }
    if (Attribute->DataLength == 0U || Attribute->DataLength > sizeof(DefaultValue.Bytes))
    {
        return PRM_ACCESS_LENGTH;
    }
    memset(&DefaultValue, 0, sizeof(DefaultValue));
    if (Attribute->DataType == DEFTYPE_VISIBLESTRING)
    {
        memcpy(DefaultValue.Bytes, Attribute->DefaultValue.String, Attribute->DataLength);
    }
    else
    {
        if (Attribute->DataLength > sizeof(Attribute->DefaultValue.Integer))
        {
            return PRM_ACCESS_TYPE;
        }
        memcpy(DefaultValue.Bytes, &Attribute->DefaultValue.Integer, Attribute->DataLength);
    }
    return PrmControlWriteByNo(Number, DefaultValue.Bytes, Attribute->DataLength, NULL);
}
