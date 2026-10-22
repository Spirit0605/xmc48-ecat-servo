#include "h03_user/usb_debug_protocol.h"
#include <string.h>

static uint16_t ReadU16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

uint16_t USB_Debug_Crc16(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFFU;
    uint16_t i;
    uint8_t bit;
    for (i = 0U; i < length; ++i)
    {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; ++bit)
            crc = (crc & 1U) ? (uint16_t)((crc >> 1) ^ 0xA001U) :
                               (uint16_t)(crc >> 1);
    }
    return crc;
}

uint16_t USB_Debug_Encode(const USB_DEBUG_FRAME_T *frame, uint8_t *output)
{
    uint16_t crc;
    if (frame->length > USB_DEBUG_MAX_PAYLOAD) return 0U;
    output[0] = 0xAAU;
    output[1] = 0x55U;
    output[2] = USB_DEBUG_VERSION;
    output[3] = frame->command;
    output[4] = (uint8_t)frame->sequence;
    output[5] = (uint8_t)(frame->sequence >> 8);
    output[6] = (uint8_t)frame->length;
    output[7] = (uint8_t)(frame->length >> 8);
    memcpy(&output[8], frame->payload, frame->length);
    crc = USB_Debug_Crc16(&output[2], (uint16_t)(frame->length + 6U));
    output[8U + frame->length] = (uint8_t)crc;
    output[9U + frame->length] = (uint8_t)(crc >> 8);
    return (uint16_t)(frame->length + 10U);
}

void USB_Debug_ParserReset(USB_DEBUG_PARSER_T *parser)
{
    parser->used = 0U;
    parser->last_byte_ms = 0U;
}

static void DiscardByte(USB_DEBUG_PARSER_T *parser)
{
    --parser->used;
    memmove(parser->data, &parser->data[1], parser->used);
}

uint8_t USB_Debug_Feed(USB_DEBUG_PARSER_T *parser, uint8_t byte,
                       uint32_t now_ms, USB_DEBUG_FRAME_T *frame)
{
    uint16_t length;
    uint16_t total;
    if ((uint32_t)(now_ms - parser->last_byte_ms) >= USB_DEBUG_RX_TIMEOUT_MS)
        parser->used = 0U;
    parser->last_byte_ms = now_ms;
    if (parser->used == USB_DEBUG_MAX_FRAME) DiscardByte(parser);
    parser->data[parser->used++] = byte;
    while (parser->used >= 2U)
    {
        if ((parser->data[0] != 0xAAU) || (parser->data[1] != 0x55U))
        {
            DiscardByte(parser);
            continue;
        }
        if (parser->used < 8U) return 0U;
        length = ReadU16(&parser->data[6]);
        if ((parser->data[2] != USB_DEBUG_VERSION) ||
            (length > USB_DEBUG_MAX_PAYLOAD))
        {
            DiscardByte(parser);
            continue;
        }
        total = (uint16_t)(length + 10U);
        if (parser->used < total) return 0U;
        if (USB_Debug_Crc16(&parser->data[2], (uint16_t)(length + 6U)) !=
            ReadU16(&parser->data[8U + length]))
        {
            DiscardByte(parser);
            continue;
        }
        frame->command = parser->data[3];
        frame->sequence = ReadU16(&parser->data[4]);
        frame->length = length;
        memcpy(frame->payload, &parser->data[8], length);
        parser->used = (uint16_t)(parser->used - total);
        memmove(parser->data, &parser->data[total], parser->used);
        return 1U;
    }
    return 0U;
}
