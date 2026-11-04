/****************************************************************************
 * USB 参数命令：仅处理协议边界，不直接修改参数RAM。
 * 0x01：Status + Capabilities + EntryCount + 全部对象条目。
 * 0x10 连续读取；0x11 按 Operation 选择只写 RAM 或写入并保存。
 ****************************************************************************/
#include "PrmUsb.h"
#include "PrmDeviceInfo.h"
#include "PrmControl.h"
#include "PrmStore.h"
#include "PrmMonitor.h"
#include "cia402appl.h"          /* 已核对等价原生读取的ModeRead */
#include "objdef.h"                 /* 原生 DEFTYPE 到 USB Type 的边界转换 */
#include <string.h>

#define PRM_USB_INFO_PREFIX_BYTES 4U
#define PRM_USB_ENTRY_HEADER_BYTES 6U

static void prmUsbWrite16(uint8_t *pData, uint16_t Value)
{
    pData[0] = (uint8_t)Value;
    pData[1] = (uint8_t)(Value >> 8);
}

static PRM_USB_STATUS prmUsbReadStatus(PRM_ACCESS_STATUS Result)
{
    if ((Result == PRM_ACCESS_NOT_FOUND) || (Result == PRM_ACCESS_UNSUPPORTED))
    {
        return PRM_USB_UNSUPPORTED;
    }
    return PRM_USB_INTERNAL_ERROR;
}

/* 设备信息服务返回原生类型；仅通信层知道线上 Type 编号。 */
static uint8_t prmUsbDataType(UINT16 DataType)
{
    switch (DataType)
    {
    case DEFTYPE_UNSIGNED16:
        return PRM_USB_TYPE_U16;
    case DEFTYPE_INTEGER16:
        return PRM_USB_TYPE_S16;
    case DEFTYPE_INTEGER32:
        return PRM_USB_TYPE_S32;
    case DEFTYPE_INTEGER8:
        return PRM_USB_TYPE_S8;
    case DEFTYPE_UNSIGNED32:
        return PRM_USB_TYPE_U32;
    case DEFTYPE_UNSIGNED8:
        return PRM_USB_TYPE_U8;
    case DEFTYPE_VISIBLESTRING:
        return PRM_USB_TYPE_STRING;
    default:
        return 0U;
    }
}

/* 整数原生值按小端输出；所有缓冲区均允许未对齐，不做指针强转取整数。 */
static void prmUsbCopyValue(uint8_t *pOutput, UINT8 Type,
                            const PRM_ACCESS_VALUE *pValue, UINT16 Length)
{
    uint32_t Value32;
    UINT16 Position;

    if (Type == PRM_USB_TYPE_U32)
    {
        memcpy(&Value32, pValue->Bytes, sizeof(Value32));
        for (Position = 0U; Position < 4U; ++Position)
        {
            pOutput[Position] = (uint8_t)(Value32 >> (8U * Position));
        }
    }
    else
    {
        memcpy(pOutput, pValue->Bytes, Length);
    }
}

/* 先读取并核对长度，再写入完整条目；出错由上层丢弃整个成功业务区。 */
static PRM_USB_STATUS prmUsbAppendEntry(PRM_USB_FRAME *pResponse,
                                       UINT16 Index, UINT8 SubIndex,
                                       UINT16 ParamNo, UINT8 *pRecordCount)
{
    PRM_ACCESS_VALUE Value;
    PRM_ACCESS_STATUS Result;
    UINT8 Type;
    UINT16 DataType;
    UINT16 Length;
    uint16_t Offset = pResponse->Length;

    if (SubIndex == 0U && (Index == 0x1018U || Index == 0x2000U))
    {
        /* SI00为记录计数，不属于可管理参数编号表。 */
        Result = PrmDeviceInfoRead(Index, SubIndex, &DataType, Value.Bytes,
                                   sizeof(Value.Bytes), &Length);
    }
    else
    {
        const PRM_ATTR_T *pAttribute = PrmAccessGetByNo(ParamNo);
        if ((pAttribute == NULL) || (pAttribute->Index != Index) ||
            (pAttribute->SubIndex != SubIndex))
        {
            return PRM_USB_UNSUPPORTED;
        }
        Result = PrmDeviceInfoReadByNo(ParamNo, &DataType, Value.Bytes,
                                       sizeof(Value.Bytes), &Length);
    }
    if (Result != PRM_ACCESS_OK)
    {
        return prmUsbReadStatus(Result);
    }
    Type = prmUsbDataType(DataType);
    if ((Type == 0U) ||
        ((Type == PRM_USB_TYPE_U32) && (Length != 4U)) ||
        ((Type == PRM_USB_TYPE_U8) && (Length != 1U)) ||
        ((uint32_t)Offset + PRM_USB_ENTRY_HEADER_BYTES + Length > PRM_USB_MAX_PAYLOAD) ||
        (pResponse->Payload[3] == 255U))
    {
        return PRM_USB_INTERNAL_ERROR;
    }

    prmUsbWrite16(pResponse->Payload + Offset, Index);
    pResponse->Payload[Offset + 2U] = SubIndex;
    pResponse->Payload[Offset + 3U] = Type;
    prmUsbWrite16(pResponse->Payload + Offset + 4U, Length);
    prmUsbCopyValue(pResponse->Payload + Offset + 6U, Type, &Value, Length);
    pResponse->Length = (uint16_t)(Offset + PRM_USB_ENTRY_HEADER_BYTES + Length);
    ++pResponse->Payload[3];

    if (pRecordCount != NULL)
    {
        if ((Type != PRM_USB_TYPE_U8) || (Length != 1U))
        {
            return PRM_USB_INTERNAL_ERROR;
        }
        *pRecordCount = Value.Bytes[0];
    }
    return PRM_USB_OK;
}

static PRM_USB_STATUS prmUsbBuildInfo(PRM_USB_FRAME *pResponse)
{
    static const UINT16 ScalarIndexes[] = {0x1008U, 0x1009U, 0x100AU};
    static const UINT16 ScalarNumbers[] = {PRM_NO_DevNam, PRM_NO_ManHarVer, PRM_NO_ManSofVer};
    static const UINT16 RecordIndexes[] = {0x1018U, 0x2000U};
    static const UINT16 RecordFirstNumbers[] = {PRM_NO_VenId, PRM_NO_FirInf};
    static const UINT8 RequiredCounts[] = {4U, 9U};
    PRM_USB_STATUS Result;
    UINT8 Count;
    UINT16 Position;
    UINT16 SubIndex;

    /*----------------------- 建立成功响应前缀 -------------------*/
    pResponse->Length = PRM_USB_INFO_PREFIX_BYTES;
    pResponse->Payload[0] = PRM_USB_OK;
    prmUsbWrite16(pResponse->Payload + 1U, (UINT16)(PRM_USB_CAPABILITIES | PRM_USB_CAPABILITY_MONITOR |
        (PrmStoreIsReady() ? PRM_USB_CAPABILITY_SAVE : 0U)));
    pResponse->Payload[3] = 0U;

    /*----------------------- 读取三个标量对象 -------------------*/
    for (Position = 0U; Position < 3U; ++Position)
    {
        Result = prmUsbAppendEntry(pResponse, ScalarIndexes[Position], 0U, ScalarNumbers[Position], NULL);
        if (Result != PRM_USB_OK)
        {
            return Result;
        }
    }

    /*----------------------- 读取两个记录的全部子项 -------------*/
    for (Position = 0U; Position < 2U; ++Position)
    {
        Result = prmUsbAppendEntry(pResponse, RecordIndexes[Position], 0U, 0U, &Count);
        if (Result != PRM_USB_OK)
        {
            return Result;
        }
        if (Count < RequiredCounts[Position])
        {
            return PRM_USB_INTERNAL_ERROR;     /* 不把缺少必需子项的结果报为成功 */
        }
        for (SubIndex = 1U; SubIndex <= Count; ++SubIndex)
        {
            Result = prmUsbAppendEntry(pResponse, RecordIndexes[Position],
                                       (UINT8)SubIndex,
                                       (UINT16)(RecordFirstNumbers[Position] + SubIndex - 1U), NULL);
            if (Result != PRM_USB_OK)
            {
                return Result;
            }
        }
    }
    return PRM_USB_OK;
}

/****************************************************************************
 * 公共协议辅助：检查线上长度/Padding，统一转换参数服务结果。
 ****************************************************************************/
static UINT16 prmUsbRead16(const uint8_t *pData)
{
    return (UINT16)((UINT16)pData[0] | ((UINT16)pData[1] << 8));
}

static BOOL prmUsbPayloadValid(const PRM_USB_FRAME *pRequest, UINT32 Logical)
{
    if ((Logical > PRM_USB_MAX_PAYLOAD) ||
        (pRequest->Length != Logical + (Logical & 1U)))
    {
        return FALSE;
    }
    return ((Logical & 1U) == 0U) || (pRequest->Payload[Logical] == 0U);
}

static PRM_USB_STATUS prmUsbAccessStatus(PRM_ACCESS_STATUS Result)
{
    switch (Result)
    {
    case PRM_ACCESS_OK:          return PRM_USB_OK;
    case PRM_ACCESS_NOT_FOUND:   return PRM_USB_INVALID_PARAM;
    case PRM_ACCESS_SAVE_FAILED: return PRM_USB_SAVE_FAILED;
    case PRM_ACCESS_LENGTH:      return PRM_USB_INVALID_LENGTH;
    case PRM_ACCESS_TYPE:        return PRM_USB_TYPE_MISMATCH;
    case PRM_ACCESS_RANGE:       return PRM_USB_OUT_OF_RANGE;
    case PRM_ACCESS_READ_ONLY:   return PRM_USB_READ_ONLY;
    case PRM_ACCESS_STATE:
    case PRM_ACCESS_CONDITION:   return PRM_USB_CONDITION;
    case PRM_ACCESS_UNSUPPORTED:
    case PRM_ACCESS_REBOOT_UNSUPPORTED:
                                return PRM_USB_UNSUPPORTED;
    default:                    return PRM_USB_INTERNAL_ERROR;
    }
}

/****************************************************************************
 * 已核对的原生RAM读取路径。
 * ModeRead仅将6060/6061的一字节RAM值打包进SSC邮箱，没有计算或读副作用；
 * 公共核心读取同一地址、同一宽度可得到相同值，无需调用SSC邮箱接口。
 * 其他专用读取函数仍需逐项核对，不能仅凭地址回调存在就绕过业务。
 ****************************************************************************/
static BOOL prmUsbHasNativeRead(const PRM_ATTR_T *pAttribute,
                                OBJCONST TOBJECT OBJMEM *pObject)
{
    if (pObject->Read == NULL)
    {
        return TRUE;
    }

    return (pObject->Read == ModeRead) &&
           ((pAttribute->Index == 0x6060U) || (pAttribute->Index == 0x6061U)) &&
           (pAttribute->SubIndex == 0U) &&
           (pAttribute->DataType == DEFTYPE_INTEGER8) &&
           (pAttribute->DataLength == 1U);
}

/****************************************************************************
 * USB访问边界：核对OD声明和RAM地址，拒绝绕过专用读取函数。
 * USB不使用EtherCAT AL状态作为通信门控；停机等业务规则由PrmControl执行。
 ****************************************************************************/
static PRM_USB_STATUS prmUsbCheckAccess(const PRM_ATTR_T *pAttribute,
                                        BOOL Write, const void **ppExpectedRam)
{
    OBJCONST TOBJECT OBJMEM *pObject;
    OBJCONST TSDOINFOENTRYDESC OBJMEM *pEntry;
    UINT32 BitOffset;

    pObject = OBJ_GetObjectHandle(pAttribute->Index);
    if ((pObject == NULL) || (pObject->pVarPtr == NULL) ||
        (pAttribute->SubIndex > (pObject->ObjDesc.ObjFlags & 0xFFU)))
    {
        return PRM_USB_INVALID_PARAM;
    }
    pEntry = OBJ_GetEntryDesc(pObject, pAttribute->SubIndex);
    if ((pEntry == NULL) || (pEntry->DataType != pAttribute->DataType) ||
        (pEntry->BitLength != (UINT32)pAttribute->DataLength * 8U))
    {
        return PRM_USB_INTERNAL_ERROR;
    }
    if (Write != FALSE)
    {
        if ((pAttribute->ReadOnly != 0U) || ((pEntry->ObjAccess & ACCESS_WRITE) == 0U))
        {
            return PRM_USB_READ_ONLY;
        }
    }
    else if (((pEntry->ObjAccess & ACCESS_READ) == 0U) ||
             (prmUsbHasNativeRead(pAttribute, pObject) == FALSE))
    {
        return PRM_USB_UNSUPPORTED;
    }
    if (pAttribute->GetRamPtrCallback == NULL)
    {
        return PRM_USB_UNSUPPORTED;
    }
    BitOffset = OBJ_GetEntryOffset(pAttribute->SubIndex, pObject);
    if ((BitOffset & 7U) != 0U)
    {
        return PRM_USB_UNSUPPORTED;
    }
    *ppExpectedRam = (const UINT8 *)pObject->pVarPtr + BitOffset / 8U;
    return PRM_USB_OK;
}

/****************************************************************************
 * 0x10：先检查完整范围、每项类型/权限和总长，再依次读取。
 * 任一项失败由分派层改为单Status错误帧；不发送已读取的部分结果。
 ****************************************************************************/
static PRM_USB_STATUS prmUsbReadParameters(const PRM_USB_FRAME *pRequest,
                                           PRM_USB_FRAME *pResponse)
{
    const PRM_ATTR_T *pAttribute;
    const void *pExpectedRam;
    PRM_ACCESS_VALUE Value;
    PRM_USB_STATUS Result;
    UINT16 ParamNo, Position, Offset;
    UINT8 Count, Type;
    UINT32 Total = 4U;

    if (prmUsbPayloadValid(pRequest, 3U) == FALSE)
    {
        return PRM_USB_INVALID_LENGTH;
    }
    ParamNo = prmUsbRead16(pRequest->Payload);
    Count = pRequest->Payload[2];
    if (Count == 0U)
    {
        return PRM_USB_INVALID_LENGTH;
    }
    if ((UINT32)ParamNo + Count > PrmTblCount)
    {
        return PRM_USB_INVALID_PARAM;
    }

    /*----------------------- 整体预检查 -------------------------*/
    for (Position = 0U; Position < Count; ++Position)
    {
        pAttribute = PrmAccessGetByNo((UINT16)(ParamNo + Position));
        if (pAttribute == NULL)
        {
            return PRM_USB_INVALID_PARAM;
        }
        if ((pAttribute->DataLength == 0U) ||
            (pAttribute->DataLength > PRM_USB_MAX_VALUE_BYTES))
        {
            return PRM_USB_INVALID_LENGTH;
        }
        Total += 3U + pAttribute->DataLength;
        if (Total > PRM_USB_MAX_PAYLOAD)
        {
            return PRM_USB_INVALID_LENGTH;
        }
        if (prmUsbDataType(pAttribute->DataType) == 0U)
        {
            return PRM_USB_UNSUPPORTED;
        }
        Result = prmUsbCheckAccess(pAttribute, FALSE, &pExpectedRam);
        if (Result != PRM_USB_OK)
        {
            return Result;
        }
    }

    /*----------------------- 顺序读取并编码 ---------------------*/
    pResponse->Payload[0] = PRM_USB_OK;
    prmUsbWrite16(pResponse->Payload + 1U, ParamNo);
    pResponse->Payload[3] = Count;
    Offset = 4U;
    for (Position = 0U; Position < Count; ++Position)
    {
        pAttribute = PrmAccessGetByNo((UINT16)(ParamNo + Position));
        Result = prmUsbCheckAccess(pAttribute, FALSE, &pExpectedRam);
        if (Result != PRM_USB_OK)
        {
            return Result;
        }
        Result = prmUsbAccessStatus(PrmControlReadByNo(pAttribute->ParamNo,
                         Value.Bytes, pAttribute->DataLength, pExpectedRam));
        if (Result != PRM_USB_OK)
        {
            return Result;
        }
        Type = prmUsbDataType(pAttribute->DataType);
        pResponse->Payload[Offset] = Type;
        prmUsbWrite16(pResponse->Payload + Offset + 1U, pAttribute->DataLength);
        memcpy(pResponse->Payload + Offset + 3U, Value.Bytes, pAttribute->DataLength);
        Offset = (UINT16)(Offset + 3U + pAttribute->DataLength);
    }
    pResponse->Length = Offset;
    return PRM_USB_OK;
}

/****************************************************************************
 * 0x11：解码临时值 -> 公共服务校验/提交 -> 读回实际值。
 * Operation=1 由公共服务检查停机、backup 和存储状态，提交成功后才回复成功。
 * XMC4800为小端，memcpy可处理未对齐的线上Data，禁止强转整数指针。
 ****************************************************************************/
static PRM_USB_STATUS prmUsbWriteParameter(const PRM_USB_FRAME *pRequest,
                                           PRM_USB_FRAME *pResponse)
{
    const PRM_ATTR_T *pAttribute;
    const void *pExpectedRam;
    PRM_ACCESS_VALUE Value;
    PRM_USB_STATUS Result;
    UINT16 ParamNo, Length;
    UINT8 Operation, Type;

    if (pRequest->Length < 6U)
    {
        return PRM_USB_INVALID_LENGTH;
    }
    Operation = pRequest->Payload[0];
    Length = prmUsbRead16(pRequest->Payload + 4U);
    if (((Operation & 0xFEU) != 0U) || (Length == 0U) ||
        (Length > PRM_USB_MAX_VALUE_BYTES) ||
        (prmUsbPayloadValid(pRequest, 6U + (UINT32)Length) == FALSE))
    {
        return PRM_USB_INVALID_LENGTH;
    }
    if (Operation != 0U && !PrmStoreIsReady())
    {
        return PRM_USB_UNSUPPORTED;
    }
    ParamNo = prmUsbRead16(pRequest->Payload + 1U);
    pAttribute = PrmAccessGetByNo(ParamNo);
    if (pAttribute == NULL)
    {
        return PRM_USB_INVALID_PARAM;
    }
    Type = prmUsbDataType(pAttribute->DataType);
    if (Type == 0U)
    {
        return PRM_USB_UNSUPPORTED;
    }
    if (pRequest->Payload[3] != Type)
    {
        return PRM_USB_TYPE_MISMATCH;
    }
    if (Length != pAttribute->DataLength)
    {
        return PRM_USB_INVALID_LENGTH;
    }
    Result = prmUsbCheckAccess(pAttribute, TRUE, &pExpectedRam);
    if (Result != PRM_USB_OK)
    {
        return Result;
    }
    /* 写后必须能读回；在提交前检查，避免失败后才发现不支持成功应答。 */
    Result = prmUsbCheckAccess(pAttribute, FALSE, &pExpectedRam);
    if (Result != PRM_USB_OK)
    {
        return Result;
    }
    memcpy(Value.Bytes, pRequest->Payload + 6U, Length);
    Result = prmUsbAccessStatus(Operation == 0U ?
        PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_USB, ParamNo, Value.Bytes, Length, pExpectedRam) :
        PrmControlWriteAndSaveByNo(ParamNo, Value.Bytes, Length, pExpectedRam));
    if (Result != PRM_USB_OK)
    {
        return Result;
    }
    Result = prmUsbAccessStatus(PrmControlReadByNo(ParamNo, Value.Bytes,
                                                  Length, pExpectedRam));
    if (Result != PRM_USB_OK)
    {
        return Result;
    }
    pResponse->Payload[0] = PRM_USB_OK;
    prmUsbWrite16(pResponse->Payload + 1U, ParamNo);
    pResponse->Payload[3] = Type;
    prmUsbWrite16(pResponse->Payload + 4U, Length);
    memcpy(pResponse->Payload + 6U, Value.Bytes, Length);
    pResponse->Length = (UINT16)(6U + Length);
    return PRM_USB_OK;
}

uint8_t PrmUsbHandle(const PRM_USB_FRAME *pRequest, PRM_USB_FRAME *pResponse)
{
    PRM_USB_STATUS Result;

    if ((pRequest == NULL) || (pResponse == NULL) ||
        ((pRequest->Axis != 0U) && (pRequest->Axis != PRM_USB_AXIS_ADDRESS)))
    {
        return 0U;
    }

    pResponse->Axis = PRM_USB_AXIS_ADDRESS;
    pResponse->Module = pRequest->Module;
    pResponse->Command = pRequest->Command;

    if (pRequest->Module != PRM_USB_MODULE)
    {
        Result = PRM_USB_UNSUPPORTED;
    }
    else if ((pRequest->Axis == 0U) && (pRequest->Command != PRM_USB_COMMAND_INFO))
    {
        return 0U;                            /* 只支持广播发现，禁止广播读写 */
    }
    else
    {
        switch (pRequest->Command)
        {
        case PRM_USB_COMMAND_INFO:
            Result = (pRequest->Length == 0U) ? prmUsbBuildInfo(pResponse) :
                                               PRM_USB_INVALID_LENGTH;
            break;
        case PRM_USB_COMMAND_READ:
            Result = prmUsbReadParameters(pRequest, pResponse);
            break;
        case PRM_USB_COMMAND_WRITE:
            Result = prmUsbWriteParameter(pRequest, pResponse);
            break;
        case PRM_USB_COMMAND_MONITOR:
            if (pRequest->Length != 0U) Result = PRM_USB_INVALID_LENGTH;
            else if (PrmMonitorRead(pResponse->Payload, sizeof(pResponse->Payload)) == 0U)
                Result = PRM_USB_INTERNAL_ERROR;
            else
            {
                pResponse->Length = PRM_MONITOR_BYTES;
                Result = PRM_USB_OK;
            }
            break;
        default:
            Result = PRM_USB_UNSUPPORTED;
            break;
        }
    }

    if (Result != PRM_USB_OK)
    {
        pResponse->Length = 1U;               /* 编码层追加唯一的末尾补齐 00 */
        pResponse->Payload[0] = (uint8_t)Result;
    }
    return 1U;
}
