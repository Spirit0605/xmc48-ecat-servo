/****************************************************************************
 * 参数访问核心
 * 处理顺序：检查访问 -> 检查数值/条件 -> 获取 RAM -> 提交 -> 计算/恢复。
 ****************************************************************************/
#include "PrmAccess.h"
#include "objdef.h"                 /* SSC DEFTYPE_* 类型常量 */
#include <string.h>

/****************************************************************************
 * 检查数据长度、数据类型及 Sign 声明是否一致，不检查参数当前值。
 ****************************************************************************/
static PRM_ACCESS_STATUS prmCheckDataType(const PRM_ATTR_T *pAttribute,
                                         UINT16 Length)
{
    UINT16 ExpectedLength;
    BOOL   ExpectedSign;

    if (pAttribute == NULL)
    {
        return PRM_ACCESS_ARGUMENT;
    }

    if ((Length == 0U) || (Length != pAttribute->DataLength) ||
        (Length > PRM_ACCESS_MAX_LENGTH))
    {
        return PRM_ACCESS_LENGTH;
    }

    switch (pAttribute->DataType)
    {
    case DEFTYPE_INTEGER8:
        ExpectedLength = 1U;
        ExpectedSign = TRUE;
        break;

    case DEFTYPE_UNSIGNED8:
        ExpectedLength = 1U;
        ExpectedSign = FALSE;
        break;

    case DEFTYPE_INTEGER16:
        ExpectedLength = 2U;
        ExpectedSign = TRUE;
        break;

    case DEFTYPE_UNSIGNED16:
        ExpectedLength = 2U;
        ExpectedSign = FALSE;
        break;

    case DEFTYPE_INTEGER32:
        ExpectedLength = 4U;
        ExpectedSign = TRUE;
        break;

    case DEFTYPE_UNSIGNED32:
        ExpectedLength = 4U;
        ExpectedSign = FALSE;
        break;

    case DEFTYPE_VISIBLESTRING:
        return PRM_ACCESS_OK;

    default:
        return PRM_ACCESS_TYPE;
    }

    if ((Length != ExpectedLength) ||
        ((pAttribute->Sign != 0U) != (ExpectedSign != FALSE)))
    {
        return PRM_ACCESS_TYPE;
    }

    return PRM_ACCESS_OK;
}

/****************************************************************************
 * 读取待校验整数。memcpy 允许输入缓冲区未按整数宽度对齐。
 * 调用前必须完成 prmCheckDataType，Length 仅为 1、2 或 4。
 ****************************************************************************/
static int32_t prmGetSignedValue(const void *pValue, UINT16 Length)
{
    int8_t  Value8;
    int16_t Value16;
    int32_t Value32;

    switch (Length)
    {
    case 1U:
        memcpy(&Value8, pValue, sizeof(Value8));
        return Value8;

    case 2U:
        memcpy(&Value16, pValue, sizeof(Value16));
        return Value16;

    default:
        memcpy(&Value32, pValue, sizeof(Value32));
        return Value32;
    }
}

static uint32_t prmGetUnsignedValue(const void *pValue, UINT16 Length)
{
    uint8_t  Value8;
    uint16_t Value16;
    uint32_t Value32;

    switch (Length)
    {
    case 1U:
        memcpy(&Value8, pValue, sizeof(Value8));
        return Value8;

    case 2U:
        memcpy(&Value16, pValue, sizeof(Value16));
        return Value16;

    default:
        memcpy(&Value32, pValue, sizeof(Value32));
        return Value32;
    }
}

/****************************************************************************
 * 通过属性回调取得 RAM，并核对通信适配层提供的可选参考地址。
 * 参数核心统一执行取地址操作，协议层不直接向目标 RAM 写入。
 ****************************************************************************/
static PRM_ACCESS_STATUS prmGetRamPointer(const PRM_ACCESS *pAccess,
                                         void **ppRamValue)
{
    void *pRamValue;

    if ((pAccess == NULL) || (pAccess->Attribute == NULL) ||
        (pAccess->Context == NULL) || (ppRamValue == NULL))
    {
        return PRM_ACCESS_ARGUMENT;
    }

    if (pAccess->ArrayIdx != 0U)
    {
        return PRM_ACCESS_NOT_FOUND;
    }

    if (pAccess->Attribute->GetRamPtrCallback == NULL)
    {
        return PRM_ACCESS_STORAGE;
    }

    pRamValue = pAccess->Attribute->GetRamPtrCallback(
        pAccess->ArrayIdx, pAccess->Context->Axis);

    if ((pRamValue == NULL) ||
        ((pAccess->ExpectedRam != NULL) &&
         (pAccess->ExpectedRam != pRamValue)))
    {
        return PRM_ACCESS_STORAGE;
    }

    *ppRamValue = pRamValue;
    return PRM_ACCESS_OK;
}

/****************************************************************************
 * 按版本内序号直接取属性：不搜索，不修改任何参数业务检查。
 ****************************************************************************/
const PRM_ATTR_T *PrmAccessGetByNo(UINT16 ParamNo)
{
    const PRM_ATTR_T *pAttribute;

    if (ParamNo >= PrmTblCount)
    {
        return NULL;
    }
    pAttribute = PrmTbl[ParamNo].Attribute;
    if ((pAttribute == NULL) || (pAttribute->ParamNo != ParamNo))
    {
        return NULL;
    }
    return pAttribute;
}

/****************************************************************************
 * 按 Index/SubIndex 二分查找属性。PrmTbl 由生成器按此顺序排列。
 ****************************************************************************/
const PRM_ATTR_T *PrmAccessFind(UINT16 Index, UINT8 SubIndex)
{
    UINT16 Low = 0U;
    UINT16 High = PrmTblCount;
    UINT16 Middle;
    const PRM_TBL_ENTRY_T *pEntry;

    while (Low < High)
    {
        Middle = (UINT16)(Low + (High - Low) / 2U);
        pEntry = &PrmTbl[Middle];

        if ((pEntry->Index < Index) ||
            ((pEntry->Index == Index) && (pEntry->SubIndex < SubIndex)))
        {
            Low = (UINT16)(Middle + 1U);
        }
        else
        {
            High = Middle;
        }
    }

    if ((Low < PrmTblCount) && (PrmTbl[Low].Index == Index) &&
        (PrmTbl[Low].SubIndex == SubIndex))
    {
        return PrmTbl[Low].Attribute;
    }

    return NULL;
}

/****************************************************************************
 * 校验待写数据；失败直接返回，不限幅，不修改输入或参数 RAM。
 ****************************************************************************/
PRM_ACCESS_STATUS PrmAccessCheck(const PRM_ATTR_T *pAttribute,
                                const void *pValue, UINT16 Length)
{
    PRM_ACCESS_STATUS Result;
    int32_t  SignedValue;
    uint32_t UnsignedValue;

    Result = prmCheckDataType(pAttribute, Length);
    if (Result != PRM_ACCESS_OK)
    {
        return Result;
    }

    if (pValue == NULL)
    {
        return PRM_ACCESS_ARGUMENT;
    }

    if (pAttribute->DataType == DEFTYPE_VISIBLESTRING)
    {
        return PRM_ACCESS_OK;
    }

    if (pAttribute->Sign != 0U)
    {
        if (pAttribute->LowerLimit > pAttribute->UpperLimit)
        {
            return PRM_ACCESS_TYPE;
        }

        SignedValue = prmGetSignedValue(pValue, Length);
        if ((SignedValue < pAttribute->LowerLimit) ||
            (SignedValue > pAttribute->UpperLimit))
        {
            return PRM_ACCESS_RANGE;
        }
    }
    else
    {
        /* 上下限保留 32 位位模式，比较时按无符号解释。 */
        if ((uint32_t)pAttribute->LowerLimit >
            (uint32_t)pAttribute->UpperLimit)
        {
            return PRM_ACCESS_TYPE;
        }

        UnsignedValue = prmGetUnsignedValue(pValue, Length);
        if ((UnsignedValue < (uint32_t)pAttribute->LowerLimit) ||
            (UnsignedValue > (uint32_t)pAttribute->UpperLimit))
        {
            return PRM_ACCESS_RANGE;
        }
    }

    return PRM_ACCESS_OK;
}

/****************************************************************************
 * 读取参数：检查长度 -> 获取 RAM -> 复制原生数据。
 * pValue 的容量至少为 Length；输出类型应与参数声明一致。
 ****************************************************************************/
PRM_ACCESS_STATUS PrmAccessRead(const PRM_ACCESS *pAccess,
                               void *pValue, UINT16 Length)
{
    PRM_ACCESS_STATUS Result;
    void *pRamValue;

    if ((pAccess == NULL) || (pValue == NULL))
    {
        return PRM_ACCESS_ARGUMENT;
    }

    Result = prmCheckDataType(pAccess->Attribute, Length);
    if (Result != PRM_ACCESS_OK)
    {
        return Result;
    }

    Result = prmGetRamPointer(pAccess, &pRamValue);
    if (Result != PRM_ACCESS_OK)
    {
        return Result;
    }

    memmove(pValue, pRamValue, Length);
    return PRM_ACCESS_OK;
}

/****************************************************************************
 * 写入参数：检查访问 -> 检查数值/条件 -> 获取 RAM -> 提交 -> 计算。
 * 计算失败恢复旧 RAM，并调用旧值计算；恢复失败单独返回 ROLLBACK。
 ****************************************************************************/
PRM_ACCESS_STATUS PrmAccessWrite(const PRM_ACCESS *pAccess,
                                const void *pValue, UINT16 Length)
{
    const PRM_ATTR_T *pAttribute;
    const PRM_ACCESS_CONTEXT *pContext;
    PRM_ACCESS_STATUS Result;
    PRM_ACCESS_VALUE NewValue;
    PRM_ACCESS_VALUE OldValue;
    void *pRamValue;

    /*----------------------- 检查访问对象 -----------------------*/
    if ((pAccess == NULL) || (pAccess->Attribute == NULL) ||
        (pAccess->Context == NULL) || (pValue == NULL))
    {
        return PRM_ACCESS_ARGUMENT;
    }

    pAttribute = pAccess->Attribute;
    pContext = pAccess->Context;

    if (pAccess->ArrayIdx != 0U)
    {
        return PRM_ACCESS_NOT_FOUND;
    }

    if (pAttribute->ReadOnly != 0U)
    {
        return PRM_ACCESS_READ_ONLY;
    }

    /* 设置值/生效值分离尚未实现，重启生效参数保持拒写。 */
    if (pAttribute->NeedReboot != 0U)
    {
        return PRM_ACCESS_REBOOT_UNSUPPORTED;
    }

    /*----------------------- 检查数值和状态 ---------------------*/
    Result = PrmAccessCheck(pAttribute, pValue, Length);
    if (Result != PRM_ACCESS_OK)
    {
        return Result;
    }

    if (pAttribute->WritableStop != 0U)
    {
        if ((pContext->IsStopped == NULL) ||
            (pContext->IsStopped(pContext->Axis) == FALSE))
        {
            return PRM_ACCESS_STATE;
        }
    }

    memcpy(NewValue.Bytes, pValue, Length);

    if (pContext->Validate != NULL)
    {
        Result = pContext->Validate(pAttribute, NewValue.Bytes, pContext->Axis);
        if (Result != PRM_ACCESS_OK)
        {
            return Result;
        }
    }

    /*----------------------- 获取地址并提交 RAM -----------------*/
    Result = prmGetRamPointer(pAccess, &pRamValue);
    if (Result != PRM_ACCESS_OK)
    {
        return Result;
    }

    memcpy(OldValue.Bytes, pRamValue, Length);       /* 备份旧值 */
    memcpy(pRamValue, NewValue.Bytes, Length);       /* 提交新值 */

    /*----------------------- 计算生效与失败恢复 -----------------*/
    if (pAttribute->PrmCalCallback == NULL)
    {
        return PRM_ACCESS_OK;
    }

    if (pAttribute->PrmCalCallback(PRM_CAL_WRITE, pAccess->ArrayIdx,
                                  pContext->Axis, NewValue.Bytes) == PRM_RESULT_OK)
    {
        return PRM_ACCESS_OK;
    }

    memcpy(pRamValue, OldValue.Bytes, Length);

    if (pAttribute->PrmCalCallback(PRM_CAL_WRITE, pAccess->ArrayIdx,
                                  pContext->Axis, OldValue.Bytes) != PRM_RESULT_OK)
    {
        return PRM_ACCESS_ROLLBACK;
    }

    return PRM_ACCESS_CALCULATION;
}

/****************************************************************************
 * 启动整组恢复：镜像已校验，只核对类型、长度及目标地址后复制。
 * 不重复检查保存值范围或关联关系，不单项触发运行期计算。
 ****************************************************************************/
PRM_ACCESS_STATUS PrmAccessLoad(const PRM_ACCESS *pAccess,
                               const void *pValue, UINT16 Length)
{
    PRM_ACCESS_STATUS Result;
    void *pRamValue;
    if ((pAccess == NULL) || (pAccess->Attribute == NULL) || (pValue == NULL))
    {
        return PRM_ACCESS_ARGUMENT;
    }
    Result = prmCheckDataType(pAccess->Attribute, Length);
    if (Result != PRM_ACCESS_OK)
    {
        return Result;
    }
    Result = prmGetRamPointer(pAccess, &pRamValue);
    if (Result == PRM_ACCESS_OK)
    {
        memmove(pRamValue, pValue, Length);
    }
    return Result;
}

PRM_ACCESS_STATUS PrmAccessInitialize(const PRM_ACCESS *pAccess)
{
    PRM_ACCESS_VALUE Value;
    PRM_ACCESS_STATUS Result;
    if ((pAccess == NULL) || (pAccess->Attribute == NULL))
    {
        return PRM_ACCESS_ARGUMENT;
    }
    Result = PrmAccessRead(pAccess, Value.Bytes, pAccess->Attribute->DataLength);
    if ((Result == PRM_ACCESS_OK) && (pAccess->Attribute->PrmCalCallback != NULL))
    {
        if (pAccess->Attribute->PrmCalCallback(PRM_CAL_INIT, pAccess->ArrayIdx,
                     pAccess->Context->Axis, Value.Bytes) != PRM_RESULT_OK)
        {
            return PRM_ACCESS_CALCULATION;
        }
    }
    return Result;
}
