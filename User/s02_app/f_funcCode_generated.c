/**
 * @file f_funcCode_generated.c
 * @brief 由 FuncCodeGenerator 自动生成的参数变量和描述表。
 *
 * 数据源：func_code_database.json
 * 请勿手工修改本文件；应修改 JSON 后重新运行生成器。
 */

#include "h02_app\f_funcCode.h"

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

/** A0-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
uint16_t fc_deviceModelCode = 1113U;

/** A0-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
uint32_t fc_deviceSerialNumber = 0UL;

/** A0-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
uint32_t fc_firmwareVersion = 197379UL;

/** A0-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
uint32_t fc_firmwareBuildDate = 20260716UL;

/** A0-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
uint32_t fc_firmwareBuildTime = 0UL;

/** A2-00：设备控制权；ECAT OD 未映射。 */
volatile uint16_t fc_controlAuthority = 2U;

/** A2-01：CAN Node 地址；ECAT OD 未映射。 */
volatile uint16_t fc_canNodeAddress = 1U;

/** A2-02：CAN 通信控制超时时间；ECAT OD 未映射。 */
volatile uint16_t fc_canControlTimeoutMs = 500U;

/** A2-03：CAN 单位时间接收帧数；ECAT OD 未映射。 */
volatile uint32_t fc_canRxFramesPerSecond = 0UL;

/** A2-04：EtherCAT Sync Mode；ECAT OD 1C32-01h (U16)。 */
volatile uint16_t fc_ecatSyncMode = 0U;

/** A2-05：EtherCAT Cycle Time；ECAT OD 1C32-02h (U32)。 */
volatile uint32_t fc_ecatCycleTimeNs = 0UL;

/** A2-06：EtherCAT Shift Time；ECAT OD 1C32-03h (U32)。 */
volatile uint32_t fc_ecatShiftTimeNs = 0UL;

/** E6-00：错误代码；ECAT OD 603F-00h (U16)。 */
volatile uint16_t fc_ecat603FErrorCode = 0U;

/** E6-01：控制字；ECAT OD 6040-00h (U16)。 */
volatile uint16_t fc_ecat6040ControlWord = 0U;

/** E6-02：状态字；ECAT OD 6041-00h (U16)。 */
volatile uint16_t fc_ecat6041StatusWord = 0U;

/** E6-03：快速停机选项代码；ECAT OD 605A-00h (S16)。 */
volatile int16_t fc_ecat605AQuickStopOption = 2;

/** E6-04：停机选项代码；ECAT OD 605B-00h (S16)。 */
volatile int16_t fc_ecat605BShutdownOption = 0;

/** E6-05：禁止运行选项代码；ECAT OD 605C-00h (S16)。 */
volatile int16_t fc_ecat605CDisableOperationOption = 1;

/** E6-06：暂停选项代码；ECAT OD 605D-00h (S16)。 */
volatile int16_t fc_ecat605DHaltOption = 1;

/** E6-07：故障反应选项代码；ECAT OD 605E-00h (S16)。 */
volatile int16_t fc_ecat605EFaultReactionOption = 2;

/** E6-08：运行模式；ECAT OD 6060-00h (S8)。 */
volatile int16_t fc_ecat6060ModeOfOperation = 0;

/** E6-09：运行模式显示；ECAT OD 6061-00h (S8)。 */
volatile int16_t fc_ecat6061ModeDisplay = 0;

/** E6-0A：位置给定值；ECAT OD 6062-00h (S32)。 */
volatile int32_t fc_ecat6062PositionDemand = 0L;

/** E6-0B：内部实际位置；ECAT OD 6063-00h (S32)。 */
volatile int32_t fc_ecat6063PositionActualInternal = 0L;

/** E6-0C：实际位置；ECAT OD 6064-00h (S32)。 */
volatile int32_t fc_ecat6064PositionActual = 0L;

/** E6-0D：跟随误差窗口；ECAT OD 6065-00h (U32)。 */
volatile uint32_t fc_ecat6065FollowingErrorWindow = 0UL;

/** E6-0E：跟随误差超时时间；ECAT OD 6066-00h (U16)。 */
volatile uint16_t fc_ecat6066FollowingErrorTimeout = 0U;

/** E6-0F：位置窗口；ECAT OD 6067-00h (U32)。 */
volatile uint32_t fc_ecat6067PositionWindow = 0UL;

/** E6-10：位置窗口时间；ECAT OD 6068-00h (U16)。 */
volatile uint16_t fc_ecat6068PositionWindowTime = 2560U;

/** E6-11：实际速度；ECAT OD 606C-00h (S32)。 */
volatile int32_t fc_ecat606CVelocityActual = 0L;

/** E6-12：目标转矩；ECAT OD 6071-00h (S16)。 */
volatile int16_t fc_ecat6071TargetTorque = 0;

/** E6-13：最大转矩；ECAT OD 6072-00h (U16)。 */
volatile uint16_t fc_ecat6072MaxTorque = 1000U;

/** E6-14：实际转矩；ECAT OD 6077-00h (S16)。 */
volatile int16_t fc_ecat6077TorqueActual = 0;

/** E6-15：实际电流；ECAT OD 6078-00h (S16)。 */
volatile int16_t fc_ecat6078CurrentActual = 0;

/** E6-16：软件位置下限；ECAT OD 607D-01h (S32)。 */
volatile int32_t fc_ecat607DMinPositionLimit = -2000000000L;

/** E6-17：软件位置上限；ECAT OD 607D-02h (S32)。 */
volatile int32_t fc_ecat607DMaxPositionLimit = 2000000000L;

/** E6-18：目标位置；ECAT OD 607A-00h (S32)。 */
volatile int32_t fc_ecat607ATargetPosition = 0L;

/** E6-19：原点偏置；ECAT OD 607C-00h (S32)。 */
volatile int32_t fc_ecat607CHomeOffset = 0L;

/** E6-1A：方向极性；ECAT OD 607E-00h (U8)。 */
volatile uint16_t fc_ecat607EInvertDirection = 0U;

/** E6-1B：最大轮廓速度；ECAT OD 607F-00h (U32)。 */
volatile uint32_t fc_ecat607FMaxProfileVelocity = 4400UL;

/** E6-1C：最大电机速度；ECAT OD 6080-00h (U32)。 */
volatile uint32_t fc_ecat6080MaxMotorSpeed = 3300UL;

/** E6-1D：轮廓速度；ECAT OD 6081-00h (U32)。 */
volatile uint32_t fc_ecat6081ProfileVelocity = 300UL;

/** E6-1E：轮廓加速度；ECAT OD 6083-00h (U32)。 */
volatile uint32_t fc_ecat6083ProfileAcceleration = 60000UL;

/** E6-1F：轮廓减速度；ECAT OD 6084-00h (U32)。 */
volatile uint32_t fc_ecat6084ProfileDeceleration = 60000UL;

/** E6-20：快速停机减速度；ECAT OD 6085-00h (U32)。 */
volatile uint32_t fc_ecat6085QuickStopDeceleration = 600UL;

/** E6-21：回零方式；ECAT OD 6098-00h (S8)。 */
volatile int16_t fc_ecat6098HomingMethod = 0;

/** E6-22：寻找开关速度；ECAT OD 6099-01h (U32)。 */
volatile uint32_t fc_ecat6099SearchSwitchSpeed = 0UL;

/** E6-23：寻找零点速度；ECAT OD 6099-02h (U32)。 */
volatile uint32_t fc_ecat6099SearchZeroSpeed = 0UL;

/** E6-24：回零加速度；ECAT OD 609A-00h (U32)。 */
volatile uint32_t fc_ecat609AHomingAcceleration = 0UL;

/** E6-25：转矩偏置；ECAT OD 60B2-00h (S16)。 */
volatile int16_t fc_ecat60B2TorqueOffset = 0;

/** E6-26：插补周期值；ECAT OD 60C2-01h (U8)。 */
volatile uint16_t fc_ecat60C2InterpolationPeriod = 1U;

/** E6-27：插补周期指数；ECAT OD 60C2-02h (S8)。 */
volatile int16_t fc_ecat60C2InterpolationIndex = -3;

/** E6-28：内部位置给定；ECAT OD 60FC-00h (S32)。 */
volatile int32_t fc_ecat60FCPositionDemandInternal = 0L;

/** E6-29：目标速度；ECAT OD 60FF-00h (S32)。 */
volatile int32_t fc_ecat60FFTargetVelocity = 0L;

/** E6-2A：支持的驱动模式；ECAT OD 6502-00h (U32)。 */
volatile uint32_t fc_ecat6502SupportedDriveModes = 901UL;

const FC_ITEM g_fcTable[FC_ID_MAX] =
{
	/** A0-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
	[FC_ID_A0_00] =
	{
		.group = FC_GROUP_A0,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A0-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
	[FC_ID_A0_01] =
	{
		.group = FC_GROUP_A0,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A0-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
	[FC_ID_A0_02] =
	{
		.group = FC_GROUP_A0,
		.grade = 2U,
		.type = FC_TYPE_U32,
		.pVar = &fc_firmwareVersion,
		.lower = FC_U32(0UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(197379UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A0-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
	[FC_ID_A0_03] =
	{
		.group = FC_GROUP_A0,
		.grade = 3U,
		.type = FC_TYPE_U32,
		.pVar = &fc_firmwareBuildDate,
		.lower = FC_U32(0UL),
		.upper = FC_U32(99991231UL),
		.init = FC_U32(20260716UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_ONLY,
			.reserved = 0U
		} },
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A0-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
	[FC_ID_A0_04] =
	{
		.group = FC_GROUP_A0,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-01：CAN Node 地址；ECAT OD 未映射。 */
	[FC_ID_A2_01] =
	{
		.group = FC_GROUP_A2,
		.grade = 1U,
		.type = FC_TYPE_U16,
		.pVar = &fc_canNodeAddress,
		.lower = FC_U16(1U),
		.upper = FC_U16(2046U),
		.init = FC_U16(1U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_AFTER_STOP,
			.writable = FC_WRITABLE_STOP_ONLY,
			.reserved = 0U
		} },
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-03：CAN 单位时间接收帧数；ECAT OD 未映射。 */
	[FC_ID_A2_03] =
	{
		.group = FC_GROUP_A2,
		.grade = 3U,
		.type = FC_TYPE_U32,
		.pVar = &fc_canRxFramesPerSecond,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-04：EtherCAT Sync Mode；ECAT OD 1C32-01h (U16)。 */
	[FC_ID_A2_04] =
	{
		.group = FC_GROUP_A2,
		.grade = 4U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecatSyncMode,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-05：EtherCAT Cycle Time；ECAT OD 1C32-02h (U32)。 */
	[FC_ID_A2_05] =
	{
		.group = FC_GROUP_A2,
		.grade = 5U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecatCycleTimeNs,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** A2-06：EtherCAT Shift Time；ECAT OD 1C32-03h (U32)。 */
	[FC_ID_A2_06] =
	{
		.group = FC_GROUP_A2,
		.grade = 6U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecatShiftTimeNs,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-00：错误代码；ECAT OD 603F-00h (U16)。 */
	[FC_ID_E6_00] =
	{
		.group = FC_GROUP_E6,
		.grade = 0U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecat603FErrorCode,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-01：控制字；ECAT OD 6040-00h (U16)。 */
	[FC_ID_E6_01] =
	{
		.group = FC_GROUP_E6,
		.grade = 1U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecat6040ControlWord,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-02：状态字；ECAT OD 6041-00h (U16)。 */
	[FC_ID_E6_02] =
	{
		.group = FC_GROUP_E6,
		.grade = 2U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecat6041StatusWord,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-03：快速停机选项代码；ECAT OD 605A-00h (S16)。 */
	[FC_ID_E6_03] =
	{
		.group = FC_GROUP_E6,
		.grade = 3U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat605AQuickStopOption,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-04：停机选项代码；ECAT OD 605B-00h (S16)。 */
	[FC_ID_E6_04] =
	{
		.group = FC_GROUP_E6,
		.grade = 4U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat605BShutdownOption,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-05：禁止运行选项代码；ECAT OD 605C-00h (S16)。 */
	[FC_ID_E6_05] =
	{
		.group = FC_GROUP_E6,
		.grade = 5U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat605CDisableOperationOption,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-06：暂停选项代码；ECAT OD 605D-00h (S16)。 */
	[FC_ID_E6_06] =
	{
		.group = FC_GROUP_E6,
		.grade = 6U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat605DHaltOption,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-07：故障反应选项代码；ECAT OD 605E-00h (S16)。 */
	[FC_ID_E6_07] =
	{
		.group = FC_GROUP_E6,
		.grade = 7U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat605EFaultReactionOption,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-08：运行模式；ECAT OD 6060-00h (S8)。 */
	[FC_ID_E6_08] =
	{
		.group = FC_GROUP_E6,
		.grade = 8U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat6060ModeOfOperation,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-09：运行模式显示；ECAT OD 6061-00h (S8)。 */
	[FC_ID_E6_09] =
	{
		.group = FC_GROUP_E6,
		.grade = 9U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat6061ModeDisplay,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0A：位置给定值；ECAT OD 6062-00h (S32)。 */
	[FC_ID_E6_0A] =
	{
		.group = FC_GROUP_E6,
		.grade = 10U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat6062PositionDemand,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0B：内部实际位置；ECAT OD 6063-00h (S32)。 */
	[FC_ID_E6_0B] =
	{
		.group = FC_GROUP_E6,
		.grade = 11U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat6063PositionActualInternal,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0C：实际位置；ECAT OD 6064-00h (S32)。 */
	[FC_ID_E6_0C] =
	{
		.group = FC_GROUP_E6,
		.grade = 12U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat6064PositionActual,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0D：跟随误差窗口；ECAT OD 6065-00h (U32)。 */
	[FC_ID_E6_0D] =
	{
		.group = FC_GROUP_E6,
		.grade = 13U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6065FollowingErrorWindow,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0E：跟随误差超时时间；ECAT OD 6066-00h (U16)。 */
	[FC_ID_E6_0E] =
	{
		.group = FC_GROUP_E6,
		.grade = 14U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecat6066FollowingErrorTimeout,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-0F：位置窗口；ECAT OD 6067-00h (U32)。 */
	[FC_ID_E6_0F] =
	{
		.group = FC_GROUP_E6,
		.grade = 15U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6067PositionWindow,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-10：位置窗口时间；ECAT OD 6068-00h (U16)。 */
	[FC_ID_E6_10] =
	{
		.group = FC_GROUP_E6,
		.grade = 16U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecat6068PositionWindowTime,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-11：实际速度；ECAT OD 606C-00h (S32)。 */
	[FC_ID_E6_11] =
	{
		.group = FC_GROUP_E6,
		.grade = 17U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat606CVelocityActual,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-12：目标转矩；ECAT OD 6071-00h (S16)。 */
	[FC_ID_E6_12] =
	{
		.group = FC_GROUP_E6,
		.grade = 18U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat6071TargetTorque,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-13：最大转矩；ECAT OD 6072-00h (U16)。 */
	[FC_ID_E6_13] =
	{
		.group = FC_GROUP_E6,
		.grade = 19U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecat6072MaxTorque,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-14：实际转矩；ECAT OD 6077-00h (S16)。 */
	[FC_ID_E6_14] =
	{
		.group = FC_GROUP_E6,
		.grade = 20U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat6077TorqueActual,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-15：实际电流；ECAT OD 6078-00h (S16)。 */
	[FC_ID_E6_15] =
	{
		.group = FC_GROUP_E6,
		.grade = 21U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat6078CurrentActual,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-16：软件位置下限；ECAT OD 607D-01h (S32)。 */
	[FC_ID_E6_16] =
	{
		.group = FC_GROUP_E6,
		.grade = 22U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat607DMinPositionLimit,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-17：软件位置上限；ECAT OD 607D-02h (S32)。 */
	[FC_ID_E6_17] =
	{
		.group = FC_GROUP_E6,
		.grade = 23U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat607DMaxPositionLimit,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-18：目标位置；ECAT OD 607A-00h (S32)。 */
	[FC_ID_E6_18] =
	{
		.group = FC_GROUP_E6,
		.grade = 24U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat607ATargetPosition,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-19：原点偏置；ECAT OD 607C-00h (S32)。 */
	[FC_ID_E6_19] =
	{
		.group = FC_GROUP_E6,
		.grade = 25U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat607CHomeOffset,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-1A：方向极性；ECAT OD 607E-00h (U8)。 */
	[FC_ID_E6_1A] =
	{
		.group = FC_GROUP_E6,
		.grade = 26U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecat607EInvertDirection,
		.lower = FC_U16(0U),
		.upper = FC_U16(255U),
		.init = FC_U16(0U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-1B：最大轮廓速度；ECAT OD 607F-00h (U32)。 */
	[FC_ID_E6_1B] =
	{
		.group = FC_GROUP_E6,
		.grade = 27U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat607FMaxProfileVelocity,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-1C：最大电机速度；ECAT OD 6080-00h (U32)。 */
	[FC_ID_E6_1C] =
	{
		.group = FC_GROUP_E6,
		.grade = 28U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6080MaxMotorSpeed,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-1D：轮廓速度；ECAT OD 6081-00h (U32)。 */
	[FC_ID_E6_1D] =
	{
		.group = FC_GROUP_E6,
		.grade = 29U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6081ProfileVelocity,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-1E：轮廓加速度；ECAT OD 6083-00h (U32)。 */
	[FC_ID_E6_1E] =
	{
		.group = FC_GROUP_E6,
		.grade = 30U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6083ProfileAcceleration,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-1F：轮廓减速度；ECAT OD 6084-00h (U32)。 */
	[FC_ID_E6_1F] =
	{
		.group = FC_GROUP_E6,
		.grade = 31U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6084ProfileDeceleration,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-20：快速停机减速度；ECAT OD 6085-00h (U32)。 */
	[FC_ID_E6_20] =
	{
		.group = FC_GROUP_E6,
		.grade = 32U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6085QuickStopDeceleration,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-21：回零方式；ECAT OD 6098-00h (S8)。 */
	[FC_ID_E6_21] =
	{
		.group = FC_GROUP_E6,
		.grade = 33U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat6098HomingMethod,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-22：寻找开关速度；ECAT OD 6099-01h (U32)。 */
	[FC_ID_E6_22] =
	{
		.group = FC_GROUP_E6,
		.grade = 34U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6099SearchSwitchSpeed,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-23：寻找零点速度；ECAT OD 6099-02h (U32)。 */
	[FC_ID_E6_23] =
	{
		.group = FC_GROUP_E6,
		.grade = 35U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6099SearchZeroSpeed,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-24：回零加速度；ECAT OD 609A-00h (U32)。 */
	[FC_ID_E6_24] =
	{
		.group = FC_GROUP_E6,
		.grade = 36U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat609AHomingAcceleration,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-25：转矩偏置；ECAT OD 60B2-00h (S16)。 */
	[FC_ID_E6_25] =
	{
		.group = FC_GROUP_E6,
		.grade = 37U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat60B2TorqueOffset,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-26：插补周期值；ECAT OD 60C2-01h (U8)。 */
	[FC_ID_E6_26] =
	{
		.group = FC_GROUP_E6,
		.grade = 38U,
		.type = FC_TYPE_U16,
		.pVar = &fc_ecat60C2InterpolationPeriod,
		.lower = FC_U16(0U),
		.upper = FC_U16(255U),
		.init = FC_U16(1U),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-27：插补周期指数；ECAT OD 60C2-02h (S8)。 */
	[FC_ID_E6_27] =
	{
		.group = FC_GROUP_E6,
		.grade = 39U,
		.type = FC_TYPE_S16,
		.pVar = &fc_ecat60C2InterpolationIndex,
		.lower = FC_S16(-128),
		.upper = FC_S16(127),
		.init = FC_S16(-3),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-28：内部位置给定；ECAT OD 60FC-00h (S32)。 */
	[FC_ID_E6_28] =
	{
		.group = FC_GROUP_E6,
		.grade = 40U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat60FCPositionDemandInternal,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-29：目标速度；ECAT OD 60FF-00h (S32)。 */
	[FC_ID_E6_29] =
	{
		.group = FC_GROUP_E6,
		.grade = 41U,
		.type = FC_TYPE_S32,
		.pVar = &fc_ecat60FFTargetVelocity,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** E6-2A：支持的驱动模式；ECAT OD 6502-00h (U32)。 */
	[FC_ID_E6_2A] =
	{
		.group = FC_GROUP_E6,
		.grade = 42U,
		.type = FC_TYPE_U32,
		.pVar = &fc_ecat6502SupportedDriveModes,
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
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	}

};

/** @brief 上位机扫描应反馈的参数 ID，顺序与 JSON 参数顺序一致。 */
const FC_ID g_fcScanFeedbackIds[FC_SCAN_FEEDBACK_COUNT] =
{
	FC_ID_A0_00,
	FC_ID_A0_01,
	FC_ID_A0_02,
	FC_ID_A0_03,
	FC_ID_A0_04
};

const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE] =
{
	[FC_GROUP_A0] = FC_ID_A0_00,
	[FC_GROUP_A2] = FC_ID_A2_00,
	[FC_GROUP_E6] = FC_ID_E6_00
};

const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE] =
{
	[FC_GROUP_A0] = FC_GRADE_A0_COUNT,
	[FC_GROUP_A2] = FC_GRADE_A2_COUNT,
	[FC_GROUP_E6] = FC_GRADE_E6_COUNT
};
