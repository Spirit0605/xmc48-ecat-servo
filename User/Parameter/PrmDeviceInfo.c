/****************************************************************************
 * 设备信息访问
 * 先核对字典属性，再通过生成参数表的 RAM 地址回调读取。
 * RECORD 的 SI00 没有生成参数项，按字典声明单独读取其 1 字节计数。
 ****************************************************************************/
#include "PrmDeviceInfo.h"
#include "objdef.h"
#include <string.h>

/* 生成地址回调要求有效的访问上下文；这些单轴只读项不使用 Axis。 */
static const PRM_ACCESS_CONTEXT PrmInfoContext = {NULL, NULL, NULL};

static BOOL prmInfoIndexSupported(UINT16 Index)
{
    return (Index == 0x1008U) || (Index == 0x1009U) || (Index == 0x100AU) ||
           (Index == 0x1018U) || (Index == 0x2000U);
}

static PRM_ACCESS_STATUS prmDeviceInfoRead(UINT16 Index, UINT8 SubIndex,
                                           const PRM_ATTR_T *pAttribute,
                                   UINT16 *pDataType, void *pValue,
                                   UINT16 Capacity, UINT16 *pLength)
{
    OBJCONST TOBJECT OBJMEM *pObject;
    OBJCONST TSDOINFOENTRYDESC OBJMEM *pEntry;
    PRM_ACCESS Access;
    PRM_ACCESS_STATUS Result;
    UINT16 Length;
    UINT32 BitOffset;

    if (pLength == NULL)
    {
        return PRM_ACCESS_ARGUMENT;
    }
    *pLength = 0U;
    if ((pDataType == NULL) || (pValue == NULL))
    {
        return PRM_ACCESS_ARGUMENT;
    }

    /*----------------------- 核对对象和属性 ---------------------*/
    if (prmInfoIndexSupported(Index) == FALSE)
    {
        return PRM_ACCESS_UNSUPPORTED;
    }
    pObject = OBJ_GetObjectHandle(Index);
    if ((pObject == NULL) || (pObject->pVarPtr == NULL))
    {
        return PRM_ACCESS_NOT_FOUND;
    }
    if (SubIndex > (pObject->ObjDesc.ObjFlags & 0xFFU))
    {
        return PRM_ACCESS_NOT_FOUND;
    }
    pEntry = OBJ_GetEntryDesc(pObject, SubIndex);
    if ((pEntry == NULL) || ((pEntry->ObjAccess & ACCESS_READ) == 0U) ||
        (pObject->Read != NULL))
    {
        return PRM_ACCESS_UNSUPPORTED;
    }
    if ((pEntry->BitLength == 0U) || ((pEntry->BitLength & 7U) != 0U))
    {
        return PRM_ACCESS_TYPE;
    }

    Length = (UINT16)(pEntry->BitLength / 8U);
    if ((Length > Capacity) || (Length > PRM_ACCESS_MAX_LENGTH))
    {
        return PRM_ACCESS_LENGTH;
    }
    switch (pEntry->DataType)
    {
    case DEFTYPE_UNSIGNED8:
    case DEFTYPE_UNSIGNED32:
    case DEFTYPE_VISIBLESTRING:
        *pDataType = pEntry->DataType;
        break;
    default:
        return PRM_ACCESS_TYPE;
    }

    BitOffset = OBJ_GetEntryOffset(SubIndex, pObject);
    if ((BitOffset & 7U) != 0U)
    {
        return PRM_ACCESS_TYPE;
    }

    /*----------------------- 读取记录的子项数 -------------------*/
    if ((SubIndex == 0U) && ((Index == 0x1018U) || (Index == 0x2000U)))
    {
        if ((pEntry->DataType != DEFTYPE_UNSIGNED8) || (Length != 1U))
        {
            return PRM_ACCESS_TYPE;
        }
        /* XMC4800 为小端；RAM 中计数成员是 UINT16，线上只发 OD 的 U8。 */
        memcpy(pValue, (const UINT8 *)pObject->pVarPtr + BitOffset / 8U, Length);
        *pLength = Length;
        return PRM_ACCESS_OK;
    }

    /*----------------------- 复用参数核心读取 -------------------*/
    if ((pAttribute == NULL) || (pAttribute->DataType != pEntry->DataType) ||
        (pAttribute->DataLength != Length))
    {
        return PRM_ACCESS_TYPE;
    }
    Access.Attribute = pAttribute;
    Access.Context = &PrmInfoContext;       /* 只读，不执行控制状态/写入检查 */
    Access.ExpectedRam = (const UINT8 *)pObject->pVarPtr + BitOffset / 8U;
    Access.ArrayIdx = 0U;

    Result = PrmAccessRead(&Access, pValue, Length);
    if (Result == PRM_ACCESS_OK)
    {
        *pLength = Length;
    }
    return Result;
}

/****************************************************************************
 * OD兼容入口仅在边界定位；USB固定条目可直接使用生成序号。
 ****************************************************************************/
PRM_ACCESS_STATUS PrmDeviceInfoRead(UINT16 Index, UINT8 SubIndex,
                                   UINT16 *pDataType, void *pValue,
                                   UINT16 Capacity, UINT16 *pLength)
{
    const PRM_ATTR_T *pAttribute = NULL;

    if (!((SubIndex == 0U) && ((Index == 0x1018U) || (Index == 0x2000U))))
    {
        pAttribute = PrmAccessFind(Index, SubIndex);
    }
    return prmDeviceInfoRead(Index, SubIndex, pAttribute,
                              pDataType, pValue, Capacity, pLength);
}

PRM_ACCESS_STATUS PrmDeviceInfoReadByNo(UINT16 ParamNo,
                                       UINT16 *pDataType, void *pValue,
                                       UINT16 Capacity, UINT16 *pLength)
{
    const PRM_ATTR_T *pAttribute = PrmAccessGetByNo(ParamNo);

    if (pAttribute == NULL)
    {
        if (pLength != NULL)
        {
            *pLength = 0U;
        }
        return PRM_ACCESS_NOT_FOUND;
    }
    return prmDeviceInfoRead(pAttribute->Index, pAttribute->SubIndex, pAttribute,
                              pDataType, pValue, Capacity, pLength);
}
