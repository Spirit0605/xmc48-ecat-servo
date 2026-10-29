/* Phase 1: native RAM access; no parameter Flash backend is linked. */
#ifndef PRM_CONTROL_H
#define PRM_CONTROL_H
#include "PrmAccess.h"
PRM_ACCESS_STATUS PrmControlReadByNo(UINT16, void *, UINT16, const void *);
PRM_ACCESS_STATUS PrmControlWriteByNo(UINT16, const void *, UINT16, const void *);
PRM_ACCESS_STATUS PrmControlRead(UINT16, UINT8, void *, UINT16, const void *);
PRM_ACCESS_STATUS PrmControlWrite(UINT16, UINT8, const void *, UINT16, const void *);
#endif
