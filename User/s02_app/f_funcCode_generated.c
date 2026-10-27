/**
 * @file f_funcCode_generated.c
 * @brief 由 FuncCodeGenerator 自动生成的参数变量和描述表。
 *
 * 数据源：func_code_database.json
 * 请勿手工修改本文件；应修改 JSON 后重新运行生成器。
 */

#include "h02_app\f_funcCode.h"
#include "h03_user/rc_can_protocol.h"
#include "h03_user/rc_can_xmc.h"
#include "../../SSC/Src/objdef.h"
#include "h02_app/motor_SetRunMode.h"
#include "h03_user/customer_interface.h"
#include "../../SSC/Src/union402appl.h"
#include "../../SSC/Src/coeappl.h"
#include "h03_user/rc_can_ctrl.h"
#include "../../SSC/Src/cia402appl.h"

const FC_DATABASE_INFO g_fcDatabaseInfo =
{
	.versionMajor = FC_PARAMETER_VERSION_MAJOR,
	.versionMinor = FC_PARAMETER_VERSION_MINOR,
	.versionPatch = FC_PARAMETER_VERSION_PATCH,
	.parameterCount = (uint16_t)FC_ID_MAX,
	.productCode = FC_DATABASE_PRODUCT_CODE,
	.versionString = FC_PARAMETER_VERSION_STRING,
	.modelCode = FC_DATABASE_MODEL_CODE,
	.modelName = FC_DATABASE_MODEL_NAME,
	.modelDescription = FC_DATABASE_MODEL_DESCRIPTION,
	.databaseDescription = FC_DATABASE_DESCRIPTION
};

/** A1-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
uint16_t fc_deviceModelCode = 1113U;

/** A1-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
uint32_t fc_deviceSerialNumber = 0UL;

/** A1-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
uint32_t fc_firmwareVersion = FC_FIRMWARE_VERSION_VALUE;

/** A1-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
uint32_t fc_firmwareBuildDate = 20261026UL;

/** A1-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
uint32_t fc_firmwareBuildTime = 0UL;

/** A1-05：参数库版本；ECAT OD 未映射。 */
uint32_t fc_parameterVersion = 69376UL;

/** A2-00：设备控制权；ECAT OD 未映射。 */
volatile uint16_t fc_controlAuthority = 2U;

/** A2-02：CAN 通信控制超时时间；ECAT OD 未映射。 */
volatile uint16_t fc_canControlTimeoutMs = 500U;

/** A2-04：CAN 状态反馈请求；ECAT OD 未映射。 */
volatile uint16_t fc_canStatusFeedbackRequest = 0U;

/** A2-05：CAN 状态反馈周期；ECAT OD 未映射。 */
volatile uint16_t fc_canStatusFeedbackPeriodMs = 200U;

/** A2-09：EEPROM 状态；ECAT OD 未映射。 */
volatile uint16_t fc_eepromStatus = 0U;

/** A2-0A：EEPROM 参数保存命令；ECAT OD 未映射。 */
volatile uint32_t fc_eepromStoreCommand = 0UL;

/** A2-0B：恢复默认命令；ECAT OD 未映射。 */
volatile uint32_t fc_eepromRestoreDefaultCommand = 0UL;

const FC_ITEM g_fcTable[FC_ID_MAX] =
{
	/** A1-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
	[FC_ID_A1_00] =
	{
		.group = FC_GROUP_A1,
		.grade = 0U,
		.type = FC_TYPE_U16,
		.pVar = &fc_deviceModelCode,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(1113U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A1-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
	[FC_ID_A1_01] =
	{
		.group = FC_GROUP_A1,
		.grade = 1U,
		.type = FC_TYPE_U32,
		.pVar = &fc_deviceSerialNumber,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A1-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
	[FC_ID_A1_02] =
	{
		.group = FC_GROUP_A1,
		.grade = 2U,
		.type = FC_TYPE_U32,
		.pVar = &fc_firmwareVersion,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(FC_FIRMWARE_VERSION_VALUE),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A1-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
	[FC_ID_A1_03] =
	{
		.group = FC_GROUP_A1,
		.grade = 3U,
		.type = FC_TYPE_U32,
		.pVar = &fc_firmwareBuildDate,
		.lower = FC_U32(0UL),
		.upper = FC_U32(99991231UL),
		.init = FC_U32(20261026UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A1-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
	[FC_ID_A1_04] =
	{
		.group = FC_GROUP_A1,
		.grade = 4U,
		.type = FC_TYPE_U32,
		.pVar = &fc_firmwareBuildTime,
		.lower = FC_U32(0UL),
		.upper = FC_U32(235959UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A1-05：参数库版本；ECAT OD 未映射。 */
	[FC_ID_A1_05] =
	{
		.group = FC_GROUP_A1,
		.grade = 5U,
		.type = FC_TYPE_U32,
		.pVar = &fc_parameterVersion,
		.lower = FC_U32(0UL),
		.upper = FC_U32(16777215UL),
		.init = FC_U32(69376UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-00：设备控制权；ECAT OD 未映射。 */
	[FC_ID_A2_00] =
	{
		.group = FC_GROUP_A2,
		.grade = 0U,
		.type = FC_TYPE_U16,
		.pVar = &fc_controlAuthority,
		.lower = FC_U16(0U),
		.upper = FC_U16(2U),
		.init = FC_U16(2U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x0910U,
		.saveEnable = 1U
	},

	/** A2-01：CAN Node 地址；ECAT OD 未映射。 */
	[FC_ID_A2_01] =
	{
		.group = FC_GROUP_A2,
		.grade = 1U,
		.type = FC_TYPE_U16,
		.pVar = &g_rc_can_node_address,
		.lower = FC_U16(1U),
		.upper = FC_U16(253U),
		.init = FC_U16(1U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x0912U,
		.saveEnable = 1U
	},

	/** A2-02：CAN 通信控制超时时间；ECAT OD 未映射。 */
	[FC_ID_A2_02] =
	{
		.group = FC_GROUP_A2,
		.grade = 2U,
		.type = FC_TYPE_U16,
		.pVar = &fc_canControlTimeoutMs,
		.lower = FC_U16(1U),
		.upper = FC_U16(60000U),
		.init = FC_U16(500U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x0914U,
		.saveEnable = 1U
	},

	/** A2-03：CAN 单位时间接收帧数；ECAT OD 未映射。 */
	[FC_ID_A2_03] =
	{
		.group = FC_GROUP_A2,
		.grade = 3U,
		.type = FC_TYPE_U32,
		.pVar = &g_rc_can_status.rx_count,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-04：CAN 状态反馈请求；ECAT OD 未映射。 */
	[FC_ID_A2_04] =
	{
		.group = FC_GROUP_A2,
		.grade = 4U,
		.type = FC_TYPE_U16,
		.pVar = &fc_canStatusFeedbackRequest,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-05：CAN 状态反馈周期；ECAT OD 未映射。 */
	[FC_ID_A2_05] =
	{
		.group = FC_GROUP_A2,
		.grade = 5U,
		.type = FC_TYPE_U16,
		.pVar = &fc_canStatusFeedbackPeriodMs,
		.lower = FC_U16(1U),
		.upper = FC_U16(60000U),
		.init = FC_U16(200U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x0916U,
		.saveEnable = 1U
	},

	/** A2-06：EtherCAT Sync Mode；ECAT OD 1C32-01h (U16)。 */
	[FC_ID_A2_06] =
	{
		.group = FC_GROUP_A2,
		.grade = 6U,
		.type = FC_TYPE_U16,
		.pVar = &sSyncManOutPar.u16SyncType,
		.lower = FC_U16(0U),
		.upper = FC_U16(3U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-07：EtherCAT Cycle Time；ECAT OD 1C32-02h (U32)。 */
	[FC_ID_A2_07] =
	{
		.group = FC_GROUP_A2,
		.grade = 7U,
		.type = FC_TYPE_U32,
		.pVar = &sSyncManOutPar.u32CycleTime,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-08：EtherCAT Shift Time；ECAT OD 1C32-03h (U32)。 */
	[FC_ID_A2_08] =
	{
		.group = FC_GROUP_A2,
		.grade = 8U,
		.type = FC_TYPE_U32,
		.pVar = &sSyncManOutPar.u32Subindex003,
		.lower = FC_U32(0UL),
		.upper = FC_U32(0UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-09：EEPROM 状态；ECAT OD 未映射。 */
	[FC_ID_A2_09] =
	{
		.group = FC_GROUP_A2,
		.grade = 9U,
		.type = FC_TYPE_U16,
		.pVar = &fc_eepromStatus,
		.lower = FC_U16(0U),
		.upper = FC_U16(2U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-0A：EEPROM 参数保存命令；ECAT OD 未映射。 */
	[FC_ID_A2_0A] =
	{
		.group = FC_GROUP_A2,
		.grade = 10U,
		.type = FC_TYPE_U32,
		.pVar = &fc_eepromStoreCommand,
		.lower = FC_U32(0UL),
		.upper = FC_U32(0UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-0B：恢复默认命令；ECAT OD 未映射。 */
	[FC_ID_A2_0B] =
	{
		.group = FC_GROUP_A2,
		.grade = 11U,
		.type = FC_TYPE_U32,
		.pVar = &fc_eepromRestoreDefaultCommand,
		.lower = FC_U32(0UL),
		.upper = FC_U32(0UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** M0-00：磁极寻相状态；ECAT OD 未映射。 */
	[FC_ID_M0_00] =
	{
		.group = FC_GROUP_M0,
		.grade = 0U,
		.type = FC_TYPE_U8,
		.pVar = &Motor0_u8ElecAlignState,
		.lower = FC_U8(0U),
		.upper = FC_U8(4U),
		.init = FC_U8(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** M0-01：编码器电角度偏移；ECAT OD 未映射。 */
	[FC_ID_M0_01] =
	{
		.group = FC_GROUP_M0,
		.grade = 1U,
		.type = FC_TYPE_S32,
		.pVar = &ui_M0_i32AngleSenOffsetAngleCW,
		.lower = FC_S32(0L),
		.upper = FC_S32(4194304L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** M0-02：电角度校准命令；ECAT OD 未映射。 */
	[FC_ID_M0_02] =
	{
		.group = FC_GROUP_M0,
		.grade = 2U,
		.type = FC_TYPE_U8,
		.pVar = &sElecCalib,
		.lower = FC_U8(0U),
		.upper = FC_U8(2U),
		.init = FC_U8(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E1-00：厂商 ID；ECAT OD 1018-01h (U32)。 */
	[FC_ID_E1_00] =
	{
		.group = FC_GROUP_E1,
		.grade = 0U,
		.type = FC_TYPE_U32,
		.pVar = &sIdentity.u32VendorID,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(5461UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E1-01：产品代码；ECAT OD 1018-02h (U32)。 */
	[FC_ID_E1_01] =
	{
		.group = FC_GROUP_E1,
		.grade = 1U,
		.type = FC_TYPE_U32,
		.pVar = &sIdentity.u32Productcode,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(18432UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E1-02：修订版本；ECAT OD 1018-03h (U32)。 */
	[FC_ID_E1_02] =
	{
		.group = FC_GROUP_E1,
		.grade = 2U,
		.type = FC_TYPE_U32,
		.pVar = &sIdentity.u32Revision,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(1UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E1-03：序列号；ECAT OD 1018-04h (U32)。 */
	[FC_ID_E1_03] =
	{
		.group = FC_GROUP_E1,
		.grade = 3U,
		.type = FC_TYPE_U32,
		.pVar = &sIdentity.u32Serialnumber,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-00：自检状态；ECAT OD 2001-00h (U16)。 */
	[FC_ID_E2_00] =
	{
		.group = FC_GROUP_E2,
		.grade = 0U,
		.type = FC_TYPE_U16,
		.pVar = &sSelfCheckStatus,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-01：自检结果；ECAT OD 2002-00h (U32)。 */
	[FC_ID_E2_01] =
	{
		.group = FC_GROUP_E2,
		.grade = 1U,
		.type = FC_TYPE_U32,
		.pVar = &sSelfCheckResult,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-02：自检进度；ECAT OD 2003-00h (U8)。 */
	[FC_ID_E2_02] =
	{
		.group = FC_GROUP_E2,
		.grade = 2U,
		.type = FC_TYPE_U8,
		.pVar = &sSelfCheckProgress,
		.lower = FC_U8(0U),
		.upper = FC_U8(255U),
		.init = FC_U8(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-03：自检详情；ECAT OD 2004-00h (U32)。 */
	[FC_ID_E2_03] =
	{
		.group = FC_GROUP_E2,
		.grade = 3U,
		.type = FC_TYPE_U32,
		.pVar = &sSelfCheckDetail,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-04：编码器原始值；ECAT OD 2008-00h (U32)。 */
	[FC_ID_E2_04] =
	{
		.group = FC_GROUP_E2,
		.grade = 4U,
		.type = FC_TYPE_U32,
		.pVar = &sEncoderRaw,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-05：多圈圈数；ECAT OD 2009-00h (S32)。 */
	[FC_ID_E2_05] =
	{
		.group = FC_GROUP_E2,
		.grade = 5U,
		.type = FC_TYPE_S32,
		.pVar = &sMultiTurnRounds,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-06：电机温度；ECAT OD 200A-00h (S16)。 */
	[FC_ID_E2_06] =
	{
		.group = FC_GROUP_E2,
		.grade = 6U,
		.type = FC_TYPE_S16,
		.pVar = &sMotorTemp,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-07：板卡温度；ECAT OD 200B-00h (S16)。 */
	[FC_ID_E2_07] =
	{
		.group = FC_GROUP_E2,
		.grade = 7U,
		.type = FC_TYPE_S16,
		.pVar = &sBoardTemp,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-08：直流母线电压；ECAT OD 200C-00h (U16)。 */
	[FC_ID_E2_08] =
	{
		.group = FC_GROUP_E2,
		.grade = 8U,
		.type = FC_TYPE_U16,
		.pVar = &sDCBusVoltage,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-09：电机功率；ECAT OD 200D-00h (S32)。 */
	[FC_ID_E2_09] =
	{
		.group = FC_GROUP_E2,
		.grade = 9U,
		.type = FC_TYPE_S32,
		.pVar = &sMotorPower,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-0A：零点偏移；ECAT OD 2010-00h (S32)。 */
	[FC_ID_E2_0A] =
	{
		.group = FC_GROUP_E2,
		.grade = 10U,
		.type = FC_TYPE_S32,
		.pVar = &sZeroPointOffset,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0918U,
		.saveEnable = 1U
	},

	/** E2-0B：位置控制模式；ECAT OD 2011-00h (U8)。 */
	[FC_ID_E2_0B] =
	{
		.group = FC_GROUP_E2,
		.grade = 11U,
		.type = FC_TYPE_U8,
		.pVar = &sPosCtrlMode,
		.lower = FC_U8(0U),
		.upper = FC_U8(255U),
		.init = FC_U8(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-0C：相序方向；ECAT OD 2012-00h (U8)。 */
	[FC_ID_E2_0C] =
	{
		.group = FC_GROUP_E2,
		.grade = 12U,
		.type = FC_TYPE_U8,
		.pVar = &sPhaseSeqDir,
		.lower = FC_U8(0U),
		.upper = FC_U8(255U),
		.init = FC_U8(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-0D：抱闸控制；ECAT OD 2013-00h (U8)。 */
	[FC_ID_E2_0D] =
	{
		.group = FC_GROUP_E2,
		.grade = 13U,
		.type = FC_TYPE_U8,
		.pVar = &sBrakeCtrl,
		.lower = FC_U8(0U),
		.upper = FC_U8(1U),
		.init = FC_U8(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-0E：过压阈值；ECAT OD 2014-00h (U16)。 */
	[FC_ID_E2_0E] =
	{
		.group = FC_GROUP_E2,
		.grade = 14U,
		.type = FC_TYPE_U16,
		.pVar = &sOverVoltageThr,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(80U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x091CU,
		.saveEnable = 1U
	},

	/** E2-0F：欠压阈值；ECAT OD 2015-00h (U16)。 */
	[FC_ID_E2_0F] =
	{
		.group = FC_GROUP_E2,
		.grade = 15U,
		.type = FC_TYPE_U16,
		.pVar = &sUnderVoltageThr,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(30U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x091EU,
		.saveEnable = 1U
	},

	/** E2-10：故障计数；ECAT OD 2016-00h (U16)。 */
	[FC_ID_E2_10] =
	{
		.group = FC_GROUP_E2,
		.grade = 16U,
		.type = FC_TYPE_U16,
		.pVar = &sFaultCount,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-11：故障重试上限；ECAT OD 2017-00h (U16)。 */
	[FC_ID_E2_11] =
	{
		.group = FC_GROUP_E2,
		.grade = 17U,
		.type = FC_TYPE_U16,
		.pVar = &sFaultRetryLimit,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(10U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-12：电角度校准；ECAT OD 2018-00h (U8)。 */
	[FC_ID_E2_12] =
	{
		.group = FC_GROUP_E2,
		.grade = 18U,
		.type = FC_TYPE_U8,
		.pVar = &sElecCalib,
		.lower = FC_U8(0U),
		.upper = FC_U8(2U),
		.init = FC_U8(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-13：电角度；ECAT OD 2020-00h (S32)。 */
	[FC_ID_E2_13] =
	{
		.group = FC_GROUP_E2,
		.grade = 19U,
		.type = FC_TYPE_S32,
		.pVar = &sElecAngle,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-14：Iq参考值；ECAT OD 2021-00h (S32)。 */
	[FC_ID_E2_14] =
	{
		.group = FC_GROUP_E2,
		.grade = 20U,
		.type = FC_TYPE_S32,
		.pVar = &sIqRef,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-15：Id参考值；ECAT OD 2022-00h (S32)。 */
	[FC_ID_E2_15] =
	{
		.group = FC_GROUP_E2,
		.grade = 21U,
		.type = FC_TYPE_S32,
		.pVar = &sIdRef,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-16：速度Hz；ECAT OD 2023-00h (S32)。 */
	[FC_ID_E2_16] =
	{
		.group = FC_GROUP_E2,
		.grade = 22U,
		.type = FC_TYPE_S32,
		.pVar = &sSpeedHz,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-17：位置环输出转速；ECAT OD 2024-00h (S32)。 */
	[FC_ID_E2_17] =
	{
		.group = FC_GROUP_E2,
		.grade = 23U,
		.type = FC_TYPE_S32,
		.pVar = &sPosOutRpm,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-18：速度环输出；ECAT OD 2025-00h (S32)。 */
	[FC_ID_E2_18] =
	{
		.group = FC_GROUP_E2,
		.grade = 24U,
		.type = FC_TYPE_S32,
		.pVar = &sSpdLoopOut,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-19：速度环Kp；ECAT OD 2030-00h (S32)。 */
	[FC_ID_E2_19] =
	{
		.group = FC_GROUP_E2,
		.grade = 25U,
		.type = FC_TYPE_S32,
		.pVar = &sSpdKpMon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-1A：速度环Ki；ECAT OD 2031-00h (S32)。 */
	[FC_ID_E2_1A] =
	{
		.group = FC_GROUP_E2,
		.grade = 26U,
		.type = FC_TYPE_S32,
		.pVar = &sSpdKiMon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-1B：启动速度环Kp；ECAT OD 2032-00h (S32)。 */
	[FC_ID_E2_1B] =
	{
		.group = FC_GROUP_E2,
		.grade = 27U,
		.type = FC_TYPE_S32,
		.pVar = &sSpdKpStartMon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0920U,
		.saveEnable = 1U
	},

	/** E2-1C：启动速度环Ki；ECAT OD 2033-00h (S32)。 */
	[FC_ID_E2_1C] =
	{
		.group = FC_GROUP_E2,
		.grade = 28U,
		.type = FC_TYPE_S32,
		.pVar = &sSpdKiStartMon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0924U,
		.saveEnable = 1U
	},

	/** E2-1D：位置环Kp；ECAT OD 2034-00h (S32)。 */
	[FC_ID_E2_1D] =
	{
		.group = FC_GROUP_E2,
		.grade = 29U,
		.type = FC_TYPE_S32,
		.pVar = &sPosKpMon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0928U,
		.saveEnable = 1U
	},

	/** E2-1E：位置环Ki；ECAT OD 2035-00h (S32)。 */
	[FC_ID_E2_1E] =
	{
		.group = FC_GROUP_E2,
		.grade = 30U,
		.type = FC_TYPE_S32,
		.pVar = &sPosKiMon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x092CU,
		.saveEnable = 1U
	},

	/** E2-1F：位置环Kp2；ECAT OD 2036-00h (S32)。 */
	[FC_ID_E2_1F] =
	{
		.group = FC_GROUP_E2,
		.grade = 31U,
		.type = FC_TYPE_S32,
		.pVar = &sPosKp2Mon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0930U,
		.saveEnable = 1U
	},

	/** E2-20：位置环Ki2；ECAT OD 2037-00h (S32)。 */
	[FC_ID_E2_20] =
	{
		.group = FC_GROUP_E2,
		.grade = 32U,
		.type = FC_TYPE_S32,
		.pVar = &sPosKi2Mon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0934U,
		.saveEnable = 1U
	},

	/** E2-21：Q轴电流环Kp；ECAT OD 2038-00h (S32)。 */
	[FC_ID_E2_21] =
	{
		.group = FC_GROUP_E2,
		.grade = 33U,
		.type = FC_TYPE_S32,
		.pVar = &sIqKpMon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0938U,
		.saveEnable = 1U
	},

	/** E2-22：Q轴电流环Ki；ECAT OD 2039-00h (S32)。 */
	[FC_ID_E2_22] =
	{
		.group = FC_GROUP_E2,
		.grade = 34U,
		.type = FC_TYPE_S32,
		.pVar = &sIqKiMon,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x093CU,
		.saveEnable = 1U
	},

	/** E2-23：Iq环Vq输出；ECAT OD 2040-00h (S32)。 */
	[FC_ID_E2_23] =
	{
		.group = FC_GROUP_E2,
		.grade = 35U,
		.type = FC_TYPE_S32,
		.pVar = &sVqOut,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E2-24：I²t过载累积值；ECAT OD 2050-00h (S32)。 */
	[FC_ID_E2_24] =
	{
		.group = FC_GROUP_E2,
		.grade = 36U,
		.type = FC_TYPE_S32,
		.pVar = &sI2tAccum,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-00：试运行模式；ECAT OD 未映射。 */
	[FC_ID_T0_00] =
	{
		.group = FC_GROUP_T0,
		.grade = 0U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0Mode,
		.lower = FC_U16(0U),
		.upper = FC_U16(2U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-01：控制命令；ECAT OD 未映射。 */
	[FC_ID_T0_01] =
	{
		.group = FC_GROUP_T0,
		.grade = 1U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0ControlCommand,
		.lower = FC_U16(0U),
		.upper = FC_U16(5U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-02：点动方向；ECAT OD 未映射。 */
	[FC_ID_T0_02] =
	{
		.group = FC_GROUP_T0,
		.grade = 2U,
		.type = FC_TYPE_S16,
		.pVar = &rcCanT0JogDirection,
		.lower = FC_S16(-1),
		.upper = FC_S16(1),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-03：控制心跳；ECAT OD 未映射。 */
	[FC_ID_T0_03] =
	{
		.group = FC_GROUP_T0,
		.grade = 3U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0Heartbeat,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-04：保留；ECAT OD 未映射。 */
	[FC_ID_T0_04] =
	{
		.group = FC_GROUP_T0,
		.grade = 4U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0CommandSequence,
		.lower = FC_U16(1U),
		.upper = FC_U16(65535U),
		.init = FC_U16(1U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-05：点动目标速度；ECAT OD 未映射。 */
	[FC_ID_T0_05] =
	{
		.group = FC_GROUP_T0,
		.grade = 5U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0JogTargetSpeed,
		.lower = FC_U16(0U),
		.upper = FC_U16(10000U),
		.init = FC_U16(100U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 1U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-06：点动上升时间；ECAT OD 未映射。 */
	[FC_ID_T0_06] =
	{
		.group = FC_GROUP_T0,
		.grade = 6U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0JogAccelerationTime,
		.lower = FC_U16(1U),
		.upper = FC_U16(65535U),
		.init = FC_U16(100U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 2U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-07：点动下降时间；ECAT OD 未映射。 */
	[FC_ID_T0_07] =
	{
		.group = FC_GROUP_T0,
		.grade = 7U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0JogDecelerationTime,
		.lower = FC_U16(1U),
		.upper = FC_U16(65535U),
		.init = FC_U16(100U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 2U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-08：点动最大速度；ECAT OD 未映射。 */
	[FC_ID_T0_08] =
	{
		.group = FC_GROUP_T0,
		.grade = 8U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0JogMaxSpeed,
		.lower = FC_U16(1U),
		.upper = FC_U16(10000U),
		.init = FC_U16(1000U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 1U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-09：点到点运行速度；ECAT OD 未映射。 */
	[FC_ID_T0_09] =
	{
		.group = FC_GROUP_T0,
		.grade = 9U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0PtpSpeed,
		.lower = FC_U16(1U),
		.upper = FC_U16(10000U),
		.init = FC_U16(200U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 1U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-0A：点到点加速时间；ECAT OD 未映射。 */
	[FC_ID_T0_0A] =
	{
		.group = FC_GROUP_T0,
		.grade = 10U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0PtpAccelerationTime,
		.lower = FC_U16(2U),
		.upper = FC_U16(65535U),
		.init = FC_U16(100U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 2U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-0B：点到点减速时间；ECAT OD 未映射。 */
	[FC_ID_T0_0B] =
	{
		.group = FC_GROUP_T0,
		.grade = 11U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0PtpDecelerationTime,
		.lower = FC_U16(2U),
		.upper = FC_U16(65535U),
		.init = FC_U16(100U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 2U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-0C：到位等待时间；ECAT OD 未映射。 */
	[FC_ID_T0_0C] =
	{
		.group = FC_GROUP_T0,
		.grade = 12U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0InPositionWaitTime,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(100U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 2U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-0D：绝对位置目标 1；ECAT OD 未映射。 */
	[FC_ID_T0_0D] =
	{
		.group = FC_GROUP_T0,
		.grade = 13U,
		.type = FC_TYPE_S32,
		.pVar = &rcCanT0PositionTarget1,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 3U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-0E：绝对位置目标 2；ECAT OD 未映射。 */
	[FC_ID_T0_0E] =
	{
		.group = FC_GROUP_T0,
		.grade = 14U,
		.type = FC_TYPE_S32,
		.pVar = &rcCanT0PositionTarget2,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(1310720L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 3U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-0F：循环次数；ECAT OD 未映射。 */
	[FC_ID_T0_0F] =
	{
		.group = FC_GROUP_T0,
		.grade = 15U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0CycleCount,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(1U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-10：点到点任务类型；ECAT OD 未映射。 */
	[FC_ID_T0_10] =
	{
		.group = FC_GROUP_T0,
		.grade = 16U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0PtpTaskType,
		.lower = FC_U16(0U),
		.upper = FC_U16(1U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-11：到位位置窗口；ECAT OD 未映射。 */
	[FC_ID_T0_11] =
	{
		.group = FC_GROUP_T0,
		.grade = 17U,
		.type = FC_TYPE_U32,
		.pVar = &rcCanT0PositionWindow,
		.lower = FC_U32(0UL),
		.upper = FC_U32(524288UL),
		.init = FC_U32(100UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 3U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-12：到位稳定时间；ECAT OD 未映射。 */
	[FC_ID_T0_12] =
	{
		.group = FC_GROUP_T0,
		.grade = 18U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0InPositionStableTime,
		.lower = FC_U16(1U),
		.upper = FC_U16(65535U),
		.init = FC_U16(20U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 2U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-13：到位/零速速度窗口；ECAT OD 未映射。 */
	[FC_ID_T0_13] =
	{
		.group = FC_GROUP_T0,
		.grade = 19U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0VelocityWindow,
		.lower = FC_U16(0U),
		.upper = FC_U16(100U),
		.init = FC_U16(1U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 1U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-14：试运行状态；ECAT OD 未映射。 */
	[FC_ID_T0_14] =
	{
		.group = FC_GROUP_T0,
		.grade = 20U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0Status,
		.lower = FC_U16(0U),
		.upper = FC_U16(9U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-15：实际使能；ECAT OD 未映射。 */
	[FC_ID_T0_15] =
	{
		.group = FC_GROUP_T0,
		.grade = 21U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0ActualEnable,
		.lower = FC_U16(0U),
		.upper = FC_U16(1U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-16：当前目标编号；ECAT OD 未映射。 */
	[FC_ID_T0_16] =
	{
		.group = FC_GROUP_T0,
		.grade = 22U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0CurrentTarget,
		.lower = FC_U16(0U),
		.upper = FC_U16(2U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-17：剩余循环次数；ECAT OD 未映射。 */
	[FC_ID_T0_17] =
	{
		.group = FC_GROUP_T0,
		.grade = 23U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0RemainingCycles,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-18：试运行错误；ECAT OD 未映射。 */
	[FC_ID_T0_18] =
	{
		.group = FC_GROUP_T0,
		.grade = 24U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0Error,
		.lower = FC_U16(0U),
		.upper = FC_U16(9U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-19：编码器校准模式；ECAT OD 未映射。 */
	[FC_ID_T0_19] =
	{
		.group = FC_GROUP_T0,
		.grade = 25U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0EncoderCalibrationMode,
		.lower = FC_U16(0U),
		.upper = FC_U16(1U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-1A：编码器SPI使能；ECAT OD 未映射。 */
	[FC_ID_T0_1A] =
	{
		.group = FC_GROUP_T0,
		.grade = 26U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0EncoderSpiEnable,
		.lower = FC_U16(0U),
		.upper = FC_U16(1U),
		.init = FC_U16(1U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-1B：VF d轴电压；ECAT OD 未映射。 */
	[FC_ID_T0_1B] =
	{
		.group = FC_GROUP_T0,
		.grade = 27U,
		.type = FC_TYPE_S32,
		.pVar = &rcCanT0VfUd,
		.lower = FC_S32(0L),
		.upper = FC_S32(10000L),
		.init = FC_S32(1200L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-1C：VF 电频率；ECAT OD 未映射。 */
	[FC_ID_T0_1C] =
	{
		.group = FC_GROUP_T0,
		.grade = 28U,
		.type = FC_TYPE_F32,
		.pVar = &rcCanT0VfFrequency,
		.lower = FC_F32(-100.0f),
		.upper = FC_F32(100.0f),
		.init = FC_F32(8.0f),
		.attribute = { .bits = {
			.point = 2U,
			.unit = 4U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-1D：VF q轴电压；ECAT OD 未映射。 */
	[FC_ID_T0_1D] =
	{
		.group = FC_GROUP_T0,
		.grade = 29U,
		.type = FC_TYPE_S32,
		.pVar = &rcCanT0VfUq,
		.lower = FC_S32(-10000L),
		.upper = FC_S32(10000L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-1E：VF 运行命令；ECAT OD 未映射。 */
	[FC_ID_T0_1E] =
	{
		.group = FC_GROUP_T0,
		.grade = 30U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0VfCommand,
		.lower = FC_U16(0U),
		.upper = FC_U16(1U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** T0-1F：VF 实际状态；ECAT OD 未映射。 */
	[FC_ID_T0_1F] =
	{
		.group = FC_GROUP_T0,
		.grade = 31U,
		.type = FC_TYPE_U16,
		.pVar = &rcCanT0VfActual,
		.lower = FC_U16(0U),
		.upper = FC_U16(1U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-00：错误代码；ECAT OD 603F-00h (U16)。 */
	[FC_ID_E6_00] =
	{
		.group = FC_GROUP_E6,
		.grade = 0U,
		.type = FC_TYPE_U16,
		.pVar = &LocalAxes[0].Objects.objErrorCode,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-01：控制字；ECAT OD 6040-00h (U16)。 */
	[FC_ID_E6_01] =
	{
		.group = FC_GROUP_E6,
		.grade = 1U,
		.type = FC_TYPE_U16,
		.pVar = &LocalAxes[0].Objects.objControlWord,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-02：状态字；ECAT OD 6041-00h (U16)。 */
	[FC_ID_E6_02] =
	{
		.group = FC_GROUP_E6,
		.grade = 2U,
		.type = FC_TYPE_U16,
		.pVar = &LocalAxes[0].Objects.objStatusWord,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-03：快速停机选项代码；ECAT OD 605A-00h (S16)。 */
	[FC_ID_E6_03] =
	{
		.group = FC_GROUP_E6,
		.grade = 3U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objQuickStopOptionCode,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(2),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-04：停机选项代码；ECAT OD 605B-00h (S16)。 */
	[FC_ID_E6_04] =
	{
		.group = FC_GROUP_E6,
		.grade = 4U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objShutdownOptionCode,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-05：禁止运行选项代码；ECAT OD 605C-00h (S16)。 */
	[FC_ID_E6_05] =
	{
		.group = FC_GROUP_E6,
		.grade = 5U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objDisableOperationOptionCode,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(1),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-06：暂停选项代码；ECAT OD 605D-00h (S16)。 */
	[FC_ID_E6_06] =
	{
		.group = FC_GROUP_E6,
		.grade = 6U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objHaltOptionCode,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(1),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-07：故障反应选项代码；ECAT OD 605E-00h (S16)。 */
	[FC_ID_E6_07] =
	{
		.group = FC_GROUP_E6,
		.grade = 7U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objFaultReactionCode,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(2),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-08：运行模式；ECAT OD 6060-00h (S8)。 */
	[FC_ID_E6_08] =
	{
		.group = FC_GROUP_E6,
		.grade = 8U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objModesOfOperation,
		.lower = FC_S16(-128),
		.upper = FC_S16(127),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-09：运行模式显示；ECAT OD 6061-00h (S8)。 */
	[FC_ID_E6_09] =
	{
		.group = FC_GROUP_E6,
		.grade = 9U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objModesOfOperationDisplay,
		.lower = FC_S16(-128),
		.upper = FC_S16(127),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0A：位置给定值；ECAT OD 6062-00h (S32)。 */
	[FC_ID_E6_0A] =
	{
		.group = FC_GROUP_E6,
		.grade = 10U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objPositionDemandValue,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0B：内部实际位置；ECAT OD 6063-00h (S32)。 */
	[FC_ID_E6_0B] =
	{
		.group = FC_GROUP_E6,
		.grade = 11U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objPositionActualInternalValue,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0C：实际位置；ECAT OD 6064-00h (S32)。 */
	[FC_ID_E6_0C] =
	{
		.group = FC_GROUP_E6,
		.grade = 12U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objPositionActualValue,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0D：跟随误差窗口；ECAT OD 6065-00h (U32)。 */
	[FC_ID_E6_0D] =
	{
		.group = FC_GROUP_E6,
		.grade = 13U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objFollowingErrorWindow,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0940U,
		.saveEnable = 1U
	},

	/** E6-0E：跟随误差超时时间；ECAT OD 6066-00h (U16)。 */
	[FC_ID_E6_0E] =
	{
		.group = FC_GROUP_E6,
		.grade = 14U,
		.type = FC_TYPE_U16,
		.pVar = &LocalAxes[0].Objects.objFollowingErrorTimeOut,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x0944U,
		.saveEnable = 1U
	},

	/** E6-0F：位置窗口；ECAT OD 6067-00h (U32)。 */
	[FC_ID_E6_0F] =
	{
		.group = FC_GROUP_E6,
		.grade = 15U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objPositionWindow,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0948U,
		.saveEnable = 1U
	},

	/** E6-10：位置窗口时间；ECAT OD 6068-00h (U16)。 */
	[FC_ID_E6_10] =
	{
		.group = FC_GROUP_E6,
		.grade = 16U,
		.type = FC_TYPE_U16,
		.pVar = &LocalAxes[0].Objects.objPositionWindowTime,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(2560U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x094CU,
		.saveEnable = 1U
	},

	/** E6-11：实际速度；ECAT OD 606C-00h (S32)。 */
	[FC_ID_E6_11] =
	{
		.group = FC_GROUP_E6,
		.grade = 17U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objVelocityActualValue,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-12：目标转矩；ECAT OD 6071-00h (S16)。 */
	[FC_ID_E6_12] =
	{
		.group = FC_GROUP_E6,
		.grade = 18U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objTargetTorqueValue,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-13：最大转矩；ECAT OD 6072-00h (U16)。 */
	[FC_ID_E6_13] =
	{
		.group = FC_GROUP_E6,
		.grade = 19U,
		.type = FC_TYPE_U16,
		.pVar = &LocalAxes[0].Objects.objMaxTorque,
		.lower = FC_U16(0U),
		.upper = FC_U16(65535U),
		.init = FC_U16(1000U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-14：实际转矩；ECAT OD 6077-00h (S16)。 */
	[FC_ID_E6_14] =
	{
		.group = FC_GROUP_E6,
		.grade = 20U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objTorqueActualValue,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-15：实际电流；ECAT OD 6078-00h (S16)。 */
	[FC_ID_E6_15] =
	{
		.group = FC_GROUP_E6,
		.grade = 21U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objCurrentActualValue,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-16：软件位置下限；ECAT OD 607D-01h (S32)。 */
	[FC_ID_E6_16] =
	{
		.group = FC_GROUP_E6,
		.grade = 22U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objSoftwarePositionLimit.i32MinLimit,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(-2000000000L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0950U,
		.saveEnable = 1U
	},

	/** E6-17：软件位置上限；ECAT OD 607D-02h (S32)。 */
	[FC_ID_E6_17] =
	{
		.group = FC_GROUP_E6,
		.grade = 23U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objSoftwarePositionLimit.i32MaxLimit,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(2000000000L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0954U,
		.saveEnable = 1U
	},

	/** E6-18：目标位置；ECAT OD 607A-00h (S32)。 */
	[FC_ID_E6_18] =
	{
		.group = FC_GROUP_E6,
		.grade = 24U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objTargetPosition,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-19：原点偏置；ECAT OD 607C-00h (S32)。 */
	[FC_ID_E6_19] =
	{
		.group = FC_GROUP_E6,
		.grade = 25U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objHomeOffset,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0958U,
		.saveEnable = 1U
	},

	/** E6-1A：方向极性；ECAT OD 607E-00h (U8)。 */
	[FC_ID_E6_1A] =
	{
		.group = FC_GROUP_E6,
		.grade = 26U,
		.type = FC_TYPE_U8,
		.pVar = &LocalAxes[0].Objects.objInvertDir,
		.lower = FC_U8(0U),
		.upper = FC_U8(255U),
		.init = FC_U8(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = 0x095CU,
		.saveEnable = 1U
	},

	/** E6-1B：最大轮廓速度；ECAT OD 607F-00h (U32)。 */
	[FC_ID_E6_1B] =
	{
		.group = FC_GROUP_E6,
		.grade = 27U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objMaxProfileVelocity,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(4400UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0960U,
		.saveEnable = 1U
	},

	/** E6-1C：最大电机速度；ECAT OD 6080-00h (U32)。 */
	[FC_ID_E6_1C] =
	{
		.group = FC_GROUP_E6,
		.grade = 28U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objMaxMotorSpeed,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(3300UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0964U,
		.saveEnable = 1U
	},

	/** E6-1D：轮廓速度；ECAT OD 6081-00h (U32)。 */
	[FC_ID_E6_1D] =
	{
		.group = FC_GROUP_E6,
		.grade = 29U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objProfileVelocity,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(300UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0968U,
		.saveEnable = 1U
	},

	/** E6-1E：轮廓加速度；ECAT OD 6083-00h (U32)。 */
	[FC_ID_E6_1E] =
	{
		.group = FC_GROUP_E6,
		.grade = 30U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objProfileAcceleration,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(60000UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x096CU,
		.saveEnable = 1U
	},

	/** E6-1F：轮廓减速度；ECAT OD 6084-00h (U32)。 */
	[FC_ID_E6_1F] =
	{
		.group = FC_GROUP_E6,
		.grade = 31U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objProfileDeceleration,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(60000UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0970U,
		.saveEnable = 1U
	},

	/** E6-20：快速停机减速度；ECAT OD 6085-00h (U32)。 */
	[FC_ID_E6_20] =
	{
		.group = FC_GROUP_E6,
		.grade = 32U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objQuickStopDeclaration,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(600UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0974U,
		.saveEnable = 1U
	},

	/** E6-21：回零方式；ECAT OD 6098-00h (S8)。 */
	[FC_ID_E6_21] =
	{
		.group = FC_GROUP_E6,
		.grade = 33U,
		.type = FC_TYPE_S8,
		.pVar = &LocalAxes[0].Objects.objHomingMethod,
		.lower = FC_S8(-128),
		.upper = FC_S8(127),
		.init = FC_S8(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = 0x0978U,
		.saveEnable = 1U
	},

	/** E6-22：寻找开关速度；ECAT OD 6099-01h (U32)。 */
	[FC_ID_E6_22] =
	{
		.group = FC_GROUP_E6,
		.grade = 34U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objHomingSpeeds.u32Speedduringsearchforswitch,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x097CU,
		.saveEnable = 1U
	},

	/** E6-23：寻找零点速度；ECAT OD 6099-02h (U32)。 */
	[FC_ID_E6_23] =
	{
		.group = FC_GROUP_E6,
		.grade = 35U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objHomingSpeeds.u32Speedduringsearchforzero,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0980U,
		.saveEnable = 1U
	},

	/** E6-24：回零加速度；ECAT OD 609A-00h (U32)。 */
	[FC_ID_E6_24] =
	{
		.group = FC_GROUP_E6,
		.grade = 36U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objHomingAcceleration,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(0UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x0984U,
		.saveEnable = 1U
	},

	/** E6-25：转矩偏置；ECAT OD 60B2-00h (S16)。 */
	[FC_ID_E6_25] =
	{
		.group = FC_GROUP_E6,
		.grade = 37U,
		.type = FC_TYPE_S16,
		.pVar = &LocalAxes[0].Objects.objTorqueOffset,
		.lower = FC_S16(-32768),
		.upper = FC_S16(32767),
		.init = FC_S16(0),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 2U,
		.eepromIndex = 0x0988U,
		.saveEnable = 1U
	},

	/** E6-26：插补周期值；ECAT OD 60C2-01h (U8)。 */
	[FC_ID_E6_26] =
	{
		.group = FC_GROUP_E6,
		.grade = 38U,
		.type = FC_TYPE_U8,
		.pVar = &LocalAxes[0].Objects.objInterpolationTimePeriod.u8InterpolationPeriod,
		.lower = FC_U8(0U),
		.upper = FC_U8(255U),
		.init = FC_U8(1U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = 0x098AU,
		.saveEnable = 1U
	},

	/** E6-27：插补周期指数；ECAT OD 60C2-02h (S8)。 */
	[FC_ID_E6_27] =
	{
		.group = FC_GROUP_E6,
		.grade = 39U,
		.type = FC_TYPE_S8,
		.pVar = &LocalAxes[0].Objects.objInterpolationTimePeriod.i8InterpolationIndex,
		.lower = FC_S8(-128),
		.upper = FC_S8(127),
		.init = FC_S8(-3),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 1U,
		.eepromIndex = 0x098BU,
		.saveEnable = 1U
	},

	/** E6-28：内部位置给定；ECAT OD 60FC-00h (S32)。 */
	[FC_ID_E6_28] =
	{
		.group = FC_GROUP_E6,
		.grade = 40U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objPosDemand,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = 0x098CU,
		.saveEnable = 1U
	},

	/** E6-29：目标速度；ECAT OD 60FF-00h (S32)。 */
	[FC_ID_E6_29] =
	{
		.group = FC_GROUP_E6,
		.grade = 41U,
		.type = FC_TYPE_S32,
		.pVar = &LocalAxes[0].Objects.objTargetVelocity,
		.lower = FC_S32((-2147483647L - 1L)),
		.upper = FC_S32(2147483647L),
		.init = FC_S32(0L),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-2A：支持的驱动模式；ECAT OD 6502-00h (U32)。 */
	[FC_ID_E6_2A] =
	{
		.group = FC_GROUP_E6,
		.grade = 42U,
		.type = FC_TYPE_U32,
		.pVar = &LocalAxes[0].Objects.objSupportedDriveModes,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(901UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.dataLength = 4U,
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	}

};

/** @brief 上位机扫描应反馈的参数 ID，顺序与 JSON 参数顺序一致。 */
const FC_ID g_fcScanFeedbackIds[FC_SCAN_FEEDBACK_COUNT] =
{
	FC_ID_A1_00,
	FC_ID_A1_01,
	FC_ID_A1_02,
	FC_ID_A1_03,
	FC_ID_A1_04
};

const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE] =
{
	[FC_GROUP_A1] = FC_ID_A1_00,
	[FC_GROUP_A2] = FC_ID_A2_00,
	[FC_GROUP_M0] = FC_ID_M0_00,
	[FC_GROUP_E1] = FC_ID_E1_00,
	[FC_GROUP_E2] = FC_ID_E2_00,
	[FC_GROUP_T0] = FC_ID_T0_00,
	[FC_GROUP_E6] = FC_ID_E6_00
};

const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE] =
{
	[FC_GROUP_A1] = FC_GRADE_A1_COUNT,
	[FC_GROUP_A2] = FC_GRADE_A2_COUNT,
	[FC_GROUP_M0] = FC_GRADE_M0_COUNT,
	[FC_GROUP_E1] = FC_GRADE_E1_COUNT,
	[FC_GROUP_E2] = FC_GRADE_E2_COUNT,
	[FC_GROUP_T0] = FC_GRADE_T0_COUNT,
	[FC_GROUP_E6] = FC_GRADE_E6_COUNT
};
