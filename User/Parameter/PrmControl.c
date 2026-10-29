/* Phase 1: one synchronous RAM service. Persistence and CAN setters remain legacy. */
#include "PrmControl.h"
#include "cia402appl.h"
#include "h02_app/motor_ctrl.h"
static BOOL PrmControlBusy = FALSE;
static BOOL PrmControlIsStopped(void *Axis)
{
    TCiA402Axis *pAxis = (TCiA402Axis *)Axis;
    return (pAxis != NULL && pAxis->bAxisFunctionEnabled == FALSE &&
        pAxis->u16PendingOptionCode == 0 && Motor0_stcRunPar.u8Status == MOTOR_STOP);
}
static const PRM_ACCESS_CONTEXT PrmControlContext = { &LocalAxes[0], PrmControlIsStopped, NULL };
static PRM_ACCESS_STATUS PrmControlAccess(UINT16 Number, void *Value, UINT16 Length, const void *Expected, BOOL Write)
{
    PRM_ACCESS Access;
    PRM_ACCESS_STATUS Result;
    if (PrmControlBusy) return PRM_ACCESS_STATE;
    Access.Attribute = PrmAccessGetByNo(Number);
    if (Access.Attribute == NULL) return PRM_ACCESS_NOT_FOUND;
    /* New command/configuration setters need business adapters in phase 2. */
    if (Write && Access.Attribute->Index != 0x607E) return PRM_ACCESS_UNSUPPORTED;
    Access.Context = &PrmControlContext;
    Access.ExpectedRam = Expected;
    Access.ArrayIdx = 0;
    PrmControlBusy = TRUE;
    Result = Write ? PrmAccessWrite(&Access, Value, Length) : PrmAccessRead(&Access, Value, Length);
    PrmControlBusy = FALSE;
    return Result;
}
PRM_ACCESS_STATUS PrmControlReadByNo(UINT16 Number, void *Value, UINT16 Length, const void *Expected)
{ return PrmControlAccess(Number, Value, Length, Expected, FALSE); }
PRM_ACCESS_STATUS PrmControlWriteByNo(UINT16 Number, const void *Value, UINT16 Length, const void *Expected)
{ return PrmControlAccess(Number, (void *)Value, Length, Expected, TRUE); }
PRM_ACCESS_STATUS PrmControlRead(UINT16 Index, UINT8 SubIndex, void *Value, UINT16 Length, const void *Expected)
{ const PRM_ATTR_T *p = PrmAccessFind(Index, SubIndex); return p == NULL ? PRM_ACCESS_NOT_FOUND : PrmControlReadByNo(p->ParamNo, Value, Length, Expected); }
PRM_ACCESS_STATUS PrmControlWrite(UINT16 Index, UINT8 SubIndex, const void *Value, UINT16 Length, const void *Expected)
{ const PRM_ATTR_T *p = PrmAccessFind(Index, SubIndex); return p == NULL ? PRM_ACCESS_NOT_FOUND : PrmControlWriteByNo(p->ParamNo, Value, Length, Expected); }
