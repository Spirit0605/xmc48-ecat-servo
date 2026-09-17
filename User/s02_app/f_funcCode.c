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

typedef union
{
	float32_t f32;
	uint32_t u32;
} FC_RAW_FLOAT;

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

/**
 * @brief 将指定参数恢复为参数描述表中的默认值。
 * @param[in] id 功能码逻辑 ID。
 * @return 返回 Fc_Write() 的执行状态。
 */
int16_t Fc_Reset(FC_ID id)
{
	const FC_ITEM *item = Fc_GetItem(id);

	if (item == NULL)
		return FC_ERR_ARGUMENT;

	return Fc_Write(id, &item->init);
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
			result = Fc_RawToValue(item->type, rawData, &value);
			if (result == FC_OK) result = Fc_Write(id, &value);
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
