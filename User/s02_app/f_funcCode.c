/**
 * @file f_funcCode.c
 * @brief 功能码参数数据库实现。
 *
 * 本文件定义 5 个测试参数、参数描述表以及查找、读取、写入和复位接口。
 * 当前阶段仅操作 RAM 中的真实参数变量，不包含 EEPROM 读写逻辑。
 */

#include "h02_app\f_funcCode.h"

/**
 * @brief F0-00 电机控制模式真实变量。
 * @details 0、1、2 分别代表三种待协议定义的控制模式。
 */
volatile uint16_t fc_motorCtrlMode = 0U;

/**
 * @brief F0-01 预置频率真实变量。
 * @details 单位为 0.01 Hz，默认值 5000 表示 50.00 Hz。
 */
volatile uint16_t fc_presetFrq = 5000U;

/**
 * @brief F0-02 位置指令测试变量。
 * @details 有符号位置值，单位为编码器计数。
 */
volatile int32_t fc_position = 0;

/**
 * @brief F0-03 编码器分辨率测试变量。
 * @details 无符号值，表示编码器每机械圈对应的计数值。
 */
volatile uint32_t fc_encoderResolution = 131072UL;

/**
 * @brief F0-04 电流限制真实变量。
 * @details 单位为 A，可由电流限制算法直接读取。
 */
volatile float32_t fc_currentLimit = 10.0f;

/**
 * @brief 功能码参数描述表。
 *
 * 数组下标为 FC_ID。每个描述项通过 pVar 指向独立的真实参数变量，
 * 因此不同位宽的参数无需位于同一段连续 RAM 中。
 */
const FC_ITEM g_fcTable[FC_ID_MAX] =
{
	/** F0-00：电机控制模式，uint16_t，范围 0～2。 */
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

	/** F0-01：预置频率，uint16_t，范围 0～60000，单位 0.01 Hz。 */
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

	/**
	 * F0-02：位置指令，int32_t。
	 * 当前映射到独立测试变量 fc_position，用于验证 CAN 到参数数据库的写入链路。
	 */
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

	/** F0-03：编码器分辨率，uint32_t，最小值为 1。 */
	[FC_ID_F0_03] =
	{
		.group = FC_GROUP_F0,
		.grade = 3U,
		.type = FC_TYPE_U32,
		.pVar = &fc_encoderResolution,
		.lower = FC_U32(1UL),
		.upper = FC_U32(0xFFFFFFFFUL),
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

	/** F0-04：电流限制，float32_t，范围 0.0～100.0 A。 */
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
	}
};

/**
 * @brief 参数组的快速索引信息。
 *
 * base 指向该组第一个功能码 ID，count 表示该组的参数数量。
 */
typedef struct
{
	FC_ID base;      /**< 参数组第一个功能码的逻辑 ID。 */
	uint16_t count;  /**< 参数组包含的参数数量。 */
} FC_GROUP_INFO;

/**
 * @brief 参数组快速索引表。
 *
 * 通过 group 直接索引本表，再用 base + grade 得到功能码 ID，
 * 整个查找过程不需要遍历 g_fcTable。
 */
static const FC_GROUP_INFO fcGroupInfo[FC_GROUP_COUNT] =
{
	{ FC_ID_F0_00, FC_GRADE_F0_COUNT }
};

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

	if ((group >= FC_GROUP_COUNT) || (grade >= fcGroupInfo[group].count))
		return FC_ERR_NOT_FOUND;

	tableIndex = (uint32_t)fcGroupInfo[group].base + (uint32_t)grade;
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
 * @brief 根据参数组和组内序号查找参数描述项。
 * @param[in] group 参数组编号。
 * @param[in] grade 参数在组内的序号。
 * @return 成功时返回参数描述项指针；未找到时返回 NULL。
 */
const FC_ITEM *Fc_Find(uint16_t group, uint16_t grade)
{
	FC_ID id;

	if (Fc_FindId(group, grade, &id) != FC_OK)
		return NULL;

	return &g_fcTable[id];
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
