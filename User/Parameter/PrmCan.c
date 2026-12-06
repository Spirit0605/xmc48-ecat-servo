/* CAN Prm V3接入。
 * 接收中断：读取MO34并入队。
 * 主循环：检查请求、访问Prm服务、采集完整INFO/监控、通过MO32逐帧发送。
 * CAN来源固定为PRM_CONTROL_SOURCE_CAN，不保留旧功能码或编号转换。
 */
#include "PrmCan.h"
#include "PrmCanProtocol.h"
#include "PrmControl.h"
#include "PrmDeviceInfo.h"
#include "PrmMonitor.h"
#include "PrmStore.h"
#include "SSC/Src/cia402appl.h"
#include "DAVE.h"
#include <string.h>

#define CAN_RX_QUEUE_SIZE       32U
#define CAN_BULK_TIMEOUT_MS   1000U
#define CAN_CAPABILITY_READ     0x0001U
#define CAN_CAPABILITY_WRITE    0x0002U
#define CAN_CAPABILITY_SAVE     0x0008U
#define CAN_CAPABILITY_MONITOR  0x0010U

/* 单生产者/单消费者：ISR只更新writeIndex，主循环只更新readIndex。 */
static PRM_CAN_FRAME s_rxQueue[CAN_RX_QUEUE_SIZE];
static volatile uint8_t s_rxWriteIndex;
static volatile uint8_t s_rxReadIndex;
static volatile uint32_t s_timeMs;
static volatile uint8_t s_initialized;
static uint8_t s_nodeAddress;
static XMC_CAN_MO_t *s_rxMessageObject;
static XMC_CAN_MO_t *s_txMessageObject;

/* 参数应答先于后台分片发送，避免监控挤占控制命令应答。 */
static uint8_t s_parameterReplyPending;
static PRM_CAN_FRAME s_parameterReply;

/* 一次性采集完整逻辑数据，再分片；不能在发送途中重新读RAM。 */
static uint8_t s_bulkData[PRM_CAN_INFO_MAX];
static uint16_t s_bulkLength;
static uint8_t s_bulkSequence;
static uint8_t s_bulkFragmentNumber;
static uint32_t s_bulkResponseBase;
static uint32_t s_bulkStartedMs;

static uint8_t PrmCan_GetWireType(uint16_t sscType)
{
    switch (sscType)
    {
    case DEFTYPE_UNSIGNED16:
        return PRM_CAN_TYPE_U16;
    case DEFTYPE_INTEGER16:
        return PRM_CAN_TYPE_S16;
    case DEFTYPE_UNSIGNED32:
        return PRM_CAN_TYPE_U32;
    case DEFTYPE_INTEGER32:
        return PRM_CAN_TYPE_S32;
    case DEFTYPE_UNSIGNED8:
        return PRM_CAN_TYPE_U8;
    case DEFTYPE_INTEGER8:
        return PRM_CAN_TYPE_S8;
    case DEFTYPE_VISIBLESTRING:
        return PRM_CAN_TYPE_STRING;
    default:
        return PRM_CAN_TYPE_NONE;
    }
}

static uint8_t PrmCan_GetWireStatus(PRM_ACCESS_STATUS result)
{
    switch (result)
    {
    case PRM_ACCESS_OK:
        return PRM_CAN_OK;
    case PRM_ACCESS_NOT_FOUND:
        return PRM_CAN_INVALID_PARAMETER;
    case PRM_ACCESS_LENGTH:
    case PRM_ACCESS_ARGUMENT:
        return PRM_CAN_INVALID_FORMAT;
    case PRM_ACCESS_TYPE:
        return PRM_CAN_TYPE_MISMATCH;
    case PRM_ACCESS_RANGE:
        return PRM_CAN_OUT_OF_RANGE;
    case PRM_ACCESS_READ_ONLY:
        return PRM_CAN_READ_ONLY;
    case PRM_ACCESS_STATE:
    case PRM_ACCESS_CONDITION:
        return PRM_CAN_CONDITION_NOT_MET;
    case PRM_ACCESS_SAVE_FAILED:
        return PRM_CAN_SAVE_FAILED;
    case PRM_ACCESS_UNSUPPORTED:
    case PRM_ACCESS_REBOOT_UNSUPPORTED:
        return PRM_CAN_UNSUPPORTED;
    default:
        return PRM_CAN_INTERNAL_ERROR;
    }
}

/* 与USB一致：核对OD读写权限、类型、字节数和RAM地址。
 * ModeRead已核对为原生一字节读取；其他专用读取函数不能直接绕过。
 */
static uint8_t PrmCan_CheckAccess(const PRM_ATTR_T *attribute, uint8_t write,
    const void **expectedRam)
{
    OBJCONST TOBJECT OBJMEM *object = OBJ_GetObjectHandle(attribute->Index);
    OBJCONST TSDOINFOENTRYDESC OBJMEM *entry;
    uint32_t bitOffset;

    if (object == NULL || object->pVarPtr == NULL ||
        attribute->SubIndex > (object->ObjDesc.ObjFlags & 0xFFU))
    {
        return PRM_CAN_INVALID_PARAMETER;
    }
    entry = OBJ_GetEntryDesc(object, attribute->SubIndex);
    if (entry == NULL || entry->DataType != attribute->DataType ||
        entry->BitLength != (uint32_t)attribute->DataLength * 8U)
    {
        return PRM_CAN_INTERNAL_ERROR;
    }
    if (write != 0U && (attribute->ReadOnly != 0U || (entry->ObjAccess & ACCESS_WRITE) == 0U))
    {
        return PRM_CAN_READ_ONLY;
    }
    if ((entry->ObjAccess & ACCESS_READ) == 0U)
    {
        return PRM_CAN_UNSUPPORTED;
    }
    if (object->Read != NULL)
    {
        if (object->Read != ModeRead || attribute->SubIndex != 0U ||
            (attribute->Index != 0x6060U && attribute->Index != 0x6061U) ||
            attribute->DataType != DEFTYPE_INTEGER8 || attribute->DataLength != 1U)
        {
            return PRM_CAN_UNSUPPORTED;
        }
    }
    if (attribute->GetRamPtrCallback == NULL)
    {
        return PRM_CAN_UNSUPPORTED;
    }
    bitOffset = OBJ_GetEntryOffset(attribute->SubIndex, object);
    if ((bitOffset & 7U) != 0U)
    {
        return PRM_CAN_UNSUPPORTED;
    }
    *expectedRam = (const uint8_t *)object->pVarPtr + bitOffset / 8U;
    return PRM_CAN_OK;
}

/* 成功时把本片数据放到value起始位置；失败前不会提交不合法的写入。 */
static uint8_t PrmCan_AccessParameter(const PRM_CAN_FRAME *frame,
    PRM_ACCESS_VALUE *value, uint8_t *wireType, uint8_t *replyLength)
{
    uint16_t parameterNumber = PrmCanProtocolRead16(frame->Data);
    uint16_t offset = frame->Data[2];
    uint8_t control = frame->Data[3];
    uint8_t operation = (control >> 4) & 3U;
    uint8_t saveRequested = (control >> 6) & 1U;
    uint8_t status;
    uint8_t byteIndex;
    const void *expectedRam = NULL;
    const PRM_ATTR_T *attribute;
    PRM_ACCESS_STATUS result;

    *wireType = PRM_CAN_TYPE_NONE;
    *replyLength = 0U;
    if ((control & 0x80U) != 0U || (operation != 1U && saveRequested != 0U))
    {
        return PRM_CAN_INVALID_FORMAT;
    }
    if (operation > 1U)
    {
        return PRM_CAN_UNSUPPORTED;
    }
    if (operation == 0U)
    {
        if ((control & 15U) != 0U)
        {
            return PRM_CAN_INVALID_FORMAT;
        }
        for (byteIndex = 4U; byteIndex < 8U; ++byteIndex)
        {
            if (frame->Data[byteIndex] != 0U)
            {
                return PRM_CAN_INVALID_FORMAT;
            }
        }
    }

    attribute = PrmAccessGetByNo(parameterNumber);
    if (attribute == NULL)
    {
        return PRM_CAN_INVALID_PARAMETER;
    }
    *wireType = PrmCan_GetWireType(attribute->DataType);
    if (*wireType == PRM_CAN_TYPE_NONE)
    {
        return PRM_CAN_UNSUPPORTED;
    }
    if (attribute->DataLength == 0U || attribute->DataLength > 249U)
    {
        return PRM_CAN_INVALID_FORMAT;
    }
    if (operation == 1U && (control & 15U) != *wireType)
    {
        return PRM_CAN_TYPE_MISMATCH;
    }
    if (operation == 1U && *wireType == PRM_CAN_TYPE_STRING)
    {
        return PRM_CAN_UNSUPPORTED;
    }
    if ((*wireType != PRM_CAN_TYPE_STRING && offset != 0U) ||
        (*wireType == PRM_CAN_TYPE_STRING && ((offset & 3U) != 0U || offset >= attribute->DataLength)))
    {
        return PRM_CAN_OUT_OF_RANGE;
    }
    status = PrmCan_CheckAccess(attribute, operation == 1U, &expectedRam);
    if (status != PRM_CAN_OK)
    {
        return status;
    }

    if (operation == 1U)
    {
        for (byteIndex = (uint8_t)attribute->DataLength; byteIndex < 4U; ++byteIndex)
        {
            if (frame->Data[4U + byteIndex] != 0U)
            {
                return PRM_CAN_INVALID_FORMAT;
            }
        }
        memcpy(value->Bytes, frame->Data + 4U, attribute->DataLength);
        if (saveRequested != 0U)
        {
            result = PrmControlWriteAndSaveByNo(parameterNumber, value->Bytes,
                attribute->DataLength, expectedRam);
        }
        else
        {
            result = PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_CAN, parameterNumber,
                value->Bytes, attribute->DataLength, expectedRam);
        }
        if (result != PRM_ACCESS_OK)
        {
            return PrmCan_GetWireStatus(result);
        }
    }

    result = PrmControlReadByNo(parameterNumber, value->Bytes, attribute->DataLength, expectedRam);
    if (result != PRM_ACCESS_OK)
    {
        return PrmCan_GetWireStatus(result);
    }
    *replyLength = (uint8_t)(attribute->DataLength - offset);
    if (*replyLength > 4U)
    {
        *replyLength = 4U;
    }
    memmove(value->Bytes, value->Bytes + offset, *replyLength);
    return PRM_CAN_OK;
}

static void PrmCan_ProcessParameter(const PRM_CAN_FRAME *frame)
{
    PRM_ACCESS_VALUE value;
    uint8_t wireType;
    uint8_t replyLength;
    uint8_t status;

    memset(&value, 0, sizeof(value));
    status = PrmCan_AccessParameter(frame, &value, &wireType, &replyLength);
    PrmCanProtocolReply(frame, s_nodeAddress, status, wireType,
        value.Bytes, replyLength, &s_parameterReply);
    s_parameterReplyPending = 1U;
}

static uint8_t PrmCan_AppendInfoEntry(uint16_t index, uint8_t subIndex, uint16_t *position)
{
    PRM_ACCESS_VALUE value;
    PRM_ACCESS_STATUS result;
    uint16_t dataType;
    uint16_t dataLength;

    result = PrmDeviceInfoRead(index, subIndex, &dataType, value.Bytes,
        sizeof(value.Bytes), &dataLength);
    if (result != PRM_ACCESS_OK)
    {
        return PrmCan_GetWireStatus(result);
    }
    if (PrmCan_GetWireType(dataType) == PRM_CAN_TYPE_NONE ||
        (uint32_t)*position + 6U + dataLength > sizeof(s_bulkData))
    {
        return PRM_CAN_INTERNAL_ERROR;
    }
    PrmCanProtocolWrite16(s_bulkData + *position, index);
    s_bulkData[*position + 2U] = subIndex;
    s_bulkData[*position + 3U] = PrmCan_GetWireType(dataType);
    PrmCanProtocolWrite16(s_bulkData + *position + 4U, dataLength);
    memcpy(s_bulkData + *position + 6U, value.Bytes, dataLength);
    *position = (uint16_t)(*position + 6U + dataLength);
    ++s_bulkData[4];
    return PRM_CAN_OK;
}

static uint8_t PrmCan_BuildInfo(void)
{
    static const uint16_t scalarIndexes[] = {0x1008U, 0x1009U, 0x100AU};
    static const uint16_t recordIndexes[] = {0x1018U, 0x2000U};
    static const uint8_t expectedCounts[] = {4U, 9U};
    PRM_ACCESS_VALUE value;
    PRM_ACCESS_STATUS result;
    uint16_t dataType;
    uint16_t dataLength;
    uint16_t position = 5U;
    uint16_t capabilities = CAN_CAPABILITY_READ | CAN_CAPABILITY_WRITE | CAN_CAPABILITY_MONITOR;
    uint8_t recordIndex;
    uint8_t subIndex;
    uint8_t status;

    if (PrmStoreIsReady())
    {
        capabilities |= CAN_CAPABILITY_SAVE;
    }
    s_bulkData[0] = PRM_CAN_VERSION;
    s_bulkData[1] = PRM_CAN_OK;
    PrmCanProtocolWrite16(s_bulkData + 2U, capabilities);
    s_bulkData[4] = 0U;

    for (recordIndex = 0U; recordIndex < 3U; ++recordIndex)
    {
        status = PrmCan_AppendInfoEntry(scalarIndexes[recordIndex], 0U, &position);
        if (status != PRM_CAN_OK)
        {
            return status;
        }
    }
    for (recordIndex = 0U; recordIndex < 2U; ++recordIndex)
    {
        result = PrmDeviceInfoRead(recordIndexes[recordIndex], 0U, &dataType,
            value.Bytes, sizeof(value.Bytes), &dataLength);
        if (result != PRM_ACCESS_OK)
        {
            return PrmCan_GetWireStatus(result);
        }
        if (dataType != DEFTYPE_UNSIGNED8 || dataLength != 1U || value.U8 != expectedCounts[recordIndex])
        {
            return PRM_CAN_INTERNAL_ERROR;
        }
        for (subIndex = 0U; subIndex <= expectedCounts[recordIndex]; ++subIndex)
        {
            status = PrmCan_AppendInfoEntry(recordIndexes[recordIndex], subIndex, &position);
            if (status != PRM_CAN_OK)
            {
                return status;
            }
        }
    }
    s_bulkLength = position;
    return PRM_CAN_OK;
}

void PrmCanTick1ms(void)
{
    ++s_timeMs;
}

void PrmCanReceiveIrq(void)
{
    PRM_CAN_FRAME frame;
    uint8_t nextWriteIndex;

    if (s_initialized == 0U)
    {
        return;
    }
    if ((XMC_CAN_MO_GetStatus(s_rxMessageObject) & XMC_CAN_MO_STATUS_NEW_DATA) == 0U)
    {
        XMC_CAN_MO_ResetStatus(s_rxMessageObject, XMC_CAN_MO_RESET_STATUS_RX_PENDING);
        return;
    }
    if (XMC_CAN_MO_Receive(s_rxMessageObject) != XMC_CAN_STATUS_SUCCESS)
    {
        return;
    }
    XMC_CAN_MO_ResetStatus(s_rxMessageObject,
        XMC_CAN_MO_RESET_STATUS_RX_PENDING | XMC_CAN_MO_RESET_STATUS_MESSAGE_LOST);
    frame.Id = s_rxMessageObject->can_identifier;
    frame.Length = s_rxMessageObject->can_data_length;
    frame.Extended = (s_rxMessageObject->can_id_mode == XMC_CAN_FRAME_TYPE_EXTENDED_29BITS);
    memcpy(frame.Data, s_rxMessageObject->can_data, 8U);
    if (PrmCanProtocolService(&frame, s_nodeAddress) == PRM_CAN_IGNORE)
    {
        return;
    }
    nextWriteIndex = (uint8_t)((s_rxWriteIndex + 1U) % CAN_RX_QUEUE_SIZE);
    if (nextWriteIndex == s_rxReadIndex)
    {
        return; /* 队满丢弃，不覆盖未处理的写请求。 */
    }
    s_rxQueue[s_rxWriteIndex] = frame;
    __DMB();
    s_rxWriteIndex = nextWriteIndex;
}

void PrmCanInitialize(void)
{
    static const CAN_NODE_LMO_t *const messageObjects[] = {
        &CAN_NODE_0_LMO_01_Config, &CAN_NODE_0_LMO_02_Config,
        &CAN_NODE_0_LMO_03_Config, &CAN_NODE_0_LMO_04_Config,
        &CAN_NODE_0_LMO_05_Config, &CAN_NODE_0_LMO_06_Config,
        &CAN_NODE_0_LMO_07_Config, &CAN_NODE_0_LMO_08_Config,
        &CAN_NODE_0_LMO_09_Config, &CAN_NODE_0_LMO_10_Config
    };
    uint8_t objectIndex;

    if (CANNodeAddress0x5001 == 0U || CANNodeAddress0x5001 > 253U)
    {
        return; /* 地址非法时保持CAN应用未启用，不擅自改成另一个节点地址。 */
    }
    s_nodeAddress = (uint8_t)CANNodeAddress0x5001;
    s_rxMessageObject = CAN_NODE_0_LMO_04_Config.mo_ptr;
    s_txMessageObject = CAN_NODE_0_LMO_01_Config.mo_ptr;

    /* 只启用本模块使用的RX事件；其他旧消息对象不能产生未处理的中断。 */
    CAN_NODE_DisableEvent(&CAN_NODE_0, XMC_CAN_NODE_EVENT_ALERT);
    for (objectIndex = 0U; objectIndex < 10U; ++objectIndex)
    {
        XMC_CAN_MO_DisableEvent(messageObjects[objectIndex]->mo_ptr,
            (XMC_CAN_MO_EVENT_t)(XMC_CAN_MO_EVENT_TRANSMIT |
                XMC_CAN_MO_EVENT_RECEIVE | XMC_CAN_MO_EVENT_OVERFLOW));
    }
    s_rxMessageObject->can_id_mode = XMC_CAN_FRAME_TYPE_EXTENDED_29BITS;
    s_rxMessageObject->can_identifier = 0U;
    s_rxMessageObject->can_id_mask = 0U;
    s_rxMessageObject->can_ide_mask = 1U;
    XMC_CAN_MO_Config(s_rxMessageObject);
    XMC_CAN_MO_SetEventNodePointer(s_rxMessageObject, XMC_CAN_MO_POINTER_EVENT_RECEIVE, 1U);

    s_txMessageObject->can_id_mode = XMC_CAN_FRAME_TYPE_EXTENDED_29BITS;
    s_txMessageObject->can_identifier = PRM_CAN_PARAMETER_RESPONSE | s_nodeAddress;
    XMC_CAN_MO_Config(s_txMessageObject);
    s_rxWriteIndex = 0U;
    s_rxReadIndex = 0U;
    s_parameterReplyPending = 0U;
    s_bulkLength = 0U;
    s_initialized = 1U;
    __DMB();
    XMC_CAN_MO_ResetStatus(s_rxMessageObject,
        XMC_CAN_MO_RESET_STATUS_RX_PENDING | XMC_CAN_MO_RESET_STATUS_MESSAGE_LOST);
    XMC_CAN_MO_EnableEvent(s_rxMessageObject, XMC_CAN_MO_EVENT_RECEIVE);
    NVIC_ClearPendingIRQ(INTERRUPT_CAN.node);
    NVIC_EnableIRQ(INTERRUPT_CAN.node);
}

static uint8_t PrmCan_TransmitFrame(const PRM_CAN_FRAME *frame)
{
    if ((XMC_CAN_MO_GetStatus(s_txMessageObject) & XMC_CAN_MO_STATUS_TX_REQUEST) != 0U)
    {
        return 0U;
    }
    XMC_CAN_MO_SetIdentifier(s_txMessageObject, frame->Id);
    memcpy(s_txMessageObject->can_data, frame->Data, 8U);
    s_txMessageObject->can_data_length = 8U;
    if (XMC_CAN_MO_UpdateData(s_txMessageObject) != XMC_CAN_STATUS_SUCCESS)
    {
        return 0U;
    }
    return (XMC_CAN_MO_Transmit(s_txMessageObject) == XMC_CAN_STATUS_SUCCESS);
}

void PrmCanTask(void)
{
    PRM_CAN_FRAME frame;
    PRM_CAN_SERVICE service;
    uint8_t status;
    uint8_t byteIndex;
    uint8_t readIndex;
    uint8_t writeIndex;

    if (s_initialized == 0U)
    {
        return;
    }
    if (s_parameterReplyPending != 0U)
    {
        if (PrmCan_TransmitFrame(&s_parameterReply) != 0U)
        {
            s_parameterReplyPending = 0U;
        }
        return;
    }

    readIndex = s_rxReadIndex;
    writeIndex = s_rxWriteIndex;
    if (readIndex != writeIndex)
    {
        __DMB();
        frame = s_rxQueue[readIndex];
        __DMB();
        s_rxReadIndex = (uint8_t)((readIndex + 1U) % CAN_RX_QUEUE_SIZE);
        service = PrmCanProtocolService(&frame, s_nodeAddress);
        ++CANReceiveCounter0x5003; /* 本节点入队并处理的V3请求数。 */
        if (service == PRM_CAN_PARAMETER)
        {
            PrmCan_ProcessParameter(&frame);
            return;
        }
        if (service != PRM_CAN_IGNORE && s_bulkLength == 0U)
        {
            s_bulkSequence = (service == PRM_CAN_SCAN) ? frame.Data[4] : frame.Data[0];
            s_bulkFragmentNumber = 0U;
            s_bulkResponseBase = (service == PRM_CAN_MONITOR) ?
                PRM_CAN_MONITOR_RESPONSE : PRM_CAN_INFO_RESPONSE;
            status = PRM_CAN_OK;
            if (service != PRM_CAN_SCAN)
            {
                if (frame.Data[1] != PRM_CAN_VERSION)
                {
                    status = PRM_CAN_INVALID_FORMAT;
                }
                for (byteIndex = 2U; byteIndex < 8U; ++byteIndex)
                {
                    if (frame.Data[byteIndex] != 0U)
                    {
                        status = PRM_CAN_INVALID_FORMAT;
                    }
                }
            }
            if (service == PRM_CAN_MONITOR)
            {
                if (status == PRM_CAN_OK && PrmMonitorRead(s_bulkData, sizeof(s_bulkData)) == 0U)
                {
                    status = PRM_CAN_INTERNAL_ERROR;
                }
                if (status == PRM_CAN_OK)
                {
                    s_bulkLength = PRM_MONITOR_BYTES;
                }
                else
                {
                    s_bulkData[0] = status;
                    s_bulkLength = 1U;
                }
            }
            else
            {
                if (status == PRM_CAN_OK)
                {
                    status = PrmCan_BuildInfo();
                }
                if (status != PRM_CAN_OK)
                {
                    s_bulkData[0] = PRM_CAN_VERSION;
                    s_bulkData[1] = status;
                    s_bulkLength = 2U;
                }
            }
            s_bulkStartedMs = s_timeMs;
        }
    }

    if (s_bulkLength != 0U && (uint32_t)(s_timeMs - s_bulkStartedMs) >= CAN_BULK_TIMEOUT_MS)
    {
        s_bulkLength = 0U;
    }
    if (s_bulkLength != 0U)
    {
        if (PrmCanProtocolFragment(s_bulkResponseBase, s_nodeAddress, s_bulkSequence,
            s_bulkFragmentNumber, s_bulkData, s_bulkLength, &frame) != 0U &&
            PrmCan_TransmitFrame(&frame) != 0U)
        {
            ++s_bulkFragmentNumber;
            if ((uint16_t)s_bulkFragmentNumber * 4U >= s_bulkLength)
            {
                s_bulkLength = 0U;
            }
        }
    }
}
