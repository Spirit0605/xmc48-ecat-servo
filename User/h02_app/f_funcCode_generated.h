/**
 * @file f_funcCode_generated.h
 * @brief 由 FuncCodeGenerator 自动生成的参数数据库声明。
 *
 * 数据源：func_code_database.json
 * 请勿手工修改本文件；应修改 JSON 后重新运行生成器。
 */

#ifndef __F_FUNCCODE_GENERATED_H__
#define __F_FUNCCODE_GENERATED_H__

#define FC_PARAMETER_VERSION_MAJOR       (1U)
#define FC_PARAMETER_VERSION_MINOR       (0U)
#define FC_PARAMETER_VERSION_PATCH       (0U)
#define FC_PARAMETER_VERSION_STRING      "1.0.0"
#define FC_DATABASE_PRODUCT_CODE         (1113U)
#define FC_DATABASE_MODEL_CODE           "XMC4800_SERVO_TEST"
#define FC_DATABASE_MODEL_NAME           "XMC4800 EtherCAT Servo"
#define FC_DATABASE_MODEL_DESCRIPTION    "UNION DRIVE XMC4800 EtherCAT 伺服驱动器功能码测试参数库"
#define FC_DATABASE_DESCRIPTION          "FuncCode 参数数据库；当前包含 F0 组的 5 个读写验证参数和 N0 组的 2 个隐藏身份参数。"

/** @brief 参数数据库版本和适用型号信息。 */
typedef struct
{
	uint16_t versionMajor;     /**< 主版本号。 */
	uint16_t versionMinor;     /**< 次版本号。 */
	uint16_t versionPatch;     /**< 修订版本号。 */
	uint16_t parameterCount;   /**< 参数总数。 */
	uint16_t productCode;      /**< 设备产品代码。 */
	const char *versionString; /**< 点分版本字符串。 */
	const char *modelCode;     /**< 型号代码。 */
	const char *modelName;     /**< 型号名称。 */
	const char *modelDescription; /**< 型号说明。 */
	const char *databaseDescription; /**< 参数库说明。 */
} FC_DATABASE_INFO;

/** @brief 功能码逻辑 ID，由 JSON 中的组号和 grade 生成。 */
typedef enum
{
	FC_ID_F0_00 = 0, /**< F0-00：电机控制模式；ECAT OD 6060-00h。 */
	FC_ID_F0_01, /**< F0-01：预置频率；ECAT OD 60FF-00h。 */
	FC_ID_F0_02, /**< F0-02：位置指令；ECAT OD 607A-00h。 */
	FC_ID_F0_03, /**< F0-03：编码器分辨率；ECAT OD 608F-01h。 */
	FC_ID_F0_04, /**< F0-04：电流限制；ECAT OD 6073-00h。 */
	FC_ID_N0_00, /**< N0-00：Product Code；ECAT OD 1018-02h。 */
	FC_ID_N0_01, /**< N0-01：参数库版本；ECAT OD 2000-07h。 */
	FC_ID_MAX /**< 功能码数量，同时作为 ID 上边界。 */
} FC_ID;

#define FC_GROUP_F0 (0U)
#define FC_GRADE_F0_COUNT (5U)
#define FC_GROUP_N0 (255U)
#define FC_GRADE_N0_COUNT (2U)
#define FC_GROUP_COUNT (2U)
#define FC_GROUP_INDEX_SIZE (256U)

extern const FC_DATABASE_INFO g_fcDatabaseInfo;
extern const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE];
extern const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE];

extern volatile uint16_t fc_motorCtrlMode; /**< F0-00：电机控制模式；ECAT OD 6060-00h。 */
extern volatile uint16_t fc_presetFrq; /**< F0-01：预置频率；ECAT OD 60FF-00h。 */
extern volatile int32_t fc_position; /**< F0-02：位置指令；ECAT OD 607A-00h。 */
extern volatile uint32_t fc_encoderResolution; /**< F0-03：编码器分辨率；ECAT OD 608F-01h。 */
extern volatile float32_t fc_currentLimit; /**< F0-04：电流限制；ECAT OD 6073-00h。 */
extern uint16_t fc_productCode; /**< N0-00：Product Code；ECAT OD 1018-02h。 */
extern uint32_t fc_parameterVersion; /**< N0-01：参数库版本；ECAT OD 2000-07h。 */

extern const FC_ITEM g_fcTable[FC_ID_MAX];

#endif /* __F_FUNCCODE_GENERATED_H__ */
