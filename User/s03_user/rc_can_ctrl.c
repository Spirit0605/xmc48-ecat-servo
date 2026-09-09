#include "DAVE.h"
#include "h03_user/rc_can_ctrl.h"

volatile uint16_t rcCanT0Mode = 0U;
volatile uint16_t rcCanT0ControlCommand = 0U;
volatile int16_t rcCanT0JogDirection = 0;
volatile uint16_t rcCanT0Heartbeat = 0U;
volatile uint16_t rcCanT0CommandSequence = 1U;
volatile uint16_t rcCanT0JogTargetSpeed = 100U;
volatile uint16_t rcCanT0JogAccelerationTime = 100U;
volatile uint16_t rcCanT0JogDecelerationTime = 100U;
volatile uint16_t rcCanT0JogMaxSpeed = 1000U;
volatile uint16_t rcCanT0PtpSpeed = 200U;
volatile uint16_t rcCanT0PtpAccelerationTime = 100U;
volatile uint16_t rcCanT0PtpDecelerationTime = 100U;
volatile uint16_t rcCanT0InPositionWaitTime = 100U;
volatile int32_t rcCanT0PositionTarget1 = 0;
volatile int32_t rcCanT0PositionTarget2 = 1310720;
volatile uint16_t rcCanT0CycleCount = 1U;
volatile uint16_t rcCanT0PtpTaskType = 0U;
volatile uint32_t rcCanT0PositionWindow = 100U;
volatile uint16_t rcCanT0InPositionStableTime = 20U;
volatile uint16_t rcCanT0VelocityWindow = 1U;
volatile uint16_t rcCanT0Status = 0U;
volatile uint16_t rcCanT0ActualEnable = 0U;
volatile uint16_t rcCanT0CurrentTarget = 0U;
volatile uint16_t rcCanT0RemainingCycles = 0U;
volatile uint16_t rcCanT0Error = 0U;
volatile uint16_t rcCanT0ProcessedCommandSequence = 0U;
volatile uint16_t rcCanT0CommandResult = 0U;
volatile uint32_t rcCanT0AppliedConfigVersion = 0U;
volatile uint16_t rcCanT0LastCommand = 0U;
