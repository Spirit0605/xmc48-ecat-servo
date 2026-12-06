#include "PrmCanProtocol.h"
#include <string.h>

uint16_t PrmCanProtocolRead16(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
}

void PrmCanProtocolWrite16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
}

PRM_CAN_SERVICE PrmCanProtocolService(const PRM_CAN_FRAME *frame, uint8_t nodeAddress)
{
    uint32_t serviceBase;
    uint8_t destination;

    if (frame == NULL || nodeAddress == 0U || nodeAddress > 253U ||
        frame->Length != 8U || frame->Extended != 1U || frame->Id > 0x1FFFFFFFUL)
    {
        return PRM_CAN_IGNORE;
    }

    /* 只有带V3标识的扫描可以广播；广播不能读写普通参数。 */
    if (frame->Id == 0x1820FF00UL)
    {
        if (memcmp(frame->Data, "PRM\x03", 4U) == 0 &&
            frame->Data[5] == 0U && frame->Data[6] == 0U && frame->Data[7] == 0U)
        {
            return PRM_CAN_SCAN;
        }
        return PRM_CAN_IGNORE;
    }

    destination = (uint8_t)(frame->Id >> 8);
    if ((frame->Id & 0xFFU) != 0U || destination != nodeAddress)
    {
        return PRM_CAN_IGNORE;
    }

    serviceBase = frame->Id & 0x1FFF0000UL;
    switch (serviceBase)
    {
    case PRM_CAN_PARAMETER_REQUEST:
        return PRM_CAN_PARAMETER;
    case PRM_CAN_INFO_REQUEST:
        return PRM_CAN_INFO;
    case PRM_CAN_MONITOR_REQUEST:
        return PRM_CAN_MONITOR;
    default:
        return PRM_CAN_IGNORE;
    }
}

void PrmCanProtocolReply(const PRM_CAN_FRAME *request, uint8_t nodeAddress,
    uint8_t status, uint8_t type, const uint8_t *value, uint8_t length,
    PRM_CAN_FRAME *reply)
{
    memset(reply, 0, sizeof(*reply));
    reply->Id = PRM_CAN_PARAMETER_RESPONSE | nodeAddress;
    reply->Length = 8U;
    reply->Extended = 1U;
    memcpy(reply->Data, request->Data, 3U);
    reply->Data[3] = (uint8_t)(status << 4);

    /* 错误响应只保留编号、偏移和错误码，不携带旧数据。 */
    if (status == 0U)
    {
        reply->Data[3] |= type;
        if (value != NULL && length <= 4U)
        {
            memcpy(reply->Data + 4U, value, length);
        }
    }
}

uint8_t PrmCanProtocolFragment(uint32_t serviceBase, uint8_t nodeAddress,
    uint8_t sequence, uint8_t fragmentNumber, const uint8_t *data,
    uint16_t totalLength, PRM_CAN_FRAME *frame)
{
    uint16_t offset = (uint16_t)fragmentNumber * 4U;
    uint16_t fragmentLength;

    if (data == NULL || frame == NULL || totalLength == 0U ||
        totalLength > PRM_CAN_INFO_MAX || offset >= totalLength)
    {
        return 0U;
    }

    fragmentLength = (uint16_t)(totalLength - offset);
    if (fragmentLength > 4U)
    {
        fragmentLength = 4U;
    }

    memset(frame, 0, sizeof(*frame));
    frame->Id = serviceBase | nodeAddress;
    frame->Length = 8U;
    frame->Extended = 1U;
    frame->Data[0] = sequence;
    frame->Data[1] = fragmentNumber;
    PrmCanProtocolWrite16(frame->Data + 2U, totalLength);
    memcpy(frame->Data + 4U, data + offset, fragmentLength);
    return 1U;
}
