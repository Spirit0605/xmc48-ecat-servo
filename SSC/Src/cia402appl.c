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

#define _CiA402_
#include "cia402appl.h"
#undef _CiA402_

#include "h02_app\motor_Ecat2Ctrl.h"
#include "h02_app\f_funcCode.h"

extern uint16_t g_u16FaultRecoveryCnt; // protect.c, FaultReset清零

/*--------------------------------------------------------------------------------------
------
------    local types and defines
------
--------------------------------------------------------------------------------------*/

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
        Motor_StartQuickStop(Motor_OutputRateToMotor(pAxis->Objects.objQuickStopDeclaration));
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

        pAxis->Objects.objControlWord = 0;
        pAxis->Objects.objTargetPosition = pAxis->Objects.objPositionActualValue;
        pAxis->Objects.objTargetVelocity = 0;
        pAxis->Objects.objTargetTorqueValue = 0;
        pAxis->Objects.objTorqueOffset = 0;

        pAxis->Objects.objStatusWord &= ~(STATUSWORD_STATE_MASK |
                                          STATUSWORD_VOLTAGE_ENABLED |
                                          STATUSWORD_DRIVE_FOLLOWS_COMMAND);
        pAxis->Objects.objStatusWord |= STATUSWORD_STATE_SWITCHEDONDISABLED;
    }

}

static void CiA402_StopAxesOnOutputLoss(void)
{
    CiA402_ResetAxes();

    /* EtherCAT output loss must not stop a motor owned by CAN. */
    if ((fc_controlAuthority != MOTOR_CONTROL_AUTHORITY_CAN) &&
        (Motor_BrakeNeedsTorqueHold() == 0U))
    {
        Motor_CommandStop();
    }
}

void CiA402_HandleControlAuthorityChange(void)
{
    static UINT16 previous_authority = 0xFFFFU;
    UINT16 current_authority = fc_controlAuthority;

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
UINT16 CiA402_Init(void)
{
    UINT16 result = 0;
    UINT16 AxisCnt = 0;
    UINT16 j = 0;
    UINT32 ObjectOffset = 0x800;
    UINT8 PDOOffset = 0x10;

    for(AxisCnt = 0; AxisCnt < MAX_AXES ; AxisCnt++)
    {
        /*Reset Axis buffer*/
        HMEMSET(&LocalAxes[AxisCnt],0,SIZEOF(TCiA402Axis));

        LocalAxes[AxisCnt].bAxisIsActive = FALSE;
        LocalAxes[AxisCnt].bBrakeApplied = TRUE;
        LocalAxes[AxisCnt].bLowLevelPowerApplied = TRUE;
        LocalAxes[AxisCnt].bHighLevelPowerApplied = FALSE;
        LocalAxes[AxisCnt].bAxisFunctionEnabled = FALSE;
        LocalAxes[AxisCnt].bConfigurationAllowed = TRUE;

        LocalAxes[AxisCnt].i16State = STATE_NOT_READY_TO_SWITCH_ON;
        LocalAxes[AxisCnt].u16PendingOptionCode = 0x00;

        LocalAxes[AxisCnt].fCurPosition = 0;
        LocalAxes[AxisCnt].u32CycleTime = 0;


        /***********************************
            init objects
        *************************************/

        /*set default values*/
        HMEMCPY(&LocalAxes[AxisCnt].Objects,&DefCiA402ObjectValues,CIA402_OBJECTS_SIZE);

        /***set Object offset to PDO entries***/

        /*csv/csp RxPDO*/
        for (j = 0; j < LocalAxes[AxisCnt].Objects.sRxPDOMap0.u16SubIndex0; j++)
        {
            LocalAxes[AxisCnt].Objects.sRxPDOMap0.aEntries[j] += AxisCnt* (ObjectOffset << 16);
        }

        /*csp RxPDO*/
        for (j = 0; j < LocalAxes[AxisCnt].Objects.sRxPDOMap1.u16SubIndex0; j++)
        {
            LocalAxes[AxisCnt].Objects.sRxPDOMap1.aEntries[j] += AxisCnt* (ObjectOffset << 16);
        }

        /*csv RxPDO*/
        for (j = 0; j < LocalAxes[AxisCnt].Objects.sRxPDOMap2.u16SubIndex0; j++)
        {
            LocalAxes[AxisCnt].Objects.sRxPDOMap2.aEntries[j] += AxisCnt* (ObjectOffset << 16);
        }


        /*csv/csp TxPDO*/
        for (j = 0; j < LocalAxes[AxisCnt].Objects.sTxPDOMap0.u16SubIndex0; j++)
        {
            LocalAxes[AxisCnt].Objects.sTxPDOMap0.aEntries[j] += AxisCnt* (ObjectOffset << 16);
        }

        /*csp TxPDO*/
        for (j = 0; j < LocalAxes[AxisCnt].Objects.sTxPDOMap1.u16SubIndex0; j++)
        {
            LocalAxes[AxisCnt].Objects.sTxPDOMap1.aEntries[j] += AxisCnt* (ObjectOffset << 16);
        }

        /*csv TxPDO*/
        for (j = 0; j < LocalAxes[AxisCnt].Objects.sTxPDOMap2.u16SubIndex0; j++)
        {
            LocalAxes[AxisCnt].Objects.sTxPDOMap2.aEntries[j] += AxisCnt* (ObjectOffset << 16);
        }



        /***********************************
            init objects dictionary entries
        *************************************/
        LocalAxes[AxisCnt].ObjDic = (TOBJECT *) ALLOCMEM(SIZEOF(DefCiA402AxisObjDic));
        HMEMCPY(LocalAxes[AxisCnt].ObjDic,&DefCiA402AxisObjDic,SIZEOF(DefCiA402AxisObjDic));
        {
        TOBJECT OBJMEM *pDiCEntry = LocalAxes[AxisCnt].ObjDic;

        /*adapt Object index and assign Var pointer*/
        while(pDiCEntry->Index != 0xFFFF)
        {
            switch(pDiCEntry->Index)
            {
            case 0x1600:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.sRxPDOMap0;
                break;
            case 0x1601:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.sRxPDOMap1;
                break;
            case 0x1602:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.sRxPDOMap2;
                break;
            case 0x1A00:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.sTxPDOMap0;
                break;
            case 0x1A01:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.sTxPDOMap1;
                break;
            case 0x1A02:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.sTxPDOMap2;
                break;
            case 0x603F:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objErrorCode;
                break;
            case 0x6040:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objControlWord;
                break;
            case 0x6041:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objStatusWord;
                break;
            case 0x605A:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objQuickStopOptionCode;
                break;
            case 0x605B:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objShutdownOptionCode;
                break;
            case 0x605C:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objDisableOperationOptionCode;
                break;
			case 0x605D:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objHaltOptionCode;
                break;
            case 0x605E:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objFaultReactionCode;
                break;
            case 0x6060:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objModesOfOperation;
                break;
            case 0x6061:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objModesOfOperationDisplay;
                break;
			case 0x6062:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objPositionDemandValue;
                break;
			case 0x6063:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objPositionActualInternalValue;
                break;
            case 0x6064:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objPositionActualValue;
                break;
			case 0x6065:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objFollowingErrorWindow;
                break;
			case 0x6066:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objFollowingErrorTimeOut;
                break;
			case 0x6067:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objPositionWindow;
                break;
			case 0x6068:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objPositionWindowTime;
                break;
            case 0x606C:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objVelocityActualValue;
                break;
             case 0x6071:
                 pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objTargetTorqueValue;
                 break;
            case 0x6072:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objMaxTorque;
                break;
            case 0x6077:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objTorqueActualValue;
                break;
            case 0x6078:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objCurrentActualValue;
                break;
            case 0x607A:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objTargetPosition;
                break;
			case 0x607C:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objHomeOffset;
                break;
            case 0x607D:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objSoftwarePositionLimit;
                break;
			case 0x607E:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objInvertDir;
                break;
			case 0x607F:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objMaxProfileVelocity;
                break;
			case 0x6080:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objMaxMotorSpeed;
                break;
			case 0x6081: 
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objProfileVelocity;
                break;
			case 0x6083: 
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objProfileAcceleration;
                break;
            case 0x6084: 
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objProfileDeceleration;
                break;													
            case 0x6085:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objQuickStopDeclaration;
                break;
			case 0x6098:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objHomingMethod;
                break;
			case 0x6099:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objHomingSpeeds;
                break;
			case 0x609A:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objHomingAcceleration;
                break;
            case 0x60B2:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objTorqueOffset;
                break;
            case 0x60C2:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objInterpolationTimePeriod;
                break;
			case 0x60FC:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objPosDemand;
                break;
            case 0x60FF:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objTargetVelocity;
                break;
            case 0x6502:
                pDiCEntry->pVarPtr = &LocalAxes[AxisCnt].Objects.objSupportedDriveModes;
                break;
            default :
            break;
            }//switch(pDiCEntry->Index)

            /*increment object index*/
            if (pDiCEntry->Index >= 0x1400 && pDiCEntry->Index <= 0x1BFF)    //PDO region
            {
                pDiCEntry->Index += AxisCnt* PDOOffset;
            }
            else
            {
                pDiCEntry->Index += AxisCnt* (UINT16)ObjectOffset;
            }

            pDiCEntry++;
        }//while(pDiCEntry->Index != 0xFFFF)

        }
    }// for "all active axes"

    return result;
}
/////////////////////////////////////////////////////////////////////////////////////////
/**
 \brief    CiA402_DeallocateAxis
 \brief    Remove all allocated axes resources
*////////////////////////////////////////////////////////////////////////////////////////
void CiA402_DeallocateAxis(void)
{
    UINT8 cnt = 0;

    for(cnt = 0 ; cnt < MAX_AXES ; cnt++)
    {
    /*Remove object dictionary entries*/
    if(LocalAxes[cnt].ObjDic != NULL)
    {
        TOBJECT OBJMEM *pEntry = LocalAxes[cnt].ObjDic;

        while(pEntry->Index != 0xFFFF)
        {
            COE_RemoveDicEntry(pEntry->Index);

            pEntry++;
        }

        FREEMEM(LocalAxes[cnt].ObjDic);
    }

    nPdOutputSize = 0;
    nPdInputSize = 0;

    }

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
        StatusWord = pCiA402Axis->Objects.objStatusWord;
        ControlWord6040 = pCiA402Axis->Objects.objControlWord;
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
            if(nAlStatus == STATE_OP)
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
                if(pCiA402Axis->Objects.objDisableOperationOptionCode!= DISABLE_DRIVE)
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
                    if (pCiA402Axis->Objects.objQuickStopOptionCode != DISABLE_DRIVE)
                        pCiA402Axis->u16PendingOptionCode = 0x605A;
                } else
                    if ((ControlWord6040 & CONTROLWORD_COMMAND_SHUTDOWN_MASK) == CONTROLWORD_COMMAND_SHUTDOWN)
                    {
                        if(pCiA402Axis->Objects.objShutdownOptionCode != DISABLE_DRIVE)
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

            if((pCiA402Axis->Objects.objQuickStopOptionCode != DISABLE_DRIVE) &&
                ((pCiA402Axis->Objects.objStatusWord & STATUSWORD_STATE_MASK)!= STATUSWORD_STATE_QUICKSTOPACTIVE))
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
            if(pCiA402Axis->Objects.objFaultReactionCode!= DISABLE_DRIVE)
            {
                /*fault reaction pending*/
                pCiA402Axis->u16PendingOptionCode = 0x605E;
                /* 7.30C: 先写objStatusWord,再在当前周期处理过渡,避免return跳过待处理过渡 */
                pCiA402Axis->Objects.objStatusWord = (StatusWord | STATUSWORD_REMOTE);
                /* 直接执行过渡,不依赖后续switch(u16PendingOptionCode)(已被return跳过) */
                if(CiA402_TransitionAction(pCiA402Axis->Objects.objFaultReactionCode, pCiA402Axis))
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
        pCiA402Axis->Objects.objStatusWord = (StatusWord | STATUSWORD_REMOTE);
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
            LocalAxes[counter].Objects.objErrorCode = ErrorCode;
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
    pCiA402Axis->fCurPosition += ((double)pCiA402Axis->Objects.objVelocityActualValue) * IncFactor;
    pCiA402Axis->Objects.objPositionActualValue = (INT32)(pCiA402Axis->fCurPosition);


    if(pCiA402Axis->bAxisFunctionEnabled &&
    pCiA402Axis->bLowLevelPowerApplied &&
    pCiA402Axis->bHighLevelPowerApplied &&
    !pCiA402Axis->bBrakeApplied)
    {
        if((pCiA402Axis->Objects.objSoftwarePositionLimit.i32MaxLimit> pCiA402Axis->Objects.objPositionActualValue
            || pCiA402Axis->Objects.objPositionActualValue > pCiA402Axis->Objects.objTargetPosition) &&
            (pCiA402Axis->Objects.objSoftwarePositionLimit.i32MinLimit < pCiA402Axis->Objects.objPositionActualValue
            || pCiA402Axis->Objects.objPositionActualValue < pCiA402Axis->Objects.objTargetPosition))
        {
            pCiA402Axis->Objects.objStatusWord &= ~STATUSWORD_INTERNAL_LIMIT;

            switch(pCiA402Axis->Objects.objModesOfOperationDisplay)
            {
            case CYCLIC_SYNC_POSITION_MODE:
                    if (IncFactor != 0)
                    {
                        i32TargetVelocity = (pCiA402Axis->Objects.objTargetPosition - pCiA402Axis->Objects.objPositionActualValue) / ((long)IncFactor);
                    }
                    else
                    {
                        i32TargetVelocity = 0;
                    }
                break;
            case CYCLIC_SYNC_VELOCITY_MODE:
                    if (pCiA402Axis->i16State == STATE_OPERATION_ENABLED)
                    {
                        i32TargetVelocity = pCiA402Axis->Objects.objTargetVelocity;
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
            pCiA402Axis->Objects.objStatusWord |= STATUSWORD_INTERNAL_LIMIT;
        }
    }
    pCiA402Axis->Objects.objVelocityActualValue= i32TargetVelocity;

    /*Accept new mode of operation*/
    pCiA402Axis->Objects.objModesOfOperationDisplay = pCiA402Axis->Objects.objModesOfOperation;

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
    uint8_t ethercat_control_allowed;
    uint8_t quick_stop_cycle =
        ((pCiA402Axis->i16State == STATE_QUICK_STOP_ACTIVE) ||
         (pCiA402Axis->u16PendingOptionCode == 0x605A)) ? 1U : 0U;

    /*clear "Drive follows the command value" flag if the target values from the master overwritten by the local application*/
    /* 7.30C: FAULT状态下不设置bit12(DriveFollowsCommand) */
    if(pCiA402Axis->i16State == STATE_FAULT || pCiA402Axis->i16State == STATE_FAULT_REACTION_ACTIVE)
    {
        pCiA402Axis->Objects.objStatusWord &= ~STATUSWORD_DRIVE_FOLLOWS_COMMAND;
    }
    else if(pCiA402Axis->u16PendingOptionCode != 0 &&
        (pCiA402Axis->Objects.objModesOfOperationDisplay == CYCLIC_SYNC_POSITION_MODE ||
				 pCiA402Axis->Objects.objModesOfOperationDisplay == PROFILE_POSITION_MODE     ||
        pCiA402Axis->Objects.objModesOfOperationDisplay == CYCLIC_SYNC_VELOCITY_MODE))
    {
        pCiA402Axis->Objects.objStatusWord &= ~ STATUSWORD_DRIVE_FOLLOWS_COMMAND;
    }
    else
    {
        pCiA402Axis->Objects.objStatusWord |= STATUSWORD_DRIVE_FOLLOWS_COMMAND;
    }


    switch(pCiA402Axis->u16PendingOptionCode)
    {
    case 0x605A:
        /*state transition 11 is pending analyse shutdown option code (0x605A)*/
        {
            UINT16 ramp = pCiA402Axis->Objects.objQuickStopOptionCode;

            if (pCiA402Axis->i16State != STATE_QUICK_STOP_ACTIVE)
            {
                CiA402_ResetQuickStop(pCiA402Axis);
                pCiA402Axis->u16PendingOptionCode = 0U;
                break;
            }


            /*masked and execute specified quick stop ramp characteristic */
            if(pCiA402Axis->Objects.objQuickStopOptionCode > 4 && pCiA402Axis->Objects.objQuickStopOptionCode <9)
            {
                    if (pCiA402Axis->Objects.objQuickStopOptionCode == 5)
                    {
                        ramp = 1;
                    }
                if (pCiA402Axis->Objects.objQuickStopOptionCode == 6)
                {
                    ramp = 2;
                }
                if (pCiA402Axis->Objects.objQuickStopOptionCode == 7)
                {
                    ramp = 3;
                }
                if (pCiA402Axis->Objects.objQuickStopOptionCode == 8)
                {
                    ramp = 4;
                }
            }

            if(CiA402_TransitionAction(ramp,pCiA402Axis))
            {
                /*quick stop ramp is finished complete state transition*/
                pCiA402Axis->u16PendingOptionCode = 0x0;
                if(pCiA402Axis->Objects.objQuickStopOptionCode > 0 && pCiA402Axis->Objects.objQuickStopOptionCode < 5)
                {
                    pCiA402Axis->i16State = STATE_SWITCH_ON_DISABLED;    //continue state transition 12
                }
                else if (pCiA402Axis->Objects.objQuickStopOptionCode > 4 && pCiA402Axis->Objects.objQuickStopOptionCode < 9)
                {
                    pCiA402Axis->Objects.objStatusWord |= STATUSWORD_TARGET_REACHED;
                }
            }
        }
        break;
    case 0x605B:
        /*state transition 8 is pending analyse shutdown option code (0x605B)*/
        {
            if(CiA402_TransitionAction(pCiA402Axis->Objects.objShutdownOptionCode,pCiA402Axis))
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
            if(CiA402_TransitionAction(pCiA402Axis->Objects.objDisableOperationOptionCode,pCiA402Axis))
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
            if(CiA402_TransitionAction(pCiA402Axis->Objects.objFaultReactionCode,pCiA402Axis))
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
            pCiA402Axis->Objects.objStatusWord |= STATUSWORD_DRIVE_FOLLOWS_COMMAND;
        }
        break;
    }
    /* 新 CAN 协议仅提供参数通道，控制权直接由 A2-00 参数决定。 */
    ethercat_control_allowed =
        (fc_controlAuthority == MOTOR_CONTROL_AUTHORITY_ETHERCAT) ? 1U : 0U;
    /* 抱闸请求由周期状态机维护，不依赖DC运动控制继续运行。 */
    Motor_BrakeSetEthercatRequest(ethercat_control_allowed,
        ((pCiA402Axis->bBrakeApplied == FALSE) &&
         (CiA402_IsMotionMode(pCiA402Axis->Objects.objModesOfOperation) != 0U)) ? 1U : 0U);

    if(bDcSyncActive
        && (pCiA402Axis->u32CycleTime != 0)
        && ((pCiA402Axis->Objects.objSupportedDriveModes >> (pCiA402Axis->Objects.objModesOfOperation - 1)) & 0x1)) //Mode of Operation (0x6060) - 1 specifies the Bit within Supported Drive Modes (0x6502)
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
    if((ethercat_control_allowed != 0U) &&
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
    if ((fc_controlAuthority != MOTOR_CONTROL_AUTHORITY_ETHERCAT) ||
        (LocalAxes[0].i16State == STATE_OPERATION_ENABLED) ||
        (LocalAxes[0].bAxisFunctionEnabled != FALSE) ||
        ((LocalAxes[0].Objects.objControlWord & 0x0008U) != 0U) ||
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
    if (fc_controlAuthority != MOTOR_CONTROL_AUTHORITY_ETHERCAT)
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
    if ((fc_controlAuthority != MOTOR_CONTROL_AUTHORITY_ETHERCAT) ||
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

UINT8 Write0xF030( UINT16 index, UINT8 subindex, UINT32 dataSize, UINT16 MBXMEM * pData, UINT8 bCompleteAccess )
{

    UINT16 i = subindex;
    UINT16 maxSubindex = sConfiguredModuleIdentList.u16SubIndex0;
    OBJCONST TSDOINFOENTRYDESC OBJMEM *pEntry;
    /* lastSubindex is used for complete access to make loop over the requested entries
       to be read, we initialize this variable with the requested subindex that only
       one loop will be done for a single access */
    UINT8 lastSubindex = subindex;

    if ( bCompleteAccess )
    {
        if ( subindex == 0 )
        {
            /* we change the subindex 0 */
            maxSubindex = (UINT8) pData[0];
        }

        /* we write until the maximum subindex */
        lastSubindex = (UINT8)maxSubindex;
    }
    else
        if (subindex > maxSubindex)
        {
            /* the maximum subindex is reached */
            return ABORTIDX_SUBINDEX_NOT_EXISTING;
        }
    else
    {
        /* we check the write access for single accesses here, a complete write access
           is allowed if at least one entry is writable (in this case the values for the
            read only entries shall be ignored) */
        /* we get the corresponding entry description */
        pEntry = &asEntryDesc0xF030[subindex];

        /* check if we have write access (bits 3-5 (PREOP, SAFEOP, OP) of ObjAccess)
           by comparing with the actual state (bits 1-3 (PREOP, SAFEOP, OP) of AL Status) */
        if (0 == (((UINT8) ((pEntry->ObjAccess & ACCESS_WRITE) >> 2)) & (nAlStatus & STATE_MASK) ))
        {
            /* we don't have write access */
            if ( (pEntry->ObjAccess & ACCESS_WRITE) == 0 )
            {
                /* it is a read only entry */
                return ABORTIDX_READ_ONLY_ENTRY;
            }
            else
            {
                /* we don't have write access in this state */
                return ABORTIDX_IN_THIS_STATE_DATA_CANNOT_BE_READ_OR_STORED;
            }
        }
    }

        /* we use the standard write function */
        for (i = subindex; i <= lastSubindex; i++)
        {
            /* we have to copy the entry */
            if (i == 0)
            {
                /*check if the value for subindex0 is valid */
                if(MAX_AXES < (UINT8) pData[0])
                {
                    return ABORTIDX_VALUE_TOO_GREAT;
                }

                sConfiguredModuleIdentList.u16SubIndex0 =  pData[0];

                /* we increment the destination pointer by 2 because the subindex 0 will be
                    transmitted as UINT16 for a complete access */
                pData++;
            }
            else
            {
                UINT32 CurValue = sConfiguredModuleIdentList.aEntries[(i-1)];
                UINT16 MBXMEM *pVarPtr = (UINT16 MBXMEM *) &sConfiguredModuleIdentList.aEntries[(i-1)];

                pVarPtr[0] = pData[0];
                pVarPtr[1] = pData[1];
                pData += 2;

                /*Check if valid value was written*/
                if((sConfiguredModuleIdentList.aEntries[(i-1)] != (UINT32)CSV_CSP_MODULE_ID)
                && (sConfiguredModuleIdentList.aEntries[(i-1)] != (UINT32)CSP_MODULE_ID)
                && (sConfiguredModuleIdentList.aEntries[(i-1)] != (UINT32)CSV_MODULE_ID)
                && (sConfiguredModuleIdentList.aEntries[(i-1)] != 0))
                {
                    /*write previous value*/
                    sConfiguredModuleIdentList.aEntries[(i-1)] = CurValue;

                    /*reset subindex 0 (if required)*/
                    if(sConfiguredModuleIdentList.aEntries[(i-1)] != 0)
                    {
                        sConfiguredModuleIdentList.u16SubIndex0 = i;
                    }
                    else
                    {
                        /*current entry is 0 => set subindex0 value i-1*/
                        sConfiguredModuleIdentList.u16SubIndex0 = (i-1);
                    }


                    return ABORTIDX_VALUE_EXCEEDED;
                }
           }
        }

        /*Update PDO assign objects and 0xF010 (Module Profile List)*/
        {
        UINT8 cnt = 0;

        /*Update 0xF010.0 */
        sModuleProfileInfo.u16SubIndex0 = sConfiguredModuleIdentList.u16SubIndex0;
        
        /*Update PDO assign SI0*/
        sRxPDOassign.u16SubIndex0 = sConfiguredModuleIdentList.u16SubIndex0;
        sTxPDOassign.u16SubIndex0 = sConfiguredModuleIdentList.u16SubIndex0;

        for (cnt = 0 ; cnt < sConfiguredModuleIdentList.u16SubIndex0; cnt++)
        {
            /*all Modules have the same profile number*/
/*ECATCHANGE_START(V5.13) CIA402 2*/
            sModuleProfileInfo.aEntries[cnt] = (DEVICE_PROFILE_TYPE >> 16);
/*ECATCHANGE_END(V5.13) CIA402 2*/

            switch(sConfiguredModuleIdentList.aEntries[cnt])
            {
                case CSV_CSP_MODULE_ID:
                    sRxPDOassign.aEntries[cnt] = (0x1600 +(0x10*cnt));
                    sTxPDOassign.aEntries[cnt] = (0x1A00 +(0x10*cnt));
                break;
                case CSP_MODULE_ID:
                    sRxPDOassign.aEntries[cnt] = (0x1601 +(0x10*cnt));
                    sTxPDOassign.aEntries[cnt] = (0x1A01 +(0x10*cnt));
                break;
                case CSV_MODULE_ID:
                    sRxPDOassign.aEntries[cnt] = (0x1602 +(0x10*cnt));
                    sTxPDOassign.aEntries[cnt] = (0x1A02 +(0x10*cnt));
                break;
                default:
                    sRxPDOassign.aEntries[cnt] = 0;
                    sTxPDOassign.aEntries[cnt] = 0;

                    sModuleProfileInfo.aEntries[cnt] = 0;
                break;
            }
        }
        }

    return 0;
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
    UINT32 Sync0CycleTime = 0;
    if(sConfiguredModuleIdentList.u16SubIndex0 == 0)
    {
        /* Object 0xF030 was not written before 
        * => update object 0xF010 (Module profile list) and 0xF050 (Detected Module List)*/
    
        UINT8 cnt = 0;


        /*Update 0xF010.0 */
        sModuleProfileInfo.u16SubIndex0 = sRxPDOassign.u16SubIndex0;

        /*Update 0xF050.0*/
        sDetectedModuleIdentList.u16SubIndex0 = sRxPDOassign.u16SubIndex0;
        
        for (cnt = 0 ; cnt < sRxPDOassign.u16SubIndex0; cnt++)
        {
            /*all Modules have the same profile number*/
/*ECATCHANGE_START(V5.13) CIA402 2*/
            sModuleProfileInfo.aEntries[cnt] = (DEVICE_PROFILE_TYPE >> 16);
/*ECATCHANGE_END(V5.13) CIA402 2*/

            switch((sRxPDOassign.aEntries[cnt] & 0x000F)) //get only identification of the PDO mapping object
            {
                case 0x0:   //csv/csp PDO selected
                    sDetectedModuleIdentList.aEntries[cnt] = CSV_CSP_MODULE_ID;
                break;
                case 0x1:   //csp PDO selected
                    sDetectedModuleIdentList.aEntries[cnt] = CSP_MODULE_ID;
                break;
                case 0x2:   //csv PDO selected
                    sDetectedModuleIdentList.aEntries[cnt] = CSV_MODULE_ID;
                break;

            }
            
        }
    }

    HW_EscReadDWord(Sync0CycleTime, ESC_DC_SYNC0_CYCLETIME_OFFSET);
    Sync0CycleTime = SWAPDWORD(Sync0CycleTime);

    /*Init CiA402 structure if the device is in SM Sync mode
    the CiA402 structure will be Initialized after calculation of the Cycle time*/
    if(bDcSyncActive == TRUE)
    {
        UINT16 i;
        Sync0CycleTime = Sync0CycleTime / 1000; //get cycle time in us
        for(i = 0; i< MAX_AXES;i++)
        {
                if (LocalAxes[i].bAxisIsActive)
                {
                    LocalAxes[i].u32CycleTime = Sync0CycleTime;
                }
        }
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
    /* OP输出停止时立即撤销松闸请求，不能等待DC周期再次运行。 */
    Motor_BrakeSetEthercatRequest(
        (fc_controlAuthority == MOTOR_CONTROL_AUTHORITY_ETHERCAT) ? 1U : 0U, 0U);
    CiA402_StopAxesOnOutputLoss();

    return ALSTATUSCODE_NOERROR;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
\brief    Helper: Get pointer to PDO mapping object from PDO assign entry
*////////////////////////////////////////////////////////////////////////////////////////
static TOBJ_PDOMAP* GetPDOMapPtr(UINT8 axisIndex, UINT16 pdoAssignEntry)
{
    UINT16 basePdoIndex;

    if (axisIndex >= MAX_AXES)
        return NULL;

    basePdoIndex = pdoAssignEntry - (axisIndex * 0x10);
    switch(basePdoIndex)
    {
        case 0x1600: return &LocalAxes[axisIndex].Objects.sRxPDOMap0;
        case 0x1601: return &LocalAxes[axisIndex].Objects.sRxPDOMap1;
        case 0x1602: return &LocalAxes[axisIndex].Objects.sRxPDOMap2;
        case 0x1A00: return &LocalAxes[axisIndex].Objects.sTxPDOMap0;
        case 0x1A01: return &LocalAxes[axisIndex].Objects.sTxPDOMap1;
        case 0x1A02: return &LocalAxes[axisIndex].Objects.sTxPDOMap2;
        default: return NULL;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
\brief    Helper: Resolve object index to variable pointer within axis objects.
          The objIndex must be the base index (without axis offset).
*////////////////////////////////////////////////////////////////////////////////////////
static UINT8* GetObjectVarPtr(TCiA402Axis *pAxis, UINT16 objIndex)
{
    switch(objIndex)
    {
        case 0x603F: return (UINT8*)&pAxis->Objects.objErrorCode;
        case 0x6040: return (UINT8*)&pAxis->Objects.objControlWord;
        case 0x6041: return (UINT8*)&pAxis->Objects.objStatusWord;
        case 0x605A: return (UINT8*)&pAxis->Objects.objQuickStopOptionCode;
        case 0x605B: return (UINT8*)&pAxis->Objects.objShutdownOptionCode;
        case 0x605C: return (UINT8*)&pAxis->Objects.objDisableOperationOptionCode;
        case 0x605D: return (UINT8*)&pAxis->Objects.objHaltOptionCode;
        case 0x605E: return (UINT8*)&pAxis->Objects.objFaultReactionCode;
        case 0x6060: return (UINT8*)&pAxis->Objects.objModesOfOperation;
        case 0x6061: return (UINT8*)&pAxis->Objects.objModesOfOperationDisplay;
        case 0x6062: return (UINT8*)&pAxis->Objects.objPositionDemandValue;
        case 0x6063: return (UINT8*)&pAxis->Objects.objPositionActualInternalValue;
        case 0x6064: return (UINT8*)&pAxis->Objects.objPositionActualValue;
        case 0x6065: return (UINT8*)&pAxis->Objects.objFollowingErrorWindow;
        case 0x6066: return (UINT8*)&pAxis->Objects.objFollowingErrorTimeOut;
        case 0x6067: return (UINT8*)&pAxis->Objects.objPositionWindow;
        case 0x6068: return (UINT8*)&pAxis->Objects.objPositionWindowTime;
        case 0x606C: return (UINT8*)&pAxis->Objects.objVelocityActualValue;
        case 0x6071: return (UINT8*)&pAxis->Objects.objTargetTorqueValue;
        case 0x6072: return (UINT8*)&pAxis->Objects.objMaxTorque;
        case 0x6077: return (UINT8*)&pAxis->Objects.objTorqueActualValue;
        case 0x6078: return (UINT8*)&pAxis->Objects.objCurrentActualValue;
        case 0x607A: return (UINT8*)&pAxis->Objects.objTargetPosition;
        case 0x607C: return (UINT8*)&pAxis->Objects.objHomeOffset;
        case 0x607E: return (UINT8*)&pAxis->Objects.objInvertDir;
        case 0x607F: return (UINT8*)&pAxis->Objects.objMaxProfileVelocity;
        case 0x6080: return (UINT8*)&pAxis->Objects.objMaxMotorSpeed;
        case 0x6081: return (UINT8*)&pAxis->Objects.objProfileVelocity; 
        case 0x6083: return (UINT8*)&pAxis->Objects.objProfileAcceleration; 
        case 0x6084: return (UINT8*)&pAxis->Objects.objProfileDeceleration; 
        case 0x6085: return (UINT8*)&pAxis->Objects.objQuickStopDeclaration;
        case 0x6098: return (UINT8*)&pAxis->Objects.objHomingMethod;
        case 0x609A: return (UINT8*)&pAxis->Objects.objHomingAcceleration;
        case 0x60B2: return (UINT8*)&pAxis->Objects.objTorqueOffset;
        case 0x60FC: return (UINT8*)&pAxis->Objects.objPosDemand;
        case 0x60FF: return (UINT8*)&pAxis->Objects.objTargetVelocity;
        case 0x6502: return (UINT8*)&pAxis->Objects.objSupportedDriveModes;
        default: return NULL;
    }
}

/* Validate once while entering SAFEOP. PDO mappings cannot change afterwards. */
static BOOL IsPdoMapEntryValid(UINT8 axisIndex, UINT32 mapEntry, BOOL isRxPdo)
{
    UINT16 objIndex = (UINT16)(mapEntry >> 16);
    UINT8 subIndex = (UINT8)(mapEntry >> 8);
    UINT8 bitSize = (UINT8)mapEntry;
    UINT16 baseIndex;
    UINT16 requiredAccess;
    OBJCONST TOBJECT OBJMEM *pObject;
    OBJCONST TSDOINFOENTRYDESC OBJMEM *pEntry;
    UINT8 *pVar;

    /* This implementation copies whole bytes; 0x0000 entries are padding. */
    if ((bitSize == 0U) || ((bitSize & 0x07U) != 0U))
        return FALSE;
    if (objIndex == 0U)
        return (subIndex == 0U) ? TRUE : FALSE;
    if ((axisIndex >= MAX_AXES) || (subIndex != 0U))
        return FALSE;

    pObject = OBJ_GetObjectHandle(objIndex);
    if (pObject == NULL)
        return FALSE;

    pEntry = OBJ_GetEntryDesc(pObject, subIndex);
    requiredAccess = isRxPdo ? OBJACCESS_RXPDOMAPPING : OBJACCESS_TXPDOMAPPING;
    if ((pEntry->BitLength != bitSize) ||
        ((pEntry->ObjAccess & requiredAccess) == 0U))
        return FALSE;

    baseIndex = objIndex - (axisIndex * 0x800U);
    pVar = GetObjectVarPtr(&LocalAxes[axisIndex], baseIndex);
    if ((pVar == NULL) && !isRxPdo &&
        (objIndex >= 0x2000U) && (objIndex < 0x5FFFU))
        pVar = (UINT8 *)pObject->pVarPtr;

    return (pVar != NULL) ? TRUE : FALSE;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
\return     0(ALSTATUSCODE_NOERROR), NOERROR_INWORK
\param      pInputSize  pointer to save the input process data length
\param      pOutputSize  pointer to save the output process data length

\brief    This function calculates the process data sizes from the actual SM-PDO-Assign
            and PDO mapping
*////////////////////////////////////////////////////////////////////////////////////////
UINT16 APPL_GenerateMapping(UINT16* pInputSize,UINT16* pOutputSize)
{
    UINT16 result = ALSTATUSCODE_NOERROR;
    UINT16 PDOAssignEntryCnt = 0;
    UINT8 AxisIndex = 0;
    UINT16 u16cnt = 0;
    UINT32 InputBits = 0;
    UINT32 OutputBits = 0;
    TOBJECT OBJMEM *pDiCEntry = NULL;
    TOBJ_PDOMAP *pPdoMap = NULL;


    if (sRxPDOassign.u16SubIndex0 > MAX_AXES)
        return ALSTATUSCODE_NOVALIDOUTPUTS;
    if (sTxPDOassign.u16SubIndex0 > MAX_AXES)
        return ALSTATUSCODE_NOVALIDINPUTS;

    /*Update object dictionary according to activated axis
    which axes are activated is calculated by object 0x1C12*/
    for(PDOAssignEntryCnt = 0; PDOAssignEntryCnt < sRxPDOassign.u16SubIndex0; PDOAssignEntryCnt++)
    {
        /*The PDO mapping objects are specified with an 0x10 offset => get the axis index*/
        AxisIndex = (sRxPDOassign.aEntries[PDOAssignEntryCnt] & 0xF0) >> 4;

        if(AxisIndex == PDOAssignEntryCnt)
        {
            /*Axis is mapped to process data check if axis objects need to be added to the object dictionary*/

            if(!LocalAxes[PDOAssignEntryCnt].bAxisIsActive)
            {
                /*add objects to dictionary*/
                pDiCEntry = LocalAxes[PDOAssignEntryCnt].ObjDic;

                while(pDiCEntry->Index != 0xFFFF)
                {
                    result = COE_AddObjectToDic(pDiCEntry);

                    if(result != 0)
                    {
                        return result;
                    }

                    pDiCEntry++;    //get next entry
                }

                LocalAxes[PDOAssignEntryCnt].bAxisIsActive = TRUE;
            }

        }
        else
        {
            /*Axis is not mapped to process data check if axis objects need to be removed from object dictionary*/
            if(LocalAxes[PDOAssignEntryCnt].bAxisIsActive)
            {
                /*add objects to dictionary*/
                pDiCEntry = LocalAxes[PDOAssignEntryCnt].ObjDic;

                while(pDiCEntry->Index != 0xFFFF)
                {
                    COE_RemoveDicEntry(pDiCEntry->Index);

                    pDiCEntry++;    //get next entry
                }

                LocalAxes[PDOAssignEntryCnt].bAxisIsActive = FALSE;
            }
        }
    }

    /*Scan object 0x1C12 RXPDO assign - dynamic size calculation*/
    for(PDOAssignEntryCnt = 0; PDOAssignEntryCnt < sRxPDOassign.u16SubIndex0; PDOAssignEntryCnt++)
    {            
        /*drive mode supported  
        cst(cyclic sync torque) : bit 9
        csv(cyclic sync velocity) : bit 8
        csp (cyclic sync position) : bit 7
        pv (profile velocity) : bit 2 +
        pp (profile position) : bit 0 */
        LocalAxes[PDOAssignEntryCnt].Objects.objSupportedDriveModes = CIA402_SUPPORTED_DRIVE_MODES_DEFAULT;

        AxisIndex = (sRxPDOassign.aEntries[PDOAssignEntryCnt] & 0xF0) >> 4;
        pPdoMap = GetPDOMapPtr(AxisIndex, sRxPDOassign.aEntries[PDOAssignEntryCnt]);
        if ((pPdoMap == NULL) || (pPdoMap->u16SubIndex0 > MAX_PDO_ENTRIES))
            return ALSTATUSCODE_INVALIDOUTPUTMAPPING;

        for(u16cnt = 0; u16cnt < pPdoMap->u16SubIndex0; u16cnt++)
        {
            if (!IsPdoMapEntryValid(AxisIndex, pPdoMap->aEntries[u16cnt], TRUE))
                return ALSTATUSCODE_INVALIDOUTPUTMAPPING;
            OutputBits += (UINT8)pPdoMap->aEntries[u16cnt];
        }
    }

    /*Scan Object 0x1C13 TXPDO assign - dynamic size calculation*/
    for(PDOAssignEntryCnt = 0; PDOAssignEntryCnt < sTxPDOassign.u16SubIndex0; PDOAssignEntryCnt++)
    {
        AxisIndex = (sTxPDOassign.aEntries[PDOAssignEntryCnt] & 0xF0) >> 4;
        pPdoMap = GetPDOMapPtr(AxisIndex, sTxPDOassign.aEntries[PDOAssignEntryCnt]);
        if ((pPdoMap == NULL) || (pPdoMap->u16SubIndex0 > MAX_PDO_ENTRIES))
            return ALSTATUSCODE_INVALIDINPUTMAPPING;

        for(u16cnt = 0; u16cnt < pPdoMap->u16SubIndex0; u16cnt++)
        {
            if (!IsPdoMapEntryValid(AxisIndex, pPdoMap->aEntries[u16cnt], FALSE))
                return ALSTATUSCODE_INVALIDINPUTMAPPING;
            InputBits += (UINT8)pPdoMap->aEntries[u16cnt];
        }
    }

    *pInputSize = (UINT16)(InputBits >> 3);
    *pOutputSize = (UINT16)(OutputBits >> 3);
    return result;
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
\param      pData  pointer to input process data
\brief      This function will copies the inputs from the local memory to the ESC memory
            to the hardware. Dynamic PDO: iterates mapping entries and copies by object index.
*////////////////////////////////////////////////////////////////////////////////////////
void APPL_InputMapping(UINT16* pData)
{
    UINT16 j = 0;
    UINT8 *pTmpData = (UINT8 *)pData;
    UINT8 AxisIndex;
    UINT16 u16cnt;
    TOBJ_PDOMAP *pPdoMap;
    UINT32 mapEntry;
    UINT16 objIndex;
    UINT16 baseIndex;
    UINT16 bitSize;
    UINT16 byteSize;
    UINT8 *pObjVar;

    for (j = 0; j < sTxPDOassign.u16SubIndex0; j++)
    {
        /*The Axis index is based on the PDO mapping offset (0x10)*/
        AxisIndex = ((sTxPDOassign.aEntries[j] & 0xF0) >> 4);
        pPdoMap = GetPDOMapPtr(AxisIndex, sTxPDOassign.aEntries[j]);
        if(pPdoMap == NULL) continue;

        for(u16cnt = 0; u16cnt < pPdoMap->u16SubIndex0; u16cnt++)
        {
            mapEntry = pPdoMap->aEntries[u16cnt];
            objIndex = (UINT16)(mapEntry >> 16);
            bitSize = (UINT16)(mapEntry & 0xFF);
            byteSize = bitSize >> 3;

            if(objIndex == 0x0000 || bitSize == 0)
            {
                /* Gap/padding entry - skip bytes */
                pTmpData += byteSize;
                continue;
            }

            /* Strip axis object offset to get base index */
            baseIndex = objIndex - (AxisIndex * 0x800);
            pObjVar = GetObjectVarPtr(&LocalAxes[AxisIndex], baseIndex);

            /* QXZ.030079: 轴对象没找到时, 尝试从全局厂商字典查找 (0x2000+) */
            if(pObjVar == NULL && objIndex >= 0x2000 && objIndex < 0x5FFF)
            {
                OBJCONST TOBJECT OBJMEM *pGlobalObj = OBJ_GetObjectHandle(objIndex);
                if(pGlobalObj != NULL)
                {
                    pObjVar = (UINT8 *)pGlobalObj->pVarPtr;
                }
            }

            if(pObjVar != NULL)
            {
                HMEMCPY(pTmpData, pObjVar, byteSize);
            }

            pTmpData += byteSize;
        }
    }
}

/////////////////////////////////////////////////////////////////////////////////////////
/**
\param      pData  pointer to output process data

\brief    This function will copies the outputs from the ESC memory to the local memory
            to the hardware. Dynamic PDO: iterates mapping entries and copies by object index.
*////////////////////////////////////////////////////////////////////////////////////////
void APPL_OutputMapping(UINT16* pData)
{
    UINT16 j = 0;
    UINT8 *pTmpData = (UINT8 *)pData;
    UINT8 AxisIndex;
    UINT16 u16cnt;
    TOBJ_PDOMAP *pPdoMap;
    UINT32 mapEntry;
    UINT16 objIndex;
    UINT16 baseIndex;
    UINT16 bitSize;
    UINT16 byteSize;
    UINT8 *pObjVar;

    for (j = 0; j < sRxPDOassign.u16SubIndex0; j++)
    {
        /*The Axis index is based on the PDO mapping offset (0x10)*/
        AxisIndex = ((sRxPDOassign.aEntries[j] & 0xF0) >> 4);
        pPdoMap = GetPDOMapPtr(AxisIndex, sRxPDOassign.aEntries[j]);
        if(pPdoMap == NULL) continue;

        for(u16cnt = 0; u16cnt < pPdoMap->u16SubIndex0; u16cnt++)
        {
            mapEntry = pPdoMap->aEntries[u16cnt];
            objIndex = (UINT16)(mapEntry >> 16);
            bitSize = (UINT16)(mapEntry & 0xFF);
            byteSize = bitSize >> 3;

            if(objIndex == 0x0000 || bitSize == 0)
            {
                /* Gap/padding entry - skip bytes */
                pTmpData += byteSize;
                continue;
            }

            /* Strip axis object offset to get base index */
            baseIndex = objIndex - (AxisIndex * 0x800);
            pObjVar = GetObjectVarPtr(&LocalAxes[AxisIndex], baseIndex);

            if(pObjVar != NULL)
            {
                HMEMCPY(pObjVar, pTmpData, byteSize);
            }

            pTmpData += byteSize;
        }
    }
}
/////////////////////////////////////////////////////////////////////////////////////////
/**
\brief    This function will called from the synchronisation ISR 
            or from the mainloop if no synchronisation is supported
*////////////////////////////////////////////////////////////////////////////////////////
void APPL_Application(void)
{
    UINT16 i;

    for(i = 0; i < MAX_AXES;i++)
    {
            if (LocalAxes[i].bAxisIsActive)
            {
                CiA402_Application(&LocalAxes[i]);
            }
    }
}



/** @} */

