#ifndef RC_CAN_PROTOCOL_H
#define RC_CAN_PROTOCOL_H

#include <stdint.h>
#include "define.h"
#include "h02_app\f_funcCode.h"

/** @brief RC_Para 请求帧固定部分，目标地址填入 Bit[15:8]。 */
#define RC_CAN_ID_RC_PARA_BASE        0x18200000UL
/** @brief FB_Para 应答帧固定部分，从机地址填入 Bit[7:0]。 */
#define RC_CAN_ID_FB_PARA_BASE        0x18210000UL
/** @brief Live Watch 周期反馈固定部分，从机地址填入 Bit[7:0]。 */
#define RC_CAN_ID_FB_LIVE_WATCH_BASE  0x18230000UL
/** @brief 生成指定 8 位从机地址的 RC_Para 请求扩展帧 ID。 */
#define RC_CAN_ID_RC_PARA(address_) \
    (RC_CAN_ID_RC_PARA_BASE | ((uint32_t)((uint8_t)(address_)) << 8))
/** @brief 生成指定 8 位从机地址的 FB_Para 应答扩展帧 ID。 */
#define RC_CAN_ID_FB_PARA(address_) \
    (RC_CAN_ID_FB_PARA_BASE | (uint32_t)((uint8_t)(address_)))
/** @brief 生成指定从机地址的 Live Watch 周期反馈 ID。 */
#define RC_CAN_ID_FB_LIVE_WATCH(address_) \
    (RC_CAN_ID_FB_LIVE_WATCH_BASE | (uint32_t)((uint8_t)(address_)))

#define RC_CAN_BROADCAST_ADDRESS      0xFFu
#define RC_CAN_DLC                    8u
#define RC_CAN_LIVE_WATCH_TIMEOUT_MS  1000u
/** @brief Live Watch 启动/续租命令参数位置（数据库 M0 组 grade 5）。 */
#define RC_CAN_LIVE_WATCH_REQUEST_GROUP  FC_GROUP_M0
#define RC_CAN_LIVE_WATCH_REQUEST_GRADE  5U
#define RC_CAN_NODE_ADDRESS_MIN       0x01u
#define RC_CAN_NODE_ADDRESS_MAX       0xFDu

/** @brief RC_Para/FB_Para 协议数据类型编码。 */
typedef enum
{
    RC_CAN_PARA_TYPE_NONE = FC_TYPE_NONE,
    RC_CAN_PARA_TYPE_U16  = FC_TYPE_U16,
    RC_CAN_PARA_TYPE_S16  = FC_TYPE_S16,
    RC_CAN_PARA_TYPE_U32  = FC_TYPE_U32,
    RC_CAN_PARA_TYPE_S32  = FC_TYPE_S32,
    RC_CAN_PARA_TYPE_F32  = FC_TYPE_F32
} RC_CAN_PARA_TYPE_E;

/** @brief RC_Para 的读写操作编码。 */
typedef enum
{
    RC_CAN_PARA_READ  = FC_ACCESS_READ,
    RC_CAN_PARA_WRITE = FC_ACCESS_WRITE,
    RC_CAN_PARA_RESET = FC_ACCESS_RESET
} RC_CAN_PARA_RW_E;

/** @brief FB_Para 的执行状态编码。 */
typedef enum
{
    RC_CAN_PARA_STATUS_OK                = FC_OK,
    RC_CAN_PARA_STATUS_INVALID_PARAMETER = FC_ERR_NOT_FOUND,
    RC_CAN_PARA_STATUS_INVALID_OPERATION = FC_ERR_OPERATION,
    RC_CAN_PARA_STATUS_TYPE_MISMATCH     = FC_ERR_TYPE,
    RC_CAN_PARA_STATUS_OUT_OF_RANGE      = FC_ERR_RANGE,
    RC_CAN_PARA_STATUS_READ_ONLY         = FC_ERR_READ_ONLY,
    RC_CAN_PARA_STATUS_STOP_REQUIRED     = FC_ERR_STATE,
    RC_CAN_PARA_STATUS_SAVE_FAILED       = FC_ERR_SAVE,
    RC_CAN_PARA_STATUS_INVALID_OPERATION_ALT = 8u,
    RC_CAN_PARA_STATUS_BUSY              = FC_ERR_BUSY,
    RC_CAN_PARA_STATUS_INTERNAL_ERROR    = FC_ERR_INTERNAL
} RC_CAN_PARA_STATUS_E;

typedef enum
{
    RC_CAN_IGNORED = 0,
    RC_CAN_ACCEPTED,
    RC_CAN_REPLY_READY
} RC_CAN_RESULT_E;

/** @brief RC_Para Byte 3 位域。 */
typedef union
{
    uint8_t all;
    struct
    {
        uint8_t datatype       : 4;
        uint8_t RW             : 2;
        uint8_t saveToEeprom   : 1;
        uint8_t reserved       : 1;
    } bit;
} RC_CAN_REQUEST_CONTROL_U;

/** @brief FB_Para Byte 3 位域。 */
typedef union
{
    uint8_t all;
    struct
    {
        uint8_t datatype : 4;
        uint8_t status   : 4;
    } bit;
} RC_CAN_RESPONSE_RESULT_U;

typedef union
{
    uint8_t  can_data_byte[8];
    uint16_t can_data_word[4];
    uint32_t can_data[2];
    uint64_t can_data_long;
} RC_CAN_DATA_U;

typedef struct
{
    uint32_t can_id;          /* 11 位标准 ID 或 29 位扩展 ID。 */
    uint8_t  can_data_length; /* DLC，范围 0~8 */
    RC_CAN_DATA_U data;
} RC_CAN_MSG_T;


void RC_CAN_ProtocolInit(uint16_t node_address);

/*
 * 输入一帧接收报文。
 * 返回 RC_CAN_REPLY_READY 时，tx_message 中有一帧待发送数据。
 */
RC_CAN_RESULT_E RC_CAN_Process(const RC_CAN_MSG_T *rx_message,
                               RC_CAN_MSG_T *tx_message);

/**
 * @brief 执行 Live Watch 的 1 ms 周期处理。
 * @param[out] tx_message 本周期需要发送的固定监控参数帧。
 * @return RC_CAN_REPLY_READY 表示有一帧待发送，否则表示当前未启用或已超时。
 */
RC_CAN_RESULT_E RC_CAN_LiveWatch1ms(RC_CAN_MSG_T *tx_message);

extern volatile uint16_t g_rc_can_node_address;

/** @brief Live Watch 启动/续租命令寄存器：写入 1 时在参数处理中立即触发并清 0，读取通常为 0。 */
extern volatile uint16_t g_rc_can_live_watch_command;
/** @brief Live Watch 当前运行状态：0=停止，1=运行中。 */
extern volatile uint16_t g_rc_can_live_watch_active;
/** @brief Live Watch 剩余租期，单位 ms。 */
extern volatile uint16_t g_rc_can_live_watch_timeout_ms;
/** @brief Live Watch 自协议初始化以来已成功触发的启动/续租请求累计次数。 */
extern volatile uint32_t g_rc_can_live_watch_request_count;

#endif /* RC_CAN_PROTOCOL_H */
