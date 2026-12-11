/****************************************************************************
 * SSC 参数适配：对象权限检查、邮箱数据解码及 SDO 结果转换。
 * 在源表 CoeWrite 列绑定 PrmSscWrite，具体提交交给 PrmControl。
 ****************************************************************************/
#ifndef PRM_SSC_H
#define PRM_SSC_H

#include "ecat_def.h"

UINT8 PrmSscWrite(UINT16 Index, UINT8 SubIndex, UINT32 DataSize,
                  UINT16 MBXMEM *pData, UINT8 CompleteAccess);

#endif /* PRM_SSC_H */
