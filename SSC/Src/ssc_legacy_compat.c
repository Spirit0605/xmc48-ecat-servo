/* Legacy CAN-only diagnostics not present in the imported dictionary. */
#include "cia402appl.h"
UINT32 sSelfCheckResult = 0;
UINT8 sSelfCheckProgress = 0;
UINT32 sSelfCheckDetail = 0;

#include "h02_app/f_funcCode.h"

/* Phase 1 exposes the current CAN values without giving the OD a second command path. */
void SscLegacySnapshot_Update(void)
{
    FC_VALUE value;
    if (Fc_Read(FC_ID_A2_00, &value) == FC_OK) ControlAuthority0x5000 = value.u16;
    if (Fc_Read(FC_ID_A2_01, &value) == FC_OK) CANNodeAddress0x5001 = value.u16;
    if (Fc_Read(FC_ID_A2_02, &value) == FC_OK) CANControlTimeout0x5002 = value.u16;
    if (Fc_Read(FC_ID_A2_03, &value) == FC_OK) CANReceiveCounter0x5003 = value.u32;
    if (Fc_Read(FC_ID_A2_04, &value) == FC_OK) CANFeedbackRequest0x5004 = value.u16;
    if (Fc_Read(FC_ID_A2_05, &value) == FC_OK) CANFeedbackPeriod0x5005 = value.u16;
    if (Fc_Read(FC_ID_A2_09, &value) == FC_OK) ParameterStoreStatus0x5009 = value.u16;
    if (Fc_Read(FC_ID_A2_0A, &value) == FC_OK) ParameterStoreCommand0x500A = value.u32;
    if (Fc_Read(FC_ID_A2_0B, &value) == FC_OK) RestoreDefaultsCommand0x500B = value.u32;
    if (Fc_Read(FC_ID_M0_00, &value) == FC_OK) ElectricalAlignmentState0x5010 = value.u8;
    if (Fc_Read(FC_ID_M0_01, &value) == FC_OK) ElectricalAngleOffset0x5011 = value.s32;
    if (Fc_Read(FC_ID_T0_00, &value) == FC_OK) TrialMode0x5100 = value.u16;
    if (Fc_Read(FC_ID_T0_01, &value) == FC_OK) TrialControlCommand0x5101 = value.u16;
    if (Fc_Read(FC_ID_T0_02, &value) == FC_OK) TrialJogDirection0x5102 = value.s16;
    if (Fc_Read(FC_ID_T0_03, &value) == FC_OK) TrialHeartbeat0x5103 = value.u16;
    if (Fc_Read(FC_ID_T0_05, &value) == FC_OK) TrialJogTargetSpeed0x5105 = value.u16;
    if (Fc_Read(FC_ID_T0_06, &value) == FC_OK) TrialJogAccelerationTime0x5106 = value.u16;
    if (Fc_Read(FC_ID_T0_07, &value) == FC_OK) TrialJogDecelerationTime0x5107 = value.u16;
    if (Fc_Read(FC_ID_T0_08, &value) == FC_OK) TrialJogMaxSpeed0x5108 = value.u16;
    if (Fc_Read(FC_ID_T0_09, &value) == FC_OK) TrialPtpSpeed0x5109 = value.u16;
    if (Fc_Read(FC_ID_T0_0A, &value) == FC_OK) TrialPtpAccelerationTime0x510A = value.u16;
    if (Fc_Read(FC_ID_T0_0B, &value) == FC_OK) TrialPtpDecelerationTime0x510B = value.u16;
    if (Fc_Read(FC_ID_T0_0C, &value) == FC_OK) TrialInPositionWaitTime0x510C = value.u16;
    if (Fc_Read(FC_ID_T0_0D, &value) == FC_OK) TrialPositionTarget10x510D = value.s32;
    if (Fc_Read(FC_ID_T0_0E, &value) == FC_OK) TrialPositionTarget20x510E = value.s32;
    if (Fc_Read(FC_ID_T0_0F, &value) == FC_OK) TrialCycleCount0x510F = value.u16;
    if (Fc_Read(FC_ID_T0_10, &value) == FC_OK) TrialPtpTaskType0x5110 = value.u16;
    if (Fc_Read(FC_ID_T0_11, &value) == FC_OK) TrialPositionWindow0x5111 = value.u32;
    if (Fc_Read(FC_ID_T0_12, &value) == FC_OK) TrialInPositionStableTime0x5112 = value.u16;
    if (Fc_Read(FC_ID_T0_13, &value) == FC_OK) TrialVelocityWindow0x5113 = value.u16;
    if (Fc_Read(FC_ID_T0_14, &value) == FC_OK) TrialStatus0x5114 = value.u16;
    if (Fc_Read(FC_ID_T0_15, &value) == FC_OK) TrialActualEnable0x5115 = value.u16;
    if (Fc_Read(FC_ID_T0_16, &value) == FC_OK) TrialCurrentTarget0x5116 = value.u16;
    if (Fc_Read(FC_ID_T0_17, &value) == FC_OK) TrialRemainingCycles0x5117 = value.u16;
    if (Fc_Read(FC_ID_T0_18, &value) == FC_OK) TrialError0x5118 = value.u16;
    if (Fc_Read(FC_ID_T0_19, &value) == FC_OK) TrialEncoderCalibrationMode0x5119 = value.u16;
    if (Fc_Read(FC_ID_T0_1A, &value) == FC_OK) TrialEncoderSpiEnable0x511A = value.u16;
    if (Fc_Read(FC_ID_T0_1B, &value) == FC_OK) TrialVfUd0x511B = value.s32;
    if (Fc_Read(FC_ID_T0_1C, &value) == FC_OK) TrialVfFrequency0x511C = value.f32;
    if (Fc_Read(FC_ID_T0_1D, &value) == FC_OK) TrialVfUq0x511D = value.s32;
    if (Fc_Read(FC_ID_T0_1E, &value) == FC_OK) TrialVfCommand0x511E = value.u16;
    if (Fc_Read(FC_ID_T0_1F, &value) == FC_OK) CANTrialVfActual0x511F = value.u16;
}
