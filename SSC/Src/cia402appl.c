/*
* This source file is part of the EtherCAT Slave Stack Code licensed by Beckhoff Automation GmbH & Co KG, 33415 Verl, Germany.
* The corresponding license agreement applies. This hint shall not be removed.
* https://www.beckhoff.com/media/downloads/slave-stack-code/ethercat_ssc_license.pdf
*/

/**
\addtogroup CiA402appl CiA402 Sample Application
@{
*/

/**
\file cia402appl.c
\author EthercatSSC@beckhoff.com
\brief Implementation
This file contains all ciA402 specific functions

\version 5.13

<br>Changes to version V5.12:<br>
V5.13 CIA402 2: write profile info to 0xF010.x bit15-0 (was bit16-31 before)<br>
V5.13 CIA402 3: change define "CIA402_DEVICE" to "CiA402_SAMPLE_APPLICATION"<br>
<br>Changes to version V5.11:<br>
V5.12 COE3: update entry access right handling<br>
<br>Changes to version V5.10:<br>
V5.11 ECAT11: create application interface function pointer, add eeprom emulation interface functions<br>
<br>Changes to version V5.01:<br>
V5.10 CIA402 1: Update complete access handling for 0xF030<br>
V5.10 ECAT6: Add "USE_DEFAULT_MAIN" to enable or disable the main function<br>
<br>Changes to version V5.0:<br>
V5.01 ESC2: Add missed value swapping<br>
<br>Changes to version V4.40:<br>
V5.0 CIA402 1: Syntax bugfix in dummy motion controller<br>
V5.0 CIA402 2: Handle 0xF030/0xF050 in correlation do PDO assign/mapping objects<br>
V5.0 CIA402 3: Trigger dummy motion controller if valid mode of operation is set.<br>
V5.0 CIA402 4: Change Axes structure handling and resources allocation.<br>
V5.0 ECAT2: Create generic application interface functions. Documentation in Application Note ET9300.<br>
<br>Changes to version V4.30:<br>
V4.40 CoE 6: add AL Status code to Init functions<br>
V4.40 CIA402 2: set motion control trigger depending on "Synchronisation", "mode of operation" and "cycle time"<br>
V4.40 CIA402 1: change behaviour and name of bit12 of the status word (0x6041) (WG CIA402 24.02.2010)<br>
V4.30 : create file (state machine; handling state transition options; input feedback)
*/

/*-----------------------------------------------------------------------------------------
------
------    Includes
------
-----------------------------------------------------------------------------------------*/
#include "ecat_def.h"

/*ECATCHANGE_START(V5.13) CIA402 3*/
/*ECATCHANGE_END(V5.13) CIA402 3*/

#include "applInterface.h"


#include "coeappl.h"
#include "../Bootloader/firmwareupdate_SSC.h"
#include "h02_app\motor_SetRunMode.h"
#include "h02_app\BrakeControl.h"
#include "h02_app\Motor_ctrlInit.h"

#include "cia402appl.h"

#include "h02_app\motor_Ecat2Ctrl.h"
#include "PrmSsc.h"

extern uint16_t g_u16FaultRecoveryCnt; // protect.c, FaultReset清零

/*--------------------------------------------------------------------------------------
------
------    local types and defines
------
--------------------------------------------------------------------------------------*/
#if BACKUP_PARAMETER_SUPPORTED
/* TODO: Implement non-volatile parameter storage.
 * These placeholders do not save, load, or restore parameters. */
BOOL EE_IsDefaultDataInitialized(void)
{
    return FALSE;
}

UINT32 EE_GetChecksum(void)
{
    return 0;
}

void EE_ResetFlashData(void)
{
}

UINT32 EE_WriteWordsToNonVolatileMemory(UINT16 wordOffset, const UINT16 *pData, UINT16 wordSize)
{
    (void)wordOffset;
    (void)pData;
    (void)wordSize;
    return 0;
}

void EE_ReadWordsFromNonVolatileMemory(UINT16 *pData, UINT16 wordOffset, UINT16 wordSize)
{
    /* Keep the current RAM values while storage is not implemented. */
    (void)pData;
    (void)wordOffset;
    (void)wordSize;
}

void EE_StoreDefaultData(void)
{
}

void EE_LoadDefaultData(void)
{
}
#endif

/*-----------------------------------------------------------------------------------------
------
------    local variables and constants
------
-----------------------------------------------------------------------------------------*/
TCiA402Axis       LocalAxes[MAX_AXES];
static UINT8 s_u8FaultResetPending[MAX_AXES];
static UINT8 s_u8FaultResetLevelAccepted[MAX_AXES];

#define QUICK_STOP_SPEED_WINDOW_RPM      5
#define QUICK_STOP_CONFIRM_TIME_US       50000UL
#define QUICK_STOP_DEFAULT_CYCLE_US       1000UL

typedef struct
{
    UINT8 started;
    UINT32 stableTimeUs;
} TQuickStopState;

static TQuickStopState s_quickStop[MAX_AXES];

static UINT16 CiA402_GetAxisIndex(const TCiA402Axis *pAxis)
{
    return (UINT16)(pAxis - LocalAxes);
}

static void CiA402_ResetQuickStop(TCiA402Axis *pAxis)
{
    UINT16 axis = CiA402_GetAxisIndex(pAxis);

    if (axis < MAX_AXES)
    {
        s_quickStop[axis].started = 0U;
        s_quickStop[axis].stableTimeUs = 0U;
    }
}

static BOOL CiA402_RunQuickStop(TCiA402Axis *pAxis)
{
    UINT16 axis = CiA402_GetAxisIndex(pAxis);
    TQuickStopState *state;
    INT32 speed_rpm;

    if (axis >= MAX_AXES)
        return FALSE;
    state = &s_quickStop[axis];

    if (state->started == 0U)
    {
        Motor_StartQuickStop(Motor_OutputRateToMotor(QuickStopDeceleration0x6085));
        state->started = 1U;
    }

    speed_rpm = Motor_GetVelocity();
    if ((speed_rpm <= QUICK_STOP_SPEED_WINDOW_RPM) &&
        (speed_rpm >= -QUICK_STOP_SPEED_WINDOW_RPM))
    {
        UINT32 cycle_us = (pAxis->u32CycleTime != 0U) ?
                          pAxis->u32CycleTime : QUICK_STOP_DEFAULT_CYCLE_US;
        if (state->stableTimeUs < QUICK_STOP_CONFIRM_TIME_US)
            state->stableTimeUs += cycle_us;
    }
    else
    {
        state->stableTimeUs = 0U;
    }

    if (state->stableTimeUs >= QUICK_STOP_CONFIRM_TIME_US)
    {
        CiA402_ResetQuickStop(pAxis);
        return TRUE;
    }
    return FALSE;
}

static void CiA402_ResetAxes(void)
{
    UINT16 i;

    for(i = 0; i < MAX_AXES; i++)
    {
        TCiA402Axis *pAxis = &LocalAxes[i];

        s_u8FaultResetPending[i] = 0;
        s_u8FaultResetLevelAccepted[i] = 0;
        CiA402_ResetQuickStop(pAxis);

        if(!pAxis->bAxisIsActive)
        {
            continue;
        }

        pAxis->u16PendingOptionCode = 0;
        pAxis->i16State = STATE_SWITCH_ON_DISABLED;
        pAxis->bBrakeApplied = TRUE;
        pAxis->bHighLevelPowerApplied = FALSE;
        pAxis->bAxisFunctionEnabled = FALSE;
        pAxis->bConfigurationAllowed = TRUE;

        ControlWord0x6040 = 0;
        TargetPosition0x607A = PositionActualValue0x6064;
        TargetVelocity0x60FF = 0;
        TargetTorqueValue0x6071 = 0;
        TorqueOffset0x60B2 = 0;

        Statusword0x6041 &= ~(STATUSWORD_STATE_MASK |
                                          STATUSWORD_VOLTAGE_ENABLED |
                                          STATUSWORD_DRIVE_FOLLOWS_COMMAND);
        Statusword0x6041 |= STATUSWORD_STATE_SWITCHEDONDISABLED;
    }

}

static void CiA402_StopAxesOnOutputLoss(void)
{
    CiA402_ResetAxes();

    /* EtherCAT output loss must not stop a motor owned by CAN. */
    if ((ControlAuthority0x5000 != MOTOR_CONTROL_AUTHORITY_CAN) &&
        (Motor_BrakeNeedsTorqueHold() == 0U))
    {
        Motor_CommandStop();
    }
}

/* 本地轴由主循环1ms推进，EtherCAT轴由原SSC/DC路径推进。 */
BOOL CiA402_IsLocalControlSource(void)
{
    return (ControlAuthority0x5000 == MOTOR_CONTROL_AUTHORITY_CAN ||
            ControlAuthority0x5000 == MOTOR_CONTROL_AUTHORITY_USB) ? TRUE : FALSE;
}

void CiA402_HandleControlAuthorityChange(void)
{
    static UINT16 previous_authority = 0xFFFFU;
    UINT16 current_authority = ControlAuthority0x5000;

    if (previous_authority == 0xFFFFU)
    {
        previous_authority = current_authority;
        return;
    }
    if (current_authority == previous_authority)
        return;

    previous_authority = current_authority;
    CiA402_ResetAxes();
    Motor_BrakeSetEthercatRequest(0U, 0U);
    Motor_ResetControlCommandState();
}

/*-----------------------------------------------------------------------------------------
------
------    application specific functions
------
-----------------------------------------------------------------------------------------*/

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \return    0               Init CiA402 device successful
            ALSTATUSCODE_XX Init CiA402 device failed

 \brief    This function initializes the Axes structures
*////////////////////////////////////////////////////////////////////////////////////////
static void CiA402_ApplyLegacyBootDefaults(void)
{
    /* Preserve current drive defaults while parameter persistence is migrated. */
    QuickStopOptionCode0x605A = 2;
    ShutdownOptionCode0x605B = DISABLE_DRIVE;
    DisableOperationOptionCode0x605C = SLOW_DOWN_RAMP;
    FaultReactionOptionCode0x605E = QUICKSTOP_RAMP;
    FollowingErrorWindow0x6065 = 200000;
    FollowingErrorTimeOut0x6066 = 80;
    SubIndex0000x6067 = 0;
    PositionWindowTime0x6068 = 2560;
    MaxTorque0x6072 = CIA402_DEFAULT_MAX_TORQUE;
    SoftwarePositionLimit0x607D.MinPositionLimit = -2000000000L;
    SoftwarePositionLimit0x607D.MaxPositionLimit = 2000000000L;
    MaxProfileVelocity0x607F = CIA402_DEFAULT_MAX_PROFILE_VELOCITY;
    MaxMotorSpeed0x6080 = CIA402_DEFAULT_MAX_MOTOR_SPEED;
    ProfileVelocity0x6081 = CIA402_DEFAULT_PROFILE_VELOCITY;
    ProfileAcceleration0x6083 = CIA402_DEFAULT_PROFILE_ACCELERATION;
    ProfileDeceleration0x6084 = CIA402_DEFAULT_PROFILE_DECELERATION;
    QuickStopDeceleration0x6085 = CIA402_DEFAULT_QUICK_STOP_DECELERATION;
    InterpolationTimePeriod0x60C2.InterpolationTimePeriodValue = 1;
    InterpolationTimePeriod0x60C2.InterpolationTimeIndex = -3;
    SupportedDriveModes0x6502 = CIA402_SUPPORTED_DRIVE_MODES_DEFAULT;
    OverVoltageThreshold0x2014 = 80;
    UnderVoltageThreshold0x2015 = 30;
    FaultRetryLimit0x2017 = 5;
}

UINT16 CiA402_Init(void)
{
    TCiA402Axis *pAxis = &LocalAxes[0];
    HMEMSET(pAxis, 0, SIZEOF(TCiA402Axis));
    pAxis->bAxisIsActive = TRUE;
    pAxis->bBrakeApplied = TRUE;
    pAxis->bLowLevelPowerApplied = TRUE;
    pAxis->bConfigurationAllowed = TRUE;
    pAxis->i16State = STATE_NOT_READY_TO_SWITCH_ON;
    CiA402_ApplyLegacyBootDefaults();
    return ALSTATUSCODE_NOERROR;
}
/////////////////////////////////////////////////////////////////////////////////////////
/**
 \brief    CiA402_DeallocateAxis
 \brief    Remove all allocated axes resources
*////////////////////////////////////////////////////////////////////////////////////////
void CiA402_DeallocateAxis(void)
{
    LocalAxes[0].bAxisIsActive = FALSE;
    nPdOutputSize = 0;
    nPdInputSize = 0;
}
/////////////////////////////////////////////////////////////////////////////////////////
/**
 \brief    CiA402-Statemachine
        This function handles the state machine for devices using the CiA402 profile.
        called cyclic from MainLoop()
        All described transition numbers are referring to the document
        "ETG Implementation Guideline for the CiA402 Axis Profile" located on the EtherCAT.org download section

*////////////////////////////////////////////////////////////////////////////////////////
/* 7.30C: CiA402_TransitionAction 前向声明(函数定义在文件末尾,避免隐式int声明冲突) */
BOOL CiA402_TransitionAction(INT16 Characteristic, TCiA402Axis *pCiA402Axis);

void CiA402_StateMachine(void)
{
    TCiA402Axis *pCiA402Axis;
    UINT16 StatusWord = 0;
    UINT16 ControlWord6040 = 0;
    UINT16 counter = 0;
    UINT8 FaultResetActive = 0;

    for(counter = 0; counter < MAX_AXES;counter++)
    {
        if(!LocalAxes[counter].bAxisIsActive)
        {
            continue;
        }

        pCiA402Axis = &LocalAxes[counter];
        StatusWord = Statusword0x6041;
        ControlWord6040 = ControlWord0x6040;
        FaultResetActive =
            ((ControlWord6040 & CONTROLWORD_COMMAND_FAULTRESET_MASK) ==
             CONTROLWORD_COMMAND_FAULTRESET) ? 1U : 0U;
        if (FaultResetActive == 0U)
        {
            s_u8FaultResetLevelAccepted[counter] = 0U;
        }

        /*clear statusword state and controlword processed complete bits*/
        StatusWord &= ~(STATUSWORD_STATE_MASK | STATUSWORD_REMOTE);

        /*skip state state transition if the previous transition is pending*/
        if(pCiA402Axis->u16PendingOptionCode!= 0x0)
        {
            return;
        }

        switch(pCiA402Axis->i16State)
        {
        case STATE_NOT_READY_TO_SWITCH_ON:
            StatusWord |= (STATUSWORD_STATE_NOTREADYTOSWITCHON);
            /* 本地CAN/USB轴不以EtherCAT OP作为启动条件。 */
            if(nAlStatus == STATE_OP || CiA402_IsLocalControlSource())
            {
                // Automatic transition -> Communication shall be activated
                pCiA402Axis->i16State = STATE_SWITCH_ON_DISABLED; // Transition 1
            }
            else
            {
                /*
                CiA402 statemachine shall stay in "STATE_NOT_READY_TO_SWITCH_ON" if EtherCAT state is not OP.
                */
                pCiA402Axis->i16State = STATE_NOT_READY_TO_SWITCH_ON; // stay in current state
            }

            break;
        case STATE_SWITCH_ON_DISABLED:
            StatusWord |= (STATUSWORD_STATE_SWITCHEDONDISABLED);
            if ((ControlWord6040 & CONTROLWORD_COMMAND_SHUTDOWN_MASK) == CONTROLWORD_COMMAND_SHUTDOWN)
            {
                pCiA402Axis->i16State = STATE_READY_TO_SWITCH_ON; // Transition 2
            }
            break;
        case STATE_READY_TO_SWITCH_ON:
            StatusWord |= (STATUSWORD_STATE_READYTOSWITCHON);
            if (((ControlWord6040 & CONTROLWORD_COMMAND_QUICKSTOP_MASK) == CONTROLWORD_COMMAND_QUICKSTOP)
                || ((ControlWord6040 & CONTROLWORD_COMMAND_DISABLEVOLTAGE_MASK) == CONTROLWORD_COMMAND_DISABLEVOLTAGE))
            {
                pCiA402Axis->i16State = STATE_SWITCH_ON_DISABLED; // Transition 7
            } 
            else if (((ControlWord6040 & CONTROLWORD_COMMAND_SWITCHON_MASK) == CONTROLWORD_COMMAND_SWITCHON) ||
                    ((ControlWord6040 & CONTROLWORD_COMMAND_SWITCHON_ENABLEOPERATION_MASK) == CONTROLWORD_COMMAND_SWITCHON_ENABLEOPERATION))
                {
                    // #if defined(CONFIG_CIA402_USING_ACTUAL_MOTOR) && CONFIG_CIA402_USING_ACTUAL_MOTOR
                    // motor_enable();
                    // #endif
                    pCiA402Axis->i16State = STATE_SWITCHED_ON;           // Transition 3
                }
                break;
        case STATE_SWITCHED_ON:
            StatusWord |= (STATUSWORD_STATE_SWITCHEDON);

            if ((ControlWord6040 & CONTROLWORD_COMMAND_SHUTDOWN_MASK) == CONTROLWORD_COMMAND_SHUTDOWN)
            {
                // #if defined(CONFIG_CIA402_USING_ACTUAL_MOTOR) && CONFIG_CIA402_USING_ACTUAL_MOTOR
                // motor_disable();
                // #endif
                pCiA402Axis->i16State = STATE_READY_TO_SWITCH_ON; // Transition 6

            } 
            else if (((ControlWord6040 & CONTROLWORD_COMMAND_QUICKSTOP_MASK) == CONTROLWORD_COMMAND_QUICKSTOP
                    || (ControlWord6040 & CONTROLWORD_COMMAND_DISABLEVOLTAGE_MASK) == CONTROLWORD_COMMAND_DISABLEVOLTAGE))
                {
                    // #if defined(CONFIG_CIA402_USING_ACTUAL_MOTOR) && CONFIG_CIA402_USING_ACTUAL_MOTOR
                    // motor_disable();
                    // #endif
                    pCiA402Axis->i16State = STATE_SWITCH_ON_DISABLED; // Transition 10

                } 
            else if ((ControlWord6040 & CONTROLWORD_COMMAND_ENABLEOPERATION_MASK) == CONTROLWORD_COMMAND_ENABLEOPERATION)
                    {
                        // #if defined(CONFIG_CIA402_USING_ACTUAL_MOTOR) && CONFIG_CIA402_USING_ACTUAL_MOTOR
                        // motor_enable();
                        // #endif
                        pCiA402Axis->i16State = STATE_OPERATION_ENABLED;  // Transition 4
                        //The Axis function shall be enabled and all internal set-points cleared.
                    }
                    break;
        case STATE_OPERATION_ENABLED:
            StatusWord |= (STATUSWORD_STATE_OPERATIONENABLED);

            if ((ControlWord6040 & CONTROLWORD_COMMAND_DISABLEOPERATION_MASK) == CONTROLWORD_COMMAND_DISABLEOPERATION)
            {
                if(DisableOperationOptionCode0x605C!= DISABLE_DRIVE)
                {
                    /*disable operation pending*/
                    pCiA402Axis->u16PendingOptionCode = 0x605C; //STATE_TRANSITION (STATE_OPERATION_ENABLED,STATE_SWITCHED_ON);
                    return;
                }
                pCiA402Axis->i16State = STATE_SWITCHED_ON;           // Transition 5
            } else
                if ((ControlWord6040 & CONTROLWORD_COMMAND_QUICKSTOP_MASK) == CONTROLWORD_COMMAND_QUICKSTOP)
                {
                    pCiA402Axis->i16State = STATE_QUICK_STOP_ACTIVE;  // Transition 11
                    if (QuickStopOptionCode0x605A != DISABLE_DRIVE)
                        pCiA402Axis->u16PendingOptionCode = 0x605A;
                } else
                    if ((ControlWord6040 & CONTROLWORD_COMMAND_SHUTDOWN_MASK) == CONTROLWORD_COMMAND_SHUTDOWN)
                    {
                        if(ShutdownOptionCode0x605B != DISABLE_DRIVE)
                        {
                            /*shutdown operation required*/
                            pCiA402Axis->u16PendingOptionCode = 0x605B; //STATE_TRANSITION (STATE_OPERATION_ENABLED,STATE_READY_TO_SWITCH_ON);
                            return;
                        }
                        // #if defined(CONFIG_CIA402_USING_ACTUAL_MOTOR) && CONFIG_CIA402_USING_ACTUAL_MOTOR
                        // motor_disable();
                        // #endif
                        pCiA402Axis->i16State = STATE_READY_TO_SWITCH_ON; // Transition 8

                    } else
                        if ((ControlWord6040 & CONTROLWORD_COMMAND_DISABLEVOLTAGE_MASK) == CONTROLWORD_COMMAND_DISABLEVOLTAGE)
                        {
                            // #if defined(CONFIG_CIA402_USING_ACTUAL_MOTOR) && CONFIG_CIA402_USING_ACTUAL_MOTOR
                            // motor_disable();
                            // #endif
                            pCiA402Axis->i16State = STATE_SWITCH_ON_DISABLED; // Transition 9
                        }
                        break;
        case STATE_QUICK_STOP_ACTIVE:
            StatusWord |= STATUSWORD_STATE_QUICKSTOPACTIVE;

            if((QuickStopOptionCode0x605A != DISABLE_DRIVE) &&
                ((Statusword0x6041 & STATUSWORD_STATE_MASK)!= STATUSWORD_STATE_QUICKSTOPACTIVE))
            {
                /*Only execute quick stop action in state transition 11*/
                pCiA402Axis->u16PendingOptionCode = 0x605A;//STATE_TRANSITION (STATE_OPERATION_ENABLED,STATE_QUICK_STOP_ACTIVE);
                return;
            }

            if ((ControlWord6040 & CONTROLWORD_COMMAND_DISABLEVOLTAGE_MASK) == CONTROLWORD_COMMAND_DISABLEVOLTAGE)
            {
                // #if defined(CONFIG_CIA402_USING_ACTUAL_MOTOR) && CONFIG_CIA402_USING_ACTUAL_MOTOR
                // motor_disable();
                // #endif
                pCiA402Axis->i16State = STATE_SWITCH_ON_DISABLED; // Transition 12
            }

            /*NOTE: it is not recommend to support transition 16 */
            break;
        case STATE_FAULT_REACTION_ACTIVE:
            /* 7.30C: 清除旧状态残留再设新状态 */
            StatusWord &= ~STATUSWORD_STATE_MASK;
            StatusWord |= (STATUSWORD_STATE_FAULTREACTIONACTIVE);
            if(FaultReactionOptionCode0x605E!= DISABLE_DRIVE)
            {
                /*fault reaction pending*/
                pCiA402Axis->u16PendingOptionCode = 0x605E;
                /* 7.30C: 先写objStatusWord,再在当前周期处理过渡,避免return跳过待处理过渡 */
                Statusword0x6041 = (StatusWord | STATUSWORD_REMOTE);
                /* 直接执行过渡,不依赖后续switch(u16PendingOptionCode)(已被return跳过) */
                if(CiA402_TransitionAction(FaultReactionOptionCode0x605E, pCiA402Axis))
                {
                    pCiA402Axis->u16PendingOptionCode = 0x0;
                    pCiA402Axis->i16State = STATE_FAULT;
                }
                return;
            }

            // Automatic transition
            pCiA402Axis->i16State = STATE_FAULT;// Transition 14
            break;
        case STATE_FAULT:
            /* 7.30C: 清除状态位+TargetReached+FollowsCmd,保留Remote/Warning */
            StatusWord &= ~(STATUSWORD_STATE_MASK | STATUSWORD_TARGET_REACHED | STATUSWORD_DRIVE_FOLLOWS_COMMAND);
            StatusWord |= (STATUSWORD_STATE_FAULT);

            /* 锁存一次128上升沿，主站随后清零也不会丢失复位请求。 */
            if ((FaultResetActive != 0U) &&
                (s_u8FaultResetLevelAccepted[counter] == 0U))
            {
                s_u8FaultResetPending[counter] = 1U;
                s_u8FaultResetLevelAccepted[counter] = 1U;
            }

            if (s_u8FaultResetPending[counter] != 0U)
            {
                /* 底层停机完成后才能复位，禁止出现CiA402已使能而电机仍在停机的状态。 */
                if (Motor0_stcRunPar.u8Status == MOTOR_STOP &&
                    (((Motor0_stcRunPar.u32ErrorType & ERROR_POSITION_LIMIT) == 0U) ||
                     (Motor_IsPositionLimitExceeded() == 0U)))
                {
                    Motor0_stcRunPar.u32ErrorType = ERROR_NONE;
                    Motor0_stcRunPar.u8StopFlag = 0;
                    Motor0_stcProtectDc.cDCError = FALSE;
                    Motor0_stcProtectDc.cDCOver = FALSE;
                    Motor0_stcProtectDc.cDCUnder = FALSE;
                    Motor0_stcProtectDc.u8DcLatched = 0;
                    g_u16FaultRecoveryCnt = 0;
                    s_u8FaultResetPending[counter] = 0U;
                    pCiA402Axis->i16State = STATE_SWITCH_ON_DISABLED;// Transition 15
                }
                else
                {
                    Motor_CommandStop();
                }
            }
            break;

        default:    //the sate variable is set to in invalid value => rest Axis
            StatusWord = (STATUSWORD_STATE_NOTREADYTOSWITCHON);
            pCiA402Axis->i16State = STATE_NOT_READY_TO_SWITCH_ON;
            break;

        }// switch(current state)



        /*Update operational functions (the low level power supply is always TRUE*/
        switch(pCiA402Axis->i16State)
        {
        case STATE_NOT_READY_TO_SWITCH_ON:
        case STATE_SWITCH_ON_DISABLED:
        case STATE_READY_TO_SWITCH_ON:
            pCiA402Axis->bBrakeApplied = TRUE;
            pCiA402Axis->bHighLevelPowerApplied =  FALSE;
            pCiA402Axis->bAxisFunctionEnabled = FALSE;
            pCiA402Axis->bConfigurationAllowed = TRUE;
            break;
        case STATE_SWITCHED_ON:
            pCiA402Axis->bBrakeApplied = TRUE;
            pCiA402Axis->bHighLevelPowerApplied =  TRUE;
            pCiA402Axis->bAxisFunctionEnabled = FALSE;
            pCiA402Axis->bConfigurationAllowed = TRUE;
            break;
        case STATE_OPERATION_ENABLED:
        case STATE_QUICK_STOP_ACTIVE:
        case STATE_FAULT_REACTION_ACTIVE:
            pCiA402Axis->bBrakeApplied = FALSE;
            pCiA402Axis->bHighLevelPowerApplied =  TRUE;
            pCiA402Axis->bAxisFunctionEnabled = TRUE;
            pCiA402Axis->bConfigurationAllowed = FALSE;
            break;
        case STATE_FAULT:
            pCiA402Axis->bBrakeApplied = TRUE;
            pCiA402Axis->bHighLevelPowerApplied =  FALSE;
            pCiA402Axis->bAxisFunctionEnabled = FALSE;
            pCiA402Axis->bConfigurationAllowed = TRUE;
            break;
        default:
            pCiA402Axis->bBrakeApplied = TRUE;
            pCiA402Axis->bHighLevelPowerApplied =  FALSE;
            pCiA402Axis->bAxisFunctionEnabled = FALSE;
            pCiA402Axis->bConfigurationAllowed = TRUE;
            break;
        }

        if (pCiA402Axis->bHighLevelPowerApplied == TRUE)
        {
            StatusWord |= STATUSWORD_VOLTAGE_ENABLED;
        }
        else
        {
            StatusWord &= ~STATUSWORD_VOLTAGE_ENABLED;
        }

        /* bit8表示抱闸管理器状态：0=锁紧或过渡中，1=已完全释放。 */
        if (Motor_BrakeIsReleased() != 0U)
        {
            StatusWord |= STATUSWORD_MANUFACTURER_SPECIFIC;
        }
        else
        {
            StatusWord &= ~STATUSWORD_MANUFACTURER_SPECIFIC;
        }

        /*state transition finished set controlword complete bit and update status object 0x6041*/
        Statusword0x6041 = (StatusWord | STATUSWORD_REMOTE);
    }
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \param ErrorCode

 \brief    CiA402_LocalError
 \brief this function is called if an error was detected
*////////////////////////////////////////////////////////////////////////////////////////
void CiA402_LocalError(UINT16 ErrorCode)
{
    UINT16 counter = 0;
    for(counter = 0; counter < MAX_AXES; counter++)
    {
        if(LocalAxes[counter].bAxisIsActive)
        {
            /* 7.30C: 只在非故障状态才写入,避免每周期覆盖FAULT→FAULT_REACTION */
            if(LocalAxes[counter].i16State != STATE_FAULT_REACTION_ACTIVE
                && LocalAxes[counter].i16State != STATE_FAULT)
            {
                LocalAxes[counter].i16State = STATE_FAULT_REACTION_ACTIVE;
            }
            ErrorCode0x603F = ErrorCode;
        }
    }
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \brief    CiA402_DummyMotionControl
 \brief this functions provides an simple feedback functionality
*////////////////////////////////////////////////////////////////////////////////////////
void CiA402_DummyMotionControl(TCiA402Axis *pCiA402Axis)
{
    float IncFactor    = (float)0.0010922 * (float) pCiA402Axis->u32CycleTime;

    INT32 i32TargetVelocity = 0;
    /*Motion Controller shall only be triggered if application is trigger by DC Sync Signals,
    and a valid mode of operation is set*/

    /*calculate actual position */
    pCiA402Axis->fCurPosition += ((double)VelocityActualValue0x606C) * IncFactor;
    PositionActualValue0x6064 = (INT32)(pCiA402Axis->fCurPosition);


    if(pCiA402Axis->bAxisFunctionEnabled &&
    pCiA402Axis->bLowLevelPowerApplied &&
    pCiA402Axis->bHighLevelPowerApplied &&
    !pCiA402Axis->bBrakeApplied)
    {
        if((SoftwarePositionLimit0x607D.MaxPositionLimit> PositionActualValue0x6064
            || PositionActualValue0x6064 > TargetPosition0x607A) &&
            (SoftwarePositionLimit0x607D.MinPositionLimit < PositionActualValue0x6064
            || PositionActualValue0x6064 < TargetPosition0x607A))
        {
            Statusword0x6041 &= ~STATUSWORD_INTERNAL_LIMIT;

            switch(ModesOfOperationDisplay0x6061)
            {
            case CYCLIC_SYNC_POSITION_MODE:
                    if (IncFactor != 0)
                    {
                        i32TargetVelocity = (TargetPosition0x607A - PositionActualValue0x6064) / ((long)IncFactor);
                    }
                    else
                    {
                        i32TargetVelocity = 0;
                    }
                break;
            case CYCLIC_SYNC_VELOCITY_MODE:
                    if (pCiA402Axis->i16State == STATE_OPERATION_ENABLED)
                    {
                        i32TargetVelocity = TargetVelocity0x60FF;
                    }
                    else
                    {
                        i32TargetVelocity = 0;
                    }
                break;
            default:
                break;
            }
        }
        else
        {
            Statusword0x6041 |= STATUSWORD_INTERNAL_LIMIT;
        }
    }
    VelocityActualValue0x606C= i32TargetVelocity;

    /*Accept new mode of operation*/
    ModesOfOperationDisplay0x6061 = ModesOfOperation0x6060;

}
/////////////////////////////////////////////////////////////////////////////////////////
/**
 \return TRUE if moving on predefined ramp is finished

 \brief    CiA402-TransitionAction
 \brief this function shall calculate the desired Axis input values to move on a predefined ramp
 \brief if the ramp is finished return TRUE
*////////////////////////////////////////////////////////////////////////////////////////
BOOL CiA402_TransitionAction(INT16 Characteristic,TCiA402Axis *pCiA402Axis)
{
   switch(Characteristic)
   {

   case SLOW_DOWN_RAMP:
#if _WIN32
      #pragma message ("Warning: Implement slowdown ramp")
#else
      #warning "Implement slowdown ramp"
#endif
      return TRUE;
      break;
   case QUICKSTOP_RAMP:
      if (pCiA402Axis->i16State == STATE_QUICK_STOP_ACTIVE)
         return CiA402_RunQuickStop(pCiA402Axis);
      return TRUE; /* 保持原故障反应流程，不在故障状态强制闭环减速。 */
   case STOP_ON_CURRENT_LIMIT:
#if _WIN32
      #pragma message ("Warning: Implement slowdown on current limit ramp")
#else
      #warning "Implement slowdown on current limit ramp"
#endif
      return TRUE;
      break;
   case STOP_ON_VOLTAGE_LIMIT:
#if _WIN32
      #pragma message ("Warning: Implement slowdown on voltage limit ramp")
#else
      #warning "Implement slowdown on voltage limit ramp"
#endif
      return TRUE;
      break;
   default:
      break;
   }
    return FALSE;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \brief    CiA402-Application
 \brief check if a state transition is pending and pass desired ramp-code to CiA402TransitionAction()
 \brief if this functions returns true the state transition is finished.
*////////////////////////////////////////////////////////////////////////////////////////
uint16_t CIA402_Debug_Close = 1;//临时使用的YQY.030035_260414
void CiA402_Application(TCiA402Axis *pCiA402Axis)
{
    uint8_t drive_control_allowed;
    uint8_t quick_stop_cycle =
        ((pCiA402Axis->i16State == STATE_QUICK_STOP_ACTIVE) ||
         (pCiA402Axis->u16PendingOptionCode == 0x605A)) ? 1U : 0U;

    /*clear "Drive follows the command value" flag if the target values from the master overwritten by the local application*/
    /* 7.30C: FAULT状态下不设置bit12(DriveFollowsCommand) */
    if(pCiA402Axis->i16State == STATE_FAULT || pCiA402Axis->i16State == STATE_FAULT_REACTION_ACTIVE)
    {
        Statusword0x6041 &= ~STATUSWORD_DRIVE_FOLLOWS_COMMAND;
    }
    else if(pCiA402Axis->u16PendingOptionCode != 0 &&
        (ModesOfOperationDisplay0x6061 == CYCLIC_SYNC_POSITION_MODE ||
				 ModesOfOperationDisplay0x6061 == PROFILE_POSITION_MODE     ||
        ModesOfOperationDisplay0x6061 == CYCLIC_SYNC_VELOCITY_MODE))
    {
        Statusword0x6041 &= ~ STATUSWORD_DRIVE_FOLLOWS_COMMAND;
    }
    else
    {
        Statusword0x6041 |= STATUSWORD_DRIVE_FOLLOWS_COMMAND;
    }


    switch(pCiA402Axis->u16PendingOptionCode)
    {
    case 0x605A:
        /*state transition 11 is pending analyse shutdown option code (0x605A)*/
        {
            UINT16 ramp = QuickStopOptionCode0x605A;

            if (pCiA402Axis->i16State != STATE_QUICK_STOP_ACTIVE)
            {
                CiA402_ResetQuickStop(pCiA402Axis);
                pCiA402Axis->u16PendingOptionCode = 0U;
                break;
            }


            /*masked and execute specified quick stop ramp characteristic */
            if(QuickStopOptionCode0x605A > 4 && QuickStopOptionCode0x605A <9)
            {
                    if (QuickStopOptionCode0x605A == 5)
                    {
                        ramp = 1;
                    }
                if (QuickStopOptionCode0x605A == 6)
                {
                    ramp = 2;
                }
                if (QuickStopOptionCode0x605A == 7)
                {
                    ramp = 3;
                }
                if (QuickStopOptionCode0x605A == 8)
                {
                    ramp = 4;
                }
            }

            if(CiA402_TransitionAction(ramp,pCiA402Axis))
            {
                /*quick stop ramp is finished complete state transition*/
                pCiA402Axis->u16PendingOptionCode = 0x0;
                if(QuickStopOptionCode0x605A > 0 && QuickStopOptionCode0x605A < 5)
                {
                    pCiA402Axis->i16State = STATE_SWITCH_ON_DISABLED;    //continue state transition 12
                }
                else if (QuickStopOptionCode0x605A > 4 && QuickStopOptionCode0x605A < 9)
                {
                    Statusword0x6041 |= STATUSWORD_TARGET_REACHED;
                }
            }
        }
        break;
    case 0x605B:
        /*state transition 8 is pending analyse shutdown option code (0x605B)*/
        {
            if(CiA402_TransitionAction(ShutdownOptionCode0x605B,pCiA402Axis))
            {
                /*shutdown ramp is finished complete state transition*/
                pCiA402Axis->u16PendingOptionCode = 0x0;
                pCiA402Axis->i16State = STATE_READY_TO_SWITCH_ON;    //continue state transition 8
            }
        }
        break;
    case 0x605C:
        /*state transition 5 is pending analyse Disable operation option code (0x605C)*/
        {
            if(CiA402_TransitionAction(DisableOperationOptionCode0x605C,pCiA402Axis))
            {
                /*disable operation ramp is finished complete state transition*/
                pCiA402Axis->u16PendingOptionCode = 0x0;
                pCiA402Axis->i16State = STATE_SWITCHED_ON;    //continue state transition 5
            }
        }
        break;

    case 0x605E:
        /*state transition 14 is pending analyse Fault reaction option code (0x605E)*/
        {
            if(CiA402_TransitionAction(FaultReactionOptionCode0x605E,pCiA402Axis))
            {
                /*fault reaction ramp is finished complete state transition*/
                pCiA402Axis->u16PendingOptionCode = 0x0;
                pCiA402Axis->i16State = STATE_FAULT;    //continue state transition 14
            }
        }
        break;
    default:
        //pending transition code is invalid => values from the master are used
        /* 7.30C: FAULT状态下不设bit12(已由上述FAULT检查清除) */
        if(pCiA402Axis->i16State != STATE_FAULT && pCiA402Axis->i16State != STATE_FAULT_REACTION_ACTIVE)
        {
            Statusword0x6041 |= STATUSWORD_DRIVE_FOLLOWS_COMMAND;
        }
        break;
    }
    /* CAN/USB与EtherCAT复用同一个抱闸管理器；目标分别由各自周期维护。 */
    drive_control_allowed =
        (ControlAuthority0x5000 == MOTOR_CONTROL_AUTHORITY_ETHERCAT ||
         CiA402_IsLocalControlSource()) ? 1U : 0U;
    /* 抱闸请求由周期状态机维护，不依赖DC运动控制继续运行。 */
    Motor_BrakeSetEthercatRequest(drive_control_allowed,
        ((pCiA402Axis->bBrakeApplied == FALSE) &&
         (CiA402_IsMotionMode(ModesOfOperation0x6060) != 0U)) ? 1U : 0U);

    /* CAN/USB的PV/PP目标由PrmTrial下发，不能被EtherCAT目标再次覆盖。 */
    if(ControlAuthority0x5000 == MOTOR_CONTROL_AUTHORITY_ETHERCAT && bDcSyncActive
        && (pCiA402Axis->u32CycleTime != 0)
        && ((SupportedDriveModes0x6502 >> (ModesOfOperation0x6060 - 1)) & 0x1)) //Mode of Operation (0x6060) - 1 specifies the Bit within Supported Drive Modes (0x6502)
    {
        // CiA402_DummyMotionControl(pCiA402Axis);
        if(CIA402_Debug_Close)//替换掉例程中对应的 YQY.030035_260407
        {
            if (quick_stop_cycle == 0U)
                CiA402_RealMotionControl(pCiA402Axis);
        }
    }
    
    CiA402_RealMotionFeedBack(pCiA402Axis);

    //防止切换模式后模式没有正确归零 YQYQ.030035_260414
    if((drive_control_allowed != 0U) &&
       (pCiA402Axis->i16State != STATE_OPERATION_ENABLED) &&
       (quick_stop_cycle == 0U) &&
       CIA402_Debug_Close &&
       (Motor_BrakeNeedsTorqueHold() == 0U))
    {
        /*clear target values if the drive is not in operation enabled state*/
        Motor_CommandStop();
    }

}


/////////////////////////////////////////////////////////////////////////////////////////
/**
 \param     index                 index of the requested object.
 \param     subindex                subindex of the requested object.
 \param     dataSize                received data size of the SDO Download
 \param     pObjEntry            handle to the dictionary object returned by
                                     OBJ_GetObjectHandle which was called before
 \param    pData                    Pointer to the buffer where the written data can be copied from
 \param    bCompleteAccess    Indicates if a complete write of all subindices of the
                                     object shall be done or not

 \return    result of the write operation (0 (success) or an abort code (ABORTIDX_.... defined in
            sdosrv.h))

 \brief    This function writes "Configured Modules" Object 0xF030
*////////////////////////////////////////////////////////////////////////////////////////

/* 0x2010：写1保存当前位置为机械零点；读返回已保存的Q19偏移。 */
UINT8 Write0x2010(UINT16 index, UINT8 subindex, UINT32 dataSize, UINT16 MBXMEM *pData, UINT8 bCompleteAccess)
{
    UINT32 command;
    (void)index;
    if (bCompleteAccess)
        return ABORTIDX_COMPLETE_ACCESS_NOT_SUPPORTED;
    if (subindex != 0U)
        return ABORTIDX_SUBINDEX_NOT_EXISTING;
    if (dataSize != 4U)
        return ABORTIDX_PARAM_LENGTH_ERROR;

    command = (UINT32)SWAPWORD(pData[0]) |
              ((UINT32)SWAPWORD(pData[1]) << 16);
    if (command > 1U)
        return ABORTIDX_VALUE_EXCEEDED;
    if (command == 0U)
        return 0U;

    Motor0_u8MechZeroWriteOk = 0U;
    if ((ControlAuthority0x5000 != MOTOR_CONTROL_AUTHORITY_ETHERCAT) ||
        (LocalAxes[0].i16State == STATE_OPERATION_ENABLED) ||
        (LocalAxes[0].bAxisFunctionEnabled != FALSE) ||
        ((ControlWord0x6040 & 0x0008U) != 0U) ||
        (sElecCalib != 0U) || (Motor0_MechZeroCanSet() == 0U))
        return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;

    return Motor0_MechZeroSaveCurrent() ? 0U : ABORTIDX_HARDWARE_ERROR;
}

/* 0x2018：请求校准前检查控制权和停机条件。 */
UINT8 Write0x2018(UINT16 index, UINT8 subindex, UINT32 dataSize, UINT16 MBXMEM *pData, UINT8 bCompleteAccess)
{
    UINT8 request;
    (void)index;
    if (bCompleteAccess)
        return ABORTIDX_COMPLETE_ACCESS_NOT_SUPPORTED;
    if (subindex != 0U)
        return ABORTIDX_SUBINDEX_NOT_EXISTING;
    if (dataSize != 1U)
        return ABORTIDX_PARAM_LENGTH_ERROR;

    request = (UINT8)(SWAPWORD(pData[0]) & 0xFFU);
    if (request > 1U)
        return ABORTIDX_VALUE_EXCEEDED;
    if (ControlAuthority0x5000 != MOTOR_CONTROL_AUTHORITY_ETHERCAT)
        return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;
    if (request == 0U)
    {
        sElecCalib = 0U;
        return 0U;
    }
    if (sElecCalib != 0U)
        return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;

    return Motor_RequestElecAngleCalibration() ? 0U :
        ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;
}

/* 0x2013：0锁存受控停机合闸，1恢复自动管理；不改Controlword，不直接操作BK。 */
UINT8 Write0x2013(UINT16 index, UINT8 subindex, UINT32 dataSize, UINT16 MBXMEM *pData, UINT8 bCompleteAccess)
{
    UINT8 request;
    (void)index;
    if (bCompleteAccess)
        return ABORTIDX_COMPLETE_ACCESS_NOT_SUPPORTED;
    if (subindex != 0U)
        return ABORTIDX_SUBINDEX_NOT_EXISTING;
    if (dataSize != 1U)
        return ABORTIDX_PARAM_LENGTH_ERROR;
    request = (UINT8)(SWAPWORD(pData[0]) & 0xFFU);
    if (request > 1U)
        return ABORTIDX_VALUE_EXCEEDED;

#if (BK_HARDWRAD_ENABLE == 0U)
    return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;
#else
    if ((ControlAuthority0x5000 != MOTOR_CONTROL_AUTHORITY_ETHERCAT) ||
        (LocalAxes[0].i16State != STATE_OPERATION_ENABLED) ||
        (Set_RunMode == ZERO_ALIGN_MODE) || (sElecCalib != 0) ||
        (CIA402_Debug_Close == 0U))
        return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;

    /* 必须先完成合闸和封波，不能写1中途取消减速而恢复旧运动。 */
    if ((request != 0U) && (Motor0_u8EthercatBrakeControl == 0U) &&
        ((Motor_BrakeIsEngaged() == 0U) ||
         (Motor0_stcRunPar.u8Status != MOTOR_STOP) || (Set_RunMode != RUN_MODE) ||
         (Motor0_stcRunPar.u32ErrorType != ERROR_NONE)))
        return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;

    Motor0_u8EthercatBrakeControl = request;
    return 0U;
#endif
}



/*-----------------------------------------------------------------------------------------
------
------    generic functions
------
-----------------------------------------------------------------------------------------*/
/////////////////////////////////////////////////////////////////////////////////////////
/**
 \brief    The function is called when an error state was acknowledged by the master

*////////////////////////////////////////////////////////////////////////////////////////

/* Prepare byte-aligned PDO copy entries when starting SAFEOP inputs. XMC4800 is
 * little-endian; byte copies avoid unaligned 32-bit process-buffer accesses. */
#define CIA402_MAX_PDO_ENTRIES 30

typedef struct
{
    UINT8 *pObject;
    UINT16 ByteLength;
} TCiA402MappedEntry;

static TCiA402MappedEntry InputEntries[CIA402_MAX_PDO_ENTRIES];
static TCiA402MappedEntry OutputEntries[CIA402_MAX_PDO_ENTRIES];
static UINT16 InputEntryCount;
static UINT16 OutputEntryCount;
static UINT16 InputByteSize;

static UINT16 CiA402_BuildMapping(UINT16 AssignCount, const UINT16 *pAssign,
    BOOL IsInput, TCiA402MappedEntry *pEntries, UINT16 *pCount, UINT16 *pSize)
{
    UINT16 i;
    UINT16 Count = 0;
    UINT32 ByteSize = 0;
    UINT16 Error = IsInput ? ALSTATUSCODE_INVALIDINPUTMAPPING : ALSTATUSCODE_INVALIDOUTPUTMAPPING;
    UINT16 RequiredAccess = IsInput ? OBJACCESS_TXPDOMAPPING : OBJACCESS_RXPDOMAPPING;
    UINT16 FirstIndex = IsInput ? 0x1A00 : 0x1600;

    if (AssignCount > 2)
        return Error;

    for (i = 0; i < AssignCount; i++)
    {
        OBJCONST TOBJECT OBJMEM *pMap;
        UINT16 MapCount;
        UINT16 j;
        if (pAssign[i] < FirstIndex || pAssign[i] > FirstIndex + 2)
            return Error;
        pMap = OBJ_GetObjectHandle(pAssign[i]);
        if (pMap == NULL || pMap->pVarPtr == NULL)
            return Error;
        HMEMCPY(&MapCount, pMap->pVarPtr, SIZEOF(MapCount));
        if (MapCount > (pMap->ObjDesc.ObjFlags & OBJFLAGS_MAXSUBINDEXMASK))
            return Error;

        for (j = 1; j <= MapCount; j++)
        {
            UINT32 Mapping;
            UINT16 Index;
            UINT8 SubIndex;
            UINT16 Bits;
            UINT16 Offset;
            UINT8 *pObject = NULL;
            OBJCONST TOBJECT OBJMEM *pEntryObject;
            OBJCONST TSDOINFOENTRYDESC OBJMEM *pDesc;
            HMEMCPY(&Mapping, (UINT8 *)pMap->pVarPtr +
                (OBJ_GetEntryOffset((UINT8)j, pMap) >> 3), SIZEOF(Mapping));
            /* SSC Tool emits unused slots as zero-length padding. */
            if (Mapping == 0)
                continue;
            Bits = (UINT16)(Mapping & 0xFF);
            Index = (UINT16)(Mapping >> 16);
            SubIndex = (UINT8)(Mapping >> 8);
            if (Bits == 0 || (Bits & 7) != 0 || Count >= CIA402_MAX_PDO_ENTRIES)
                return Error;
            if (Index != 0)
            {
                pEntryObject = OBJ_GetObjectHandle(Index);
                if (pEntryObject == NULL || pEntryObject->pVarPtr == NULL ||
                    SubIndex > (pEntryObject->ObjDesc.ObjFlags & OBJFLAGS_MAXSUBINDEXMASK))
                    return Error;
                /* Configuration writes require PrmSscWrite validation; direct
                 * RxPDO byte copies cannot execute that transaction. */
                if (!IsInput && pEntryObject->Write == PrmSscWrite)
                    return Error;
                pDesc = OBJ_GetEntryDesc(pEntryObject, SubIndex);
                Offset = OBJ_GetEntryOffset(SubIndex, pEntryObject);
                if (pDesc->BitLength != Bits || (pDesc->ObjAccess & RequiredAccess) == 0 ||
                    (Offset & 7) != 0)
                    return Error;
                pObject = (UINT8 *)pEntryObject->pVarPtr + (Offset >> 3);
            }
            else if (SubIndex != 0)
                return Error;
            pEntries[Count].pObject = pObject;
            pEntries[Count].ByteLength = Bits >> 3;
            Count++;
            ByteSize += Bits >> 3;
        }
    }
    if (ByteSize > (IsInput ? MAX_PD_INPUT_SIZE : MAX_PD_OUTPUT_SIZE))
        return Error;
    *pCount = Count;
    *pSize = (UINT16)ByteSize;
    return ALSTATUSCODE_NOERROR;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
\return     0(ALSTATUSCODE_NOERROR), or an invalid mapping error
\param      pInputSize  pointer to save the input process data length
\param      pOutputSize pointer to save the output process data length

\brief      Calculate process data sizes from SM-PDO assignments and PDO mappings.
*////////////////////////////////////////////////////////////////////////////////////////

void    APPL_AckErrorInd(UINT16 stateTrans)
{
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \return    AL Status Code (see ecatslv.h ALSTATUSCODE_....)

 \brief    The function is called in the state transition from INIT to PREOP when
           all general settings were checked to start the mailbox handler. This function
           informs the application about the state transition, the application can refuse
           the state transition when returning an AL Status error code.
           The return code NOERROR_INWORK can be used, if the application cannot confirm
           the state transition immediately, in that case the application need to be complete 
           the transition by calling ECAT_StateChange.

*////////////////////////////////////////////////////////////////////////////////////////

UINT16 APPL_StartMailboxHandler(void)
{
    return ALSTATUSCODE_NOERROR;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \return     0, NOERROR_INWORK

 \brief    The function is called in the state transition from PREEOP to INIT
           to stop the mailbox handler. This functions informs the application
           about the state transition, the application cannot refuse
           the state transition.

*////////////////////////////////////////////////////////////////////////////////////////

UINT16 APPL_StopMailboxHandler(void)
{
    FWUPDATE_StateTransitionInit();

    return ALSTATUSCODE_NOERROR;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \param    pIntMask    pointer to the AL Event Mask which will be written to the AL event Mask
                        register (0x204) when this function is succeeded. The event mask can be adapted
                        in this function
 \return    AL Status Code (see ecatslv.h ALSTATUSCODE_....)

 \brief    The function is called in the state transition from PREOP to SAFEOP when
             all general settings were checked to start the input handler. This function
             informs the application about the state transition, the application can refuse
             the state transition when returning an AL Status error code.
            The return code NOERROR_INWORK can be used, if the application cannot confirm
            the state transition immediately, in that case the application need to be complete 
            the transition by calling ECAT_StateChange.
*////////////////////////////////////////////////////////////////////////////////////////

UINT16 APPL_StartInputHandler(UINT16 *pIntMask)
{
    UINT32 CycleTime = 0;
    UINT16 result;
    UINT16 OutputByteSize = 0;
    (void)pIntMask;

    /* Prepare the copy addresses here; APPL_GenerateMapping only counts bytes. */
    InputEntryCount = 0;
    OutputEntryCount = 0;
    InputByteSize = 0;
    result = CiA402_BuildMapping(sRxPDOassign.u16SubIndex0, sRxPDOassign.aEntries,
        FALSE, OutputEntries, &OutputEntryCount, &OutputByteSize);
    if (result == ALSTATUSCODE_NOERROR)
        result = CiA402_BuildMapping(sTxPDOassign.u16SubIndex0, sTxPDOassign.aEntries,
            TRUE, InputEntries, &InputEntryCount, &InputByteSize);
    if (result != ALSTATUSCODE_NOERROR)
    {
        InputEntryCount = 0;
        OutputEntryCount = 0;
        InputByteSize = 0;
        return result;
    }

    LocalAxes[0].bAxisIsActive = TRUE;
    /* Fixed CSP/CSV PDOs do not carry 0x6060. The combined PDO carries it. */
    if (!CiA402_IsLocalControlSource() && sRxPDOassign.u16SubIndex0 == 1)
    {
        if (sRxPDOassign.aEntries[0] == 0x1601)
            ModesOfOperation0x6060 = CYCLIC_SYNC_POSITION_MODE;
        else if (sRxPDOassign.aEntries[0] == 0x1602)
            ModesOfOperation0x6060 = CYCLIC_SYNC_VELOCITY_MODE;
    }
    if (CiA402_IsLocalControlSource())
        return ALSTATUSCODE_NOERROR; /* 本地周期保持1000us，不读取DC周期。 */
    LocalAxes[0].u32CycleTime = 0;
    if (bDcSyncActive)
    {
        HW_EscReadDWord(CycleTime, ESC_DC_SYNC0_CYCLETIME_OFFSET);
        LocalAxes[0].u32CycleTime = SWAPDWORD(CycleTime) / 1000;
    }
    return ALSTATUSCODE_NOERROR;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \return     0, NOERROR_INWORK

 \brief    The function is called in the state transition from SAFEOP to PREEOP
             to stop the input handler. This functions informs the application
             about the state transition, the application cannot refuse
             the state transition.

*////////////////////////////////////////////////////////////////////////////////////////

UINT16 APPL_StopInputHandler(void)
{
    InputEntryCount = 0;
    OutputEntryCount = 0;
    InputByteSize = 0;
    if (!CiA402_IsLocalControlSource())
        LocalAxes[0].u32CycleTime = 0;
    return ALSTATUSCODE_NOERROR;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \return    AL Status Code (see ecatslv.h ALSTATUSCODE_....)

 \brief    The function is called in the state transition from SAFEOP to OP when
             all general settings were checked to start the output handler. This function
             informs the application about the state transition, the application can refuse
             the state transition when returning an AL Status error code.
           The return code NOERROR_INWORK can be used, if the application cannot confirm
           the state transition immediately, in that case the application need to be complete 
           the transition by calling ECAT_StateChange.
*////////////////////////////////////////////////////////////////////////////////////////

UINT16 APPL_StartOutputHandler(void)
{
    return ALSTATUSCODE_NOERROR;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
 \return     0, NOERROR_INWORK

 \brief    The function is called in the state transition from OP to SAFEOP
             to stop the output handler. This functions informs the application
             about the state transition, the application cannot refuse
             the state transition.

*////////////////////////////////////////////////////////////////////////////////////////

UINT16 APPL_StopOutputHandler(void)
{
    if (CiA402_IsLocalControlSource())
        return ALSTATUSCODE_NOERROR; /* EtherCAT输出停止不撤销CAN/USB轴或抱闸请求。 */
    /* OP输出停止时立即撤销松闸请求，不能等待DC周期再次运行。 */
    Motor_BrakeSetEthercatRequest(
        (ControlAuthority0x5000 == MOTOR_CONTROL_AUTHORITY_ETHERCAT) ? 1U : 0U, 0U);
    CiA402_StopAxesOnOutputLoss();

    return ALSTATUSCODE_NOERROR;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
\brief    Helper: Get pointer to PDO mapping object from PDO assign entry
*////////////////////////////////////////////////////////////////////////////////////////
UINT16 APPL_GenerateMapping(UINT16 *pInputSize,UINT16 *pOutputSize)
{
    UINT16 result = ALSTATUSCODE_NOERROR;
    UINT16 PDOAssignEntryCnt = 0;
    OBJCONST TOBJECT OBJMEM *pPDO = NULL;
    UINT16 PDOSubindex0 = 0;
    UINT32 *pPDOEntry = NULL;
    UINT16 PDOEntryCnt = 0;
    UINT16 InputSize = 0;
    UINT16 OutputSize = 0;

    /* Only reject assignment counts that would read beyond the arrays. */
    *pInputSize = 0;
    *pOutputSize = 0;
    if (sRxPDOassign.u16SubIndex0 > SIZEOF(sRxPDOassign.aEntries) / SIZEOF(sRxPDOassign.aEntries[0]))
        return ALSTATUSCODE_INVALIDOUTPUTMAPPING;
    if (sTxPDOassign.u16SubIndex0 > SIZEOF(sTxPDOassign.aEntries) / SIZEOF(sTxPDOassign.aEntries[0]))
        return ALSTATUSCODE_INVALIDINPUTMAPPING;

    /*Scan object 0x1C12 RXPDO assign*/
    for(PDOAssignEntryCnt = 0; PDOAssignEntryCnt < sRxPDOassign.u16SubIndex0; PDOAssignEntryCnt++)
    {
        pPDO = OBJ_GetObjectHandle(sRxPDOassign.aEntries[PDOAssignEntryCnt]);
        if(pPDO != NULL && pPDO->pVarPtr != NULL)
        {
            PDOSubindex0 = *((UINT16 *)pPDO->pVarPtr);
            if (PDOSubindex0 > (pPDO->ObjDesc.ObjFlags & OBJFLAGS_MAXSUBINDEXMASK))
            {
                OutputSize = 0;
                result = ALSTATUSCODE_INVALIDOUTPUTMAPPING;
                break;
            }
            for(PDOEntryCnt = 0; PDOEntryCnt < PDOSubindex0; PDOEntryCnt++)
            {
                pPDOEntry = (UINT32 *)((UINT16 *)pPDO->pVarPtr + (OBJ_GetEntryOffset((PDOEntryCnt+1),pPDO)>>3)/2);
                OutputSize += (UINT16)((*pPDOEntry) & 0xFF);
            }
        }
        else
        {
            /*assigned PDO was not found in object dictionary. return invalid mapping*/
            OutputSize = 0;
            result = ALSTATUSCODE_INVALIDOUTPUTMAPPING;
            break;
        }
    }
    OutputSize = (OutputSize + 7) >> 3;

    if(result == ALSTATUSCODE_NOERROR)
    {
        /*Scan Object 0x1C13 TXPDO assign*/
        for(PDOAssignEntryCnt = 0; PDOAssignEntryCnt < sTxPDOassign.u16SubIndex0; PDOAssignEntryCnt++)
        {
            pPDO = OBJ_GetObjectHandle(sTxPDOassign.aEntries[PDOAssignEntryCnt]);
            if(pPDO != NULL && pPDO->pVarPtr != NULL)
            {
                PDOSubindex0 = *((UINT16 *)pPDO->pVarPtr);
                if (PDOSubindex0 > (pPDO->ObjDesc.ObjFlags & OBJFLAGS_MAXSUBINDEXMASK))
                {
                    InputSize = 0;
                    result = ALSTATUSCODE_INVALIDINPUTMAPPING;
                    break;
                }
                for(PDOEntryCnt = 0; PDOEntryCnt < PDOSubindex0; PDOEntryCnt++)
                {
                    pPDOEntry = (UINT32 *)((UINT16 *)pPDO->pVarPtr + (OBJ_GetEntryOffset((PDOEntryCnt+1),pPDO)>>3)/2);
                    InputSize += (UINT16)((*pPDOEntry) & 0xFF);
                }
            }
            else
            {
                /*assigned PDO was not found in object dictionary. return invalid mapping*/
                InputSize = 0;
                result = ALSTATUSCODE_INVALIDINPUTMAPPING;
                break;
            }
        }
    }
    InputSize = (InputSize + 7) >> 3;

    *pInputSize = InputSize;
    *pOutputSize = OutputSize;
    return result;
}

void APPL_InputMapping(UINT16 *pData)
{
    UINT8 *pBytes = (UINT8 *)pData;
    UINT16 i;
    /* SSC prewrites inputs before APPL_StartInputHandler prepares the cache. */
    HMEMSET(pBytes, 0, InputEntryCount != 0 ? InputByteSize : nPdInputSize);
    for (i = 0; i < InputEntryCount; i++)
    {
        if (InputEntries[i].pObject != NULL)
            HMEMCPY(pBytes, InputEntries[i].pObject, InputEntries[i].ByteLength);
        pBytes += InputEntries[i].ByteLength;
    }
}

void APPL_OutputMapping(UINT16 *pData)
{
    UINT8 *pBytes = (UINT8 *)pData;
    UINT16 i;
    if (CiA402_IsLocalControlSource())
        return; /* CAN/USB持有控制权时丢弃RxPDO，TxPDO反馈仍可读取。 */
    for (i = 0; i < OutputEntryCount; i++)
    {
        if (OutputEntries[i].pObject != NULL)
            HMEMCPY(OutputEntries[i].pObject, pBytes, OutputEntries[i].ByteLength);
        pBytes += OutputEntries[i].ByteLength;
    }
}

/* 仅复用原状态机、过渡处理、抱闸和反馈；本地目标留在PrmTrial中。 */
void CiA402_LocalControlCycle(void)
{
    if (!CiA402_IsLocalControlSource())
        return;
    LocalAxes[0].u32CycleTime = 1000U;
    CiA402_StateMachine();
    if (LocalAxes[0].bAxisIsActive)
        CiA402_Application(&LocalAxes[0]);
}

void APPL_Application(void)
{
    UINT16 i;
    if (CiA402_IsLocalControlSource())
        return; /* CAN/USB只走上面的1ms入口，ESC/DC中断不操作本地轴。 */

    for(i = 0; i < MAX_AXES;i++)
    {
            if (LocalAxes[i].bAxisIsActive)
            {
                CiA402_Application(&LocalAxes[i]);
            }
    }
}



/** @} */



static UINT8 CheckScalarAccess(UINT8 subindex, UINT32 dataSize,
    UINT8 bCompleteAccess, UINT32 ExpectedSize)
{
    if (bCompleteAccess)
        return ABORTIDX_UNSUPPORTED_ACCESS;
    if (subindex != 0)
        return ABORTIDX_SUBINDEX_NOT_EXISTING;
    if (dataSize != ExpectedSize)
        return ABORTIDX_PARAM_LENGTH_ERROR;
    return 0;
}

UINT8 ModeRead(UINT16 index, UINT8 subindex, UINT32 dataSize,
    UINT16 MBXMEM *pData, UINT8 bCompleteAccess)
{
    UINT8 Result = CheckScalarAccess(subindex, dataSize, bCompleteAccess, 1);
    if (Result != 0)
        return Result;
    if (index != 0x6060 && index != 0x6061)
        return ABORTIDX_PARAM_IS_INCOMPATIBLE;
    pData[0] = SWAPWORD((UINT16)(UINT8)(index == 0x6060 ?
        ModesOfOperation0x6060 : ModesOfOperationDisplay0x6061));
    return 0;
}

UINT8 ModeWrite(UINT16 index, UINT8 subindex, UINT32 dataSize,
    UINT16 MBXMEM *pData, UINT8 bCompleteAccess)
{
    UINT8 Result = CheckScalarAccess(subindex, dataSize, bCompleteAccess, 1);
    INT8 Mode;
    if (Result != 0)
        return Result;
    if (index != 0x6060)
        return ABORTIDX_PARAM_IS_INCOMPATIBLE;
    Mode = (INT8)(SWAPWORD(pData[0]) & 0xFF);
    if (Mode != 0 && Mode != 1 && Mode != 3 && Mode != 8 && Mode != 9 && Mode != 10)
        return ABORTIDX_VALUE_EXCEEDED;
    ModesOfOperation0x6060 = Mode;
    return 0;
}
