/* Legacy motor/CAN names refer to the generated single-axis OD. */
#ifndef _UNION402APPL_H_
#define _UNION402APPL_H_
#include "cia402appl.h"
#define sVendorDeviceInfo FirmwareInformation0x2000
#define sSelfCheckStatus SelfCheckStatus0x2001
#define sEncoderRaw EncoderRawValue0x2008
#define sMultiTurnRounds MultiTurnRounds0x2009
#define sMotorTemp MotorTemperature0x200A
#define sBoardTemp BoardTemperature0x200B
#define sDCBusVoltage DCBusVoltage0x200C
#define sMotorPower MotorPower0x200D
#define sPosCtrlMode PositionControlMode0x2011
#define sPhaseSeqDir PhaseSequenceDir0x2012
#define sOverVoltageThr OverVoltageThreshold0x2014
#define sUnderVoltageThr UnderVoltageThreshold0x2015
#define sFaultCount FaultCount0x2016
#define sFaultRetryLimit FaultRetryLimit0x2017
#define sElecCalib ElecAngleCalibrate0x2018
#define sElecAngle ElectricalAngle0x2020
#define sIqRef IqReference0x2021
#define sIdRef IdReference0x2022
#define sSpeedHz SpeedHz0x2023
#define sPosOutRpm PositionLoopOutRPM0x2024
#define sSpdLoopOut SpeedLoopOutput0x2025
#define sVqOut IqLoopVqOutput0x2040
#define sI2tAccum I2tOverloadAccum0x2050
#define sSpdKpMon SpeedLoopKp0x2030
#define sSpdKiMon SpeedLoopKi0x2031
#define sSpdKpStartMon SpeedLoopKpStartup0x2032
#define sSpdKiStartMon SpeedLoopKiStartup0x2033
#define sPosKpMon PositionLoopKp0x2034
#define sPosKiMon PositionLoopKi0x2035
#define sPosKp2Mon PositionLoopKp20x2036
#define sPosKi2Mon PositionLoopKi20x2037
#define sIqKpMon CurrentLoopQKp0x2038
#define sIqKiMon CurrentLoopQKi0x2039
#define sZeroPointOffset ZeroPointOffset0x2010
#define sBrakeCtrl BrakeControl0x2013

/* These legacy CAN diagnostics have no entry in the imported OD. */
extern UINT32 sSelfCheckResult;
extern UINT8 sSelfCheckProgress;
extern UINT32 sSelfCheckDetail;
#endif
