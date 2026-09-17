#include "h03_user\rc_can_protocol.h"
#include "h03_user\rc_can_ctrl.h"
#include "h03_user\rc_can_xmc.h"
#include "h02_app\f_funcCode.h"
#include "h02_app\f_funcCode_generated.h"
#include "h02_app\Motor_ctrlInit.h"
#include "DAVE.h"

#include <string.h>

volatile uint16_t g_rc_can_node_address = RC_CAN_NODE_ADDRESS_MIN;

#define RC_CAN_SLOT_MARKER    0xC3u
#define RC_CAN_SLOT_FIRST     0x812u
#define RC_CAN_SLOT_LAST      0xFF2u

typedef struct
{
    FC_ID id;
    uint16_t offset; /* EEPROM byte offset; each saved value occupies eight bytes. */
} RC_CAN_CONFIG_ENTRY_T;

/* QXZ-030079 flash写入 */
static const RC_CAN_CONFIG_ENTRY_T s_config_entries[] =
{
    /* A2 configuration */
    { FC_ID_A2_00, 0x812u }, /* 设备控制权 */
    { FC_ID_A2_01, 0x81Au }, /* CAN 节点地址 */
    { FC_ID_A2_02, 0x822u }, /* CAN 控制超时时间 */
    { FC_ID_A2_05, 0x82Au }, /* CAN 状态反馈周期 */
    { FC_ID_A2_06, 0x832u }, /* EtherCAT 同步模式 */
    /* E2 configuration */
    { FC_ID_E2_0A, 0x83Au }, /* 零点偏移 */
    { FC_ID_E2_0B, 0x842u }, /* 位置控制模式 */
    { FC_ID_E2_0C, 0x84Au }, /* 相序方向 */
    { FC_ID_E2_0E, 0x852u }, /* 过压阈值 */
    { FC_ID_E2_0F, 0x85Au }, /* 欠压阈值 */
    { FC_ID_E2_11, 0x862u }, /* 故障重试上限 */
    /* E6 configuration */
    { FC_ID_E6_03, 0x86Au }, /* 快速停机选项代码 */
    { FC_ID_E6_04, 0x872u }, /* 停机选项代码 */
    { FC_ID_E6_05, 0x87Au }, /* 禁止运行选项代码 */
    { FC_ID_E6_06, 0x882u }, /* 暂停选项代码 */
    { FC_ID_E6_07, 0x88Au }, /* 故障反应选项代码 */
    { FC_ID_E6_08, 0x892u }, /* 运行模式 */
    { FC_ID_E6_0D, 0x89Au }, /* 跟随误差窗口 */
    { FC_ID_E6_0E, 0x8A2u }, /* 跟随误差超时时间 */
    { FC_ID_E6_0F, 0x8AAu }, /* 位置窗口 */
    { FC_ID_E6_10, 0x8B2u }, /* 位置窗口时间 */
    { FC_ID_E6_13, 0x8BAu }, /* 最大转矩 */
    { FC_ID_E6_16, 0x8C2u }, /* 软件位置下限 */
    { FC_ID_E6_17, 0x8CAu }, /* 软件位置上限 */
    { FC_ID_E6_19, 0x8D2u }, /* 原点偏置 */
    { FC_ID_E6_1A, 0x8DAu }, /* 方向极性 */
    { FC_ID_E6_1B, 0x8E2u }, /* 最大轮廓速度 */
    { FC_ID_E6_1C, 0x8EAu }, /* 最大电机速度 */
    { FC_ID_E6_1D, 0x8F2u }, /* 轮廓速度 */
    { FC_ID_E6_1E, 0x8FAu }, /* 轮廓加速度 */
    { FC_ID_E6_1F, 0x902u }, /* 轮廓减速度 */
    { FC_ID_E6_20, 0x90Au }, /* 快速停机减速度 */
    { FC_ID_E6_21, 0x912u }, /* 回零方式 */
    { FC_ID_E6_22, 0x91Au }, /* 寻找开关速度 */
    { FC_ID_E6_23, 0x922u }, /* 寻找零点速度 */
    { FC_ID_E6_24, 0x92Au }, /* 回零加速度 */
    { FC_ID_E6_26, 0x932u }, /* 插补周期值 */
    { FC_ID_E6_27, 0x93Au }, /* 插补周期指数 */
    /* T0 configuration */
    { FC_ID_T0_05, 0x942u }, /* 点动目标速度 */
    { FC_ID_T0_06, 0x94Au }, /* 点动上升时间 */
    { FC_ID_T0_07, 0x952u }, /* 点动下降时间 */
    { FC_ID_T0_08, 0x95Au }, /* 点动最大速度 */
    { FC_ID_T0_09, 0x962u }, /* 点到点运行速度 */
    { FC_ID_T0_0A, 0x96Au }, /* 点到点加速时间 */
    { FC_ID_T0_0B, 0x972u }, /* 点到点减速时间 */
    { FC_ID_T0_0C, 0x97Au }, /* 到位等待时间 */
    { FC_ID_T0_0F, 0x982u }, /* 循环次数 */
    { FC_ID_T0_10, 0x98Au }, /* 点到点任务类型 */
    { FC_ID_T0_11, 0x992u }, /* 到位位置窗口 */
    { FC_ID_T0_12, 0x99Au }, /* 到位稳定时间 */
    { FC_ID_T0_13, 0x9A2u }  /* 到位/零速速度窗口 */
};

typedef struct
{
    uint16_t code;
    uint8_t type;
    uint8_t marker;
    uint32_t raw_data;
} RC_CAN_CONFIG_SLOT_T;

typedef char RC_CAN_ConfigSlotSizeCheck[(sizeof(RC_CAN_CONFIG_SLOT_T) == 8u) ? 1 : -1];

static uint8_t RC_CAN_SlotOffset(FC_ID id, uint16_t *offset)
{
    uint32_t i;

    for (i = 0u; i < (sizeof(s_config_entries) / sizeof(s_config_entries[0])); ++i)
    {
        if (s_config_entries[i].id == id)
        {
            uint16_t slot_offset = s_config_entries[i].offset;
            if ((slot_offset < RC_CAN_SLOT_FIRST) ||
                (slot_offset > RC_CAN_SLOT_LAST) ||
                (((slot_offset - RC_CAN_SLOT_FIRST) & 7u) != 0u))
            {
                return 0u;
            }
            *offset = slot_offset;
            return 1u;
        }
    }
    return 0u;
}

void RC_CAN_ConfigLoad(void)
{
    RC_CAN_CONFIG_SLOT_T slot;
    const FC_ITEM *item;
    uint16_t offset;
    uint32_t i;
    FC_ID id;

    /* The EEPROM driver checks the entire Flash block with CRC32 on startup. */
    for (i = 0u; i < (sizeof(s_config_entries) / sizeof(s_config_entries[0])); ++i)
    {
        id = s_config_entries[i].id;
        item = Fc_GetItem(id);
        if ((item == 0) || (RC_CAN_SlotOffset(id, &offset) == 0u))
        {
            continue;
        }
        E_EEPROM_XMC4_ReadArray(offset, (uint8_t *)&slot, (uint16_t)sizeof(slot));
        if ((slot.marker == RC_CAN_SLOT_MARKER) &&
            (slot.code == (uint16_t)((item->group << 8) | item->grade)))
        {
            (void)Fc_RestoreRaw(id, slot.type, slot.raw_data);
        }
    }
}

static uint8_t RC_CAN_ConfigSave(FC_ID id, const FC_ITEM *item, uint32_t raw_data)
{
    RC_CAN_CONFIG_SLOT_T slot;
    RC_CAN_CONFIG_SLOT_T previous;
    uint16_t offset;

    if (RC_CAN_SlotOffset(id, &offset) == 0u)
    {
        return 0u;
    }
    E_EEPROM_XMC4_ReadArray(offset, (uint8_t *)&previous,
                             (uint16_t)sizeof(previous));
    slot.code = (uint16_t)((item->group << 8) | item->grade);
    slot.type = (uint8_t)item->type;
    slot.marker = RC_CAN_SLOT_MARKER;
    slot.raw_data = raw_data;

    if (!E_EEPROM_XMC4_WriteArray(offset, (const uint8_t *)&slot,
                                   (uint16_t)sizeof(slot)))
    {
        return 1u; /* Unchanged: avoid Flash wear. */
    }
    if (E_EEPROM_XMC4_UpdateFlashContents() != E_EEPROM_XMC4_STATUS_OK)
    {
        (void)E_EEPROM_XMC4_WriteArray(offset, (const uint8_t *)&previous,
                                        (uint16_t)sizeof(previous));
        return 0u;
    }
    return 1u;
}

static uint32_t RC_CAN_ReadU32LE(const uint8_t *data)
{
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) |
           ((uint32_t)data[3] << 24);
}

static void RC_CAN_WriteU32LE(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
    data[2] = (uint8_t)(value >> 16);
    data[3] = (uint8_t)(value >> 24);
}

static void RC_CAN_ClearMessage(RC_CAN_MSG_T *message)
{
    message->can_id = 0u;
    message->can_data_length = 0u;
    memset(message->data.can_data_byte, 0, sizeof(message->data.can_data_byte));
}

static void RC_CAN_BuildParameterResponse(RC_CAN_MSG_T *message,
                                          uint8_t group,
                                          uint8_t grade,
                                          uint8_t status,
                                          const FC_ACCESS_RESULT *value)
{
    RC_CAN_RESPONSE_RESULT_U result;
    uint8_t *data;

    RC_CAN_ClearMessage(message);
    message->can_id = RC_CAN_ID_FB_PARA((uint8_t)g_rc_can_node_address);
    message->can_data_length = RC_CAN_DLC;
    data = message->data.can_data_byte;

    result.all = 0u;
    result.bit.status = status;
    if (value != 0)
    {
        result.bit.datatype = value->datatype;
    }

    data[0] = group;
    data[1] = grade;
    data[2] = 0u;
    data[3] = result.all;
    RC_CAN_WriteU32LE(&data[4], (value != 0) ? value->rawData : 0u);
}

void RC_CAN_BuildBusyResponse(const RC_CAN_MSG_T *request,
                              RC_CAN_MSG_T *response)
{
    RC_CAN_BuildParameterResponse(response, request->data.can_data_byte[0],
        request->data.can_data_byte[1], RC_CAN_PARA_STATUS_BUSY, 0);
}

static int16_t RC_CAN_AccessParameter(const uint8_t *data,
                                     RC_CAN_REQUEST_CONTROL_U control,
                                     FC_ACCESS_RESULT *value)
{
    const FC_ITEM *item;
    FC_ACCESS_RESULT previous;
    FC_ID id;
    uint16_t offset;
    int16_t result;
    uint32_t raw_data = RC_CAN_ReadU32LE(&data[4]);

    if (control.bit.saveToEeprom == 0u)
    {
        return Fc_Access(data[0], data[1], control.bit.datatype,
                         control.bit.RW, raw_data, value);
    }
    if ((control.bit.RW == RC_CAN_PARA_READ) ||
        (Fc_FindId(data[0], data[1], &id) != FC_OK))
    {
        return FC_ERR_OPERATION;
    }
    item = Fc_GetItem(id);
    if ((item == 0) || (RC_CAN_SlotOffset(id, &offset) == 0u))
    {
        return FC_ERR_OPERATION;
    }
    if ((Motor0_stcRunPar.u8Status != MOTOR_STOP) ||
        (Motor0_stcRunPar.u8ControlDoingFlag != 0u))
    {
        return FC_ERR_STATE;
    }
    result = Fc_Access(data[0], data[1], FC_TYPE_NONE,
                       FC_ACCESS_READ, 0u, &previous);
    if (result != FC_OK)
    {
        return result;
    }

    result = Fc_Access(data[0], data[1], control.bit.datatype,
                       control.bit.RW, raw_data, value);
    if ((result == FC_OK) && (RC_CAN_ConfigSave(id, item, value->rawData) == 0u))
    {
        (void)Fc_Access(data[0], data[1], previous.datatype,
                        FC_ACCESS_WRITE, previous.rawData, value);
        return FC_ERR_SAVE;
    }
    return result;
}

/**
 * @brief 处理一帧参数读写请求并生成应答。
 *
 * 对成功的 T0-03 写入额外发送心跳事件通知，使相同数值的重复写入也能
 * 刷新试运行通信租期；通用功能码读写模块不承担此协议事件语义。
 */
static RC_CAN_RESULT_E RC_CAN_ProcessParameter(const RC_CAN_MSG_T *request,
                                                RC_CAN_MSG_T *response)
{
    const uint8_t *data = request->data.can_data_byte;
    RC_CAN_REQUEST_CONTROL_U control;
    FC_ACCESS_RESULT value;
    int16_t parameter_result;
    uint8_t status;

    control.all = data[3];
    value.datatype = FC_TYPE_NONE;
    value.rawData = 0u;

    if ((data[2] != 0u) || (control.bit.reserved != 0u) ||
        (control.bit.RW > RC_CAN_PARA_RESET))
    {
        RC_CAN_BuildParameterResponse(response, data[0], data[1],
            RC_CAN_PARA_STATUS_INVALID_OPERATION, 0);
        return RC_CAN_REPLY_READY;
    }

    parameter_result = RC_CAN_AccessParameter(data, control, &value);

    /*
     * T0-03 是写入事件心跳。通知放在 CAN 协议层，不侵入通用功能码模块；
     * 即使上位机重复写入相同数值，也会刷新试运行通信租期。
     */
    if ((parameter_result == FC_OK) &&
        (control.bit.RW == RC_CAN_PARA_WRITE) &&
        (data[0] == (uint8_t)FC_GROUP_T0) &&
        (data[1] == 3U))
    {
        RC_CAN_NotifyHeartbeatWrite();
    }

    /* A2-04 是事件型续租参数；重复写入相同数值同样刷新反馈租期。 */
    if ((parameter_result == FC_OK) &&
        (control.bit.RW == RC_CAN_PARA_WRITE) &&
        (data[0] == (uint8_t)FC_GROUP_A2) &&
        (data[1] == 4U))
    {
        RC_CAN_XMC_RenewFeedbackLease();
    }

    status = (uint8_t)parameter_result;
    if (parameter_result != FC_OK)
    {
        (void)Fc_Access(data[0], data[1], FC_TYPE_NONE,
                        FC_ACCESS_READ, 0U, &value);
    }
    RC_CAN_BuildParameterResponse(response, data[0], data[1], status, &value);
    return RC_CAN_REPLY_READY;
}

static RC_CAN_RESULT_E RC_CAN_ProcessScan(RC_CAN_MSG_T *response)
{
    FC_ACCESS_RESULT value;
    int16_t result;

    result = Fc_Access(2U, 1U, FC_TYPE_NONE,
                       FC_ACCESS_READ, 0U, &value);
    if (result != FC_OK)
    {
        return RC_CAN_IGNORED;
    }
    RC_CAN_XMC_RenewFeedbackLease();
    RC_CAN_BuildParameterResponse(response, 2u, 1u,
                                  RC_CAN_PARA_STATUS_OK, &value);
    return RC_CAN_REPLY_READY;
}

void RC_CAN_ProtocolInit(uint16_t node_address)
{
    if ((node_address >= RC_CAN_NODE_ADDRESS_MIN) &&
        (node_address <= RC_CAN_NODE_ADDRESS_MAX))
    {
        g_rc_can_node_address = node_address;
    }
}

RC_CAN_RESULT_E RC_CAN_Process(const RC_CAN_MSG_T *request,
                               RC_CAN_MSG_T *response)
{
    if ((request == 0) || (response == 0))
    {
        return RC_CAN_IGNORED;
    }

    if (request->can_data_length != RC_CAN_DLC)
    {
        return RC_CAN_IGNORED;
    }

    if (request->can_id ==
        RC_CAN_ID_RC_PARA((uint8_t)g_rc_can_node_address))
    {
        return RC_CAN_ProcessParameter(request, response);
    }

    if (request->can_id ==
        RC_CAN_ID_RC_PARA(RC_CAN_BROADCAST_ADDRESS))
    {
        return RC_CAN_ProcessScan(response);
    }

    return RC_CAN_IGNORED;
}
