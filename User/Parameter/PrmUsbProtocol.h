/****************************************************************************
 * USB 报文的打包和解析：7 字节报文头、数据区、CRC16/MODBUS 校验。
 * 数据区不足偶数字节时补一个字节；报文头中的长度按 2 字节为单位填写。
 * 本模块只处理报文字节，参数读写由 PrmUsb.c 处理。
 ****************************************************************************/
#ifndef PRM_USB_PROTOCOL_H
#define PRM_USB_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#define PRM_USB_HEADER_BYTES          7U
#define PRM_USB_CRC_BYTES             2U
#define PRM_USB_MAX_PAYLOAD         256U
#define PRM_USB_MAX_FRAME           265U
#define PRM_USB_INTER_BYTE_MS       100U
#define PRM_USB_COMMAND_INFO       0x01U
#define PRM_USB_COMMAND_READ       0x10U
#define PRM_USB_COMMAND_WRITE      0x11U
#define PRM_USB_COMMAND_MONITOR    0x20U
#define PRM_USB_CAPABILITY_MONITOR 0x0010U /* 固定72字节模组监控V1。 */
#define PRM_USB_CAPABILITIES       0x0003U /* 基础能力：bit0 读取，bit1 写 RAM。 */
#define PRM_USB_CAPABILITY_SAVE    0x0008U /* 存储后端就绪时，由 INFO 动态加入 bit3。 */
#define PRM_USB_MAX_VALUE_BYTES      249U
#define PRM_USB_MODULE             0x01U

typedef enum
{
    PRM_USB_OK             = 0,
    PRM_USB_INVALID_PARAM  = 1,
    PRM_USB_INVALID_LENGTH = 2,
    PRM_USB_TYPE_MISMATCH  = 3,
    PRM_USB_OUT_OF_RANGE    = 4,
    PRM_USB_READ_ONLY       = 5,
    PRM_USB_CONDITION       = 6,
    PRM_USB_SAVE_FAILED     = 7,
    PRM_USB_UNSUPPORTED    = 8,
    PRM_USB_BUSY           = 9,
    PRM_USB_INTERNAL_ERROR = 10
} PRM_USB_STATUS;

/* USB 报文中使用的数据类型编号。编号 5 留给 F32，当前不支持浮点参数读写。 */
typedef enum
{
    PRM_USB_TYPE_U16    = 1,
    PRM_USB_TYPE_S16    = 2,
    PRM_USB_TYPE_U32    = 3,
    PRM_USB_TYPE_S32    = 4,
    PRM_USB_TYPE_U8     = 6,
    PRM_USB_TYPE_S8     = 7,
    PRM_USB_TYPE_STRING = 8
} PRM_USB_DATA_TYPE;

typedef struct
{
    uint8_t  Axis;
    uint8_t  Module;
    uint8_t  Command;
    uint16_t Length;
    uint8_t  Payload[PRM_USB_MAX_PAYLOAD];
} PRM_USB_FRAME;

typedef struct
{
    uint8_t  Data[PRM_USB_MAX_FRAME];
    uint16_t Used;
    uint32_t LastByteMs;
} PRM_USB_PARSER;

void PrmUsbProtocolReset(PRM_USB_PARSER *pParser);
uint16_t PrmUsbProtocolCrc(const uint8_t *pData, uint16_t Length);

/* 接收请求头 AA AA。Length 是线上字节数，可能包含末尾 Padding。
 * 返回 1 表示得到完整且 CRC 正确的请求，否则继续收字节。
 * 时间由外层提供；无等待、无中断操作，允许 32 位毫秒计数回绕。
 */
uint8_t PrmUsbProtocolFeed(PRM_USB_PARSER *pParser, uint8_t Byte,
                         uint32_t NowMs, PRM_USB_FRAME *pFrame);

/* 构造响应头 AB AB。调用前 Length 是业务字节数，不包含 Padding。
 * 容量不足或输入无效返回 0，输出不会包含被截断的成功帧。
 */
uint16_t PrmUsbProtocolEncode(const PRM_USB_FRAME *pFrame,
                             uint8_t *pOutput, uint16_t Capacity);

#endif /* PRM_USB_PROTOCOL_H */
