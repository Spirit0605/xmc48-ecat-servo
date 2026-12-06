/****************************************************************************
 * USB 字节流编解码
 * 接收：找帧头 -> 检查字数 -> 收完整帧 -> 验 CRC -> 交付请求。
 ****************************************************************************/
#include "PrmUsbProtocol.h"
#include <string.h>

static uint16_t prmUsbGet16(const uint8_t *pData)
{
    return (uint16_t)((uint16_t)pData[0] | ((uint16_t)pData[1] << 8));
}

static void prmUsbPut16(uint8_t *pData, uint16_t Value)
{
    pData[0] = (uint8_t)Value;
    pData[1] = (uint8_t)(Value >> 8);
}

void PrmUsbProtocolReset(PRM_USB_PARSER *pParser)
{
    if (pParser != NULL)
    {
        pParser->Used = 0U;
        pParser->LastByteMs = 0U;
    }
}

uint16_t PrmUsbProtocolCrc(const uint8_t *pData, uint16_t Length)
{
    uint16_t Crc = 0xFFFFU;
    uint16_t Position;
    uint8_t Bit;

    for (Position = 0U; Position < Length; ++Position)
    {
        Crc ^= pData[Position];
        for (Bit = 0U; Bit < 8U; ++Bit)
        {
            Crc = (uint16_t)((Crc >> 1) ^ ((Crc & 1U) ? 0xA001U : 0U));
        }
    }

    return Crc;
}

/* 错帧只丢一个字节，保留其余字节继续寻找重叠的 AA AA。 */
static void prmUsbDiscardByte(PRM_USB_PARSER *pParser)
{
    --pParser->Used;
    memmove(pParser->Data, pParser->Data + 1U, pParser->Used);
}

uint8_t PrmUsbProtocolFeed(PRM_USB_PARSER *pParser, uint8_t Byte,
                         uint32_t NowMs, PRM_USB_FRAME *pFrame)
{
    uint16_t Words;
    uint16_t PayloadBytes;
    uint16_t FrameBytes;

    if ((pParser == NULL) || (pFrame == NULL))
    {
        return 0U;
    }

    /*----------------------- 检查接收间隔 -----------------------*/
    if ((uint32_t)(NowMs - pParser->LastByteMs) >= PRM_USB_INTER_BYTE_MS)
    {
        pParser->Used = 0U;
    }
    pParser->LastByteMs = NowMs;

    if (pParser->Used >= PRM_USB_MAX_FRAME)
    {
        pParser->Used = 0U;
    }
    pParser->Data[pParser->Used++] = Byte;

    /*----------------------- 寻找并校验一帧 ---------------------*/
    while (pParser->Used >= 2U)
    {
        if ((pParser->Data[0] != 0xAAU) || (pParser->Data[1] != 0xAAU))
        {
            prmUsbDiscardByte(pParser);
            continue;
        }
        if (pParser->Used < PRM_USB_HEADER_BYTES)
        {
            break;
        }

        Words = prmUsbGet16(pParser->Data + 4U);
        if (Words > (PRM_USB_MAX_PAYLOAD / 2U))
        {
            prmUsbDiscardByte(pParser);
            continue;
        }

        PayloadBytes = (uint16_t)(Words * 2U);
        FrameBytes = (uint16_t)(PRM_USB_HEADER_BYTES + PayloadBytes + PRM_USB_CRC_BYTES);
        if (pParser->Used < FrameBytes)
        {
            break;
        }
        if (PrmUsbProtocolCrc(pParser->Data + 2U, (uint16_t)(FrameBytes - 4U)) !=
            prmUsbGet16(pParser->Data + FrameBytes - 2U))
        {
            prmUsbDiscardByte(pParser);
            continue;
        }

        /* CRC 已通过；Padding 是否有效由具体 Command 检查。 */
        pFrame->Axis = pParser->Data[2];
        pFrame->Module = pParser->Data[3];
        pFrame->Command = pParser->Data[6];
        pFrame->Length = PayloadBytes;
        memcpy(pFrame->Payload, pParser->Data + 7U, PayloadBytes);
        pParser->Used = (uint16_t)(pParser->Used - FrameBytes);
        memmove(pParser->Data, pParser->Data + FrameBytes, pParser->Used);
        return 1U;
    }

    return 0U;
}

uint16_t PrmUsbProtocolEncode(const PRM_USB_FRAME *pFrame,
                             uint8_t *pOutput, uint16_t Capacity)
{
    uint16_t WireLength;
    uint16_t FrameLength;

    if ((pFrame == NULL) || (pOutput == NULL) ||
        (pFrame->Length > PRM_USB_MAX_PAYLOAD))
    {
        return 0U;
    }

    WireLength = (uint16_t)(pFrame->Length + (pFrame->Length & 1U));
    FrameLength = (uint16_t)(PRM_USB_HEADER_BYTES + WireLength + PRM_USB_CRC_BYTES);
    if (Capacity < FrameLength)
    {
        return 0U;
    }

    pOutput[0] = 0xABU;
    pOutput[1] = 0xABU;
    pOutput[2] = pFrame->Axis;
    pOutput[3] = pFrame->Module;
    prmUsbPut16(pOutput + 4U, (uint16_t)(WireLength / 2U));
    pOutput[6] = pFrame->Command;
    memcpy(pOutput + 7U, pFrame->Payload, pFrame->Length);
    if (WireLength != pFrame->Length)
    {
        pOutput[7U + pFrame->Length] = 0U;
    }
    prmUsbPut16(pOutput + FrameLength - 2U,
                PrmUsbProtocolCrc(pOutput + 2U, (uint16_t)(FrameLength - 4U)));

    return FrameLength;
}
