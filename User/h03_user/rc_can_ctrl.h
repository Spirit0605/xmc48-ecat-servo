#ifndef RC_CAN_CTRL_H
#define RC_CAN_CTRL_H

#include <stdint.h>

/* T0 CAN 试运行参数：独立 RAM 空间，不映射 EtherCAT 6040h/607Ah/60FFh。 */
extern volatile uint16_t rcCanT0Mode;
extern volatile uint16_t rcCanT0ControlCommand;
extern volatile int16_t rcCanT0JogDirection;
extern volatile uint16_t rcCanT0Heartbeat;
extern volatile uint16_t rcCanT0CommandSequence;
extern volatile uint16_t rcCanT0JogTargetSpeed;
extern volatile uint16_t rcCanT0JogAccelerationTime;
extern volatile uint16_t rcCanT0JogDecelerationTime;
extern volatile uint16_t rcCanT0JogMaxSpeed;
extern volatile uint16_t rcCanT0PtpSpeed;
extern volatile uint16_t rcCanT0PtpAccelerationTime;
extern volatile uint16_t rcCanT0PtpDecelerationTime;
extern volatile uint16_t rcCanT0InPositionWaitTime;
extern volatile int32_t rcCanT0PositionTarget1;
extern volatile int32_t rcCanT0PositionTarget2;
extern volatile uint16_t rcCanT0CycleCount;
extern volatile uint16_t rcCanT0PtpTaskType;
extern volatile uint32_t rcCanT0PositionWindow;
extern volatile uint16_t rcCanT0InPositionStableTime;
extern volatile uint16_t rcCanT0VelocityWindow;
extern volatile uint16_t rcCanT0Status;
extern volatile uint16_t rcCanT0ActualEnable;
extern volatile uint16_t rcCanT0CurrentTarget;
extern volatile uint16_t rcCanT0RemainingCycles;
extern volatile uint16_t rcCanT0Error;
extern volatile uint16_t rcCanT0ProcessedCommandSequence;
extern volatile uint16_t rcCanT0CommandResult;
extern volatile uint32_t rcCanT0AppliedConfigVersion;
extern volatile uint16_t rcCanT0LastCommand;

#endif /* RC_CAN_CTRL_C_H */
