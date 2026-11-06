/****************************************************************************
 * SSC 参数写入适配
 * 处理顺序：检查对象/权限 -> 解码邮箱数据 -> 公共参数服务 -> SDO 结果。
 * 停机判断、限位检查、RAM 操作和重入检查不在本层实现。
 ****************************************************************************/
#include "PrmSsc.h"
#include "PrmControl.h"
#include "cia402appl.h"
#include "objdef.h"
#include "ecatslv.h"
#include "sdoserv.h"
#include <string.h>

typedef struct
{
    UINT16      DataType;
    UINT16      ParamNo;
    const void *ExpectedRam;
} PRM_SSC_WRITE_INFO;

/****************************************************************************
 * 参数结果转换成 SSC 内部错误编号。完整 SDO 中止码由 SSC 封装。
 ****************************************************************************/
static UINT8 prmSscAbort(PRM_ACCESS_STATUS Result)
{
    switch (Result)
    {
    case PRM_ACCESS_OK:
        return 0U;

    case PRM_ACCESS_NOT_FOUND:
        return ABORTIDX_OBJECT_NOT_EXISTING;

    case PRM_ACCESS_LENGTH:
        return ABORTIDX_PARAM_LENGTH_ERROR;

    case PRM_ACCESS_READ_ONLY:
        return ABORTIDX_READ_ONLY_ENTRY;

    case PRM_ACCESS_RANGE:
        return ABORTIDX_VALUE_EXCEEDED;

    case PRM_ACCESS_STATE:
    case PRM_ACCESS_REBOOT_UNSUPPORTED:
        return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;

    case PRM_ACCESS_CONDITION:
        return ABORTIDX_PARAM_IS_INCOMPATIBLE;

    case PRM_ACCESS_ROLLBACK:
        return ABORTIDX_HARDWARE_ERROR;

    case PRM_ACCESS_CALCULATION:
        return ABORTIDX_GENERAL_ERROR;

    case PRM_ACCESS_UNSUPPORTED:
        return ABORTIDX_UNSUPPORTED_ACCESS;

    default:
        return ABORTIDX_INTERNAL_DEVICE_INCOMPATIBILITY;
    }
}

/****************************************************************************
 * 检查 SSC 对象、子项、写权限及当前 AL 状态，取得原生类型和参考地址。
 * 参考地址仅交给核心核对；本函数不调用 RAM 地址回调，不修改 RAM。
 ****************************************************************************/
static UINT8 prmSscCheckWrite(UINT16 Index, UINT8 SubIndex, UINT32 DataSize,
                              PRM_SSC_WRITE_INFO *pInfo)
{
    OBJCONST TOBJECT OBJMEM *pObject;
    OBJCONST TSDOINFOENTRYDESC OBJMEM *pEntry;
    const PRM_ATTR_T *pAttribute;
    UINT8  ObjectCode;
    UINT16 ActiveSubindices;
    UINT16 BitOffset;

    /*----------------------- 检查对象和子项 ---------------------*/
    pObject = OBJ_GetObjectHandle(Index);
    if (pObject == NULL)
    {
        return ABORTIDX_OBJECT_NOT_EXISTING;
    }

    if ((pObject->Write != PrmSscWrite) || (pObject->pVarPtr == NULL))
    {
        return ABORTIDX_UNSUPPORTED_ACCESS;
    }

    ObjectCode = (UINT8)((pObject->ObjDesc.ObjFlags & OBJFLAGS_OBJCODEMASK) >>
                        OBJFLAGS_OBJCODESHIFT);

    if (((ObjectCode == OBJCODE_VAR) && (SubIndex != 0U)) ||
        (SubIndex > (pObject->ObjDesc.ObjFlags & OBJFLAGS_MAXSUBINDEXMASK)))
    {
        return ABORTIDX_SUBINDEX_NOT_EXISTING;
    }

    if (ObjectCode != OBJCODE_VAR)
    {
        memcpy(&ActiveSubindices, pObject->pVarPtr, sizeof(ActiveSubindices));
        if (SubIndex > (UINT8)ActiveSubindices)
        {
            return ABORTIDX_SUBINDEX_NOT_EXISTING;
        }
    }

    /*----------------------- 检查 SSC 写权限 --------------------*/
    pEntry = OBJ_GetEntryDesc(pObject, SubIndex);
    if (pEntry == NULL)
    {
        return ABORTIDX_SUBINDEX_NOT_EXISTING;
    }

    if ((pEntry->ObjAccess & ACCESS_WRITE) == 0U)
    {
        return ABORTIDX_READ_ONLY_ENTRY;
    }

    if ((((pEntry->ObjAccess & ACCESS_WRITE) >> 2) &
         (nAlStatus & STATE_MASK)) == 0U)
    {
        return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;
    }

    if ((SubIndex == 0U) && (ObjectCode != OBJCODE_VAR))
    {
        return ABORTIDX_UNSUPPORTED_ACCESS;
    }

    /*----------------------- 核对两套属性描述 -------------------*/
    pAttribute = PrmAccessFind(Index, SubIndex);
    if (pAttribute == NULL)
    {
        return ABORTIDX_UNSUPPORTED_ACCESS;
    }

    if ((pAttribute->DataType != pEntry->DataType) ||
        ((UINT32)pAttribute->DataLength * 8U != pEntry->BitLength))
    {
        return ABORTIDX_INTERNAL_DEVICE_INCOMPATIBILITY;
    }

    if ((DataSize == 0U) || (DataSize != pAttribute->DataLength) ||
        (DataSize > PRM_ACCESS_MAX_LENGTH))
    {
        return ABORTIDX_PARAM_LENGTH_ERROR;
    }

    BitOffset = OBJ_GetEntryOffset(SubIndex, pObject);
    if ((BitOffset & 7U) != 0U)
    {
        return ABORTIDX_UNSUPPORTED_ACCESS;
    }

    pInfo->DataType = pAttribute->DataType;
    pInfo->ParamNo = pAttribute->ParamNo;
    pInfo->ExpectedRam = (const UINT8 *)pObject->pVarPtr + BitOffset / 8U;
    return 0U;
}

/****************************************************************************
 * 邮箱数据转原生值；只操作临时缓冲区，不改变参数 RAM。
 * 当前参数服务使用小端 XMC4800，SWAPWORD 保留 SSC 平台适配约定。
 ****************************************************************************/
static UINT8 prmSscDecodeValue(UINT16 DataType, UINT16 Length,
                               const UINT16 MBXMEM *pData,
                               PRM_ACCESS_VALUE *pValue)
{
    UINT16 Index;

    switch (DataType)
    {
    case DEFTYPE_INTEGER8:
    case DEFTYPE_UNSIGNED8:
        if (Length != 1U)
        {
            return ABORTIDX_INTERNAL_DEVICE_INCOMPATIBILITY;
        }
        pValue->U8 = (UINT8)(SWAPWORD(pData[0]) & 0xFFU);
        break;

    case DEFTYPE_INTEGER16:
    case DEFTYPE_UNSIGNED16:
        if (Length != 2U)
        {
            return ABORTIDX_INTERNAL_DEVICE_INCOMPATIBILITY;
        }
        pValue->U16 = SWAPWORD(pData[0]);
        break;

    case DEFTYPE_INTEGER32:
    case DEFTYPE_UNSIGNED32:
        if (Length != 4U)
        {
            return ABORTIDX_INTERNAL_DEVICE_INCOMPATIBILITY;
        }
        pValue->U32 = (UINT32)SWAPWORD(pData[0]) |
                      ((UINT32)SWAPWORD(pData[1]) << 16);
        break;

    case DEFTYPE_VISIBLESTRING:
        for (Index = 0U; Index < Length; Index++)
        {
            pValue->Bytes[Index] = (UINT8)(SWAPWORD(pData[Index / 2U]) >>
                                          ((Index & 1U) * 8U));
        }
        break;

    default:
        return ABORTIDX_UNSUPPORTED_ACCESS;
    }

    return 0U;
}

/****************************************************************************
 * SSC 对象字典 Write 回调。检查和解码通过后，统一交给控制参数服务。
 ****************************************************************************/
UINT8 PrmSscWrite(UINT16 Index, UINT8 SubIndex, UINT32 DataSize,
                  UINT16 MBXMEM *pData, UINT8 CompleteAccess)
{
    PRM_SSC_WRITE_INFO WriteInfo;
    PRM_ACCESS_VALUE Value;
    PRM_ACCESS_STATUS Result;
    UINT8 Abort;

    /*----------------------- 检查访问方式 -----------------------*/
    if (CompleteAccess != 0U)
    {
        return ABORTIDX_UNSUPPORTED_ACCESS;
    }

    Abort = prmSscCheckWrite(Index, SubIndex, DataSize, &WriteInfo);
    if (Abort != 0U)
    {
        return Abort;
    }

    if (pData == NULL)
    {
        return ABORTIDX_PARAM_LENGTH_ERROR;
    }

    /* Existing calibrated commands retain their current business handlers. */
    if (Index == 0x2010U) return Write0x2010(Index, SubIndex, DataSize, pData, CompleteAccess);
    if (Index == 0x2013U) return Write0x2013(Index, SubIndex, DataSize, pData, CompleteAccess);
    if (Index == 0x2018U) return Write0x2018(Index, SubIndex, DataSize, pData, CompleteAccess);

    /*----------------------- 解码收到的数据 ---------------------*/
    Abort = prmSscDecodeValue(WriteInfo.DataType, (UINT16)DataSize, pData, &Value);
    if (Abort != 0U)
    {
        return Abort;
    }

    /*----------------------- 提交公共参数服务 -------------------*/
    Result = PrmControlWriteByNo(WriteInfo.ParamNo, Value.Bytes,
                             (UINT16)DataSize, WriteInfo.ExpectedRam);

    return prmSscAbort(Result);
}
