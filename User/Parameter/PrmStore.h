/*
 * 普通参数的掉电保存。只使用 EEPROM 逻辑地址 0x0900..0x0CFF，
 * 不覆盖 SII、角度偏移、机械零点或扭矩传感器校准数据。
 */
#ifndef PRM_STORE_H
#define PRM_STORE_H

#include "PrmAccess.h"

#define PRM_STORE_BASE_OFFSET  0x0900U
#define PRM_STORE_SLOT_BYTES   512U
#define PRM_STORE_SLOT_COUNT   2U

/* 0x5009：低四位为状态，bit4 有有效记录，bit5 启动使用备用记录，
 * 高八位为错误原因。它与 USB 回复中的 Status 不是同一组编号。 */
#define PRM_STORE_STATE_MASK       0x000FU
#define PRM_STORE_HAS_RECORD       0x0010U
#define PRM_STORE_RECOVERED_RECORD 0x0020U
#define PRM_STORE_ERROR_SHIFT      8U

/* 0x500A：低位为命令，高十六位为目标 ParamNo。 */
#define PRM_STORE_CONTROL_SAVE     0x0001UL
#define PRM_STORE_CONTROL_ACK      0x0002UL
#define PRM_STORE_TARGET_SHIFT     16U

typedef enum
{
    PRM_STORE_INITIALIZING = 0,
    PRM_STORE_READY = 1,
    PRM_STORE_CHECKING = 2,
    PRM_STORE_WRITING = 3,
    PRM_STORE_VERIFYING = 4,
    PRM_STORE_DONE = 5,
    PRM_STORE_FAULT = 6,
    PRM_STORE_REJECTED = 7
} PRM_STORE_STATE;

typedef enum
{
    PRM_STORE_ERROR_NONE = 0,
    PRM_STORE_ERROR_BACKEND = 1,
    PRM_STORE_ERROR_CORRUPT = 2,
    PRM_STORE_ERROR_INCOMPATIBLE = 3,
    PRM_STORE_ERROR_RESTORE = 4,
    PRM_STORE_ERROR_AXIS_ENABLED = 5,
    PRM_STORE_ERROR_ACTION_PENDING = 6,
    PRM_STORE_ERROR_MOTOR_NOT_STOPPED = 7,
    PRM_STORE_ERROR_BRAKE_HOLD = 8,
    PRM_STORE_ERROR_PARAMETER = 9,
    PRM_STORE_ERROR_NOT_SAVEABLE = 10,
    PRM_STORE_ERROR_RANGE = 11,
    PRM_STORE_ERROR_RAM_LIMIT = 12,
    PRM_STORE_ERROR_CANDIDATE_RANGE = 13,
    PRM_STORE_ERROR_CANDIDATE_AUTHORITY = 14,
    PRM_STORE_ERROR_CANDIDATE_LIMIT = 15,
    PRM_STORE_ERROR_WRITE = 16,
    PRM_STORE_ERROR_VERIFY = 17,
    PRM_STORE_ERROR_INTERNAL = 18,
    PRM_STORE_ERROR_LENGTH = 19,
    PRM_STORE_ERROR_TYPE = 20,
    PRM_STORE_ERROR_CONTROL = 21
} PRM_STORE_ERROR;

/*
 * 存储设备接口。生产初始化传 NULL，使用现有 E_EEPROM_XMC4 驱动。
 * 仿真测试可传入内存实现，避免访问实际 Flash；Context 由调用者保持有效。
 * Write 修改缓存；Commit 成功后，缓存才算已经提交到掉电存储。
 */
typedef struct
{
    void *Context;
    UINT16 Capacity;
    BOOL (*Read)(void *Context, UINT16 Offset, UINT8 *Data, UINT16 Length);
    BOOL (*Write)(void *Context, UINT16 Offset, const UINT8 *Data, UINT16 Length);
    BOOL (*Commit)(void *Context);
} PRM_STORE_BACKEND;

/* 启动专用：对象字典和默认值初始化后、控制中断开放前调用。
 * 先校验完整记录和全部 RAM 地址，再恢复所有保存项并执行初始化回调。
 * 空白区域不自动写 Flash；损坏或版本不符时保留默认值并关闭保存能力。
 */
PRM_ACCESS_STATUS PrmStoreInitialize(const PRM_STORE_BACKEND *Backend);
BOOL PrmStoreIsReady(void);
BOOL PrmStoreIsBusy(void);
UINT16 PrmStoreGetStatus(void);
PRM_STORE_STATE PrmStoreGetState(void);
PRM_STORE_ERROR PrmStoreGetError(void);

/* PrmControl 提供当前轴的写入规则；接收请求、准备数据和提交前都会复查。
 * Access.Context 必须保持有效；请求值在接受时复制，不保留调用者缓冲区。
 */
typedef PRM_ACCESS_STATUS (*PRM_STORE_CHECK)(const PRM_ATTR_T *Attribute,
                                            const void *Value, PRM_STORE_ERROR *Error);

/* 0x500A 入口：bit0 上升沿保存指定参数当前 RAM 快照；bit1 确认结果。
 * 忙时不覆盖正在执行的请求；存储故障不能用确认位清除。
 */
PRM_ACCESS_STATUS PrmStoreWriteControl(UINT32 Control,
    const PRM_ACCESS_CONTEXT *Context, PRM_STORE_CHECK Check);

/* USB Operation=1 使用同一状态机，同步推进到完成或失败才返回。
 * 成功前可更新目标 RAM；保存失败时尝试恢复请求前的 RAM。
 */
PRM_ACCESS_STATUS PrmStoreWriteAndSave(const PRM_ACCESS *Access, const void *Value,
                                     UINT16 Length, PRM_STORE_CHECK Check);

/* 主循环每次调用推进一个阶段；一次底层 Flash 提交仍为同步调用。
 * 本模块不添加中断控制操作，也不检查 EtherCAT AL 状态。
 */
void PrmStoreTask(void);

#endif /* PRM_STORE_H */
