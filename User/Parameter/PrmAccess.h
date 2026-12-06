/****************************************************************************
 * 参数访问核心：属性查询、数据检查、RAM 读写及计算失败恢复。
 * 本层接收原生数据，不解析 CoE/CAN 报文，也不管理中断或通信状态。
 ****************************************************************************/
#ifndef PRM_ACCESS_H
#define PRM_ACCESS_H

#include "PrmTbl.h"

/* 固定缓冲区上限，字符串按声明容量访问，不依赖结尾 NUL。 */
#ifndef PRM_ACCESS_MAX_LENGTH
#define PRM_ACCESS_MAX_LENGTH 256U
#endif

typedef enum
{
    PRM_ACCESS_OK = 0,
    PRM_ACCESS_ARGUMENT,
    PRM_ACCESS_NOT_FOUND,
    PRM_ACCESS_LENGTH,
    PRM_ACCESS_TYPE,
    PRM_ACCESS_READ_ONLY,
    PRM_ACCESS_STATE,
    PRM_ACCESS_RANGE,
    PRM_ACCESS_CONDITION,
    PRM_ACCESS_CALCULATION,
    PRM_ACCESS_ROLLBACK,
    PRM_ACCESS_REBOOT_UNSUPPORTED,
    PRM_ACCESS_STORAGE,
    PRM_ACCESS_UNSUPPORTED,
    PRM_ACCESS_SAVE_FAILED
} PRM_ACCESS_STATUS;

/* 为整数计算回调提供对齐缓冲区；字符串使用 Bytes 成员。 */
typedef union
{
    int32_t     I32;
    uint32_t    U32;
    int16_t     I16;
    uint16_t    U16;
    int8_t      I8;
    uint8_t     U8;
    UINT8       Bytes[PRM_ACCESS_MAX_LENGTH];
} PRM_ACCESS_VALUE;

/* 控制对象及共用业务规则，由 PrmControl 提供，不属于通信协议。 */
typedef struct
{
    void *Axis;
    BOOL (*IsStopped)(void *Axis);
    PRM_ACCESS_STATUS (*Validate)(const PRM_ATTR_T *Attribute,
                                 const void *Value, void *Axis);
} PRM_ACCESS_CONTEXT;

/* 一次访问的上下文。核心始终通过 Attribute 的地址回调获取 RAM。
 * ExpectedRam 为可选地址核对项；SSC 可提供字典地址，其他入口可填 NULL。
 * 当前描述符按标量/RECORD 子项生成，ArrayIdx 仅支持 0。
 */
typedef struct
{
    const PRM_ATTR_T          *Attribute;
    const PRM_ACCESS_CONTEXT  *Context;
    const void               *ExpectedRam;
    UINT16                    ArrayIdx;
} PRM_ACCESS;

/* ParamNo 仅在当前参数库版本内有效，越界返回 NULL。 */
const PRM_ATTR_T *PrmAccessGetByNo(UINT16 ParamNo);
const PRM_ATTR_T *PrmAccessFind(UINT16 Index, UINT8 SubIndex);

PRM_ACCESS_STATUS PrmAccessCheck(const PRM_ATTR_T *Attribute,
                                const void *Value, UINT16 Length);

/* 可信内部接口：调用者保证属性来源、协议权限及读写串行化。
 * 通信适配层应串行调用 PrmControlRead/Write，复用业务规则和重入检查。
 * 读取按 Length 复制原生数据，不自动将小整数扩展为 int32_t。
 */
PRM_ACCESS_STATUS PrmAccessRead(const PRM_ACCESS *Access,
                               void *Value, UINT16 Length);

PRM_ACCESS_STATUS PrmAccessWrite(const PRM_ACCESS *Access,
                                const void *Value, UINT16 Length);

/* 启动恢复专用：调用者先完成镜像CRC/结构校验并禁止控制使能。
 * Load只核对类型/长度/地址，不复查保存值的范围或关联关系。
 * 只恢复RAM，不执行WRITE回调；所有RAM恢复后再执行INIT计算。
 */
PRM_ACCESS_STATUS PrmAccessLoad(const PRM_ACCESS *Access,
                               const void *Value, UINT16 Length);
PRM_ACCESS_STATUS PrmAccessInitialize(const PRM_ACCESS *Access);

#endif /* PRM_ACCESS_H */
