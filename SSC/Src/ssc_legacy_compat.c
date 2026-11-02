/* 运行时只读状态投影；不依赖任何旧功能码表。 */
#include "cia402appl.h"
#include "h02_app/motor_SetRunMode.h"
#include "h03_user/customer_interface.h"
UINT32 sSelfCheckResult = 0;
UINT8 sSelfCheckProgress = 0;
UINT32 sSelfCheckDetail = 0;
void SscLegacySnapshot_Update(void)
{
    /* CAN 尚未重新接入，接收计数保持为零。 */
    CANReceiveCounter0x5003 = 0U;
    ElectricalAlignmentState0x5010 = Motor0_u8ElecAlignState;
    ElectricalAngleOffset0x5011 = ui_M0_i32AngleSenOffsetAngleCW;
}
