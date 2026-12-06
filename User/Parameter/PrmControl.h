/*
 * USB 和 EtherCAT 共用的参数读写接口。
 * 各协议应在主循环中依次调用，不能从中断里同时读写这些参数。
 * PrmControlBusy 只用来拦截回调中的重复调用，不能保证多个执行任务并发安全。
 */
#ifndef PRM_CONTROL_H
#define PRM_CONTROL_H
#include "PrmAccess.h"

/* 固件调用来源，与0x5000取值对应；0表示旧接口未提供来源。 */
typedef enum
{
    PRM_CONTROL_SOURCE_UNSPECIFIED = 0,
    PRM_CONTROL_SOURCE_CAN = 1,
    PRM_CONTROL_SOURCE_ETHERCAT = 2,
    PRM_CONTROL_SOURCE_USB = 3
} PRM_CONTROL_SOURCE_E;

/*
 * 按 PrmTbl 中的参数编号读写，Number 从 0 开始，不是 0x607E 这样的对象索引。
 * Value 指向参数数据，Length 必须等于该参数在对象字典中的字节数。
 * ExpectedRam 可传 NULL；非 NULL 时，检查 PrmTbl 的变量地址是否与它相同。
 * 普通写入只修改 RAM，配置参数要求底层停机、轴未使能且无抱闸承载任务。
 * 动作命令和实时运动给定不在这个接口中执行。
 */
PRM_ACCESS_STATUS PrmControlReadByNo(UINT16 Number, void *Value, UINT16 Length,
                                    const void *ExpectedRam);
PRM_ACCESS_STATUS PrmControlWriteByNo(UINT16 Number, const void *Value, UINT16 Length,
                                     const void *ExpectedRam);
/* 试运行写入必须由通信适配层传入真实来源；这里只受理请求，不运行电机任务。 */
PRM_ACCESS_STATUS PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_E Source, UINT16 Number,
    const void *Value, UINT16 Length, const void *ExpectedRam);
/* 仅 backup 参数：先校验 RAM 和候选保存记录，再写 RAM、提交 EEPROM。
 * 另要求 EtherCAT 退出 OP。保存失败尝试恢复旧 RAM，返回 SAVE_FAILED；
 * 恢复失败返回 ROLLBACK。Flash 实际结果仍须重启读取核对，不自动重试。
 */
PRM_ACCESS_STATUS PrmControlWriteAndSaveByNo(UINT16 Number, const void *Value,
                                           UINT16 Length, const void *ExpectedRam);
/* 按对象索引和子索引访问，例如 Index=0x607E、SubIndex=0。其余参数同上。 */
PRM_ACCESS_STATUS PrmControlRead(UINT16 Index, UINT8 SubIndex, void *Value, UINT16 Length,
                                const void *ExpectedRam);
PRM_ACCESS_STATUS PrmControlWrite(UINT16 Index, UINT8 SubIndex, const void *Value, UINT16 Length,
                                 const void *ExpectedRam);
/* 将所选参数恢复为 PrmTbl 里的默认值；仍需通过正常写入检查，不保存 EEPROM。 */
PRM_ACCESS_STATUS PrmControlResetByNo(UINT16 Number);
#endif
