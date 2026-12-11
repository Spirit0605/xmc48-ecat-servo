/****************************************************************************
 * 设备信息只读服务：从当前对象字典取得真实值，不存放另一份版本常量。
 * 对外只开放 1008、1009、100A、1018、2000，不开放普通参数写入。
 ****************************************************************************/
#ifndef PRM_DEVICE_INFO_H
#define PRM_DEVICE_INFO_H

#include "PrmAccess.h"

/* DataType 返回对象字典的原生 DEFTYPE_*，不使用任何通信协议类型编号。
 * Length 是实际原始字节数，字符串不追加 NUL。失败时 Length=0。
 * 与现有公共参数服务一样，由主循环串行调用，不关闭全局中断。
 */
PRM_ACCESS_STATUS PrmDeviceInfoRead(UINT16 Index, UINT8 SubIndex,
                                   UINT16 *pDataType, void *pValue,
                                   UINT16 Capacity, UINT16 *pLength);

/* 直接按当前版本序号读取；内部不进行Index/SubIndex二分查找。 */
PRM_ACCESS_STATUS PrmDeviceInfoReadByNo(UINT16 ParamNo,
                                       UINT16 *DataType, void *Value,
                                       UINT16 Capacity, UINT16 *Length);

#endif /* PRM_DEVICE_INFO_H */
