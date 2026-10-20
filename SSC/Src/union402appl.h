/*
* UNIONTEC manufacturer specific CiA402 objects.
*
* Modified: QXZ.030079, 2026-06-29
*   Added 0x2001~0x2023 manufacturer custom SDO objects.
*/

#ifndef _UNION402APPL_H_
#define _UNION402APPL_H_

#include "objdef.h"

#ifdef _CiA402_
    #define UNION402_PROTO
#else
    #define UNION402_PROTO extern
#endif

#define UNION402_STR_SERIAL_LEN            16
#define UNION402_STR_ALIAS_LEN             16
#define UNION402_STR_HW_VERSION_LEN        8
#define UNION402_STR_PRODUCT_MODEL_LEN     24
#define UNION402_STR_FW_VERSION_LEN        12
#define UNION402_STR_PARAMETER_VERSION_LEN 12
#define UNION402_STR_EEPROM_VERSION_LEN    8
#define UNION402_STR_PROTOCOL_VERSION_LEN  8
#define UNION402_STR_BUILD_DATE_LEN        12
#define UNION402_STR_BUILD_TIME_LEN        10

#define UNION402_SERIAL_DEFAULT            "0000000000000000"
#define UNION402_ALIAS_DEFAULT             "UNIONT_Cia402"
#define UNION402_HW_VERSION_DEFAULT        "1.0.0.0"
#define UNION402_PRODUCT_MODEL_DEFAULT     "UNIONAI_JointActuator"
/* YYYYMMDDNNVV：NN=01（75 Nm）、02（30 Nm）；VV=当日版次。 */
#define UNION402_FW_VERSION1_DEFAULT       "202610200201"
#define UNION402_FW_VERSION2_DEFAULT       DEVICE_SW_VERSION
#define UNION402_PARAMETER_VERSION_DEFAULT "0.0.0.0"
#define UNION402_EEPROM_VERSION_DEFAULT    "1.0.0.0"
#define UNION402_PROTOCOL_VERSION_DEFAULT  "1.0.0.0"

/** \brief 0x2000 (Vendor Device Information) data structure*/
typedef struct OBJ_STRUCT_PACKED_START {
   UINT16   u16SubIndex0; /**< \brief SubIndex0*/
   CHAR     acSerialNumber[UNION402_STR_SERIAL_LEN]; /**< \brief Serial number*/
   CHAR     acDeviceAlias[UNION402_STR_ALIAS_LEN]; /**< \brief Device alias*/
   CHAR     acHardwareVersion[UNION402_STR_HW_VERSION_LEN]; /**< \brief Hardware version*/
   CHAR     acProductModel[UNION402_STR_PRODUCT_MODEL_LEN]; /**< \brief Product model*/
   CHAR     acFirmwareVersion1[UNION402_STR_FW_VERSION_LEN]; /**< \brief Firmware version 1*/
   CHAR     acFirmwareVersion2[UNION402_STR_FW_VERSION_LEN]; /**< \brief Firmware version 2*/
   CHAR     acParameterVersion[UNION402_STR_PARAMETER_VERSION_LEN]; /**< \brief Parameter version*/
   CHAR     acEepromVersion[UNION402_STR_EEPROM_VERSION_LEN]; /**< \brief EEPROM version*/
   CHAR     acProtocolVersion[UNION402_STR_PROTOCOL_VERSION_LEN]; /**< \brief Communication protocol version*/
   CHAR     acFirmwareBuildDate[UNION402_STR_BUILD_DATE_LEN]; /**< \brief Firmware build date*/
   CHAR     acFirmwareBuildTime[UNION402_STR_BUILD_TIME_LEN]; /**< \brief Firmware build time*/
} OBJ_STRUCT_PACKED_END
TOBJ2000;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2000[] = {
   {DEFTYPE_UNSIGNED8, 0x08, ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_SERIAL_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_ALIAS_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_HW_VERSION_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_PRODUCT_MODEL_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_FW_VERSION_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_FW_VERSION_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_PARAMETER_VERSION_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_EEPROM_VERSION_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_PROTOCOL_VERSION_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_BUILD_DATE_LEN), ACCESS_READ},
   {DEFTYPE_VISIBLESTRING, BYTE2BIT(UNION402_STR_BUILD_TIME_LEN), ACCESS_READ}};

OBJCONST UCHAR OBJMEM aName0x2000[] =
   "Vendor Device Information\000"
   "Serial number\000"
   "Device alias\000"
   "Hardware version\000"
   "Product model\000"
   "Firmware version 1\000"
   "Firmware version 2\000"
   "Parameter version\000"
   "EEPROM version\000"
   "Communication protocol version\000"
   "Firmware build date\000"
   "Firmware build time\000"
   "\377";
#endif

UNION402_PROTO TOBJ2000 sVendorDeviceInfo
#ifdef _CiA402_
= {11,
   UNION402_SERIAL_DEFAULT,
   UNION402_ALIAS_DEFAULT,
   UNION402_HW_VERSION_DEFAULT,
   UNION402_PRODUCT_MODEL_DEFAULT,
   UNION402_FW_VERSION1_DEFAULT,
   UNION402_FW_VERSION2_DEFAULT,
   UNION402_PARAMETER_VERSION_DEFAULT,
   UNION402_EEPROM_VERSION_DEFAULT,
   UNION402_PROTOCOL_VERSION_DEFAULT,
   __DATE__,
   __TIME__}
#endif
;

/******************************************************************************/
/* 0x2001~0x2004: SelfCheck Objects                                           */
/******************************************************************************/

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2001[] = {
   {DEFTYPE_UNSIGNED16, 16, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2001[] = "SelfCheck Status\000\377";
#endif
UNION402_PROTO UINT16 sSelfCheckStatus
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2002[] = {
   {DEFTYPE_UNSIGNED32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2002[] = "SelfCheck Result\000\377";
#endif
UNION402_PROTO UINT32 sSelfCheckResult
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2003[] = {
   {DEFTYPE_UNSIGNED8, 8, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2003[] = "SelfCheck Progress\000\377";
#endif
UNION402_PROTO UINT8 sSelfCheckProgress
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2004[] = {
   {DEFTYPE_UNSIGNED32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2004[] = "SelfCheck Detail\000\377";
#endif
UNION402_PROTO UINT32 sSelfCheckDetail
#ifdef _CiA402_
= 0
#endif
;

/******************************************************************************/
/* 0x2008~0x200D: Manufacturer Diagnostic Objects (PDO-mappable)              */
/******************************************************************************/

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2008[] = {
   {DEFTYPE_UNSIGNED32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2008[] = "Encoder Raw Value\000\377";
#endif
UNION402_PROTO UINT32 sEncoderRaw
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2009[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2009[] = "MultiTurn Rounds\000\377";
#endif
UNION402_PROTO INT32 sMultiTurnRounds
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x200A[] = {
   {DEFTYPE_INTEGER16, 16, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x200A[] = "Motor Temperature\000\377";
#endif
UNION402_PROTO INT16 sMotorTemp
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x200B[] = {
   {DEFTYPE_INTEGER16, 16, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x200B[] = "Board Temperature\000\377";
#endif
UNION402_PROTO INT16 sBoardTemp
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x200C[] = {
   {DEFTYPE_UNSIGNED16, 16, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x200C[] = "DC Bus Voltage\000\377";
#endif
UNION402_PROTO UINT16 sDCBusVoltage
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x200D[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x200D[] = "Motor Power\000\377";
#endif
UNION402_PROTO INT32 sMotorPower
#ifdef _CiA402_
= 0
#endif
;

/******************************************************************************/
/* 0x2010~0x2012: Configuration Objects (RW)                                  */
/******************************************************************************/

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2010[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ | ACCESS_WRITE}};
OBJCONST UCHAR OBJMEM aName0x2010[] = "Zero Point Offset\000\377";
#endif
/* CAN生成表的原占位变量；EtherCAT 0x2010已直接绑定真实机械零点偏移。 */
UNION402_PROTO INT32 sZeroPointOffset
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2011[] = {
   {DEFTYPE_UNSIGNED8, 8, ACCESS_READ | ACCESS_WRITE}};
OBJCONST UCHAR OBJMEM aName0x2011[] = "Position Control Mode\000\377";
#endif
UNION402_PROTO UINT8 sPosCtrlMode
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2012[] = {
   {DEFTYPE_UNSIGNED8, 8, ACCESS_READ | ACCESS_WRITE}};
OBJCONST UCHAR OBJMEM aName0x2012[] = "Phase Sequence Dir\000\377";
#endif
UNION402_PROTO UINT8 sPhaseSeqDir
#ifdef _CiA402_
= 0
#endif
;

/* 0x2013独立EtherCAT请求：0受控停机合闸，1自动管理；sBrakeCtrl仅保留CAN用途。 */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2013[] = {
   {DEFTYPE_UNSIGNED8, 8, ACCESS_READ | ACCESS_WRITE}};
OBJCONST UCHAR OBJMEM aName0x2013[] = "Brake Control\000\377";
#endif
UNION402_PROTO UINT8 sBrakeCtrl
#ifdef _CiA402_
= 0
#endif
;

/* QXZ.030079: 0x2014 过压阈值 (RW, UINT16). 单位: V, 默认 80 */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2014[] = {
   {DEFTYPE_UNSIGNED16, 16, ACCESS_READ | ACCESS_WRITE}};
OBJCONST UCHAR OBJMEM aName0x2014[] = "Over Voltage Threshold\000\377";
#endif
UNION402_PROTO UINT16 sOverVoltageThr
#ifdef _CiA402_
= 80
#endif
;

/* QXZ.030079: 0x2015 欠压阈值 (RW, UINT16). 单位: V, 默认 30 */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2015[] = {
   {DEFTYPE_UNSIGNED16, 16, ACCESS_READ | ACCESS_WRITE}};
OBJCONST UCHAR OBJMEM aName0x2015[] = "Under Voltage Threshold\000\377";
#endif
UNION402_PROTO UINT16 sUnderVoltageThr
#ifdef _CiA402_
= 30
#endif
;

/* QXZ.030079: 0x2016 故障计数 (RO, UINT16) / 0x2017 故障重试上限 (RW, UINT16)
 * 补注册以消除 TwinCAT InitUp 读取 0x2016/0x2017 的 SDO Abort (XML 已声明) */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2016[] = {
   {DEFTYPE_UNSIGNED16, 16, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2016[] = "Fault Count\000\377";
#endif
UNION402_PROTO UINT16 sFaultCount
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2017[] = {
   {DEFTYPE_UNSIGNED16, 16, ACCESS_READ | ACCESS_WRITE}};
OBJCONST UCHAR OBJMEM aName0x2017[] = "Fault Retry Limit\000\377";
#endif
UNION402_PROTO UINT16 sFaultRetryLimit
#ifdef _CiA402_
= 5
#endif
;

/* QXZ.030079: 0x2018 电角度校准触发 (RW, UINT8). 注意: 0x2016/0x2017 已被 Fault Count/Retry Limit 占用.
 * 写1 → 触发上电校准流程(同 Set_RunMode=1, 强拖校准);
 * 读状态: 0=空闲/完成, 1=请求中, 2=校准中 */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2018[] = {
   {DEFTYPE_UNSIGNED8, 8, ACCESS_READ | ACCESS_WRITE}};
OBJCONST UCHAR OBJMEM aName0x2018[] = "Elec Angle Calibrate\000\377";
#endif
UNION402_PROTO UINT8 sElecCalib
#ifdef _CiA402_
= 0
#endif
;

/******************************************************************************/
/* 0x2020~0x2023: FOC Debug Objects (PDO-mappable, RO)                        */
/******************************************************************************/

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2020[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2020[] = "Electrical Angle\000\377";
#endif
UNION402_PROTO INT32 sElecAngle
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2021[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ | OBJACCESS_TXPDOMAPPING}};
OBJCONST UCHAR OBJMEM aName0x2021[] = "Iq Reference\000\377";
#endif
UNION402_PROTO INT32 sIqRef
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2022[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2022[] = "Id Reference\000\377";
#endif
UNION402_PROTO INT32 sIdRef
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2023[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2023[] = "Speed Hz\000\377";
#endif
UNION402_PROTO INT32 sSpeedHz
#ifdef _CiA402_
= 0
#endif
;

/* QXZ.030079: 0x2024 位置环输出转速(rpm)，PDO可映射 */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2024[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2024[] = "Position Loop Out RPM\000\377";
#endif
UNION402_PROTO INT32 sPosOutRpm
#ifdef _CiA402_
= 0
#endif
;

/* QXZ.030079: 0x2025 速度环输出(Q8, 即Iq参考), 临时映射PDO调试 */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2025[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ | OBJACCESS_TXPDOMAPPING}};
OBJCONST UCHAR OBJMEM aName0x2025[] = "Speed Loop Output\000\377";
#endif
UNION402_PROTO INT32 sSpdLoopOut
#ifdef _CiA402_
= 0
#endif
;

/* QXZ.030079: 0x2040 电流环输出Vq(Q8), PDO映射 */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2040[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ | OBJACCESS_TXPDOMAPPING}};
OBJCONST UCHAR OBJMEM aName0x2040[] = "Iq Loop Vq Output\000\377";
#endif
UNION402_PROTO INT32 sVqOut
#ifdef _CiA402_
= 0
#endif
;

/* QXZ.030079: 0x2050 I²t过载累积值(PRO, 只读) */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2050[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2050[] = "I2t Overload Accum\000\377";
#endif
UNION402_PROTO INT32 sI2tAccum
#ifdef _CiA402_
= 0
#endif
;

/******************************************************************************/
/* 0x2030~0x2039: PID Monitor Objects (RO, reads live PI registers)          */
/******************************************************************************/

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2030[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2030[] = "Speed Loop Kp\000\377";
#endif
UNION402_PROTO INT32 sSpdKpMon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2031[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2031[] = "Speed Loop Ki\000\377";
#endif
UNION402_PROTO INT32 sSpdKiMon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2032[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2032[] = "Speed Loop Kp Startup\000\377";
#endif
UNION402_PROTO INT32 sSpdKpStartMon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2033[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2033[] = "Speed Loop Ki Startup\000\377";
#endif
UNION402_PROTO INT32 sSpdKiStartMon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2034[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2034[] = "Position Loop Kp\000\377";
#endif
UNION402_PROTO INT32 sPosKpMon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2035[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2035[] = "Position Loop Ki\000\377";
#endif
UNION402_PROTO INT32 sPosKiMon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2036[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2036[] = "Position Loop Kp2\000\377";
#endif
UNION402_PROTO INT32 sPosKp2Mon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2037[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2037[] = "Position Loop Ki2\000\377";
#endif
UNION402_PROTO INT32 sPosKi2Mon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2038[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2038[] = "Current Loop Q Kp\000\377";
#endif
UNION402_PROTO INT32 sIqKpMon
#ifdef _CiA402_
= 0
#endif
;

#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2039[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};
OBJCONST UCHAR OBJMEM aName0x2039[] = "Current Loop Q Ki\000\377";
#endif
UNION402_PROTO INT32 sIqKiMon
#ifdef _CiA402_
= 0
#endif
;

#undef UNION402_PROTO

#endif //_UNION402APPL_H_
