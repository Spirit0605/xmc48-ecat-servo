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

/** F0-00：电机控制模式；ECAT OD 6060-00h。 */
volatile uint16_t fc_motorCtrlMode = 0U;

/** F0-01：预置频率；ECAT OD 60FF-00h。 */
volatile uint16_t fc_presetFrq = 5000U;

/** F0-02：位置指令；ECAT OD 607A-00h。 */
volatile int32_t fc_position = 0L;

/** F0-03：编码器分辨率；ECAT OD 608F-01h。 */
volatile uint32_t fc_encoderResolution = 131072UL;

/** F0-04：电流限制；ECAT OD 6073-00h。 */
volatile float32_t fc_currentLimit = 10.0f;

/** N0-00：Product Code；ECAT OD 1018-02h。 */
uint16_t fc_productCode = 1113U;

/** N0-01：参数库版本；ECAT OD 2000-07h。 */
uint32_t fc_parameterVersion = 65536UL;

const FC_ITEM g_fcTable[FC_ID_MAX] =
{
	/** F0-00：电机控制模式；ECAT OD 6060-00h。 */
	[FC_ID_F0_00] =
	{
		.group = FC_GROUP_F0,
		.grade = 0U,
		.type = FC_TYPE_U16,
		.pVar = &fc_motorCtrlMode,
		.lower = FC_U16(0U),
		.upper = FC_U16(2U),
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

	/** F0-01：预置频率；ECAT OD 60FF-00h。 */
	[FC_ID_F0_01] =
	{
		.group = FC_GROUP_F0,
		.grade = 1U,
		.type = FC_TYPE_U16,
		.pVar = &fc_presetFrq,
		.lower = FC_U16(0U),
		.upper = FC_U16(60000U),
		.init = FC_U16(5000U),
		.attribute = { .bits = {
			.point = 2U,
			.unit = 1U,
			.effectTiming = FC_EFFECT_REAL_TIME,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** F0-02：位置指令；ECAT OD 607A-00h。 */
	[FC_ID_F0_02] =
	{
		.group = FC_GROUP_F0,
		.grade = 2U,
		.type = FC_TYPE_S32,
		.pVar = &fc_position,
		.lower = FC_S32(-100000000L),
		.upper = FC_S32(100000000L),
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

	/** F0-03：编码器分辨率；ECAT OD 608F-01h。 */
	[FC_ID_F0_03] =
	{
		.group = FC_GROUP_F0,
		.grade = 3U,
		.type = FC_TYPE_U32,
		.pVar = &fc_encoderResolution,
		.lower = FC_U32(1UL),
		.upper = FC_U32(4294967295UL),
		.init = FC_U32(131072UL),
		.attribute = { .bits = {
			.point = 0U,
			.unit = 0U,
			.effectTiming = FC_EFFECT_NEXT_POWER_ON,
			.writable = FC_WRITABLE_READ_WRITE,
			.reserved = 0U
		} },
		.eepromIndex = FC_EEPROM_INDEX_NONE,
		.saveEnable = 0U
	},

	/** F0-04：电流限制；ECAT OD 6073-00h。 */
	[FC_ID_F0_04] =
	{
		.group = FC_GROUP_F0,
		.grade = 4U,
		.type = FC_TYPE_F32,
		.pVar = &fc_currentLimit,
		.lower = FC_F32(0.0f),
		.upper = FC_F32(100.0f),
		.init = FC_F32(10.0f),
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

	/** N0-00：Product Code；ECAT OD 1018-02h。 */
	[FC_ID_N0_00] =
	{
		.group = FC_GROUP_N0,
		.grade = 0U,
		.type = FC_TYPE_U16,
		.pVar = &fc_productCode,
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

	/** N0-01：参数库版本；ECAT OD 2000-07h。 */
	[FC_ID_N0_01] =
	{
		.group = FC_GROUP_N0,
		.grade = 1U,
		.type = FC_TYPE_U32,
		.pVar = &fc_parameterVersion,
		.lower = FC_U32(0UL),
		.upper = FC_U32(16777215UL),
		.init = FC_U32(65536UL),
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

const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE] =
{
	[FC_GROUP_F0] = FC_ID_F0_00,
	[FC_GROUP_N0] = FC_ID_N0_00
};

const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE] =
{
	[FC_GROUP_F0] = FC_GRADE_F0_COUNT,
	[FC_GROUP_N0] = FC_GRADE_N0_COUNT
};
