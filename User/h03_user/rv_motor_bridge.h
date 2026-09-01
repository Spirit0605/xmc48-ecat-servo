#ifndef RV_MOTOR_BRIDGE_H
#define RV_MOTOR_BRIDGE_H

#include <stdint.h>

/*
 * Protocol-to-motor conversion parameters.
 * Keep protocol parsing out of this file: when the protocol changes, only
 * these conversions and the command mapping below should need adjustment.
 */
#ifndef RV_BRIDGE_POSITION_COUNTS_PER_REV
#define RV_BRIDGE_POSITION_COUNTS_PER_REV   524288.0f
#endif

/* Pulse base used by trial-run speed/acceleration fields. */
#ifndef RV_BRIDGE_TRIAL_PULSES_PER_REV
#define RV_BRIDGE_TRIAL_PULSES_PER_REV      RV_BRIDGE_POSITION_COUNTS_PER_REV
#endif

#ifndef RV_BRIDGE_PTP_ARRIVE_THRESHOLD_POS
#define RV_BRIDGE_PTP_ARRIVE_THRESHOLD_POS  50
#endif

#ifndef RV_BRIDGE_POSITION_DIRECTION
#define RV_BRIDGE_POSITION_DIRECTION        1.0f
#endif

#ifndef RV_BRIDGE_SPEED_DIRECTION
#define RV_BRIDGE_SPEED_DIRECTION           1.0f
#endif

#ifndef RV_BRIDGE_CURRENT_DIRECTION
#define RV_BRIDGE_CURRENT_DIRECTION         1.0f
#endif

/* Current mechanism: motor side to reducer output side is 49:1. */
#ifndef RV_BRIDGE_REDUCTION_RATIO
#define RV_BRIDGE_REDUCTION_RATIO            49.0f
#endif

/* Protocol speed commands are output-side values; motor API uses motor rpm. */
#ifndef RV_BRIDGE_SPEED_COMMAND_MULTIPLIER
#define RV_BRIDGE_SPEED_COMMAND_MULTIPLIER  RV_BRIDGE_REDUCTION_RATIO
#endif

#ifndef RV_BRIDGE_SPEED_FEEDBACK_DIVISOR
#define RV_BRIDGE_SPEED_FEEDBACK_DIVISOR    RV_BRIDGE_REDUCTION_RATIO
#endif

/* Protocol acceleration raw 0..2000 represents 0..20 rad/s^2. */
#ifndef RV_BRIDGE_ACCELERATION_RAW_PER_RAD_S2
#define RV_BRIDGE_ACCELERATION_RAW_PER_RAD_S2  100.0f
#endif

#ifndef RV_BRIDGE_ACCELERATION_COMMAND_MULTIPLIER
#define RV_BRIDGE_ACCELERATION_COMMAND_MULTIPLIER RV_BRIDGE_REDUCTION_RATIO
#endif

/* Current project approximation: reducer-output torque per motor Iq ampere. */
#ifndef RV_BRIDGE_TORQUE_NM_PER_AMP
#define RV_BRIDGE_TORQUE_NM_PER_AMP         5.0f
#endif

typedef struct
{
    uint8_t can_control_active;
    uint8_t ethercat_operation_enabled;
    uint8_t configured_control_authority;
    uint8_t active_control_owner;
    uint8_t servo_enable_state;
    uint8_t last_control_mode;
    uint8_t last_control_sub_mode;
    uint32_t applied_command_count;
    uint32_t applied_stop_count;
    uint32_t applied_zero_count;
    uint32_t applied_pole_alignment_count;
    uint32_t rejected_pole_alignment_count;
    uint32_t rejected_by_authority_count;
    uint32_t rejected_not_ready_count;
    uint32_t unsupported_command_count;
    uint32_t applied_authority_change_count;
    int32_t position_zero_q19;
} RV_MOTOR_BRIDGE_STATUS_T;

extern volatile RV_MOTOR_BRIDGE_STATUS_T g_rv_motor_bridge_status;

/*
 * Internal object-dictionary access helpers. The data buffer must be aligned
 * to uint16_t because the SSC object API operates on mailbox words. Return 0
 * on success or an ABORTIDX_* value from sdoserv.h on failure.
 */
uint8_t RV_MotorBridge_ODRead(uint16_t index,
                              uint8_t subindex,
                              uint16_t *data,
                              uint32_t data_capacity,
                              uint32_t *actual_size);
uint8_t RV_MotorBridge_ODWrite(uint16_t index,
                               uint8_t subindex,
                               uint16_t *data,
                               uint32_t data_size);

/* Read a UINT16 object, write the same value back, then verify it by reading. */
uint8_t RV_MotorBridge_ODTestU16(uint16_t index,
                                 uint8_t subindex,
                                 uint16_t *readback);

void RV_MotorBridge_Init(void);

/*
 * Run from a low-priority deterministic 1 ms task, never from the CAN ISR.
 * It consumes the protocol command, drives the existing motor API and then
 * publishes a coherent feedback snapshot for CAN responses.
 */
void RV_MotorBridge_1msTask(void);

/* Refresh feedback without applying a new command (diagnostics/test helper). */
void RV_MotorBridge_UpdateFeedback(void);

/*
 * Called by the CiA402 control path every control cycle.
 * Return 1 only when EtherCAT is the configured control interface.
 * Disabled/CAN authority returns 0 so CiA402 cannot overwrite Set_*.
 */
uint8_t RV_MotorBridge_EthercatControlAllowed(uint8_t operation_enabled);

/*
 * Map the raw CiA402 state-machine state to the common actual servo status.
 * CiA402 still exposes its full, unmodified 0x6041 StatusWord separately.
 */
void RV_MotorBridge_UpdateCiA402ServoState(uint16_t cia402_state);

/* Internal CAN enable state, used for validating CAN enable requests. */
uint8_t RV_MotorBridge_CanServoEnableState(void);

/* Read-only helper for EtherCAT paths that would otherwise issue a stop. */
uint8_t RV_MotorBridge_CanControlActive(void);

#endif
