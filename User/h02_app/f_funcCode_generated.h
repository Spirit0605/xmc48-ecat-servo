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
#define FC_PARAMETER_VERSION_MINOR       (1U)
#define FC_PARAMETER_VERSION_PATCH       (0U)
#define FC_PARAMETER_VERSION_STRING      "1.1.0"
#define FC_DATABASE_PRODUCT_CODE         (1113U)
#define FC_DATABASE_SERIAL_NUMBER        (0UL)
#define FC_FIRMWARE_VERSION_VALUE        (0x00030303UL)
#define FC_FIRMWARE_BUILD_DATE           (20260716UL)
#define FC_FIRMWARE_BUILD_TIME           (0UL)
#define FC_DATABASE_MODEL_CODE           "XMC4800_SERVO_TEST"
#define FC_DATABASE_MODEL_NAME           "XMC4800 EtherCAT Servo"
#define FC_DATABASE_MODEL_DESCRIPTION    "UNION DRIVE XMC4800 EtherCAT 伺服驱动器测试型号"
#define FC_DATABASE_DESCRIPTION          "FuncCode 测试参数数据库；包含 A0 基础信息、A2 通信配置和 E6 当前固件 CiA402 6000h 对象。"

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

/** @brief 功能码逻辑 ID，由 JSON 中的组号和 grade 生成。 */
typedef enum
{
	FC_ID_A0_00 = 0, /**< A0-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
	FC_ID_A0_01, /**< A0-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
	FC_ID_A0_02, /**< A0-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
	FC_ID_A0_03, /**< A0-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
	FC_ID_A0_04, /**< A0-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
	FC_ID_A2_00, /**< A2-00：设备控制权；ECAT OD 未映射。 */
	FC_ID_A2_01, /**< A2-01：CAN Node 地址；ECAT OD 未映射。 */
	FC_ID_A2_02, /**< A2-02：CAN 通信控制超时时间；ECAT OD 未映射。 */
	FC_ID_A2_03, /**< A2-03：CAN 单位时间接收帧数；ECAT OD 未映射。 */
	FC_ID_A2_04, /**< A2-04：EtherCAT Sync Mode；ECAT OD 1C32-01h (U16)。 */
	FC_ID_A2_05, /**< A2-05：EtherCAT Cycle Time；ECAT OD 1C32-02h (U32)。 */
	FC_ID_A2_06, /**< A2-06：EtherCAT Shift Time；ECAT OD 1C32-03h (U32)。 */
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

#define FC_GROUP_A0 (1U)
#define FC_GRADE_A0_COUNT (5U)
#define FC_GROUP_A2 (2U)
#define FC_GRADE_A2_COUNT (7U)
#define FC_GROUP_E6 (60U)
#define FC_GRADE_E6_COUNT (43U)
#define FC_GROUP_COUNT (3U)
#define FC_GROUP_INDEX_SIZE (61U)
#define FC_SCAN_FEEDBACK_COUNT (5U)

extern const FC_DATABASE_INFO g_fcDatabaseInfo;
extern const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE];
extern const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE];
#if FC_SCAN_FEEDBACK_COUNT > 0U
extern const FC_ID g_fcScanFeedbackIds[FC_SCAN_FEEDBACK_COUNT];
#endif

extern uint16_t fc_deviceModelCode; /**< A0-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_deviceSerialNumber; /**< A0-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareVersion; /**< A0-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareBuildDate; /**< A0-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareBuildTime; /**< A0-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
extern volatile uint16_t fc_controlAuthority; /**< A2-00：设备控制权；ECAT OD 未映射。 */
extern volatile uint16_t fc_canNodeAddress; /**< A2-01：CAN Node 地址；ECAT OD 未映射。 */
extern volatile uint16_t fc_canControlTimeoutMs; /**< A2-02：CAN 通信控制超时时间；ECAT OD 未映射。 */
extern volatile uint32_t fc_canRxFramesPerSecond; /**< A2-03：CAN 单位时间接收帧数；ECAT OD 未映射。 */
extern volatile uint16_t fc_ecatSyncMode; /**< A2-04：EtherCAT Sync Mode；ECAT OD 1C32-01h (U16)。 */
extern volatile uint32_t fc_ecatCycleTimeNs; /**< A2-05：EtherCAT Cycle Time；ECAT OD 1C32-02h (U32)。 */
extern volatile uint32_t fc_ecatShiftTimeNs; /**< A2-06：EtherCAT Shift Time；ECAT OD 1C32-03h (U32)。 */
extern volatile uint16_t fc_ecat603FErrorCode; /**< E6-00：错误代码；ECAT OD 603F-00h (U16)。 */
extern volatile uint16_t fc_ecat6040ControlWord; /**< E6-01：控制字；ECAT OD 6040-00h (U16)。 */
extern volatile uint16_t fc_ecat6041StatusWord; /**< E6-02：状态字；ECAT OD 6041-00h (U16)。 */
extern volatile int16_t fc_ecat605AQuickStopOption; /**< E6-03：快速停机选项代码；ECAT OD 605A-00h (S16)。 */
extern volatile int16_t fc_ecat605BShutdownOption; /**< E6-04：停机选项代码；ECAT OD 605B-00h (S16)。 */
extern volatile int16_t fc_ecat605CDisableOperationOption; /**< E6-05：禁止运行选项代码；ECAT OD 605C-00h (S16)。 */
extern volatile int16_t fc_ecat605DHaltOption; /**< E6-06：暂停选项代码；ECAT OD 605D-00h (S16)。 */
extern volatile int16_t fc_ecat605EFaultReactionOption; /**< E6-07：故障反应选项代码；ECAT OD 605E-00h (S16)。 */
extern volatile int16_t fc_ecat6060ModeOfOperation; /**< E6-08：运行模式；ECAT OD 6060-00h (S8)。 */
extern volatile int16_t fc_ecat6061ModeDisplay; /**< E6-09：运行模式显示；ECAT OD 6061-00h (S8)。 */
extern volatile int32_t fc_ecat6062PositionDemand; /**< E6-0A：位置给定值；ECAT OD 6062-00h (S32)。 */
extern volatile int32_t fc_ecat6063PositionActualInternal; /**< E6-0B：内部实际位置；ECAT OD 6063-00h (S32)。 */
extern volatile int32_t fc_ecat6064PositionActual; /**< E6-0C：实际位置；ECAT OD 6064-00h (S32)。 */
extern volatile uint32_t fc_ecat6065FollowingErrorWindow; /**< E6-0D：跟随误差窗口；ECAT OD 6065-00h (U32)。 */
extern volatile uint16_t fc_ecat6066FollowingErrorTimeout; /**< E6-0E：跟随误差超时时间；ECAT OD 6066-00h (U16)。 */
extern volatile uint32_t fc_ecat6067PositionWindow; /**< E6-0F：位置窗口；ECAT OD 6067-00h (U32)。 */
extern volatile uint16_t fc_ecat6068PositionWindowTime; /**< E6-10：位置窗口时间；ECAT OD 6068-00h (U16)。 */
extern volatile int32_t fc_ecat606CVelocityActual; /**< E6-11：实际速度；ECAT OD 606C-00h (S32)。 */
extern volatile int16_t fc_ecat6071TargetTorque; /**< E6-12：目标转矩；ECAT OD 6071-00h (S16)。 */
extern volatile uint16_t fc_ecat6072MaxTorque; /**< E6-13：最大转矩；ECAT OD 6072-00h (U16)。 */
extern volatile int16_t fc_ecat6077TorqueActual; /**< E6-14：实际转矩；ECAT OD 6077-00h (S16)。 */
extern volatile int16_t fc_ecat6078CurrentActual; /**< E6-15：实际电流；ECAT OD 6078-00h (S16)。 */
extern volatile int32_t fc_ecat607DMinPositionLimit; /**< E6-16：软件位置下限；ECAT OD 607D-01h (S32)。 */
extern volatile int32_t fc_ecat607DMaxPositionLimit; /**< E6-17：软件位置上限；ECAT OD 607D-02h (S32)。 */
extern volatile int32_t fc_ecat607ATargetPosition; /**< E6-18：目标位置；ECAT OD 607A-00h (S32)。 */
extern volatile int32_t fc_ecat607CHomeOffset; /**< E6-19：原点偏置；ECAT OD 607C-00h (S32)。 */
extern volatile uint16_t fc_ecat607EInvertDirection; /**< E6-1A：方向极性；ECAT OD 607E-00h (U8)。 */
extern volatile uint32_t fc_ecat607FMaxProfileVelocity; /**< E6-1B：最大轮廓速度；ECAT OD 607F-00h (U32)。 */
extern volatile uint32_t fc_ecat6080MaxMotorSpeed; /**< E6-1C：最大电机速度；ECAT OD 6080-00h (U32)。 */
extern volatile uint32_t fc_ecat6081ProfileVelocity; /**< E6-1D：轮廓速度；ECAT OD 6081-00h (U32)。 */
extern volatile uint32_t fc_ecat6083ProfileAcceleration; /**< E6-1E：轮廓加速度；ECAT OD 6083-00h (U32)。 */
extern volatile uint32_t fc_ecat6084ProfileDeceleration; /**< E6-1F：轮廓减速度；ECAT OD 6084-00h (U32)。 */
extern volatile uint32_t fc_ecat6085QuickStopDeceleration; /**< E6-20：快速停机减速度；ECAT OD 6085-00h (U32)。 */
extern volatile int16_t fc_ecat6098HomingMethod; /**< E6-21：回零方式；ECAT OD 6098-00h (S8)。 */
extern volatile uint32_t fc_ecat6099SearchSwitchSpeed; /**< E6-22：寻找开关速度；ECAT OD 6099-01h (U32)。 */
extern volatile uint32_t fc_ecat6099SearchZeroSpeed; /**< E6-23：寻找零点速度；ECAT OD 6099-02h (U32)。 */
extern volatile uint32_t fc_ecat609AHomingAcceleration; /**< E6-24：回零加速度；ECAT OD 609A-00h (U32)。 */
extern volatile int16_t fc_ecat60B2TorqueOffset; /**< E6-25：转矩偏置；ECAT OD 60B2-00h (S16)。 */
extern volatile uint16_t fc_ecat60C2InterpolationPeriod; /**< E6-26：插补周期值；ECAT OD 60C2-01h (U8)。 */
extern volatile int16_t fc_ecat60C2InterpolationIndex; /**< E6-27：插补周期指数；ECAT OD 60C2-02h (S8)。 */
extern volatile int32_t fc_ecat60FCPositionDemandInternal; /**< E6-28：内部位置给定；ECAT OD 60FC-00h (S32)。 */
extern volatile int32_t fc_ecat60FFTargetVelocity; /**< E6-29：目标速度；ECAT OD 60FF-00h (S32)。 */
extern volatile uint32_t fc_ecat6502SupportedDriveModes; /**< E6-2A：支持的驱动模式；ECAT OD 6502-00h (U32)。 */

extern const FC_ITEM g_fcTable[FC_ID_MAX];

#endif /* __F_FUNCCODE_GENERATED_H__ */
