#include <stdio.h>
#include <string.h>
#include <math.h>
#include "cia402appl.h"
#include "objdef.h"
#include "coeappl.h"
#include "ecatslv.h"
#include "PrmAccess.h"
#include "PrmDeviceInfo.h"
#include "PrmUsb.h"
#include "PrmSsc.h"
#include "PrmStore.h"
#include "PrmControl.h"
#include "PrmTrial.h"
#include "h02_app/BrakeControl.h"
#include "h02_app/motor_ctrl.h"
#include "h02_app/motor_Ecat2Ctrl.h"
#include "PrmMonitor.h"

static unsigned checks, failures;
#define CHECK(expression) do { ++checks; if (!(expression)) { \
    ++failures; printf("FAIL line=%u: %s\n", (unsigned)__LINE__, #expression); \
} } while (0)

static PRM_USB_FRAME request, response, decoded;
static PRM_USB_PARSER parser;
static uint8_t wire[PRM_USB_MAX_FRAME];

static uint16_t get16(const uint8_t *p)
{ return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static void put16(uint8_t *p, uint16_t n)
{ p[0] = (uint8_t)n; p[1] = (uint8_t)(n >> 8); }

static void begin(uint8_t command)
{
    memset(&request, 0, sizeof(request));
    request.Axis = PRM_USB_AXIS_ADDRESS;
    request.Module = PRM_USB_MODULE;
    request.Command = command;
}

static void readRequest(UINT16 number, uint8_t count)
{
    begin(PRM_USB_COMMAND_READ);
    request.Length = 4;
    put16(request.Payload, number);
    request.Payload[2] = count;
}

static void writeRequest(UINT16 number, uint8_t type, uint16_t length, uint32_t value)
{
    uint16_t i;
    begin(PRM_USB_COMMAND_WRITE);
    request.Length = (uint16_t)(6U + length + (length & 1U));
    put16(request.Payload + 1, number);
    request.Payload[3] = type;
    put16(request.Payload + 4, length);
    for (i = 0; i < length; ++i)
        request.Payload[6 + i] = (uint8_t)(value >> (8U * i));
}

static uint8_t dispatch(void)
{
    CHECK(PrmUsbHandle(&request, &response) == 1);
    return response.Payload[0];
}

static void protocolTests(void)
{
    uint16_t length, i, split, received;
    uint32_t now;
    CHECK(PrmUsbProtocolCrc((const uint8_t *)"123456789", 9) == 0x4B37);
    begin(PRM_USB_COMMAND_INFO);
    length = PrmUsbProtocolEncode(&request, wire, sizeof(wire));
    CHECK(length == 9);
    /* Requests use AA AA; CRC excludes both sync bytes. */
    wire[0] = wire[1] = 0xAA;
    for (split = 0; split <= length; ++split)
    {
        PrmUsbProtocolReset(&parser);
        received = 0;
        for (i = 0; i < split; ++i)
            received += PrmUsbProtocolFeed(&parser, wire[i], 100U, &decoded);
        for (; i < length; ++i)
            received += PrmUsbProtocolFeed(&parser, wire[i], 150U, &decoded);
        CHECK(received == 1 && decoded.Command == PRM_USB_COMMAND_INFO && decoded.Length == 0);
    }
    PrmUsbProtocolReset(&parser);
    received = 0;
    wire[length - 1] ^= 1;
    for (i = 0; i < length; ++i)
        received += PrmUsbProtocolFeed(&parser, wire[i], 0, &decoded);
    CHECK(received == 0);
    wire[length - 1] ^= 1;
    for (i = 0; i < length; ++i)
        received += PrmUsbProtocolFeed(&parser, wire[i], 1, &decoded);
    CHECK(received == 1); /* Recover from CRC corruption. */
    for (i = 0; i < length; ++i)
        received += PrmUsbProtocolFeed(&parser, wire[i], 1, &decoded);
    CHECK(received == 2); /* Concatenated requests. */

    PrmUsbProtocolReset(&parser);
    for (i = 0; i < 4; ++i)
        (void)PrmUsbProtocolFeed(&parser, wire[i], 1, &decoded);
    received = 0;
    for (; i < length; ++i)
        received += PrmUsbProtocolFeed(&parser, wire[i], 101, &decoded);
    CHECK(received == 0); /* Expired partial frame must not execute. */
    for (i = 0; i < length; ++i)
        received += PrmUsbProtocolFeed(&parser, wire[i], 102, &decoded);
    CHECK(received == 1);

    PrmUsbProtocolReset(&parser);
    received = 0;
    now = 0xFFFFFFFCUL;
    for (i = 0; i < length; ++i)
        received += PrmUsbProtocolFeed(&parser, wire[i], now++, &decoded);
    CHECK(received == 1); /* Millisecond counter wrap. */

    PrmUsbProtocolReset(&parser);
    for (i = 0; i < 7; ++i)
        (void)PrmUsbProtocolFeed(&parser, (i < 2) ? 0xAA : 0xFF, 1, &decoded);
    received = 0;
    for (i = 0; i < length; ++i)
        received += PrmUsbProtocolFeed(&parser, wire[i], 2, &decoded);
    CHECK(received == 1); /* Recover from an oversized length. */
    CHECK(PrmUsbProtocolFeed(NULL, 0, 0, &decoded) == 0);
    CHECK(PrmUsbProtocolEncode(&request, wire, 8) == 0);
}

static void serviceTests(void)
{
    static const UINT16 infoIndexes[] = {0x1008, 0x1009, 0x100A, 0x1018, 0x2000};
    static const UINT8 infoSubCounts[] = {0, 0, 0, 4, 9};
    const PRM_ATTR_T *pol = PrmAccessFind(0x607E, 0);
    const PRM_ATTR_T *mode = PrmAccessFind(0x6060, 0);
    const PRM_ATTR_T *sw = PrmAccessFind(0x100A, 0);
    const PRM_ATTR_T *status = PrmAccessFind(0x6041, 0);
    const PRM_ATTR_T *command = PrmAccessFind(0x2018, 0);
    UINT16 mailbox[2] = {0};
    uint16_t length, offset, index, entries;
    uint8_t savedCommand = ElecAngleCalibrate0x2018;
    UINT16 infoType, infoLength, infoIndex, infoSub;
    PRM_ACCESS_VALUE infoValue;
    PRM_ACCESS_STATUS infoResult;
    Motor0_stcRunPar.u8Status = MOTOR_STOP;
    LocalAxes[0].bAxisFunctionEnabled = FALSE;
    LocalAxes[0].u16PendingOptionCode = 0U;
    CHECK(pol != NULL && mode != NULL && sw != NULL && status != NULL && command != NULL);
    if (!pol || !mode || !sw || !status || !command) return;

    for (infoIndex = 0; infoIndex < 5; ++infoIndex)
        for (infoSub = 0; infoSub <= infoSubCounts[infoIndex]; ++infoSub)
        {
            infoResult = PrmDeviceInfoRead(infoIndexes[infoIndex], (UINT8)infoSub,
                &infoType, infoValue.Bytes, sizeof(infoValue.Bytes), &infoLength);
            if (infoResult != PRM_ACCESS_OK)
                printf("INFO object=%04X:%02X result=%u\n", infoIndexes[infoIndex], infoSub, (unsigned)infoResult);
            CHECK(infoResult == PRM_ACCESS_OK);
        }

    begin(PRM_USB_COMMAND_INFO);
    CHECK(dispatch() == PRM_USB_OK);
    CHECK(get16(response.Payload + 1) == 0x0013); /* No EEPROM capability. */
    CHECK(response.Payload[3] == 18);
    entries = 0;
    offset = 4;
    while (offset + 6 <= response.Length)
    {
        index = get16(response.Payload + offset);
        length = get16(response.Payload + offset + 4);
        CHECK(offset + 6 + length <= response.Length);
        if (offset + 6 + length > response.Length) break;
        if (index == 0x100A)
            CHECK(length == sizeof(DEVICE_SW_VERSION)-1 &&
                  memcmp(response.Payload + offset + 6, DEVICE_SW_VERSION, length) == 0);
        offset = (uint16_t)(offset + 6 + length);
        ++entries;
    }
    CHECK(offset == response.Length && entries == response.Payload[3]);
    length = PrmUsbProtocolEncode(&response, wire, sizeof(wire));
    CHECK(length > 64 && length <= sizeof(wire));
    CHECK(wire[0] == 0xAB && wire[1] == 0xAB);
    CHECK(7 + 2 * get16(wire + 4) + 2 == length);
    CHECK(get16(wire + length - 2) == PrmUsbProtocolCrc(wire + 2, (uint16_t)(length - 4)));
    /* 上位机集成测试直接使用真实固件服务生成的设备信息。 */
    printf("USB_INFO_RESPONSE_HEX=");
    for (index = 0; index < length; ++index)
        printf("%02X", wire[index]);
    printf("\n");

    Polarity0x607E = 0;
    writeRequest(pol->ParamNo, PRM_USB_TYPE_U8, 1, 0x80);
    CHECK(dispatch() == PRM_USB_OK && Polarity0x607E == 0x80);
    CHECK(response.Length == 7 && response.Payload[6] == 0x80);
    CHECK(OBJ_Read(0x607E, 0, 1, OBJ_GetObjectHandle(0x607E), mailbox, FALSE) == 0);
    CHECK((mailbox[0] & 0xFF) == 0x80); /* Same RAM as CoE. */
    mailbox[0] = 0x40;
    CHECK(PrmSscWrite(0x607E, 0, 1, mailbox, FALSE) == 0);
    readRequest(pol->ParamNo, 1);
    CHECK(dispatch() == PRM_USB_OK && response.Payload[7] == 0x40);

    writeRequest(pol->ParamNo, PRM_USB_TYPE_U8, 1, 0x20);
    request.Payload[0] = 1;
    CHECK(dispatch() == PRM_USB_UNSUPPORTED && Polarity0x607E == 0x40);
    CHECK(response.Length == 1); /* Save refused before the RAM write. */
    request.Payload[0] = 2;
    CHECK(dispatch() == PRM_USB_INVALID_LENGTH && Polarity0x607E == 0x40);
    writeRequest(pol->ParamNo, PRM_USB_TYPE_U16, 1, 0x20);
    CHECK(dispatch() == PRM_USB_TYPE_MISMATCH && Polarity0x607E == 0x40);
    writeRequest(pol->ParamNo, PRM_USB_TYPE_U8, 2, 0x20);
    CHECK(dispatch() == PRM_USB_INVALID_LENGTH && Polarity0x607E == 0x40);
    writeRequest(pol->ParamNo, PRM_USB_TYPE_U8, 1, 0x20);
    request.Payload[7] = 1;
    CHECK(dispatch() == PRM_USB_INVALID_LENGTH && Polarity0x607E == 0x40);
    writeRequest(status->ParamNo, PRM_USB_TYPE_U16, 2, 1);
    CHECK(dispatch() == PRM_USB_READ_ONLY);
    writeRequest(command->ParamNo, PRM_USB_TYPE_U8, 1, 1);
    CHECK(dispatch() == PRM_USB_UNSUPPORTED && ElecAngleCalibrate0x2018 == savedCommand);

    /* 未接入的 CAN、试运行和校准写入不能先改变 RAM 再返回错误。 */
    {
        const PRM_ATTR_T *trial = PrmAccessFind(0x5101, 0);
        const PRM_ATTR_T *node = PrmAccessFind(0x5001, 0);
        const PRM_ATTR_T *authority = PrmAccessFind(0x5000, 0);
        UINT16 savedTrial = TrialControlCommand0x5101;
        UINT16 savedNode = CANNodeAddress0x5001;
        UINT16 savedAuthority = ControlAuthority0x5000;
        CHECK(trial != NULL && node != NULL && authority != NULL);
        if (trial && node && authority)
        {
            writeRequest(trial->ParamNo, PRM_USB_TYPE_U16, 2, 2);
            CHECK(dispatch() == PRM_USB_CONDITION && TrialControlCommand0x5101 == savedTrial);
            writeRequest(node->ParamNo, PRM_USB_TYPE_U16, 2, 3);
            CHECK(dispatch() == PRM_USB_UNSUPPORTED && CANNodeAddress0x5001 == savedNode);
            writeRequest(authority->ParamNo, PRM_USB_TYPE_U16, 2, 1);
            CHECK(dispatch() == PRM_USB_UNSUPPORTED && ControlAuthority0x5000 == savedAuthority);
        }
    }

    ModesOfOperation0x6060 = -1;
    ModesOfOperationDisplay0x6061 = 8;
    readRequest(mode->ParamNo, 2);
    CHECK(dispatch() == PRM_USB_OK && response.Length == 12);
    CHECK(response.Payload[4] == PRM_USB_TYPE_S8 && response.Payload[7] == 0xFF &&
          response.Payload[8] == PRM_USB_TYPE_S8 && response.Payload[11] == 8);
    readRequest(sw->ParamNo, 1);
    CHECK(dispatch() == PRM_USB_OK && response.Payload[4] == PRM_USB_TYPE_STRING);
    CHECK(get16(response.Payload + 5) == sizeof(DEVICE_SW_VERSION)-1 &&
          memcmp(response.Payload + 7, DEVICE_SW_VERSION, sizeof(DEVICE_SW_VERSION)-1) == 0);
    readRequest(PrmTblCount, 1);
    CHECK(dispatch() == PRM_USB_INVALID_PARAM);
    readRequest(pol->ParamNo, 0);
    CHECK(dispatch() == PRM_USB_INVALID_LENGTH);
    readRequest(pol->ParamNo, 1);
    request.Axis = 0;
    CHECK(PrmUsbHandle(&request, &response) == 0);
    begin(PRM_USB_COMMAND_INFO);
    request.Axis = 0;
    CHECK(dispatch() == PRM_USB_OK);
    request.Axis = 2;
    CHECK(PrmUsbHandle(&request, &response) == 0);
    begin(0x7F);
    CHECK(dispatch() == PRM_USB_UNSUPPORTED);
    CHECK(PrmUsbHandle(NULL, &response) == 0);
}

static uint32_t monitorGet32(const uint8_t *Data)
{
    return (uint32_t)Data[0] | ((uint32_t)Data[1] << 8) |
           ((uint32_t)Data[2] << 16) | ((uint32_t)Data[3] << 24);
}

static void monitorTests(void)
{
    stc_motor_Run_t SavedRun = Motor0_stcRunPar;
    stc_ProtectIpm_t SavedBoard = Motor0_stcProtectIpmTemp, SavedTemp = Motor0_stcProtectMotorTemp;
    stc_TorqueSensor_t SavedSensor = TorqueSensor;
    TCiA402Axis SavedAxis = LocalAxes[0];
    INT32 SavedPosition = Motor0_stcAngleSensor.i32MechAngleValue;
    INT32 SavedTarget = Motor0_stcPosSet.i32PosAngleTargetValue;
    INT32 SavedPositionMode = Motor0_stcPosSet.i32PosCtrlEn;
    INT32 SavedIq = CV0_stcLimit.i32Q8_Iqf, SavedCurrent = CV0_stcLimit.i32Q8_IsUse;
    INT32 SavedZero = Motor0_i32MechZeroOffsetQ19, SavedOdTarget = TargetPosition0x607A;
    UINT8 SavedZeroValid = Motor0_u8MechZeroValid, SavedAl = nAlStatus;
    UINT16 SavedWord = Statusword0x6041, SavedControl = ControlWord0x6040;
    UINT16 SavedAuthority = ControlAuthority0x5000;
    INT8 SavedMode = ModesOfOperationDisplay0x6061;
    RUN_MOTOR_TYPE_ENUM SavedRunMode = Set_RunMode;
    UINT8 SavedBrake = Motor0_u8EthercatBrakeControl;
    UINT32 Sequence, Timestamp;
    UINT16 Length, Byte, State;
    static const UINT16 Words[] = {0, 0x40, 0x21, 0x23, 0x27, 7, 15, 8};
    memset(&Motor0_stcRunPar, 0, sizeof(Motor0_stcRunPar));
    Motor0_stcRunPar.i32Q0_Vbus = 22;
    Motor0_stcProtectIpmTemp.i32TempAdLpf = 2000;
    Motor0_stcProtectIpmTemp.i16Temperature = 34;
    Motor0_stcProtectMotorTemp.i32TempAdLpf = 2000;
    Motor0_stcProtectMotorTemp.i16Temperature = 28;
    TorqueSensor.u8Valid = 0;
    CV0_stcLimit.i32Q8_Iqf = CV0_stcLimit.i32Q8_IsUse = 0;
    Motor0_stcAngleSensor.i32MechAngleValue = 44448;
    Motor0_stcPosSet.i32PosCtrlEn = 0;
    Motor0_i32MechZeroOffsetQ19 = 0; Motor0_u8MechZeroValid = 1;
    TargetPosition0x607A = 44448;
    Statusword0x6041 = 0x40; ControlWord0x6040 = 0;
    ModesOfOperationDisplay0x6061 = 0; Set_RunMode = RUN_MODE;
    ControlAuthority0x5000 = 2; Motor0_u8EthercatBrakeControl = 1; nAlStatus = STATE_OP;
    PrmMonitorTick1ms();
    begin(PRM_USB_COMMAND_MONITOR);
    CHECK(dispatch() == PRM_USB_OK && response.Length == 72U);
    CHECK(response.Payload[1] == 1U && get16(response.Payload + 2U) == 0U);
    CHECK(response.Payload[16] == 8U && response.Payload[17] == 1U);
    CHECK(response.Payload[20] == 2U && get16(response.Payload + 26U) == 0x40U);
    CHECK(get16(response.Payload + 32U) == 220U && get16(response.Payload + 34U) == 340U);
    CHECK(monitorGet32(response.Payload + 48U) == 44448U && monitorGet32(response.Payload + 64U) == 0U);
    CHECK((monitorGet32(response.Payload + 12U) & (1UL << 15)) != 0U && get16(response.Payload + 38U) == 0U);
#if (BK_HARDWRAD_ENABLE == 0U)
    CHECK((monitorGet32(response.Payload + 12U) & (1UL << 7)) == 0U && response.Payload[23] == 0U);
#endif
    CHECK(response.Payload[31] == 0U && get16(response.Payload + 42U) == 0U);
    CHECK(memcmp(&SavedAxis, &LocalAxes[0], sizeof(SavedAxis)) == 0 && Statusword0x6041 == 0x40U);
    Length = PrmUsbProtocolEncode(&response, wire, sizeof(wire));
    CHECK(Length == 81U && get16(wire + 4U) == 36U);
    CHECK(PrmUsbProtocolCrc(wire + 2U, 77U) == get16(wire + 79U));
    printf("USB_MONITOR_RESPONSE_HEX=");
    for (Byte = 0; Byte < Length; ++Byte) printf("%02X", wire[Byte]);
    printf("\n");
    Sequence = monitorGet32(response.Payload + 4U); Timestamp = monitorGet32(response.Payload + 8U);
    CHECK(PrmMonitorRead(NULL, 72U) == 0U);
    memset(decoded.Payload, 0xA5, 72U);
    CHECK(PrmMonitorRead(decoded.Payload, 71U) == 0U && decoded.Payload[0] == 0xA5U);
    PrmMonitorTick1ms(); PrmMonitorTick1ms();
    CHECK(dispatch() == PRM_USB_OK && monitorGet32(response.Payload + 4U) == Sequence + 1U);
    CHECK(monitorGet32(response.Payload + 8U) == Timestamp + 2U);
    for (State = 0; State < 8U; ++State)
    {
        Statusword0x6041 = Words[State];
        CHECK(dispatch() == PRM_USB_OK && response.Payload[17] == State);
    }
    Statusword0x6041 = 0x006FU;
    CHECK(dispatch() == PRM_USB_OK && response.Payload[17] == 255U);
    Motor0_stcProtectMotorTemp.i32TempAdLpf = 0;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 14)) == 0U);
    Motor0_stcProtectMotorTemp.i32TempAdLpf = 2000;
    Motor0_stcProtectMotorTemp.i16Temperature = -12;
    CHECK(dispatch() == PRM_USB_OK && (INT16)get16(response.Payload + 36U) == -120);
#if (TorqueSensorEnable == 1U)
    TorqueSensor.u8Valid = 1; TorqueSensor.fTorqueNm = -15.3f;
    CHECK(dispatch() == PRM_USB_OK && (INT16)get16(response.Payload + 40U) == -153 && response.Payload[30] == 2U);
    TorqueSensor.fTorqueNm = 4000.0f;
    CHECK(dispatch() == PRM_USB_OK && (get16(response.Payload + 2U) & 1U) != 0U);
    CHECK((monitorGet32(response.Payload + 12U) & (1UL << 16)) != 0U && (INT16)get16(response.Payload + 40U) == 32767);
    TorqueSensor.fTorqueNm = -4000.0f;
    CHECK(dispatch() == PRM_USB_OK && (get16(response.Payload + 2U) & 1U) != 0U);
    CHECK((monitorGet32(response.Payload + 12U) & (1UL << 16)) != 0U && (INT16)get16(response.Payload + 40U) == -32768);
    TorqueSensor.fTorqueNm = NAN;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 16)) == 0U);
    CHECK(response.Payload[30] == 0U && get16(response.Payload + 40U) == 0U);
    TorqueSensor.fTorqueNm = INFINITY;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 16)) == 0U);
    CHECK(response.Payload[30] == 0U && get16(response.Payload + 40U) == 0U);
    TorqueSensor.u8Valid = 0;
#endif
    Motor0_stcRunPar.i32Q0_Vbus = 7000;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 12)) != 0U);
    CHECK(get16(response.Payload + 32U) == 65535U && (get16(response.Payload + 2U) & 1U) != 0U);
    Motor0_stcRunPar.i32Q0_Vbus = -1;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 12)) != 0U);
    CHECK(get16(response.Payload + 32U) == 0U && (get16(response.Payload + 2U) & 1U) != 0U);
    Motor0_stcRunPar.i32Q0_Vbus = 22;
    Motor0_stcRunPar.i32SpdRpmLpf = INT32_MAX;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 17)) != 0U);
    CHECK((INT32)monitorGet32(response.Payload + 44U) == INT32_MAX);
    Motor0_stcRunPar.i32SpdRpmLpf = INT32_MIN;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 17)) != 0U);
    CHECK((INT32)monitorGet32(response.Payload + 44U) == INT32_MIN);
    Motor0_stcAngleSensor.i32MechAngleValue = INT32_MIN;
    Motor0_stcPosSet.i32PosCtrlEn = 1;
    Motor0_stcPosSet.i32PosAngleTargetValue = INT32_MAX;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 22)) != 0U);
    CHECK((INT32)monitorGet32(response.Payload + 64U) == INT32_MAX);
    Motor0_stcAngleSensor.i32MechAngleValue = INT32_MAX;
    Motor0_stcPosSet.i32PosAngleTargetValue = INT32_MIN;
    CHECK(dispatch() == PRM_USB_OK && (monitorGet32(response.Payload + 12U) & (1UL << 22)) != 0U);
    CHECK((INT32)monitorGet32(response.Payload + 64U) == INT32_MIN);
    request.Length = 2U;
    CHECK(dispatch() == PRM_USB_INVALID_LENGTH && response.Length == 1U);
    begin(PRM_USB_COMMAND_MONITOR); request.Axis = 0U;
    CHECK(PrmUsbHandle(&request, &response) == 0U);
    request.Axis = 2U;
    CHECK(PrmUsbHandle(&request, &response) == 0U);
    request.Axis = PRM_USB_AXIS_ADDRESS; request.Module = 2U;
    CHECK(dispatch() == PRM_USB_UNSUPPORTED);
    Motor0_stcRunPar = SavedRun; Motor0_stcProtectIpmTemp = SavedBoard; Motor0_stcProtectMotorTemp = SavedTemp;
    TorqueSensor = SavedSensor; Motor0_stcAngleSensor.i32MechAngleValue = SavedPosition;
    Motor0_stcPosSet.i32PosAngleTargetValue = SavedTarget; Motor0_stcPosSet.i32PosCtrlEn = SavedPositionMode;
    CV0_stcLimit.i32Q8_Iqf = SavedIq; CV0_stcLimit.i32Q8_IsUse = SavedCurrent;
    Motor0_i32MechZeroOffsetQ19 = SavedZero; Motor0_u8MechZeroValid = SavedZeroValid;
    TargetPosition0x607A = SavedOdTarget; Statusword0x6041 = SavedWord; ControlWord0x6040 = SavedControl;
    ControlAuthority0x5000 = SavedAuthority; ModesOfOperationDisplay0x6061 = SavedMode;
    Set_RunMode = SavedRunMode; Motor0_u8EthercatBrakeControl = SavedBrake; nAlStatus = SavedAl;
}

/* 仿真介质有独立的缓存和掉电数据，失败注入不访问板上 Flash。 */
typedef struct
{
    UINT8 Cache[4096];
    UINT8 Flash[4096];
    UINT16 LastWrite;
    unsigned Commits;
    UINT8 Fault;
    BOOL FailRead;
    BOOL FailWrite;
} TEST_STORE;

static TEST_STORE testStore;

static BOOL testRead(void *Context, UINT16 Offset, UINT8 *Data, UINT16 Length)
{
    TEST_STORE *Store = (TEST_STORE *)Context;
    CHECK(Offset >= PRM_STORE_BASE_OFFSET &&
          (UINT32)Offset + Length <= PRM_STORE_BASE_OFFSET + 2U * PRM_STORE_SLOT_BYTES);
    if (Store->FailRead)
    {
        Store->FailRead = FALSE;
        return FALSE;
    }
    memcpy(Data, Store->Cache + Offset, Length);
    return TRUE;
}

static BOOL testWrite(void *Context, UINT16 Offset, const UINT8 *Data, UINT16 Length)
{
    TEST_STORE *Store = (TEST_STORE *)Context;
    CHECK(Offset >= PRM_STORE_BASE_OFFSET &&
          (UINT32)Offset + Length <= PRM_STORE_BASE_OFFSET + 2U * PRM_STORE_SLOT_BYTES);
    if (Store->FailWrite)
    {
        Store->FailWrite = FALSE;
        return FALSE;
    }
    memcpy(Store->Cache + Offset, Data, Length);
    Store->LastWrite = Offset;
    return TRUE;
}

static BOOL testCommit(void *Context)
{
    TEST_STORE *Store = (TEST_STORE *)Context;
    ++Store->Commits;
    if (Store->Fault == 1U)
    {
        return FALSE;
    }
    if (Store->Fault == 2U)
    {
        /* 模拟只写入下一份记录的一部分后掉电，旧记录应仍可恢复。 */
        memcpy(Store->Flash + Store->LastWrite, Store->Cache + Store->LastWrite, 30U);
        return FALSE;
    }
    memcpy(Store->Flash, Store->Cache, sizeof(Store->Flash));
    if (Store->Fault == 3U)
    {
        Store->Flash[Store->LastWrite + 40U] ^= 1U;
        Store->Cache[Store->LastWrite + 40U] ^= 1U;
    }
    if (Store->Fault == 4U)
    {
        /* Flash 已成功，只是后续读回失败：错误不能等同于“没有保存”。 */
        Store->FailRead = TRUE;
    }
    return TRUE;
}

static const PRM_STORE_BACKEND testBackend =
{
    &testStore, sizeof(testStore.Cache), testRead, testWrite, testCommit
};

static void testDefaults(void)
{
    UINT16 Number;
    PRM_ACCESS Access;
    PRM_ACCESS_VALUE Value;
    PRM_ACCESS_CONTEXT Context = { &LocalAxes[0], NULL, NULL };
    for (Number = 0U; Number < PrmTblCount; ++Number)
    {
        const PRM_ATTR_T *Attribute = PrmAccessGetByNo(Number);
        if (Attribute->eepromIndex == PRM_EEPROM_INDEX_NONE)
        {
            continue;
        }
        CHECK(Attribute->DataLength <= 4U && Attribute->DataType != DEFTYPE_VISIBLESTRING);
        memset(&Value, 0, sizeof(Value));
        memcpy(Value.Bytes, &Attribute->DefaultValue.Integer, Attribute->DataLength);
        Access.Attribute = Attribute;
        Access.Context = &Context;
        Access.ExpectedRam = NULL;
        Access.ArrayIdx = 0U;
        CHECK(PrmAccessLoad(&Access, Value.Bytes, Attribute->DataLength) == PRM_ACCESS_OK);
    }
    Motor0_stcRunPar.u8Status = MOTOR_STOP;
    LocalAxes[0].bAxisFunctionEnabled = FALSE;
    LocalAxes[0].u16PendingOptionCode = 0U;
    nAlStatus = STATE_PREOP;
}

static void testEmptyStore(void)
{
    memset(&testStore, 0, sizeof(testStore));
    memset(testStore.Cache, 0xFF, sizeof(testStore.Cache));
    /* SII 和三个校准记录所在区域用不同数据保护，任何越界都应被发现。 */
    memset(testStore.Cache, 0x5A, PRM_STORE_BASE_OFFSET);
    memset(testStore.Cache + PRM_STORE_BASE_OFFSET + 2U * PRM_STORE_SLOT_BYTES,
           0xA5, sizeof(testStore.Cache) - PRM_STORE_BASE_OFFSET - 2U * PRM_STORE_SLOT_BYTES);
    memcpy(testStore.Flash, testStore.Cache, sizeof(testStore.Flash));
    testDefaults();
    CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK);
    CHECK(PrmStoreIsReady() && PrmStoreGetState() == PRM_STORE_READY &&
          (PrmStoreGetStatus() & PRM_STORE_HAS_RECORD) == 0U);
    CHECK(testStore.Commits == 0U);
}

static void testPowerCycle(void)
{
    memcpy(testStore.Cache, testStore.Flash, sizeof(testStore.Cache));
    testStore.Fault = 0U;
    testDefaults();
}

static UINT8 testSave(const PRM_ATTR_T *Attribute, UINT8 Type, UINT32 Value)
{
    writeRequest(Attribute->ParamNo, Type, Attribute->DataLength, Value);
    request.Payload[0] = 1U;
    return dispatch();
}

static UINT32 testCrc32(const UINT8 *Data)
{
    UINT32 Result = 0xFFFFFFFFUL;
    UINT16 Position;
    UINT8 Bit;
    for (Position = 0U; Position < PRM_STORE_SLOT_BYTES; ++Position)
    {
        Result ^= (Position >= 20U && Position < 24U) ? 0U : Data[Position];
        for (Bit = 0U; Bit < 8U; ++Bit)
        {
            Result = (Result >> 1) ^ ((Result & 1U) ? 0xEDB88320UL : 0U);
        }
    }
    return Result ^ 0xFFFFFFFFUL;
}

static void testPut32(UINT8 *Data, UINT32 Value)
{
    unsigned i;
    for (i = 0U; i < 4U; ++i)
    {
        Data[i] = (UINT8)(Value >> (8U * i));
    }
}

static void storeTests(void)
{
    const PRM_ATTR_T *pol = PrmAccessFind(0x607E, 0);
    const PRM_ATTR_T *kp = PrmAccessFind(0x2030, 0);
    const PRM_ATTR_T *velocity = PrmAccessFind(0x6081, 0);
    const PRM_ATTR_T *minimum = PrmAccessFind(0x607D, 1);
    const PRM_ATTR_T *maximum = PrmAccessFind(0x607D, 2);
    const PRM_ATTR_T *authority = PrmAccessFind(0x5000, 0);
    PRM_ACCESS_VALUE Value;
    UINT32 UnsavedVelocity = 999U;
    UINT16 Position;
    unsigned Commits;
    INT32 RaisedMinimum, RaisedMaximum;
    UINT8 Fault;
    CHECK(pol && kp && velocity && minimum && maximum && authority);
    if (!pol || !kp || !velocity || !minimum || !maximum || !authority) return;
    testEmptyStore();
    begin(PRM_USB_COMMAND_INFO);
    CHECK(dispatch() == PRM_USB_OK && get16(response.Payload + 1) == 0x001B);
    {
        UINT16 WireLength, Byte;
        WireLength = PrmUsbProtocolEncode(&response, wire, sizeof(wire));
        CHECK(WireLength != 0U);
        printf("USB_INFO_STORE_READY_HEX=");
        for (Byte = 0U; Byte < WireLength; ++Byte)
            printf("%02X", wire[Byte]);
        printf("\n");
    }

    /* 普通配置可写，但只读、动作请求、运行中修改仍应拒绝。 */
    writeRequest(kp->ParamNo, PRM_USB_TYPE_S32, 4U, 100U);
    CHECK(dispatch() == PRM_USB_OK && SpeedLoopKp0x2030 == 100);
    CHECK(testSave(kp, PRM_USB_TYPE_S32, 200U) == PRM_USB_UNSUPPORTED && SpeedLoopKp0x2030 == 100);
    Motor0_stcRunPar.u8Status = MOTOR_RUNNING;
    writeRequest(kp->ParamNo, PRM_USB_TYPE_S32, 4U, 101U);
    CHECK(dispatch() == PRM_USB_CONDITION && SpeedLoopKp0x2030 == 100);
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x20U) == PRM_USB_CONDITION);
    Motor0_stcRunPar.u8Status = MOTOR_STOP;
    LocalAxes[0].bAxisFunctionEnabled = TRUE;
    writeRequest(kp->ParamNo, PRM_USB_TYPE_S32, 4U, 102U);
    CHECK(dispatch() == PRM_USB_CONDITION && SpeedLoopKp0x2030 == 100);
    LocalAxes[0].bAxisFunctionEnabled = FALSE;
    CHECK(testStore.Commits == 0U);

    /* EtherCAT OP 不单独拒绝 USB 配置写入与保存；停机条件仍然有效。 */
    {
        const PRM_ATTR_T *windowTime = PrmAccessFind(0x6068, 0);
        CHECK(windowTime != NULL);
        if (windowTime != NULL)
        {
            nAlStatus = STATE_OP;
            writeRequest(windowTime->ParamNo, PRM_USB_TYPE_U16, 2U, 2561U);
            CHECK(dispatch() == PRM_USB_OK);
            CHECK(PrmControlReadByNo(windowTime->ParamNo, &Value.U16, 2U, NULL) == PRM_ACCESS_OK && Value.U16 == 2561U);
            Motor0_stcRunPar.u8Status = MOTOR_RUNNING;
            CHECK(testSave(windowTime, PRM_USB_TYPE_U16, 2561U) == PRM_USB_CONDITION && testStore.Commits == 0U);
            Motor0_stcRunPar.u8Status = MOTOR_STOP;
            LocalAxes[0].bAxisFunctionEnabled = TRUE;
            CHECK(testSave(windowTime, PRM_USB_TYPE_U16, 2561U) == PRM_USB_CONDITION && testStore.Commits == 0U);
            LocalAxes[0].bAxisFunctionEnabled = FALSE;
            CHECK(testSave(windowTime, PRM_USB_TYPE_U16, 2561U) == PRM_USB_OK);
            CHECK(response.Length == 8U && get16(response.Payload + 6U) == 2561U);
            CHECK(testStore.Commits == 1U);
            testPowerCycle();
            CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK);
            CHECK(PrmControlReadByNo(windowTime->ParamNo, &Value.U16, 2U, NULL) == PRM_ACCESS_OK && Value.U16 == 2561U);
        }
    }
    testEmptyStore();

    /* 第一次保存只包含目标值和其他参数的出厂默认值，不能夹带 RAM 修改。 */
    writeRequest(velocity->ParamNo, PRM_USB_TYPE_U32, 4U, UnsavedVelocity);
    CHECK(dispatch() == PRM_USB_OK);
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x40U) == PRM_USB_OK && Polarity0x607E == 0x40U);
    CHECK(response.Length == 7U && response.Payload[6] == 0x40U);
    CHECK(testStore.Commits == 1U && PrmStoreGetState() == PRM_STORE_DONE &&
          (PrmStoreGetStatus() & PRM_STORE_HAS_RECORD) != 0U);
    for (Position = 0U; Position < PRM_STORE_BASE_OFFSET; ++Position)
        CHECK(testStore.Flash[Position] == 0x5AU);
    for (Position = PRM_STORE_BASE_OFFSET + 2U * PRM_STORE_SLOT_BYTES; Position < sizeof(testStore.Flash); ++Position)
        CHECK(testStore.Flash[Position] == 0xA5U);
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK && Polarity0x607E == 0x40U);
    CHECK(PrmControlReadByNo(velocity->ParamNo, &Value.U32, 4U, NULL) == PRM_ACCESS_OK);
    CHECK(Value.U32 == (UINT32)velocity->DefaultValue.Integer);
    Commits = testStore.Commits;
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x40U) == PRM_USB_OK && testStore.Commits == Commits);
    CHECK(testSave(velocity, PRM_USB_TYPE_U32, 1234U) == PRM_USB_OK);
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x80U) == PRM_USB_OK);
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK && Polarity0x607E == 0x80U);
    CHECK(PrmControlReadByNo(velocity->ParamNo, &Value.U32, 4U, NULL) == PRM_ACCESS_OK && Value.U32 == 1234U);

    /* RAM 合法还不够，候选保存记录中的两端限位也必须匹配。 */
    testEmptyStore();
    RaisedMinimum = maximum->DefaultValue.Integer + 1;
    RaisedMaximum = RaisedMinimum + 1;
    CHECK(PrmAccessCheck(minimum, &RaisedMinimum, 4U) == PRM_ACCESS_OK);
    CHECK(PrmAccessCheck(maximum, &RaisedMaximum, 4U) == PRM_ACCESS_OK);
    writeRequest(maximum->ParamNo, PRM_USB_TYPE_S32, 4U, (UINT32)RaisedMaximum);
    CHECK(dispatch() == PRM_USB_OK);
    writeRequest(minimum->ParamNo, PRM_USB_TYPE_S32, 4U, (UINT32)RaisedMinimum);
    CHECK(dispatch() == PRM_USB_OK);
    CHECK(testSave(minimum, PRM_USB_TYPE_S32, (UINT32)RaisedMinimum) == PRM_USB_CONDITION);
    CHECK(testStore.Commits == 0U);
    CHECK(testSave(maximum, PRM_USB_TYPE_S32, (UINT32)RaisedMaximum) == PRM_USB_OK);
    CHECK(testSave(minimum, PRM_USB_TYPE_S32, (UINT32)RaisedMinimum) == PRM_USB_OK);
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK);
    CHECK(PrmControlReadByNo(minimum->ParamNo, &Value.I32, 4U, NULL) == PRM_ACCESS_OK && Value.I32 == RaisedMinimum);

    /* 提交失败、部分写入或损坏读回均不能报告成功，RAM 要恢复原值。 */
    for (Fault = 1U; Fault <= 4U; ++Fault)
    {
        testEmptyStore();
        CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x40U) == PRM_USB_OK);
        testStore.Fault = Fault;
        CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x80U) == PRM_USB_SAVE_FAILED);
        CHECK(response.Length == 1U && Polarity0x607E == 0x40U);
        CHECK(!PrmStoreIsReady() && PrmStoreGetState() == PRM_STORE_FAULT &&
              PrmStoreGetError() == (Fault <= 2U ? PRM_STORE_ERROR_WRITE : PRM_STORE_ERROR_VERIFY));
        begin(PRM_USB_COMMAND_INFO);
        CHECK(dispatch() == PRM_USB_OK && get16(response.Payload + 1) == 0x0013);
        testPowerCycle();
        CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK);
        CHECK(Polarity0x607E == (Fault == 4U ? 0x80U : 0x40U));
    }
    testEmptyStore();
    testStore.FailWrite = TRUE;
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x40U) == PRM_USB_SAVE_FAILED && testStore.Commits == 0U);
    CHECK(Polarity0x607E == (UINT8)pol->DefaultValue.Integer);

    /* 最新记录坏掉时恢复上一份；两份都坏时不改出厂 RAM、不开放保存。 */
    testEmptyStore();
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x40U) == PRM_USB_OK);
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x80U) == PRM_USB_OK);
    testStore.Flash[PRM_STORE_BASE_OFFSET + PRM_STORE_SLOT_BYTES + 40U] ^= 1U;
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK && Polarity0x607E == 0x40U);
    CHECK(PrmStoreGetState() == PRM_STORE_READY &&
          (PrmStoreGetStatus() & (PRM_STORE_HAS_RECORD | PRM_STORE_RECOVERED_RECORD)) ==
          (PRM_STORE_HAS_RECORD | PRM_STORE_RECOVERED_RECORD));
    testStore.Flash[PRM_STORE_BASE_OFFSET + 40U] ^= 1U;
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) != PRM_ACCESS_OK && !PrmStoreIsReady());
    CHECK(PrmStoreGetState() == PRM_STORE_FAULT && PrmStoreGetError() == PRM_STORE_ERROR_CORRUPT && Polarity0x607E == (UINT8)pol->DefaultValue.Integer);

    /* CRC 正确但库定义不匹配也必须拒绝，不能套用旧编号。 */
    testEmptyStore();
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x40U) == PRM_USB_OK);
    testStore.Flash[PRM_STORE_BASE_OFFSET + 8U] ^= 1U;
    testPut32(testStore.Flash + PRM_STORE_BASE_OFFSET + 20U,
              testCrc32(testStore.Flash + PRM_STORE_BASE_OFFSET));
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) != PRM_ACCESS_OK);
    CHECK(PrmStoreGetState() == PRM_STORE_FAULT && PrmStoreGetError() == PRM_STORE_ERROR_INCOMPATIBLE && !PrmStoreIsReady());
    CHECK(Polarity0x607E == (UINT8)pol->DefaultValue.Integer);

    /* 代数回绕后，新记录 0 仍应比 0xFFFFFFFF 新。 */
    testEmptyStore();
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x40U) == PRM_USB_OK);
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x80U) == PRM_USB_OK);
    testPut32(testStore.Flash + PRM_STORE_BASE_OFFSET + 12U, 0xFFFFFFFEUL);
    testPut32(testStore.Flash + PRM_STORE_BASE_OFFSET + PRM_STORE_SLOT_BYTES + 12U, 0xFFFFFFFFUL);
    for (Position = 0U; Position < 2U; ++Position)
    {
        UINT8 *Image = testStore.Flash + PRM_STORE_BASE_OFFSET + Position * PRM_STORE_SLOT_BYTES;
        testPut32(Image + 20U, testCrc32(Image));
    }
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK && Polarity0x607E == 0x80U);
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x20U) == PRM_USB_OK);
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK && Polarity0x607E == 0x20U);
    testStore.FailRead = TRUE;
    CHECK(PrmStoreInitialize(&testBackend) != PRM_ACCESS_OK && !PrmStoreIsReady());
    CHECK(PrmStoreGetState() == PRM_STORE_FAULT && PrmStoreGetError() == PRM_STORE_ERROR_BACKEND);

    /* 保存后的字节宽度及正负号必须保持，不能统一扩成 32 位后截断。 */
    {
        const PRM_ATTR_T *method = PrmAccessFind(0x6098, 0);
        const PRM_ATTR_T *torque = PrmAccessFind(0x60B2, 0);
        const PRM_ATTR_T *windowTime = PrmAccessFind(0x6068, 0);
        CHECK(method && torque && windowTime);
        if (method && torque && windowTime)
        {
            testEmptyStore();
            CHECK(testSave(method, PRM_USB_TYPE_S8, 0xFFFFFFFFUL) == PRM_USB_OK);
            CHECK(testSave(torque, PRM_USB_TYPE_S16, (UINT32)-123) == PRM_USB_OK);
            CHECK(testSave(windowTime, PRM_USB_TYPE_U16, 65535U) == PRM_USB_OK);
            CHECK(testSave(minimum, PRM_USB_TYPE_S32, (UINT32)-444) == PRM_USB_OK);
            CHECK(testSave(authority, PRM_USB_TYPE_U16, 0U) == PRM_USB_OK);
            testPowerCycle();
            CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK);
            CHECK(PrmControlReadByNo(method->ParamNo, &Value.I8, 1U, NULL) == PRM_ACCESS_OK && Value.I8 == -1);
            CHECK(PrmControlReadByNo(torque->ParamNo, &Value.I16, 2U, NULL) == PRM_ACCESS_OK && Value.I16 == -123);
            CHECK(PrmControlReadByNo(windowTime->ParamNo, &Value.U16, 2U, NULL) == PRM_ACCESS_OK && Value.U16 == 65535U);
            CHECK(PrmControlReadByNo(minimum->ParamNo, &Value.I32, 4U, NULL) == PRM_ACCESS_OK && Value.I32 == -444);
            CHECK(ControlAuthority0x5000 == 0U);
        }
    }

    /* 非法长度及越界值不得触发提交；待执行 CiA402 动作也不允许保存。 */
    testEmptyStore();
    Commits = testStore.Commits;
    writeRequest(authority->ParamNo, PRM_USB_TYPE_U16, 2U, 4U);
    request.Payload[0] = 1U;
    CHECK(dispatch() == PRM_USB_OUT_OF_RANGE && ControlAuthority0x5000 == 2U);
    writeRequest(pol->ParamNo, PRM_USB_TYPE_U8, 2U, 0x40U);
    request.Payload[0] = 1U;
    CHECK(dispatch() == PRM_USB_INVALID_LENGTH);
    LocalAxes[0].u16PendingOptionCode = 1U;
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x40U) == PRM_USB_CONDITION);
    LocalAxes[0].u16PendingOptionCode = 0U;
    CHECK(testStore.Commits == Commits);
    /* 单份有效记录使用了错误库身份时，不得加载部分值。 */
    testStore.FailRead = TRUE;
    CHECK(PrmStoreInitialize(&testBackend) != PRM_ACCESS_OK);
    writeRequest(pol->ParamNo, PRM_USB_TYPE_U8, 1U, 0x40U);
    CHECK(dispatch() == PRM_USB_OK); /* 后端故障不关闭普通 RAM 配置。 */
    CHECK(testSave(pol, PRM_USB_TYPE_U8, 0x80U) == PRM_USB_UNSUPPORTED && Polarity0x607E == 0x40U);
}

/* 从真正的 USB 参数入口提交控制字；使用生成表编号而非硬编码对象地址。 */
static UINT8 testControlWord(UINT32 Control)
{
    const PRM_ATTR_T *Command = PrmAccessFind(0x500A, 0);
    if (Command == NULL) { CHECK(FALSE); return PRM_USB_INTERNAL_ERROR; }
    writeRequest(Command->ParamNo, PRM_USB_TYPE_U32, 4U, Control);
    return dispatch();
}

static void stateMachineTests(void)
{
    const PRM_ATTR_T *Window = PrmAccessFind(0x6068, 0);
    const PRM_ATTR_T *Status = PrmAccessFind(0x5009, 0);
    const PRM_ATTR_T *Kp = PrmAccessFind(0x2030, 0);
    const PRM_ATTR_T *Minimum = PrmAccessFind(0x607D, 1);
    const PRM_ATTR_T *Maximum = PrmAccessFind(0x607D, 2);
    PRM_ACCESS_VALUE Value;
    UINT32 Start, Previous;
    UINT16 SavedStatus;
    unsigned Commits;
    CHECK(Window && Status && Kp && Minimum && Maximum);
    if (!Window || !Status || !Kp || !Minimum || !Maximum) return;
    Start = ((UINT32)Window->ParamNo << PRM_STORE_TARGET_SHIFT) | PRM_STORE_CONTROL_SAVE;
    testEmptyStore();
    CHECK(PrmStoreGetStatus() == 0x0001U && ParameterStoreCommand0x500A == 0U);
    nAlStatus = STATE_OP;
    writeRequest(Window->ParamNo, PRM_USB_TYPE_U16, 2U, 2561U);
    CHECK(dispatch() == PRM_USB_OK);
    CHECK(testControlWord(Start & ~PRM_STORE_CONTROL_SAVE) == PRM_USB_OK);
    CHECK(testControlWord(Start) == PRM_USB_OK && response.Length == 10U);
    CHECK(PrmStoreGetState() == PRM_STORE_CHECKING && testStore.Commits == 0U);
    SavedStatus = PrmStoreGetStatus();
    readRequest(Status->ParamNo, 1U);
    CHECK(dispatch() == PRM_USB_OK && get16(response.Payload + 7U) == SavedStatus);
    CHECK(testControlWord(Start) == PRM_USB_CONDITION && ParameterStoreCommand0x500A == Start);
    CHECK(testControlWord(PRM_STORE_CONTROL_ACK) == PRM_USB_CONDITION);
    writeRequest(Window->ParamNo, PRM_USB_TYPE_U16, 2U, 999U);
    CHECK(dispatch() == PRM_USB_CONDITION && PrmStoreGetStatus() == SavedStatus);
    /* 即使其他内部代码直接改了 RAM，仍只保存接受命令时复制的 2561。 */
    PositionWindowTime0x6068 = 3000U;
    PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_WRITING && testStore.Commits == 0U);
    PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_VERIFYING && testStore.Commits == 1U);
    PrmStoreTask();
    CHECK(PrmStoreGetStatus() == (PRM_STORE_HAS_RECORD | PRM_STORE_DONE));
    CHECK(PositionWindowTime0x6068 == 3000U);
    PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_DONE && testStore.Commits == 1U);
    CHECK(testControlWord(Start) == PRM_USB_OK && PrmStoreGetState() == PRM_STORE_DONE);
    CHECK(testStore.Commits == 1U); /* 高电平不重复提交。 */
    CHECK(testControlWord(Start & ~PRM_STORE_CONTROL_SAVE) == PRM_USB_OK);
    CHECK(PrmStoreGetState() == PRM_STORE_DONE); /* 拉低不清除完成反馈。 */
    Motor0_stcRunPar.u8Status = MOTOR_RUNNING;
    CHECK(testControlWord(PRM_STORE_CONTROL_ACK) == PRM_USB_OK);
    CHECK(PrmStoreGetStatus() == (PRM_STORE_HAS_RECORD | PRM_STORE_READY));
    testPowerCycle();
    CHECK(PrmStoreInitialize(&testBackend) == PRM_ACCESS_OK);
    CHECK(PrmControlReadByNo(Window->ParamNo, &Value.U16, 2U, NULL) == PRM_ACCESS_OK && Value.U16 == 2561U);
    Commits = testStore.Commits;
    CHECK(testControlWord(Start) == PRM_USB_OK);
    PrmStoreTask(); PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_DONE && testStore.Commits == Commits);

    /* 条件错误有明确原因；确认只清结果，不执行电机动作或 EEPROM 写入。 */
    testEmptyStore();
    LocalAxes[0].bAxisFunctionEnabled = TRUE;
    CHECK(testControlWord(Start) == PRM_USB_CONDITION);
    CHECK(PrmStoreGetStatus() == ((PRM_STORE_ERROR_AXIS_ENABLED << 8) | PRM_STORE_REJECTED));
    CHECK(testStore.Commits == 0U && PrmStoreIsReady());
    LocalAxes[0].bAxisFunctionEnabled = FALSE;
    CHECK(testControlWord(Start) == PRM_USB_OK && PrmStoreGetState() == PRM_STORE_REJECTED);
    CHECK(testControlWord(2U) == PRM_USB_OK);
    LocalAxes[0].u16PendingOptionCode = 1U;
    CHECK(testControlWord(Start) == PRM_USB_CONDITION && PrmStoreGetError() == PRM_STORE_ERROR_ACTION_PENDING);
    LocalAxes[0].u16PendingOptionCode = 0U;
    CHECK(testControlWord(2U) == PRM_USB_OK);
    Motor0_stcRunPar.u8Status = MOTOR_RUNNING;
    CHECK(testControlWord(Start) == PRM_USB_CONDITION && PrmStoreGetError() == PRM_STORE_ERROR_MOTOR_NOT_STOPPED);
    Motor0_stcRunPar.u8Status = MOTOR_STOP;
    CHECK(testControlWord(2U) == PRM_USB_OK);
    CHECK(testControlWord(Start) == PRM_USB_OK);
    Motor0_stcRunPar.u8Status = MOTOR_RUNNING; /* 接受后、检查阶段前发生变化。 */
    PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_REJECTED && PrmStoreGetError() == PRM_STORE_ERROR_MOTOR_NOT_STOPPED);
    CHECK(testStore.Commits == 0U);
    Motor0_stcRunPar.u8Status = MOTOR_STOP;
    CHECK(testControlWord(2U) == PRM_USB_OK);
    CHECK(testControlWord(Start) == PRM_USB_OK);
    PrmStoreTask();
    LocalAxes[0].bAxisFunctionEnabled = TRUE; /* 提交前还会再次复查。 */
    PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_REJECTED && PrmStoreGetError() == PRM_STORE_ERROR_AXIS_ENABLED);
    CHECK(testStore.Commits == 0U);
    LocalAxes[0].bAxisFunctionEnabled = FALSE;

    /* 非法控制组合、编号及不可保存目标均不提交；不能覆盖正在执行的请求。 */
    CHECK(testControlWord(2U) == PRM_USB_OK);
    Previous = ParameterStoreCommand0x500A;
    CHECK(testControlWord(4U) == PRM_USB_OUT_OF_RANGE && PrmStoreGetError() == PRM_STORE_ERROR_CONTROL);
    CHECK(ParameterStoreCommand0x500A == Previous);
    CHECK(testControlWord(3U) == PRM_USB_OUT_OF_RANGE);
    CHECK(testControlWord(0x10002UL) == PRM_USB_OUT_OF_RANGE);
    CHECK(testControlWord(0U) == PRM_USB_OK);
    CHECK(testControlWord(((UINT32)PrmTblCount << 16) | 1U) == PRM_USB_INVALID_PARAM);
    CHECK(PrmStoreGetError() == PRM_STORE_ERROR_PARAMETER);
    CHECK(testControlWord(0U) == PRM_USB_OK);
    CHECK(testControlWord(((UINT32)Kp->ParamNo << 16) | 1U) == PRM_USB_UNSUPPORTED);
    CHECK(PrmStoreGetError() == PRM_STORE_ERROR_NOT_SAVEABLE);
    CHECK(testStore.Commits == 0U);

    /* 完整候选记录的限位关系有独立错误码，和目标 RAM 比较分开。 */
    testEmptyStore();
    writeRequest(Maximum->ParamNo, PRM_USB_TYPE_S32, 4U, Maximum->DefaultValue.Integer + 2U);
    CHECK(dispatch() == PRM_USB_OK);
    writeRequest(Minimum->ParamNo, PRM_USB_TYPE_S32, 4U, Maximum->DefaultValue.Integer + 1U);
    CHECK(dispatch() == PRM_USB_OK);
    CHECK(testControlWord(((UINT32)Minimum->ParamNo << 16) | 1U) == PRM_USB_OK);
    PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_REJECTED && PrmStoreGetError() == PRM_STORE_ERROR_CANDIDATE_LIMIT);
    CHECK(testStore.Commits == 0U);

    /* 核对故障保持锁存；ACK 和重新触发均不能把后端故障清成就绪。 */
    testEmptyStore();
    CHECK(testControlWord(Start) == PRM_USB_OK);
    PrmStoreTask();
    testStore.Fault = 3U;
    PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_VERIFYING);
    PrmStoreTask();
    CHECK(PrmStoreGetState() == PRM_STORE_FAULT && PrmStoreGetError() == PRM_STORE_ERROR_VERIFY);
    SavedStatus = PrmStoreGetStatus();
    CHECK(!PrmStoreIsReady() && testControlWord(2U) == PRM_USB_UNSUPPORTED);
    CHECK(PrmStoreGetStatus() == SavedStatus);
    CHECK(testControlWord(Start) == PRM_USB_UNSUPPORTED && PrmStoreGetStatus() == SavedStatus);
    CHECK(testControlWord(0U) == PRM_USB_OK);
    CHECK(testControlWord(Start) == PRM_USB_UNSUPPORTED && PrmStoreGetStatus() == SavedStatus);
    begin(PRM_USB_COMMAND_INFO);
    CHECK(dispatch() == PRM_USB_OK && get16(response.Payload + 1U) == 0x0013U);

    /* CoE 通过已注册的 PrmSscWrite 入口使用同一控制字和任务，不直接写 Flash。 */
    {
        UINT16 Mailbox[2];
        testEmptyStore();
        nAlStatus = STATE_OP;
        Value.U16 = 2561U;
        CHECK(PrmControlWriteByNo(Window->ParamNo, &Value.U16, 2U, NULL) == PRM_ACCESS_OK);
        Mailbox[0] = SWAPWORD((UINT16)Start);
        Mailbox[1] = SWAPWORD((UINT16)(Start >> 16));
        CHECK(PrmSscWrite(0x500AU, 0U, 4U, Mailbox, FALSE) == 0U);
        CHECK(PrmStoreGetState() == PRM_STORE_CHECKING && testStore.Commits == 0U);
        PrmStoreTask(); PrmStoreTask(); PrmStoreTask();
        CHECK(PrmStoreGetState() == PRM_STORE_DONE && testStore.Commits == 1U);
        Mailbox[0] = SWAPWORD(2U);
        Mailbox[1] = 0U;
        CHECK(PrmSscWrite(0x500AU, 0U, 4U, Mailbox, FALSE) == 0U);
        CHECK(PrmStoreGetState() == PRM_STORE_READY);
    }
}

/* 本阶段只验证服务/周期接线；运动执行未开放，不模拟使能成功。 */
static UINT8 trialWrite16(UINT16 Index, UINT16 Value)
{
    const PRM_ATTR_T *Attribute = PrmAccessFind(Index, 0);
    CHECK(Attribute != NULL);
    if (!Attribute) return PRM_USB_INVALID_PARAM;
    writeRequest(Attribute->ParamNo,
        Index == 0x5102U ? PRM_USB_TYPE_S16 : PRM_USB_TYPE_U16, 2, Value);
    return dispatch();
}

static void trialServiceTests(void)
{
    const PRM_ATTR_T *Mode = PrmAccessFind(0x5100, 0);
    const PRM_ATTR_T *Heartbeat = PrmAccessFind(0x5103, 0);
    const PRM_ATTR_T *Authority = PrmAccessFind(0x5000, 0);
    UINT16 Value, Readback, Mailbox[1];
    unsigned i, Commits;
    CHECK(Mode && Heartbeat && Authority);
    if (!Mode || !Heartbeat || !Authority) return;
    testEmptyStore();
    CHECK(CiA402_Init() == 0);
    Motor0_stcRunPar.u8Status = MOTOR_STOP;
    Motor0_stcRunPar.u32ErrorType = 0;
    Set_RunMode = RUN_MODE;
    Set_CtrlMode = NONE_MODE;
    ControlAuthority0x5000 = 0;
    PrmTrial_Initialize();
    CHECK(TrialMode0x5100 == 0 && TrialControlCommand0x5101 == 0 &&
          TrialJogDirection0x5102 == 0 && TrialHeartbeat0x5103 == 0);
    CHECK(TrialStatus0x5114 == PRM_TRIAL_STATUS_INIT && TrialActualEnable0x5115 == 0);

    /* 显式接管USB会话后才能写试运行参数；CAN控制权仍未开放。 */
    CHECK(trialWrite16(0x5100, 1) == PRM_USB_CONDITION && TrialMode0x5100 == 0);
    CHECK(trialWrite16(0x5000, 3) == PRM_USB_OK && ControlAuthority0x5000 == 3);
    CHECK(trialWrite16(0x5100, 3) == PRM_USB_OUT_OF_RANGE && TrialMode0x5100 == 0);
    CHECK(trialWrite16(0x5100, 1) == PRM_USB_OK);
    CHECK(trialWrite16(0x5105, 345) == PRM_USB_OK && TrialJogTargetSpeed0x5105 == 345);
    CHECK(trialWrite16(0x5106, 100) == PRM_USB_OK);
    CHECK(trialWrite16(0x5107, 100) == PRM_USB_OK);
    CHECK(trialWrite16(0x5108, 1000) == PRM_USB_OK);
    CHECK(trialWrite16(0x5110, 2) == PRM_USB_OUT_OF_RANGE);
    Value = 2;
    CHECK(PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_CAN, Mode->ParamNo,
        &Value, 2, NULL) == PRM_ACCESS_CONDITION && TrialMode0x5100 == 1);
    CHECK(PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_ETHERCAT, Mode->ParamNo,
        &Value, 2, NULL) == PRM_ACCESS_UNSUPPORTED);
    CHECK(PrmControlWriteByNo(Mode->ParamNo, &Value, 2, NULL) == PRM_ACCESS_UNSUPPORTED);
    nAlStatus = STATE_PREOP;
    Mailbox[0] = SWAPWORD(2);
    CHECK(PrmSscWrite(0x5100, 0, 2, Mailbox, FALSE) != 0 && TrialMode0x5100 == 1);
    CHECK(PrmControlReadByNo(Mode->ParamNo, &Readback, 2, NULL) == PRM_ACCESS_OK && Readback == 1);

    /* APPLY为一次检查请求；成功应答不等于已经执行周期。 */
    CHECK(trialWrite16(0x5101, PRM_TRIAL_COMMAND_APPLY) == PRM_USB_OK);
    CHECK(TrialControlCommand0x5101 == PRM_TRIAL_COMMAND_APPLY);
    PrmTrial_ControlTask1ms();
    CHECK(TrialControlCommand0x5101 == 0 && TrialStatus0x5114 == PRM_TRIAL_STATUS_WAIT_ENABLE);
    CHECK(TrialError0x5118 == PRM_TRIAL_ERROR_NONE);
    PrmTrial_ControlTask1ms();
    CHECK(TrialStatus0x5114 == PRM_TRIAL_STATUS_WAIT_ENABLE && Motor0_stcRunPar.u8Status == MOTOR_STOP);

    /* 轴使能/电机运行时配置拒写，但心跳仍按写事件接收，包括同值和回绕。 */
    LocalAxes[0].bAxisFunctionEnabled = TRUE;
    CHECK(trialWrite16(0x5105, 346) == PRM_USB_CONDITION && TrialJogTargetSpeed0x5105 == 345);
    CHECK(trialWrite16(0x5103, 7) == PRM_USB_OK && TrialHeartbeat0x5103 == 7);
    CHECK(trialWrite16(0x5103, 7) == PRM_USB_OK && TrialHeartbeat0x5103 == 7);
    LocalAxes[0].bAxisFunctionEnabled = FALSE;
    Motor0_stcRunPar.u8Status = MOTOR_RUNNING;
    CHECK(trialWrite16(0x5105, 346) == PRM_USB_CONDITION && TrialJogTargetSpeed0x5105 == 345);
    CHECK(trialWrite16(0x5103, 65535) == PRM_USB_OK);
    CHECK(trialWrite16(0x5103, 0) == PRM_USB_OK && TrialHeartbeat0x5103 == 0);
    Motor0_stcRunPar.u8Status = MOTOR_STOP;
    Value = 8;
    CHECK(PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_USB, Heartbeat->ParamNo,
        &Value, 1, NULL) == PRM_ACCESS_LENGTH && TrialHeartbeat0x5103 == 0);
    CHECK(PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_USB, Heartbeat->ParamNo,
        &Value, 2, &TrialMode0x5100) == PRM_ACCESS_STORAGE && TrialHeartbeat0x5103 == 0);
    CHECK(PrmControlWriteFromByNo(PRM_CONTROL_SOURCE_CAN, Heartbeat->ParamNo,
        &Value, 2, NULL) == PRM_ACCESS_CONDITION && TrialHeartbeat0x5103 == 0);

    CHECK(trialWrite16(0x5114, 5) == PRM_USB_READ_ONLY);
    CHECK(trialWrite16(0x5119, 1) == PRM_USB_UNSUPPORTED);
    CHECK(trialWrite16(0x5101, 99) == PRM_USB_OUT_OF_RANGE);
    CHECK(trialWrite16(0x5101, PRM_TRIAL_COMMAND_ENABLE) == PRM_USB_UNSUPPORTED);
    CHECK(trialWrite16(0x5101, PRM_TRIAL_COMMAND_START) == PRM_USB_UNSUPPORTED);
    CHECK(trialWrite16(0x5102, 2) == PRM_USB_OUT_OF_RANGE);
    CHECK(trialWrite16(0x5102, 1) == PRM_USB_UNSUPPORTED);
    CHECK(trialWrite16(0x5102, 0xFFFF) == PRM_USB_UNSUPPORTED);
    CHECK(trialWrite16(0x5102, 0) == PRM_USB_OK && TrialJogDirection0x5102 == 0);
    CHECK(TrialControlCommand0x5101 == 0);

    /* 周期本身也挡住未接入的ENABLE/START，不能借直接改RAM启动旧路径。 */
    TrialControlCommand0x5101 = PRM_TRIAL_COMMAND_ENABLE;
    PrmTrial_ControlTask1ms();
    CHECK(TrialControlCommand0x5101 == 0 && TrialError0x5118 == PRM_TRIAL_ERROR_NOT_IMPLEMENTED);
    TrialControlCommand0x5101 = PRM_TRIAL_COMMAND_START;
    PrmTrial_ControlTask1ms();
    CHECK(TrialControlCommand0x5101 == 0 && TrialError0x5118 == PRM_TRIAL_ERROR_NOT_IMPLEMENTED);
    for (i = 0; i < 1100; ++i) PrmTrial_ControlTask1ms();
    CHECK(TrialActualEnable0x5115 == 0 && Motor0_stcRunPar.u8Status == MOTOR_STOP && Set_CtrlMode == NONE_MODE);

    /* 本阶段的试运行RAM和USB控制权不进入持久记录。 */
    Commits = testStore.Commits;
    CHECK(testSave(Mode, PRM_USB_TYPE_U16, 1) == PRM_USB_UNSUPPORTED);
    CHECK(testSave(Authority, PRM_USB_TYPE_U16, 3) == PRM_USB_UNSUPPORTED);
    CHECK(testStore.Commits == Commits && ControlAuthority0x5000 == 3);
    CHECK(trialWrite16(0x5000, 0) == PRM_USB_OK);
    PrmTrial_ControlTask1ms();
    CHECK(TrialStatus0x5114 == PRM_TRIAL_STATUS_INIT);

    /* 其他控制源运行/故障时，本任务只复位自身，不发停机。 */
    ControlAuthority0x5000 = 2;
    Set_RunMode = RUN_MODE;
    Motor0_stcRunPar.u8Status = MOTOR_RUNNING;
    Motor0_stcRunPar.u32ErrorType = 1;
    PrmTrial_ControlTask1ms();
    CHECK(Set_RunMode == RUN_MODE && Motor0_stcRunPar.u8Status == MOTOR_RUNNING);
    Motor0_stcRunPar.u8Status = MOTOR_STOP;
    Motor0_stcRunPar.u32ErrorType = 0;
    printf("USB_TRIAL_SERVICE_TESTS state=%u actual_enable=%u\n", TrialStatus0x5114, TrialActualEnable0x5115);
}

int main(void)
{
    CHECK(COE_ObjDictionaryInit() == 0);
    CHECK(CiA402_Init() == 0);
    nAlStatus = STATE_PREOP;
    protocolTests();
    serviceTests();
    monitorTests();
    storeTests();
    stateMachineTests();
    trialServiceTests();
    printf("USB_PRM_TESTS checks=%u failures=%u\n", checks, failures);
    return failures ? 1 : 0;
}
