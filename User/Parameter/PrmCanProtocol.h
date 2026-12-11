/* CAN Prm V3线上格式；本层不访问CAN寄存器，也不执行参数业务。 */
#ifndef PRM_CAN_PROTOCOL_H
#define PRM_CAN_PROTOCOL_H

#include <stdint.h>

#define PRM_CAN_VERSION             3U
#define PRM_CAN_INFO_MAX          257U
#define PRM_CAN_PARAMETER_REQUEST  0x18200000UL
#define PRM_CAN_PARAMETER_RESPONSE 0x18210000UL
#define PRM_CAN_INFO_REQUEST       0x18220000UL
#define PRM_CAN_INFO_RESPONSE      0x18230000UL
#define PRM_CAN_MONITOR_REQUEST    0x18240000UL
#define PRM_CAN_MONITOR_RESPONSE   0x1C250000UL

/* 状态码与USB公共参数服务保持同义。 */
typedef enum
{
    PRM_CAN_OK = 0,
    PRM_CAN_INVALID_PARAMETER = 1,
    PRM_CAN_INVALID_FORMAT = 2,
    PRM_CAN_TYPE_MISMATCH = 3,
    PRM_CAN_OUT_OF_RANGE = 4,
    PRM_CAN_READ_ONLY = 5,
    PRM_CAN_CONDITION_NOT_MET = 6,
    PRM_CAN_SAVE_FAILED = 7,
    PRM_CAN_UNSUPPORTED = 8,
    PRM_CAN_BUSY = 9,
    PRM_CAN_INTERNAL_ERROR = 10
} PRM_CAN_STATUS;

typedef enum
{
    PRM_CAN_TYPE_NONE = 0,
    PRM_CAN_TYPE_U16 = 1,
    PRM_CAN_TYPE_S16 = 2,
    PRM_CAN_TYPE_U32 = 3,
    PRM_CAN_TYPE_S32 = 4,
    PRM_CAN_TYPE_U8 = 6,
    PRM_CAN_TYPE_S8 = 7,
    PRM_CAN_TYPE_STRING = 8
} PRM_CAN_DATA_TYPE;

/* 接收驱动填写Length/Extended，协议层只接受扩展数据帧DLC=8。 */
typedef struct
{
    uint32_t Id;
    uint8_t Data[8];
    uint8_t Length;
    uint8_t Extended;
} PRM_CAN_FRAME;

typedef enum
{
    PRM_CAN_IGNORE = 0,
    PRM_CAN_PARAMETER,
    PRM_CAN_INFO,
    PRM_CAN_MONITOR,
    PRM_CAN_SCAN
} PRM_CAN_SERVICE;

PRM_CAN_SERVICE PrmCanProtocolService(const PRM_CAN_FRAME *frame, uint8_t nodeAddress);
uint16_t PrmCanProtocolRead16(const uint8_t *data);
void PrmCanProtocolWrite16(uint8_t *data, uint16_t value);

/* 构造参数应答；成功返回实际读回值，失败数据区清零。 */
void PrmCanProtocolReply(const PRM_CAN_FRAME *request, uint8_t nodeAddress,
    uint8_t status, uint8_t type, const uint8_t *value, uint8_t length,
    PRM_CAN_FRAME *reply);

/* fragmentNumber从0开始；无此分片时返回0，末片不足4字节自动补零。 */
uint8_t PrmCanProtocolFragment(uint32_t serviceBase, uint8_t nodeAddress,
    uint8_t sequence, uint8_t fragmentNumber, const uint8_t *data,
    uint16_t totalLength, PRM_CAN_FRAME *frame);

#endif /* PRM_CAN_PROTOCOL_H */
