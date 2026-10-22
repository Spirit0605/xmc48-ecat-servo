#ifndef USB_DEBUG_PROTOCOL_H
#define USB_DEBUG_PROTOCOL_H

#include <stdint.h>

#define USB_DEBUG_VERSION       1U
#define USB_DEBUG_MAX_PAYLOAD   48U
#define USB_DEBUG_MAX_FRAME     (USB_DEBUG_MAX_PAYLOAD + 10U)
#define USB_DEBUG_RX_TIMEOUT_MS 100U

typedef struct
{
    uint8_t command;
    uint16_t sequence;
    uint16_t length;
    uint8_t payload[USB_DEBUG_MAX_PAYLOAD];
} USB_DEBUG_FRAME_T;

typedef struct
{
    uint8_t data[USB_DEBUG_MAX_FRAME];
    uint16_t used;
    uint32_t last_byte_ms;
} USB_DEBUG_PARSER_T;

uint16_t USB_Debug_Crc16(const uint8_t *data, uint16_t length);
uint16_t USB_Debug_Encode(const USB_DEBUG_FRAME_T *frame, uint8_t *output);
void USB_Debug_ParserReset(USB_DEBUG_PARSER_T *parser);
/* Returns 1 only after a complete, CRC-checked version-1 frame. */
uint8_t USB_Debug_Feed(USB_DEBUG_PARSER_T *parser, uint8_t byte,
                       uint32_t now_ms, USB_DEBUG_FRAME_T *frame);

#endif
