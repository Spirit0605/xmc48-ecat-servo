/**
 * @file f_funcCode.c
 * @brief 功能码参数数据库公共 API 实现。
 *
 * 参数变量、参数描述表、功能码 ID、版本及型号信息由 JSON 自动生成到
 * f_funcCode_generated.c/.h；本文件只维护稳定的查找、读取、写入和复位接口。
 */

#include "h02_app\f_funcCode.h"
#include "h02_app\Motor_ctrlInit.h"
#include "h02_app\motor_SetRunMode.h"
#include "SSC\Src\cia402appl.h"
#include "E_EEPROM_XMC4/e_eeprom_xmc4.h"

typedef union
{
	float32_t f32;
	uint32_t u32;
} FC_RAW_FLOAT;

static int16_t Fc_ValidateValue(const FC_ITEM *item, const FC_VALUE *value);

static uint16_t Fc_TypeDataLength(FC_DATA_TYPE type)
{
	switch (type)
	{
		case FC_TYPE_U8:
		case FC_TYPE_S8: return 1U;
		case FC_TYPE_U16:
		case FC_TYPE_S16: return 2U;
		case FC_TYPE_U32:
		case FC_TYPE_S32:
		case FC_TYPE_F32: return 4U;
		default: return 0U;
	}
}

static int16_t Fc_ValueToRaw(FC_DATA_TYPE type,
						 const FC_VALUE *value,
						 uint32_t *rawData)
{
	FC_RAW_FLOAT raw;

	if ((value == NULL) || (rawData == NULL)) return FC_ERR_ARGUMENT;
	switch (type)
	{
		case FC_TYPE_U8: *rawData = value->u8; break;
		case FC_TYPE_S8: *rawData = (uint8_t)value->s8; break;
		case FC_TYPE_U16: *rawData = value->u16; break;
		case FC_TYPE_S16: *rawData = (uint16_t)value->s16; break;
		case FC_TYPE_U32: *rawData = value->u32; break;
		case FC_TYPE_S32: *rawData = (uint32_t)value->s32; break;
		case FC_TYPE_F32:
			raw.f32 = value->f32;
			*rawData = raw.u32;
			break;
		default: return FC_ERR_TYPE;
	}
	return FC_OK;
}

static int16_t Fc_RawToValue(FC_DATA_TYPE type,
						 uint32_t rawData,
						 FC_VALUE *value)
{
	FC_RAW_FLOAT raw;

	if (value == NULL) return FC_ERR_ARGUMENT;
	switch (type)
	{
		case FC_TYPE_U8: value->u8 = (uint8_t)rawData; break;
		case FC_TYPE_S8: value->s8 = (int8_t)(uint8_t)rawData; break;
		case FC_TYPE_U16: value->u16 = (uint16_t)rawData; break;
		case FC_TYPE_S16: value->s16 = (int16_t)(uint16_t)rawData; break;
		case FC_TYPE_U32: value->u32 = rawData; break;
		case FC_TYPE_S32: value->s32 = (int32_t)rawData; break;
		case FC_TYPE_F32:
			raw.u32 = rawData;
			value->f32 = raw.f32;
			break;
		default: return FC_ERR_TYPE;
	}
	return FC_OK;
}

/**
 * @brief 获取参数数据库版本和适用型号信息。
 * @return 只读的数据库信息指针。
 */
const FC_DATABASE_INFO *Fc_GetDatabaseInfo(void)
{
	return &g_fcDatabaseInfo;
}

/**
 * @brief 根据逻辑 ID 获取参数描述项。
 * @param[in] id 功能码逻辑 ID。
 * @return 成功时返回参数描述项指针；ID 无效或变量指针为空时返回 NULL。
 */
const FC_ITEM *Fc_GetItem(FC_ID id)
{
	if ((uint32_t)id >= (uint32_t)FC_ID_MAX)
		return NULL;

	if (g_fcTable[id].pVar == NULL)
		return NULL;

	return &g_fcTable[id];
}

/**
 * @brief 根据属性字检查参数在当前运行状态下是否允许在线写入。
 * @param[in] id 功能码逻辑 ID。
 * @param[in] isRunning 0 表示停机，非 0 表示正在运行。
 * @return 返回属性检查结果，具体错误码见 f_funcCode.h。
 */
int16_t Fc_CheckWriteAccess(FC_ID id, uint8_t isRunning)
{
	const FC_ITEM *item = Fc_GetItem(id);

	if (item == NULL)
	{
		return FC_ERR_ARGUMENT;
	}

	switch ((FC_WRITABLE_TYPE)item->attribute.bits.writable)
	{
		case FC_WRITABLE_READ_WRITE:
			break;

		case FC_WRITABLE_STOP_ONLY:
			if (isRunning != 0U)
			{
				return FC_ERR_STATE;
			}
			break;

		case FC_WRITABLE_READ_ONLY:
		case FC_WRITABLE_RESERVED:
		default:
			return FC_ERR_READ_ONLY;
	}

	switch ((FC_EFFECT_TIMING_TYPE)item->attribute.bits.effectTiming)
	{
		case FC_EFFECT_REAL_TIME:
			return FC_OK;

		case FC_EFFECT_AFTER_STOP:
			return (isRunning == 0U) ? FC_OK : FC_ERR_STATE;

		case FC_EFFECT_NEXT_POWER_ON:
		case FC_EFFECT_RESERVED:
		default:
			return FC_ERR_EFFECT_TIMING;
	}
}

/**
 * @brief 根据参数组和组内序号查找功能码逻辑 ID。
 * @param[in] group 参数组编号。
 * @param[in] grade 参数在组内的序号。
 * @param[out] id 用于接收查找到的逻辑 ID。
 * @retval FC_OK 查找成功。
 * @retval FC_ERR_ARGUMENT id 指针为空。
 * @retval FC_ERR_NOT_FOUND 参数不存在或描述项配置不一致。
 */
int16_t Fc_FindId(uint16_t group, uint16_t grade, FC_ID *id)
{
	uint32_t tableIndex;

	if (id == NULL)
		return FC_ERR_ARGUMENT;

	if ((group >= FC_GROUP_INDEX_SIZE) ||
		(grade >= g_fcGroupParamCount[group]))
		return FC_ERR_NOT_FOUND;

	tableIndex = (uint32_t)g_fcGroupBase[group] + (uint32_t)grade;
	if (tableIndex >= (uint32_t)FC_ID_MAX)
		return FC_ERR_NOT_FOUND;

	if ((g_fcTable[tableIndex].group != group) ||
		(g_fcTable[tableIndex].grade != grade) ||
		(g_fcTable[tableIndex].pVar == NULL))
		return FC_ERR_NOT_FOUND;

	*id = (FC_ID)tableIndex;
	return FC_OK;
}



/**
 * @brief 从真实参数变量读取当前值。
 * @param[in] id 功能码逻辑 ID。
 * @param[out] value 用于接收参数值的联合体。
 * @retval FC_OK 读取成功。
 * @retval FC_ERR_ARGUMENT ID 或输出指针无效。
 * @retval FC_ERR_TYPE 参数类型无效。
 */
int16_t Fc_Read(FC_ID id, FC_VALUE *value)
{
	const FC_ITEM *item;

	if (value == NULL)
		return FC_ERR_ARGUMENT;

	item = Fc_GetItem(id);
	if (item == NULL)
		return FC_ERR_ARGUMENT;

	/* Preserve legacy CAN widths without dereferencing a differently sized OD variable. */
	switch (id)
	{
	case FC_ID_E6_08: value->s16 = ModesOfOperation0x6060; return FC_OK;
	case FC_ID_E6_09: value->s16 = ModesOfOperationDisplay0x6061; return FC_OK;
	case FC_ID_E6_0D: value->u32 = (uint32_t)FollowingErrorWindow0x6065; return FC_OK;
	case FC_ID_E6_0E: if (FollowingErrorTimeOut0x6066 < 0 || FollowingErrorTimeOut0x6066 > 65535L) return FC_ERR_RANGE; value->u16 = (uint16_t)FollowingErrorTimeOut0x6066; return FC_OK;
	case FC_ID_E6_0F: value->u32 = (uint32_t)SubIndex0000x6067; return FC_OK;
	case FC_ID_E6_14: if (TorqueActualValue0x6077 < -32768L || TorqueActualValue0x6077 > 32767L) return FC_ERR_RANGE; value->s16 = (int16_t)TorqueActualValue0x6077; return FC_OK;
	default: break;
	}

	switch (item->type)
	{
		case FC_TYPE_U8:
			value->u8 = *((volatile uint8_t *)item->pVar);
			break;
		case FC_TYPE_S8:
			value->s8 = *((volatile int8_t *)item->pVar);
			break;
		case FC_TYPE_U16:
			value->u16 = *((volatile uint16_t *)item->pVar);
			break;
		case FC_TYPE_S16:
			value->s16 = *((volatile int16_t *)item->pVar);
			break;
		case FC_TYPE_U32:
			value->u32 = *((volatile uint32_t *)item->pVar);
			break;
		case FC_TYPE_S32:
			value->s32 = *((volatile int32_t *)item->pVar);
			break;
		case FC_TYPE_F32:
			value->f32 = *((volatile float32_t *)item->pVar);
			break;
		default:
			return FC_ERR_TYPE;
	}

	return FC_OK;
}

/**
 * @brief 检查参数范围并写入真实参数变量。
 * @param[in] id 功能码逻辑 ID。
 * @param[in] value 待写入的参数值。
 * @retval FC_OK 写入成功。
 * @retval FC_ERR_ARGUMENT ID 或输入指针无效。
 * @retval FC_ERR_RANGE 数值越界或浮点数为 NaN。
 * @retval FC_ERR_TYPE 参数类型无效。
 * @note 写入成功后控制算法可直接读取对应的 fc_* 真实变量。
 */
int16_t Fc_Write(FC_ID id, const FC_VALUE *value)
{
	const FC_ITEM *item;

	if (value == NULL)
		return FC_ERR_ARGUMENT;

	item = Fc_GetItem(id);
	if (item == NULL)
		return FC_ERR_ARGUMENT;

	/* Validate the legacy wire value before converting to native OD storage. */
	if (id == FC_ID_E6_08 || id == FC_ID_E6_09 || id == FC_ID_E6_0D ||
	    id == FC_ID_E6_0E || id == FC_ID_E6_0F || id == FC_ID_E6_14)
	{
		int16_t status = Fc_ValidateValue(item, value);
		if (status != FC_OK) return status;
		switch (id)
		{
		case FC_ID_E6_08: if (value->s16 < -128 || value->s16 > 127) return FC_ERR_RANGE; ModesOfOperation0x6060 = (INT8)value->s16; break;
		case FC_ID_E6_09: if (value->s16 < -128 || value->s16 > 127) return FC_ERR_RANGE; ModesOfOperationDisplay0x6061 = (INT8)value->s16; break;
		case FC_ID_E6_0D: if (value->u32 > 2147483647UL) return FC_ERR_RANGE; FollowingErrorWindow0x6065 = (INT32)value->u32; break;
		case FC_ID_E6_0E: FollowingErrorTimeOut0x6066 = value->u16; break;
		case FC_ID_E6_0F: if (value->u32 > 2147483647UL) return FC_ERR_RANGE; SubIndex0000x6067 = (INT32)value->u32; break;
		case FC_ID_E6_14: TorqueActualValue0x6077 = value->s16; break;
		default: return FC_ERR_ARGUMENT;
		}
		return FC_OK;
	}

	switch (item->type)
	{
		case FC_TYPE_U8:
			if ((value->u8 < item->lower.u8) ||
				(value->u8 > item->upper.u8))
				return FC_ERR_RANGE;
			*((volatile uint8_t *)item->pVar) = value->u8;
			break;

		case FC_TYPE_S8:
			if ((value->s8 < item->lower.s8) ||
				(value->s8 > item->upper.s8))
				return FC_ERR_RANGE;
			*((volatile int8_t *)item->pVar) = value->s8;
			break;

		case FC_TYPE_U16:
			if ((value->u16 < item->lower.u16) ||
				(value->u16 > item->upper.u16))
				return FC_ERR_RANGE;
			*((volatile uint16_t *)item->pVar) = value->u16;
			break;

		case FC_TYPE_S16:
			if ((value->s16 < item->lower.s16) ||
				(value->s16 > item->upper.s16))
				return FC_ERR_RANGE;
			*((volatile int16_t *)item->pVar) = value->s16;
			break;

		case FC_TYPE_U32:
			if ((value->u32 < item->lower.u32) ||
				(value->u32 > item->upper.u32))
				return FC_ERR_RANGE;
			*((volatile uint32_t *)item->pVar) = value->u32;
			break;

		case FC_TYPE_S32:
			if ((value->s32 < item->lower.s32) ||
				(value->s32 > item->upper.s32))
				return FC_ERR_RANGE;
			*((volatile int32_t *)item->pVar) = value->s32;
			break;

		case FC_TYPE_F32:
			/* 浮点数与自身不相等时为 NaN，必须在上下限检查前拒绝。 */
			if ((value->f32 != value->f32) ||
				(value->f32 < item->lower.f32) ||
				(value->f32 > item->upper.f32))
				return FC_ERR_RANGE;
			*((volatile float32_t *)item->pVar) = value->f32;
			break;

		default:
			return FC_ERR_TYPE;
	}

	return FC_OK;
}

int16_t Fc_RestoreRaw(FC_ID id, uint8_t datatype, uint32_t rawData)
{
	const FC_ITEM *item = Fc_GetItem(id);
	FC_VALUE value;
	int16_t result;

	if (item == NULL)
		return FC_ERR_ARGUMENT;
	if ((uint8_t)item->type != datatype)
		return FC_ERR_TYPE;

	result = Fc_RawToValue(item->type, rawData, &value);
	return (result == FC_OK) ? Fc_Write(id, &value) : result;
}

/* 生成数据库保留电机单位；协议RAM及FCP2保存末端count单位。 */
static uint8_t Fc_IsOutputRateParameter(const FC_ITEM *item)
{
	return (item == &g_fcTable[FC_ID_E6_1B]) ||
		(item == &g_fcTable[FC_ID_E6_1D]) ||
		(item == &g_fcTable[FC_ID_E6_1E]) ||
		(item == &g_fcTable[FC_ID_E6_1F]) ||
		(item == &g_fcTable[FC_ID_E6_20]);
}

static uint32_t Fc_MotorRateToCounts(uint32_t motor_rate)
{
	uint64_t counts = CIA402_MOTOR_RATE_TO_COUNTS(motor_rate);

	return (counts > UINT32_MAX) ? UINT32_MAX : (uint32_t)counts;
}

static FC_VALUE Fc_DefaultValue(const FC_ITEM *item)
{
	FC_VALUE value = item->init;

	if (Fc_IsOutputRateParameter(item))
		value.u32 = Fc_MotorRateToCounts(value.u32);
	return value;
}

/**
 * @brief 恢复默认值；速度类参数同步换算为当前接口的末端单位。
 * @param[in] id 功能码逻辑 ID。
 * @return 返回 Fc_Write() 的执行状态。
 */
int16_t Fc_Reset(FC_ID id)
{
	const FC_ITEM *item = Fc_GetItem(id);
	FC_VALUE value;

	if (item == NULL)
		return FC_ERR_ARGUMENT;

	value = Fc_DefaultValue(item);
	return Fc_Write(id, &value);
}

int16_t Fc_Access(uint16_t group,
				  uint16_t grade,
				  uint8_t datatype,
				  uint8_t rw,
				  uint32_t rawData,
				  FC_ACCESS_RESULT *output)
{
	const FC_ITEM *item;
	FC_VALUE value;
	FC_ID id;
	uint8_t actualType;
	int16_t result;

	if (output == NULL) return FC_ERR_ARGUMENT;
	output->datatype = FC_TYPE_NONE;
	output->rawData = 0U;

	result = Fc_FindId(group, grade, &id);
	if (result != FC_OK) return result;
	item = Fc_GetItem(id);
	if (item == NULL) return FC_ERR_NOT_FOUND;

	actualType = (uint8_t)item->type;
	if ((actualType <= FC_TYPE_NONE) || (actualType >= FC_TYPE_MAX))
		return FC_ERR_TYPE;
	output->datatype = actualType;

	if (rw == FC_ACCESS_READ)
	{
		if ((datatype != FC_TYPE_NONE) && (datatype != actualType))
			return FC_ERR_TYPE;
	}
	else if ((rw == FC_ACCESS_WRITE) || (rw == FC_ACCESS_RESET))
	{
		if ((rw == FC_ACCESS_WRITE) && (datatype != actualType))
			return FC_ERR_TYPE;
		result = Fc_CheckWriteAccess(
			id, (Motor0_stcRunPar.u8Status == MOTOR_STOP) ? 0U : 1U);
		if (result != FC_OK) return result;
		if (rw == FC_ACCESS_WRITE)
		{
			/* 命令对象只校验写入签名，不将签名保存到参数变量中。 */
			if (id == FC_ID_A2_0A)
			{
				if (rawData != FC_EEPROM_COMMAND_SAVE) return FC_ERR_RANGE;
				result = f_StoreValueToEeprom();
				fc_eepromStatus = (result == FC_OK) ? FC_EEPROM_STATUS_SUCCESS :
					FC_EEPROM_STATUS_SAVE_FAILED;
			}
			else if (id == FC_ID_A2_0B)
			{
				if (rawData != FC_EEPROM_COMMAND_LOAD) return FC_ERR_RANGE;
				result = f_RestoreDefaultValue();
				fc_eepromStatus = (result == FC_OK) ? FC_EEPROM_STATUS_SUCCESS :
					FC_EEPROM_STATUS_RESTORE_FAILED;
			}
			else
			{
				result = Fc_RawToValue(item->type, rawData, &value);
				if (result == FC_OK) result = Fc_Write(id, &value);
			}
		}
		else
		{
			result = Fc_Reset(id);
		}
		if (result != FC_OK) return result;
	}
	else
	{
		return FC_ERR_OPERATION;
	}

	result = Fc_Read(id, &value);
	if (result != FC_OK) return result;
	return Fc_ValueToRaw(item->type, &value, &output->rawData);
}

/**
 * @brief 将所有已配置参数恢复为默认值。
 * @note 当前参数表在编译期保证默认值合法，因此忽略单项复位返回值。
 */
void Fc_ResetAll(void)
{
	uint32_t id;

	for (id = 0U; id < (uint32_t)FC_ID_MAX; ++id)
		(void)Fc_Reset((FC_ID)id);
}

int16_t Fc_CheckStoreAccess(FC_ID id)
{
	const FC_ITEM *item = Fc_GetItem(id);

	if (item == NULL)
		return FC_ERR_ARGUMENT;
	if (item->saveEnable == 0U)
		return FC_ERR_OPERATION;
	if ((item->eepromIndex == FC_EEPROM_INDEX_NONE) ||
		(item->dataLength != Fc_TypeDataLength(item->type)))
		return FC_ERR_INTERNAL;
	if (Motor0_stcRunPar.u8Status != MOTOR_STOP)
		return FC_ERR_STATE;
	return FC_OK;
}

static uint8_t Fc_WriteEepromMagic(void)
{
	const uint8_t magic[4] = {
		(uint8_t)FC_EEPROM_MAGIC_VALUE,
		(uint8_t)(FC_EEPROM_MAGIC_VALUE >> 8),
		(uint8_t)(FC_EEPROM_MAGIC_VALUE >> 16),
		(uint8_t)(FC_EEPROM_MAGIC_VALUE >> 24)
	};

	return E_EEPROM_XMC4_WriteArray(FC_EEPROM_MAGIC_ADDRESS,
		magic, (uint16_t)sizeof(magic)) ? 1U : 0U;
}

static uint32_t Fc_ReadEepromMagic(void)
{
	uint8_t data[4];
	uint32_t magic;

	E_EEPROM_XMC4_ReadArray(FC_EEPROM_MAGIC_ADDRESS,
		data, (uint16_t)sizeof(data));
	magic = ((uint32_t)data[0]) |
		((uint32_t)data[1] << 8) |
		((uint32_t)data[2] << 16) |
		((uint32_t)data[3] << 24);
	return magic;
}

static uint8_t Fc_IsEepromMagicValid(void)
{
	uint32_t magic = Fc_ReadEepromMagic();

	return (magic == FC_EEPROM_MAGIC_VALUE) ||
		(magic == FC_EEPROM_LEGACY_MAGIC_VALUE);
}

static uint32_t Fc_UpdateCrc32(uint32_t crc, const uint8_t *data,
	uint16_t length)
{
	uint16_t index;
	uint8_t bit;

	for (index = 0U; index < length; ++index)
	{
		crc ^= data[index];
		for (bit = 0U; bit < 8U; ++bit)
			crc = ((crc & 1U) != 0U) ?
				((crc >> 1) ^ 0xEDB88320UL) : (crc >> 1);
	}
	return crc;
}

static uint32_t Fc_CalculateEepromPayloadCrc32(void)
{
	uint32_t id;
	uint32_t crc = 0xFFFFFFFFUL;

	for (id = 0U; id < (uint32_t)FC_ID_MAX; ++id)
	{
		const FC_ITEM *item = Fc_GetItem((FC_ID)id);
		uint8_t data[4] = {0U, 0U, 0U, 0U};

		if ((item == NULL) || (item->saveEnable == 0U))
			continue;
		E_EEPROM_XMC4_ReadArray(item->eepromIndex, data, item->dataLength);
		crc = Fc_UpdateCrc32(crc, data, item->dataLength);
	}
	return crc ^ 0xFFFFFFFFUL;
}

static uint8_t Fc_WriteEepromPayloadCrc32(void)
{
	const uint32_t crc = Fc_CalculateEepromPayloadCrc32();
	const uint8_t data[4] = {
		(uint8_t)crc,
		(uint8_t)(crc >> 8),
		(uint8_t)(crc >> 16),
		(uint8_t)(crc >> 24)
	};

	return E_EEPROM_XMC4_WriteArray(FC_EEPROM_CRC32_ADDRESS,
		data, (uint16_t)sizeof(data)) ? 1U : 0U;
}

static uint8_t Fc_IsEepromPayloadValid(void)
{
	uint8_t data[4];
	uint32_t storedCrc;

	if (Fc_IsEepromMagicValid() == 0U)
		return 0U;
	E_EEPROM_XMC4_ReadArray(FC_EEPROM_CRC32_ADDRESS,
		data, (uint16_t)sizeof(data));
	storedCrc = ((uint32_t)data[0]) |
		((uint32_t)data[1] << 8) |
		((uint32_t)data[2] << 16) |
		((uint32_t)data[3] << 24);
	return (storedCrc == Fc_CalculateEepromPayloadCrc32()) ? 1U : 0U;
}

static int16_t Fc_WriteValueToEepromBuffer(const FC_ITEM *item,
	const FC_VALUE *value, uint8_t *changed)
{
	uint32_t rawData;
	uint8_t data[4];

	if ((item == NULL) || (value == NULL) || (changed == NULL))
		return FC_ERR_ARGUMENT;
	if (Fc_ValueToRaw(item->type, value, &rawData) != FC_OK)
		return FC_ERR_TYPE;
	data[0] = (uint8_t)rawData;
	data[1] = (uint8_t)(rawData >> 8);
	data[2] = (uint8_t)(rawData >> 16);
	data[3] = (uint8_t)(rawData >> 24);
	if (E_EEPROM_XMC4_WriteArray(item->eepromIndex, data, item->dataLength))
		*changed = 1U;
	return FC_OK;
}

/* 单参数保存前迁移全部旧速度字段，防止新标志搭配未转换的旧数据。 */
static int16_t Fc_MigrateOutputRates(uint8_t *changed)
{
	uint32_t id;

	for (id = 0U; id < (uint32_t)FC_ID_MAX; ++id)
	{
		const FC_ITEM *item = Fc_GetItem((FC_ID)id);
		uint8_t data[4];
		FC_VALUE value;
		int16_t result;

		if ((item == NULL) || !Fc_IsOutputRateParameter(item))
			continue;
		E_EEPROM_XMC4_ReadArray(item->eepromIndex, data, 4U);
		value.u32 = Fc_MotorRateToCounts((uint32_t)data[0] |
			((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) |
			((uint32_t)data[3] << 24));
		result = Fc_WriteValueToEepromBuffer(item, &value, changed);
		if (result != FC_OK) return result;
	}
	return FC_OK;
}

/** @brief 只校验参数值，不修改真实变量。 */
static int16_t Fc_ValidateValue(const FC_ITEM *item, const FC_VALUE *value)
{
	if ((item == NULL) || (value == NULL))
		return FC_ERR_ARGUMENT;

	switch (item->type)
	{
		case FC_TYPE_U8:
			return ((value->u8 < item->lower.u8) ||
				(value->u8 > item->upper.u8)) ? FC_ERR_RANGE : FC_OK;
		case FC_TYPE_S8:
			return ((value->s8 < item->lower.s8) ||
				(value->s8 > item->upper.s8)) ? FC_ERR_RANGE : FC_OK;
		case FC_TYPE_U16:
			return ((value->u16 < item->lower.u16) ||
				(value->u16 > item->upper.u16)) ? FC_ERR_RANGE : FC_OK;
		case FC_TYPE_S16:
			return ((value->s16 < item->lower.s16) ||
				(value->s16 > item->upper.s16)) ? FC_ERR_RANGE : FC_OK;
		case FC_TYPE_U32:
			return ((value->u32 < item->lower.u32) ||
				(value->u32 > item->upper.u32)) ? FC_ERR_RANGE : FC_OK;
		case FC_TYPE_S32:
			return ((value->s32 < item->lower.s32) ||
				(value->s32 > item->upper.s32)) ? FC_ERR_RANGE : FC_OK;
		case FC_TYPE_F32:
			return ((value->f32 != value->f32) ||
				(value->f32 < item->lower.f32) ||
				(value->f32 > item->upper.f32)) ? FC_ERR_RANGE : FC_OK;
		default:
			return FC_ERR_TYPE;
	}
}

int16_t Fc_StoreItemToEeprom(FC_ID id)
{
	const FC_ITEM *item;
	FC_VALUE value;
	uint8_t anyChanged = 0U;
	uint32_t initId;
	int16_t result;

	result = Fc_CheckStoreAccess(id);
	if (result != FC_OK)
		return result;
	item = Fc_GetItem(id);
	if ((Fc_Read(id, &value) != FC_OK) ||
		(Fc_ValidateValue(item, &value) != FC_OK))
		return FC_ERR_SAVE;

	/* 首次单参数保存时，其余持久参数先写入数据库默认值。 */
	if (Fc_IsEepromPayloadValid() == 0U)
	{
		for (initId = 0U; initId < (uint32_t)FC_ID_MAX; ++initId)
		{
			const FC_ITEM *initItem = Fc_GetItem((FC_ID)initId);
			FC_VALUE defaultValue;

			if ((initItem == NULL) || (initItem->saveEnable == 0U))
				continue;
			defaultValue = Fc_DefaultValue(initItem);
			result = Fc_WriteValueToEepromBuffer(initItem,
				&defaultValue, &anyChanged);
			if (result != FC_OK)
				return FC_ERR_SAVE;
		}
	}
	else if ((Fc_ReadEepromMagic() == FC_EEPROM_LEGACY_MAGIC_VALUE) &&
		(Fc_IsEepromPayloadValid() != 0U))
	{
		result = Fc_MigrateOutputRates(&anyChanged);
		if (result != FC_OK) return result;
	}
	result = Fc_WriteValueToEepromBuffer(item, &value, &anyChanged);
	if (result != FC_OK)
		return FC_ERR_SAVE;
	if (Fc_WriteEepromMagic() != 0U)
		anyChanged = 1U;
	if (Fc_WriteEepromPayloadCrc32() != 0U)
		anyChanged = 1U;
	if (anyChanged == 0U)
		return FC_OK;
	return (E_EEPROM_XMC4_UpdateFlashContents() == E_EEPROM_XMC4_STATUS_OK) ?
		FC_OK : FC_ERR_SAVE;
}

int16_t f_StoreValueToEeprom(void)
{
	uint32_t id;
	uint8_t anyChanged = 0U;

	if (Motor0_stcRunPar.u8Status != MOTOR_STOP)
		return FC_ERR_STATE;

	for (id = 0U; id < (uint32_t)FC_ID_MAX; ++id)
	{
		const FC_ITEM *item = Fc_GetItem((FC_ID)id);
		FC_VALUE value;

		if ((item == NULL) || (item->saveEnable == 0U))
			continue;
		if ((item->eepromIndex == FC_EEPROM_INDEX_NONE) ||
			(item->dataLength != Fc_TypeDataLength(item->type)))
			return FC_ERR_SAVE;
		if (Fc_Read((FC_ID)id, &value) != FC_OK)
			return FC_ERR_SAVE;
		if (Fc_WriteValueToEepromBuffer(item, &value, &anyChanged) != FC_OK)
			return FC_ERR_SAVE;
	}
	if (Fc_WriteEepromMagic() != 0U)
		anyChanged = 1U;
	if (Fc_WriteEepromPayloadCrc32() != 0U)
		anyChanged = 1U;

	if (anyChanged == 0U)
		return FC_OK;
	return (E_EEPROM_XMC4_UpdateFlashContents() == E_EEPROM_XMC4_STATUS_OK) ?
		FC_OK : FC_ERR_SAVE;
}

// 读取并进行小端反序列化，最后通过 Fc_Write() 检查类型、范围并写入真实变量。
static int16_t Fc_LoadItemFromEeprom(FC_ID id)
{
	const FC_ITEM *item = Fc_GetItem(id);
	FC_VALUE value;
	uint32_t rawData;
	uint8_t data[4] = {0U, 0U, 0U, 0U};
	int16_t result;

	if (item == NULL)
		return FC_ERR_ARGUMENT;
	if (item->saveEnable == 0U)
		return FC_ERR_OPERATION;
	if ((item->eepromIndex == FC_EEPROM_INDEX_NONE) ||
		(item->dataLength != Fc_TypeDataLength(item->type)))
		return FC_ERR_INTERNAL;

	E_EEPROM_XMC4_ReadArray(item->eepromIndex, data, item->dataLength);
	rawData = ((uint32_t)data[0]) |
		((uint32_t)data[1] << 8) |
		((uint32_t)data[2] << 16) |
		((uint32_t)data[3] << 24);
	result = Fc_RawToValue(item->type, rawData, &value);
	if (result != FC_OK)
		return result;
	if (Fc_IsOutputRateParameter(item) &&
		(Fc_ReadEepromMagic() == FC_EEPROM_LEGACY_MAGIC_VALUE))
		value.u32 = Fc_MotorRateToCounts(value.u32);
	return Fc_Write(id, &value);
}

// 实现全部参数恢复
int16_t Fc_LoadValuesFromEeprom(void)
{
	uint32_t id;
	int16_t result;

	if (Fc_IsEepromMagicValid() == 0U)
	{
		fc_eepromStatus = FC_EEPROM_STATUS_SUCCESS;
		return FC_OK;
	}
	if (Fc_IsEepromPayloadValid() == 0U)
	{
		fc_eepromStatus = FC_EEPROM_STATUS_RESTORE_FAILED;
		return FC_ERR_SAVE;
	}

	/* 先验证整张持久参数表，避免元数据错误造成部分参数已恢复。 */
	for (id = 0U; id < (uint32_t)FC_ID_MAX; ++id)
	{
		const FC_ITEM *item = Fc_GetItem((FC_ID)id);

		if ((item != NULL) && (item->saveEnable != 0U) &&
			((item->eepromIndex == FC_EEPROM_INDEX_NONE) ||
			 (item->dataLength != Fc_TypeDataLength(item->type))))
		{
			fc_eepromStatus = FC_EEPROM_STATUS_RESTORE_FAILED;
			return FC_ERR_INTERNAL;
		}
	}

	for (id = 0U; id < (uint32_t)FC_ID_MAX; ++id)
	{
		const FC_ITEM *item = Fc_GetItem((FC_ID)id);

		if ((item == NULL) || (item->saveEnable == 0U))
			continue;
		result = Fc_LoadItemFromEeprom((FC_ID)id);
		if (result != FC_OK)
		{
			fc_eepromStatus = FC_EEPROM_STATUS_RESTORE_FAILED;
			return result;
		}
	}

	fc_eepromStatus = FC_EEPROM_STATUS_SUCCESS;
	return FC_OK;
}

int16_t f_RestoreDefaultValue(void)
{
	uint32_t id;

	if (Motor0_stcRunPar.u8Status != MOTOR_STOP)
		return FC_ERR_STATE;

	/* 先检查整张持久参数表，避免配置错误造成部分参数已恢复。 */
	for (id = 0U; id < (uint32_t)FC_ID_MAX; ++id)
	{
		const FC_ITEM *item = Fc_GetItem((FC_ID)id);

		if ((item != NULL) && (item->saveEnable != 0U) &&
			((item->eepromIndex == FC_EEPROM_INDEX_NONE) ||
			 (item->dataLength != Fc_TypeDataLength(item->type))))
			return FC_ERR_INTERNAL;
	}

	for (id = 0U; id < (uint32_t)FC_ID_MAX; ++id)
	{
		const FC_ITEM *item = Fc_GetItem((FC_ID)id);
		int16_t result;

		if ((item == NULL) || (item->saveEnable == 0U))
			continue;
		result = Fc_Reset((FC_ID)id);
		if (result != FC_OK)
			return result;
	}
	return FC_OK;
}
