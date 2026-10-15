/**
 * @file f_funcCode.h
 * @brief 功能码参数数据库公共接口。
 *
 * 本模块使用逻辑功能码 ID 定位参数描述项，再通过 FC_ITEM::pVar 访问
 * 独立存放的真实参数变量。功能码 ID、RAM 地址和 EEPROM 地址彼此独立。
 */

#ifndef __F_FUNCCODE_H__
#define __F_FUNCCODE_H__

#include "define.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 功能码参数的数据类型。
 */
typedef enum
{
	FC_TYPE_NONE = 0, /**< 未指定类型，仅允许用于读取请求。 */
	FC_TYPE_U16 = 1, /**< 16 位无符号整数。 */
	FC_TYPE_S16,     /**< 16 位有符号整数。 */
	FC_TYPE_U32,     /**< 32 位无符号整数。 */
	FC_TYPE_S32,     /**< 32 位有符号整数。 */
	FC_TYPE_F32,     /**< 32 位单精度浮点数。 */
	FC_TYPE_U8,      /**< 8 位无符号整数；追加编码以保持既有线协议兼容。 */
	FC_TYPE_S8,      /**< 8 位有符号整数；追加编码以保持既有线协议兼容。 */
	FC_TYPE_MAX      /**< 数据类型数量，同时作为非法类型边界。 */
} FC_DATA_TYPE;

/**
 * @brief 功能码通用参数值。
 *
 * 通信层和参数数据库使用此联合体传递不同类型的参数。调用读写接口时，
 * 必须按照对应 FC_ITEM::type 访问正确的联合体成员。
 */
typedef union
{
	uint8_t   u8;  /**< 8 位无符号值。 */
	int8_t    s8;  /**< 8 位有符号值。 */
	uint16_t  u16; /**< 16 位无符号值。 */
	int16_t   s16; /**< 16 位有符号值。 */
	uint32_t  u32; /**< 32 位无符号值。 */
	int32_t   s32; /**< 32 位有符号值。 */
	float32_t f32; /**< 32 位单精度浮点值。 */
} FC_VALUE;

/** @brief 面向通信接口的参数操作编码。 */
typedef enum
{
	FC_ACCESS_READ  = 0U,
	FC_ACCESS_WRITE = 1U,
	FC_ACCESS_RESET = 2U
} FC_ACCESS_RW;

/** @brief Fc_Access() 返回的参数类型和 32 位原始值。 */
typedef struct
{
	uint8_t datatype;
	uint32_t rawData;
} FC_ACCESS_RESULT;

/** @brief 表示参数当前未分配 E_EEPROM_XMC4 字节偏移。 */
#define FC_EEPROM_INDEX_NONE       (0xFFFFU)
/** @brief 参数区有效标志在 E_EEPROM_XMC4 数据块中的字节偏移。 */
#define FC_EEPROM_MAGIC_ADDRESS    (0x0900U)
/** @brief FCP1保存电机rpm；FCP2的协议速度参数保存末端count单位。 */
#define FC_EEPROM_LEGACY_MAGIC_VALUE (0x31504346UL)
#define FC_EEPROM_MAGIC_VALUE      (0x32504346UL)
/** @brief 持久参数 Payload CRC32 的 EEPROM 字节偏移。 */
#define FC_EEPROM_CRC32_ADDRESS    (0x0904U)
/** @brief 后续参数保存命令写入ASCII "save"时的32位小端值。 */
#define FC_EEPROM_COMMAND_SAVE      (0x65766173UL)
/** @brief 后续恢复默认命令写入ASCII "load"时的32位小端值。 */
#define FC_EEPROM_COMMAND_LOAD      (0x64616F6CUL)
/** @brief 最近一次参数 EEPROM 操作成功。 */
#define FC_EEPROM_STATUS_SUCCESS         (0U)
/** @brief 最近一次参数 EEPROM 保存失败。 */
#define FC_EEPROM_STATUS_SAVE_FAILED     (1U)
/** @brief 最近一次参数恢复默认值失败。 */
#define FC_EEPROM_STATUS_RESTORE_FAILED  (2U)

/**
 * @brief 功能码访问状态。
 * @note 数值与 RC_CAN 的 Para_status 线编码完全一致，协议层无需转换。
 */
/** @brief 接口执行成功。 */
#define FC_OK                      ((int16_t)0)
/** @brief 输入参数、功能码 ID 或指针无效。 */
#define FC_ERR_ARGUMENT            ((int16_t)1)
/** @brief 操作码无效，或当前生效方式不支持该操作。 */
#define FC_ERR_OPERATION           ((int16_t)2)
/** @brief 待写入值超出参数允许范围。 */
#define FC_ERR_RANGE               ((int16_t)4)
/** @brief 参数数据类型无效或暂不支持。 */
#define FC_ERR_TYPE                ((int16_t)3)
/** @brief 未找到指定 group 和 grade 对应的参数。 */
#define FC_ERR_NOT_FOUND           ((int16_t)1)
/** @brief 参数属性为始终只读，禁止写入。 */
#define FC_ERR_READ_ONLY           ((int16_t)5)
/** @brief 当前电机运行状态不允许写入或生效。 */
#define FC_ERR_STATE               ((int16_t)6)
/** @brief 参数需要再次上电生效，当前在线写入流程暂不支持。 */
#define FC_ERR_EFFECT_TIMING       FC_ERR_OPERATION
/** @brief EEPROM 保存失败。 */
#define FC_ERR_SAVE                ((int16_t)7)
/** @brief 参数服务忙。 */
#define FC_ERR_BUSY                ((int16_t)9)
/** @brief 功能码库内部错误。 */
#define FC_ERR_INTERNAL            ((int16_t)10)

/** @brief 生成 uint16_t 类型的 FC_VALUE 静态初始化器。 */
#define FC_U16(value_)             { .u16 = (uint16_t)(value_) }
/** @brief 生成 int16_t 类型的 FC_VALUE 静态初始化器。 */
#define FC_S16(value_)             { .s16 = (int16_t)(value_) }
/** @brief 生成 uint32_t 类型的 FC_VALUE 静态初始化器。 */
#define FC_U32(value_)             { .u32 = (uint32_t)(value_) }
/** @brief 生成 int32_t 类型的 FC_VALUE 静态初始化器。 */
#define FC_S32(value_)             { .s32 = (int32_t)(value_) }
/** @brief 生成 float32_t 类型的 FC_VALUE 静态初始化器。 */
#define FC_F32(value_)             { .f32 = (float32_t)(value_) }
/** @brief 生成 uint8_t 类型的 FC_VALUE 静态初始化器。 */
#define FC_U8(value_)              { .u8 = (uint8_t)(value_) }
/** @brief 生成 int8_t 类型的 FC_VALUE 静态初始化器。 */
#define FC_S8(value_)              { .s8 = (int8_t)(value_) }

/**
 * @brief 属性字 Bit[9:8] 的写权限编码。
 */
typedef enum
{
	FC_WRITABLE_READ_WRITE = 0U, /**< 任何状态均可读写。 */
	FC_WRITABLE_STOP_ONLY  = 1U, /**< 运行中只读，停机时可写。 */
	FC_WRITABLE_READ_ONLY  = 2U, /**< 任何状态均只读。 */
	FC_WRITABLE_RESERVED   = 3U  /**< 保留编码。 */
} FC_WRITABLE_TYPE;

/**
 * @brief 属性字 Bit[7:6] 的参数生效时序。
 */
typedef enum
{
	FC_EFFECT_REAL_TIME     = 0U, /**< 写入成功后实时生效。 */
	FC_EFFECT_AFTER_STOP    = 1U, /**< 电机停机后生效。 */
	FC_EFFECT_NEXT_POWER_ON = 2U, /**< 再次上电后生效。 */
	FC_EFFECT_RESERVED      = 3U  /**< 保留编码。 */
} FC_EFFECT_TIMING_TYPE;

/**
 * @brief 16 位功能码属性字位域。
 *
 * 位域声明顺序与目标 IAR ARM 编译器的低位到高位分配规则一致。
 * 所有字段宽度合计为 16 位。
 */
typedef struct
{
	uint16_t point       : 3; /**< Bit[2:0]：小数点位数。 */
	uint16_t unit        : 3; /**< Bit[5:3]：单位编码。 */
	uint16_t effectTiming : 2; /**< Bit[7:6]：参数生效时序，取值见 FC_EFFECT_TIMING_TYPE。 */
	uint16_t writable    : 2; /**< Bit[9:8]：写权限，取值见 FC_WRITABLE_TYPE。 */
	uint16_t reserved    : 6; /**< Bit[15:10]：保留位，必须写 0。 */
} FC_ATTRIBUTE_BITS;

/**
 * @brief 16 位功能码属性字。
 *
 * bits 用于按字段访问，all 用于通信、EEPROM 或调试器读取完整的 16 位编码。
 */
typedef union
{
	uint16_t all;          /**< 完整的 16 位属性字。 */
	FC_ATTRIBUTE_BITS bits; /**< 属性位域。 */
} FC_ATTRIBUTE;

/** 编译期检查：属性字必须严格占用 2 字节。 */
typedef char FC_ATTRIBUTE_SIZE_MUST_BE_2_BYTES[
	(sizeof(FC_ATTRIBUTE) == sizeof(uint16_t)) ? 1 : -1];

/**
 * @brief 单个功能码参数的描述项。
 *
 * 描述项保存参数地址、类型、上下限、默认值及属性等元数据。
 * pVar 指向真正供控制算法使用的参数变量，变量之间不要求连续存放。
 */
typedef struct
{
	uint16_t group;        /**< 参数组编号，例如 F0 对应 0。 */
	uint16_t grade;        /**< 参数在组内的序号，例如 F0-03 对应 3。 */
	FC_DATA_TYPE type;     /**< 参数真实数据类型。 */
	volatile void *pVar;   /**< 指向真实参数变量的指针。 */
	FC_VALUE lower;        /**< 参数允许的最小值。 */
	FC_VALUE upper;        /**< 参数允许的最大值。 */
	FC_VALUE init;         /**< 参数默认值。 */
	FC_ATTRIBUTE attribute; /**< 16 位属性字，可通过 all 或 bits 访问。 */
	uint16_t dataLength;   /**< 参数序列化长度，单位 Byte，可直接作为 WriteArray 的 length。 */
	uint16_t eepromIndex;  /**< E_EEPROM_XMC4 字节偏移，可直接作为 WriteArray 的 offset_address。 */
	uint16_t saveEnable;   /**< EEPROM 保存使能。 */
} FC_ITEM;

/**
 * @brief 引入由 JSON 参数数据库生成的 ID、变量、描述表及版本型号信息。
 * @note 该文件由 TOOLS/FuncCodeGenerator 生成，请勿手工修改。
 */
#include "h02_app\f_funcCode_generated.h"

/**
 * @brief 获取参数数据库版本和适用型号信息。
 * @return 始终返回只读的参数数据库信息指针。
 */
const FC_DATABASE_INFO *Fc_GetDatabaseInfo(void);

/**
 * @brief 根据逻辑 ID 获取参数描述项。
 * @param[in] id 功能码逻辑 ID。
 * @return 成功时返回参数描述项指针；ID 无效或描述项未配置时返回 NULL。
 */
const FC_ITEM *Fc_GetItem(FC_ID id);

/**
 * @brief 根据参数组和组内序号查找参数描述项。
 * @param[in] group 参数组编号。
 * @param[in] grade 参数在组内的序号。
 * @return 成功时返回参数描述项指针；未找到时返回 NULL。
 */
const FC_ITEM *Fc_Find(uint16_t group, uint16_t grade);

/**
 * @brief 将全部saveEnable参数写入E_EEPROM_XMC4并统一提交一次Flash。
 * @return FC_OK表示内容未变化或提交成功，失败返回FC_ERR_SAVE。
 */
int16_t f_StoreValueToEeprom(void);

/**
 * @brief 检查指定参数是否允许执行单参数 EEPROM 保存。
 * @param[in] id 功能码逻辑 ID。
 * @retval FC_OK 参数已配置持久化空间且电机处于停机状态。
 * @retval FC_ERR_ARGUMENT ID 无效。
 * @retval FC_ERR_OPERATION 参数未配置 EEPROM 保存。
 * @retval FC_ERR_STATE 电机未停机。
 * @retval FC_ERR_INTERNAL 参数 EEPROM 元数据与类型不一致。
 */
int16_t Fc_CheckStoreAccess(FC_ID id);

/**
 * @brief 仅将指定参数的当前 RAM 值写入 EEPROM 并提交 Flash。
 * @param[in] id 功能码逻辑 ID。
 * @return FC_OK 表示内容未变化或提交成功，否则返回 FC_ERR_*。
 * @note 与 f_StoreValueToEeprom() 的“保存全部”语义不同，本接口只保存一个参数。
 */
int16_t Fc_StoreItemToEeprom(FC_ID id);

/**
 * @brief 从 EEPROM 恢复全部 saveEnable 参数到真实 RAM 变量。
 * @return FC_OK 表示参数区尚未初始化或全部恢复成功，否则返回 FC_ERR_*。
 * @note Magic 无效时保留程序和数据库默认值，不将空白 EEPROM 数据写入 RAM。
 */
int16_t Fc_LoadValuesFromEeprom(void);

/**
 * @brief 将全部saveEnable参数恢复为数据库默认值，但不自动写入Flash。
 * @return FC_OK表示全部恢复成功，否则返回对应功能码错误。
 */
int16_t f_RestoreDefaultValue(void);

/**
 * @brief 根据属性字检查参数在当前运行状态下是否允许在线写入。
 * @param[in] id 功能码逻辑 ID。
 * @param[in] isRunning 0 表示停机，非 0 表示电机正在运行。
 * @retval FC_OK 允许立即调用 Fc_Write()。
 * @retval FC_ERR_ARGUMENT ID 无效。
 * @retval FC_ERR_READ_ONLY 参数始终只读。
 * @retval FC_ERR_STATE 参数只能在停机状态写入或生效。
 * @retval FC_ERR_EFFECT_TIMING 参数需要再次上电生效，当前无 EEPROM 暂存流程。
 */
int16_t Fc_CheckWriteAccess(FC_ID id, uint8_t isRunning);

/**
 * @brief 根据参数组和组内序号换算逻辑 ID。
 * @param[in] group 参数组编号。
 * @param[in] grade 参数在组内的序号。
 * @param[out] id 用于接收查找到的功能码逻辑 ID。
 * @retval FC_OK 查找成功。
 * @retval FC_ERR_ARGUMENT id 指针为空。
 * @retval FC_ERR_NOT_FOUND group、grade 无效或描述项未配置。
 */
int16_t Fc_FindId(uint16_t group, uint16_t grade, FC_ID *id);

/**
 * @brief 读取指定参数的当前值。
 * @param[in] id 功能码逻辑 ID。
 * @param[out] value 用于接收参数值的联合体。
 * @retval FC_OK 读取成功。
 * @retval FC_ERR_ARGUMENT ID 或输出指针无效。
 * @retval FC_ERR_TYPE 参数类型无效。
 * @note 调用者应按照参数描述项的 type 读取 value 中对应的成员。
 */
int16_t Fc_Read(FC_ID id, FC_VALUE *value);

/**
 * @brief 检查范围并写入指定参数。
 * @param[in] id 功能码逻辑 ID。
 * @param[in] value 待写入的参数值。
 * @retval FC_OK 写入成功。
 * @retval FC_ERR_ARGUMENT ID 或输入指针无效。
 * @retval FC_ERR_RANGE 参数值越界，或浮点值为 NaN。
 * @retval FC_ERR_TYPE 参数类型无效。
 * @note 本接口只修改 RAM 中的真实变量，不执行 EEPROM 保存操作。
 */
int16_t Fc_Write(FC_ID id, const FC_VALUE *value);

/** 上电恢复已选定的保存值：检查类型和范围，不应用运行时写入限制。 */
int16_t Fc_RestoreRaw(FC_ID id, uint8_t datatype, uint32_t rawData);

/**
 * @brief 将指定参数恢复为描述表中的默认值。
 * @param[in] id 功能码逻辑 ID。
 * @retval FC_OK 恢复成功。
 * @retval FC_ERR_ARGUMENT ID 无效。
 * @retval FC_ERR_RANGE 默认值不在允许范围内。
 * @retval FC_ERR_TYPE 参数类型无效。
 */
int16_t Fc_Reset(FC_ID id);

/**
 * @brief 使用 group、grade、datatype、RW 和 Raw_Data 完成一次参数访问。
 * @param[in] group 参数组编号。
 * @param[in] grade 参数组内编号。
 * @param[in] datatype 数据类型，读取时允许为 FC_TYPE_NONE。
 * @param[in] rw 操作类型，取值见 FC_ACCESS_RW。
 * @param[in] rawData 写入时使用的 32 位原始数据；读和复位时忽略。
 * @param[out] output 返回参数真实类型和操作后的实际原始值。
 * @return FC_OK 或 FC_ERR_* 错误码。
 * @note 本接口不包含任何 CAN 定义，可供 CAN、菜单或其他通信通道共同使用。
 */
int16_t Fc_Access(uint16_t group,
				  uint16_t grade,
				  uint8_t datatype,
				  uint8_t rw,
				  uint32_t rawData,
				  FC_ACCESS_RESULT *output);

/**
 * @brief 将参数表中的所有参数恢复为默认值。
 * @note 当前实现忽略单个参数恢复失败的返回值。
 */
void Fc_ResetAll(void);

#ifdef __cplusplus
}
#endif

#endif /* __F_FUNCCODE_H__ */
