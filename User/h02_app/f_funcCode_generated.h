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
#define FC_PARAMETER_VERSION_MINOR       (3U)
#define FC_PARAMETER_VERSION_PATCH       (0U)
#define FC_PARAMETER_VERSION_STRING      "1.3.0"
#define FC_DATABASE_PRODUCT_CODE         (1113U)
#define FC_DATABASE_SERIAL_NUMBER        (0UL)
#define FC_FIRMWARE_VERSION_VALUE        (0x00030303UL)
#define FC_FIRMWARE_BUILD_DATE           (20260716UL)
#define FC_FIRMWARE_BUILD_TIME           (0UL)
#define FC_DATABASE_MODEL_CODE           "XMC4800_SERVO_TEST"
#define FC_DATABASE_MODEL_NAME           "XMC4800 EtherCAT Servo"
#define FC_DATABASE_MODEL_DESCRIPTION    "UNION DRIVE XMC4800 EtherCAT 伺服驱动器测试型号"
#define FC_DATABASE_DESCRIPTION          "FuncCode 测试参数数据库；包含 A1 基础信息、A2 通信配置、M0 Live Watch（含启动/续租控制与状态）和 E6 当前固件 CiA402 6000h 对象。"

/** @brief 参数数据库版本和适用型号信息。 */
typedef struct
{
	uint16_t versionMajor;     /**< 主版本号。 */
	uint16_t versionMinor;     /**< 次版本号。 */
	uint16_t versionPatch;     /**< 修订版本号。 */
	uint16_t parameterCount;   /**< 参数总数。 */
	uint16_t productCode;      /**< CAN 扫描及参数库使用的设备型号代码。 */
	const char *versionString; /**< 点分版本字符串。 */
	const char *modelCode;     /**< 型号代码。 */
	const char *modelName;     /**< 型号名称。 */
	const char *modelDescription; /**< 型号说明。 */
	const char *databaseDescription; /**< 参数库说明。 */
} FC_DATABASE_INFO;

/** @brief 参数在线地址，由 group 与 grade 组成，不包含 RAM 地址。 */
typedef struct
{
	uint16_t group; /**< 参数组编号。 */
	uint16_t grade; /**< 参数组内编号。 */
} FC_PARAMETER_ADDRESS;

/** @brief 功能码逻辑 ID，由 JSON 中的组号和 grade 生成。 */
typedef enum
{
	FC_ID_A1_00 = 0, /**< A1-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
	FC_ID_A1_01, /**< A1-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
	FC_ID_A1_02, /**< A1-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
	FC_ID_A1_03, /**< A1-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
	FC_ID_A1_04, /**< A1-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
	FC_ID_A1_05, /**< A1-05：参数库版本；ECAT OD 未映射。 */
	FC_ID_A2_00, /**< A2-00：设备控制权；ECAT OD 未映射。 */
	FC_ID_A2_01, /**< A2-01：CAN Node 地址；ECAT OD 未映射。 */
	FC_ID_A2_02, /**< A2-02：CAN 通信控制超时时间；ECAT OD 未映射。 */
	FC_ID_A2_03, /**< A2-03：CAN 单位时间接收帧数；ECAT OD 未映射。 */
	FC_ID_A2_04, /**< A2-04：EtherCAT Sync Mode；ECAT OD 1C32-01h (U16)。 */
	FC_ID_A2_05, /**< A2-05：EtherCAT Cycle Time；ECAT OD 1C32-02h (U32)。 */
	FC_ID_A2_06, /**< A2-06：EtherCAT Shift Time；ECAT OD 1C32-03h (U32)。 */
	FC_ID_M0_00, /**< M0-00：编码器单圈位置；ECAT OD 未映射；上位机 Live Watch。 */
	FC_ID_M0_01, /**< M0-01：机械实际位置；ECAT OD 未映射；上位机 Live Watch。 */
	FC_ID_M0_02, /**< M0-02：机械目标位置；ECAT OD 未映射；上位机 Live Watch。 */
	FC_ID_M0_03, /**< M0-03：电机实际速度；ECAT OD 未映射；上位机 Live Watch。 */
	FC_ID_M0_04, /**< M0-04：电机目标速度；ECAT OD 未映射；上位机 Live Watch。 */
	FC_ID_M0_05, /**< M0-05：Live Watch 启动/续租请求；ECAT OD 未映射。 */
	FC_ID_M0_06, /**< M0-06：Live Watch 运行状态；ECAT OD 未映射；上位机 Live Watch。 */
	FC_ID_M0_07, /**< M0-07：Live Watch 剩余租期；ECAT OD 未映射；上位机 Live Watch。 */
	FC_ID_M0_08, /**< M0-08：Live Watch 累计请求数；ECAT OD 未映射；上位机 Live Watch。 */
	FC_ID_E6_00, /**< E6-00：错误代码；ECAT OD 603F-00h (U16)。 */
	FC_ID_E6_01, /**< E6-01：控制字；ECAT OD 6040-00h (U16)。 */
	FC_ID_E6_02, /**< E6-02：状态字；ECAT OD 6041-00h (U16)。 */
	FC_ID_E6_03, /**< E6-03：快速停机选项代码；ECAT OD 605A-00h (S16)。 */
	FC_ID_E6_04, /**< E6-04：停机选项代码；ECAT OD 605B-00h (S16)。 */
	FC_ID_E6_05, /**< E6-05：禁止运行选项代码；ECAT OD 605C-00h (S16)。 */
	FC_ID_E6_06, /**< E6-06：暂停选项代码；ECAT OD 605D-00h (S16)。 */
	FC_ID_E6_07, /**< E6-07：故障反应选项代码；ECAT OD 605E-00h (S16)。 */
	FC_ID_E6_08, /**< E6-08：运行模式；ECAT OD 6060-00h (S8)。 */
	FC_ID_E6_09, /**< E6-09：运行模式显示；ECAT OD 6061-00h (S8)。 */
	FC_ID_E6_0A, /**< E6-0A：位置给定值；ECAT OD 6062-00h (S32)。 */
	FC_ID_E6_0B, /**< E6-0B：内部实际位置；ECAT OD 6063-00h (S32)。 */
	FC_ID_E6_0C, /**< E6-0C：实际位置；ECAT OD 6064-00h (S32)。 */
	FC_ID_E6_0D, /**< E6-0D：跟随误差窗口；ECAT OD 6065-00h (U32)。 */
	FC_ID_E6_0E, /**< E6-0E：跟随误差超时时间；ECAT OD 6066-00h (U16)。 */
	FC_ID_E6_0F, /**< E6-0F：位置窗口；ECAT OD 6067-00h (U32)。 */
	FC_ID_E6_10, /**< E6-10：位置窗口时间；ECAT OD 6068-00h (U16)。 */
	FC_ID_E6_11, /**< E6-11：实际速度；ECAT OD 606C-00h (S32)。 */
	FC_ID_E6_12, /**< E6-12：目标转矩；ECAT OD 6071-00h (S16)。 */
	FC_ID_E6_13, /**< E6-13：最大转矩；ECAT OD 6072-00h (U16)。 */
	FC_ID_E6_14, /**< E6-14：实际转矩；ECAT OD 6077-00h (S16)。 */
	FC_ID_E6_15, /**< E6-15：实际电流；ECAT OD 6078-00h (S16)。 */
	FC_ID_E6_16, /**< E6-16：软件位置下限；ECAT OD 607D-01h (S32)。 */
	FC_ID_E6_17, /**< E6-17：软件位置上限；ECAT OD 607D-02h (S32)。 */
	FC_ID_E6_18, /**< E6-18：目标位置；ECAT OD 607A-00h (S32)。 */
	FC_ID_E6_19, /**< E6-19：原点偏置；ECAT OD 607C-00h (S32)。 */
	FC_ID_E6_1A, /**< E6-1A：方向极性；ECAT OD 607E-00h (U8)。 */
	FC_ID_E6_1B, /**< E6-1B：最大轮廓速度；ECAT OD 607F-00h (U32)。 */
	FC_ID_E6_1C, /**< E6-1C：最大电机速度；ECAT OD 6080-00h (U32)。 */
	FC_ID_E6_1D, /**< E6-1D：轮廓速度；ECAT OD 6081-00h (U32)。 */
	FC_ID_E6_1E, /**< E6-1E：轮廓加速度；ECAT OD 6083-00h (U32)。 */
	FC_ID_E6_1F, /**< E6-1F：轮廓减速度；ECAT OD 6084-00h (U32)。 */
	FC_ID_E6_20, /**< E6-20：快速停机减速度；ECAT OD 6085-00h (U32)。 */
	FC_ID_E6_21, /**< E6-21：回零方式；ECAT OD 6098-00h (S8)。 */
	FC_ID_E6_22, /**< E6-22：寻找开关速度；ECAT OD 6099-01h (U32)。 */
	FC_ID_E6_23, /**< E6-23：寻找零点速度；ECAT OD 6099-02h (U32)。 */
	FC_ID_E6_24, /**< E6-24：回零加速度；ECAT OD 609A-00h (U32)。 */
	FC_ID_E6_25, /**< E6-25：转矩偏置；ECAT OD 60B2-00h (S16)。 */
	FC_ID_E6_26, /**< E6-26：插补周期值；ECAT OD 60C2-01h (U8)。 */
	FC_ID_E6_27, /**< E6-27：插补周期指数；ECAT OD 60C2-02h (S8)。 */
	FC_ID_E6_28, /**< E6-28：内部位置给定；ECAT OD 60FC-00h (S32)。 */
	FC_ID_E6_29, /**< E6-29：目标速度；ECAT OD 60FF-00h (S32)。 */
	FC_ID_E6_2A, /**< E6-2A：支持的驱动模式；ECAT OD 6502-00h (U32)。 */
	FC_ID_MAX /**< 功能码数量，同时作为 ID 上边界。 */
} FC_ID;

#define FC_GROUP_A1 (1U)
#define FC_GRADE_A1_COUNT (6U)
#define FC_GROUP_A2 (2U)
#define FC_GRADE_A2_COUNT (7U)
#define FC_GROUP_M0 (16U)
#define FC_GRADE_M0_COUNT (9U)
#define FC_GROUP_E6 (60U)
#define FC_GRADE_E6_COUNT (43U)
#define FC_GROUP_COUNT (4U)
#define FC_GROUP_INDEX_SIZE (61U)
#define FC_SCAN_FEEDBACK_COUNT (5U)
#define FC_LIVE_WATCH_COUNT (8U)

extern const FC_DATABASE_INFO g_fcDatabaseInfo;
extern const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE];
extern const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE];
#if FC_SCAN_FEEDBACK_COUNT > 0U
extern const FC_ID g_fcScanFeedbackIds[FC_SCAN_FEEDBACK_COUNT];
#endif
#if FC_LIVE_WATCH_COUNT > 0U
extern const FC_PARAMETER_ADDRESS g_fcLiveWatchParameters[FC_LIVE_WATCH_COUNT];
#endif

extern uint16_t fc_deviceModelCode; /**< A1-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_deviceSerialNumber; /**< A1-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareVersion; /**< A1-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareBuildDate; /**< A1-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareBuildTime; /**< A1-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
extern uint32_t fc_parameterVersion; /**< A1-05：参数库版本；ECAT OD 未映射。 */
extern volatile uint16_t fc_controlAuthority; /**< A2-00：设备控制权；ECAT OD 未映射。 */
extern volatile uint16_t fc_canControlTimeoutMs; /**< A2-02：CAN 通信控制超时时间；ECAT OD 未映射。 */
extern volatile uint16_t fc_ecat607EInvertDirection; /**< E6-1A：方向极性；ECAT OD 607E-00h (U8)。 */
extern volatile int16_t fc_ecat6098HomingMethod; /**< E6-21：回零方式；ECAT OD 6098-00h (S8)。 */
extern volatile uint16_t fc_ecat60C2InterpolationPeriod; /**< E6-26：插补周期值；ECAT OD 60C2-01h (U8)。 */
extern volatile int16_t fc_ecat60C2InterpolationIndex; /**< E6-27：插补周期指数；ECAT OD 60C2-02h (S8)。 */

extern const FC_ITEM g_fcTable[FC_ID_MAX];

#endif /* __F_FUNCCODE_GENERATED_H__ */
