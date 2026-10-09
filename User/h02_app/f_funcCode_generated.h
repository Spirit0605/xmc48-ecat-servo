/**
 * @file f_funcCode_generated.h
 * @brief 由 FuncCodeGenerator 自动生成的参数数据库声明。
 *
 * 数据源：func_code_database.json
 * 请勿手工修改本文件；应修改 JSON 后重新运行生成器。
 */

#ifndef __F_FUNCCODE_GENERATED_H__
#define __F_FUNCCODE_GENERATED_H__

#include "../../SSC/Src/ecat_def.h"

#define FC_PARAMETER_VERSION_MAJOR       (1U)
#define FC_PARAMETER_VERSION_MINOR       (15U)
#define FC_PARAMETER_VERSION_PATCH       (0U)
#define FC_PARAMETER_VERSION_STRING      "1.15.0"
#define FC_DATABASE_PRODUCT_CODE         (1113U)
#define FC_DATABASE_SERIAL_NUMBER        (0UL)
#define FC_FIRMWARE_VERSION_VALUE        DEVICE_SW_VERSION_FOR_CAN_VALUE
#define FC_FIRMWARE_BUILD_DATE           (20260716UL)
#define FC_FIRMWARE_BUILD_TIME           (0UL)
#define FC_DATABASE_MODEL_CODE           "XMC4800_SERVO_TEST"
#define FC_DATABASE_MODEL_NAME           "XMC4800 EtherCAT Servo"
#define FC_DATABASE_MODEL_DESCRIPTION    "UNION DRIVE XMC4800 EtherCAT 伺服驱动器测试型号"
#define FC_DATABASE_DESCRIPTION          "FuncCode 测试参数数据库；包含 A1 基础信息、A2 通信配置、M0 维护参数、E2 厂家对象、E6 CiA402 对象和独立 T0 CAN 试运行参数。"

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
	FC_ID_A2_04, /**< A2-04：CAN 状态反馈请求；ECAT OD 未映射。 */
	FC_ID_A2_05, /**< A2-05：CAN 状态反馈周期；ECAT OD 未映射。 */
	FC_ID_A2_06, /**< A2-06：EtherCAT Sync Mode；ECAT OD 1C32-01h (U16)。 */
	FC_ID_A2_07, /**< A2-07：EtherCAT Cycle Time；ECAT OD 1C32-02h (U32)。 */
	FC_ID_A2_08, /**< A2-08：EtherCAT Shift Time；ECAT OD 1C32-03h (U32)。 */
	FC_ID_A2_09, /**< A2-09：EEPROM 状态；ECAT OD 未映射。 */
	FC_ID_A2_0A, /**< A2-0A：EEPROM 参数保存命令；ECAT OD 未映射。 */
	FC_ID_A2_0B, /**< A2-0B：恢复默认命令；ECAT OD 未映射。 */
	FC_ID_M0_00, /**< M0-00：磁极寻相状态；ECAT OD 未映射。 */
	FC_ID_M0_01, /**< M0-01：编码器电角度偏移；ECAT OD 未映射。 */
	FC_ID_M0_02, /**< M0-02：电角度校准命令；ECAT OD 未映射。 */
	FC_ID_E1_00, /**< E1-00：厂商 ID；ECAT OD 1018-01h (U32)。 */
	FC_ID_E1_01, /**< E1-01：产品代码；ECAT OD 1018-02h (U32)。 */
	FC_ID_E1_02, /**< E1-02：修订版本；ECAT OD 1018-03h (U32)。 */
	FC_ID_E1_03, /**< E1-03：序列号；ECAT OD 1018-04h (U32)。 */
	FC_ID_E2_00, /**< E2-00：自检状态；ECAT OD 2001-00h (U16)。 */
	FC_ID_E2_01, /**< E2-01：自检结果；ECAT OD 2002-00h (U32)。 */
	FC_ID_E2_02, /**< E2-02：自检进度；ECAT OD 2003-00h (U8)。 */
	FC_ID_E2_03, /**< E2-03：自检详情；ECAT OD 2004-00h (U32)。 */
	FC_ID_E2_04, /**< E2-04：编码器原始值；ECAT OD 2008-00h (U32)。 */
	FC_ID_E2_05, /**< E2-05：多圈圈数；ECAT OD 2009-00h (S32)。 */
	FC_ID_E2_06, /**< E2-06：电机温度；ECAT OD 200A-00h (S16)。 */
	FC_ID_E2_07, /**< E2-07：板卡温度；ECAT OD 200B-00h (S16)。 */
	FC_ID_E2_08, /**< E2-08：直流母线电压；ECAT OD 200C-00h (U16)。 */
	FC_ID_E2_09, /**< E2-09：电机功率；ECAT OD 200D-00h (S32)。 */
	FC_ID_E2_0A, /**< E2-0A：零点偏移；ECAT OD 2010-00h (S32)。 */
	FC_ID_E2_0B, /**< E2-0B：位置控制模式；ECAT OD 2011-00h (U8)。 */
	FC_ID_E2_0C, /**< E2-0C：相序方向；ECAT OD 2012-00h (U8)。 */
	FC_ID_E2_0D, /**< E2-0D：抱闸控制；ECAT OD 2013-00h (U8)。 */
	FC_ID_E2_0E, /**< E2-0E：过压阈值；ECAT OD 2014-00h (U16)。 */
	FC_ID_E2_0F, /**< E2-0F：欠压阈值；ECAT OD 2015-00h (U16)。 */
	FC_ID_E2_10, /**< E2-10：故障计数；ECAT OD 2016-00h (U16)。 */
	FC_ID_E2_11, /**< E2-11：故障重试上限；ECAT OD 2017-00h (U16)。 */
	FC_ID_E2_12, /**< E2-12：电角度校准；ECAT OD 2018-00h (U8)。 */
	FC_ID_E2_13, /**< E2-13：电角度；ECAT OD 2020-00h (S32)。 */
	FC_ID_E2_14, /**< E2-14：Iq参考值；ECAT OD 2021-00h (S32)。 */
	FC_ID_E2_15, /**< E2-15：Id参考值；ECAT OD 2022-00h (S32)。 */
	FC_ID_E2_16, /**< E2-16：速度Hz；ECAT OD 2023-00h (S32)。 */
	FC_ID_E2_17, /**< E2-17：位置环输出转速；ECAT OD 2024-00h (S32)。 */
	FC_ID_E2_18, /**< E2-18：速度环输出；ECAT OD 2025-00h (S32)。 */
	FC_ID_E2_19, /**< E2-19：速度环Kp；ECAT OD 2030-00h (S32)。 */
	FC_ID_E2_1A, /**< E2-1A：速度环Ki；ECAT OD 2031-00h (S32)。 */
	FC_ID_E2_1B, /**< E2-1B：启动速度环Kp；ECAT OD 2032-00h (S32)。 */
	FC_ID_E2_1C, /**< E2-1C：启动速度环Ki；ECAT OD 2033-00h (S32)。 */
	FC_ID_E2_1D, /**< E2-1D：位置环Kp；ECAT OD 2034-00h (S32)。 */
	FC_ID_E2_1E, /**< E2-1E：位置环Ki；ECAT OD 2035-00h (S32)。 */
	FC_ID_E2_1F, /**< E2-1F：位置环Kp2；ECAT OD 2036-00h (S32)。 */
	FC_ID_E2_20, /**< E2-20：位置环Ki2；ECAT OD 2037-00h (S32)。 */
	FC_ID_E2_21, /**< E2-21：Q轴电流环Kp；ECAT OD 2038-00h (S32)。 */
	FC_ID_E2_22, /**< E2-22：Q轴电流环Ki；ECAT OD 2039-00h (S32)。 */
	FC_ID_E2_23, /**< E2-23：Iq环Vq输出；ECAT OD 2040-00h (S32)。 */
	FC_ID_E2_24, /**< E2-24：I²t过载累积值；ECAT OD 2050-00h (S32)。 */
	FC_ID_T0_00, /**< T0-00：试运行模式；ECAT OD 未映射。 */
	FC_ID_T0_01, /**< T0-01：控制命令；ECAT OD 未映射。 */
	FC_ID_T0_02, /**< T0-02：点动方向；ECAT OD 未映射。 */
	FC_ID_T0_03, /**< T0-03：控制心跳；ECAT OD 未映射。 */
	FC_ID_T0_04, /**< T0-04：保留；ECAT OD 未映射。 */
	FC_ID_T0_05, /**< T0-05：点动目标速度；ECAT OD 未映射。 */
	FC_ID_T0_06, /**< T0-06：点动上升时间；ECAT OD 未映射。 */
	FC_ID_T0_07, /**< T0-07：点动下降时间；ECAT OD 未映射。 */
	FC_ID_T0_08, /**< T0-08：点动最大速度；ECAT OD 未映射。 */
	FC_ID_T0_09, /**< T0-09：点到点运行速度；ECAT OD 未映射。 */
	FC_ID_T0_0A, /**< T0-0A：点到点加速时间；ECAT OD 未映射。 */
	FC_ID_T0_0B, /**< T0-0B：点到点减速时间；ECAT OD 未映射。 */
	FC_ID_T0_0C, /**< T0-0C：到位等待时间；ECAT OD 未映射。 */
	FC_ID_T0_0D, /**< T0-0D：绝对位置目标 1；ECAT OD 未映射。 */
	FC_ID_T0_0E, /**< T0-0E：绝对位置目标 2；ECAT OD 未映射。 */
	FC_ID_T0_0F, /**< T0-0F：循环次数；ECAT OD 未映射。 */
	FC_ID_T0_10, /**< T0-10：点到点任务类型；ECAT OD 未映射。 */
	FC_ID_T0_11, /**< T0-11：到位位置窗口；ECAT OD 未映射。 */
	FC_ID_T0_12, /**< T0-12：到位稳定时间；ECAT OD 未映射。 */
	FC_ID_T0_13, /**< T0-13：到位/零速速度窗口；ECAT OD 未映射。 */
	FC_ID_T0_14, /**< T0-14：试运行状态；ECAT OD 未映射。 */
	FC_ID_T0_15, /**< T0-15：实际使能；ECAT OD 未映射。 */
	FC_ID_T0_16, /**< T0-16：当前目标编号；ECAT OD 未映射。 */
	FC_ID_T0_17, /**< T0-17：剩余循环次数；ECAT OD 未映射。 */
	FC_ID_T0_18, /**< T0-18：试运行错误；ECAT OD 未映射。 */
	FC_ID_T0_19, /**< T0-19：编码器校准模式；ECAT OD 未映射。 */
	FC_ID_T0_1A, /**< T0-1A：编码器SPI使能；ECAT OD 未映射。 */
	FC_ID_T0_1B, /**< T0-1B：VF d轴电压；ECAT OD 未映射。 */
	FC_ID_T0_1C, /**< T0-1C：VF 电频率；ECAT OD 未映射。 */
	FC_ID_T0_1D, /**< T0-1D：VF q轴电压；ECAT OD 未映射。 */
	FC_ID_T0_1E, /**< T0-1E：VF 运行命令；ECAT OD 未映射。 */
	FC_ID_T0_1F, /**< T0-1F：VF 实际状态；ECAT OD 未映射。 */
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
#define FC_GRADE_A2_COUNT (12U)
#define FC_GROUP_M0 (3U)
#define FC_GRADE_M0_COUNT (3U)
#define FC_GROUP_E1 (10U)
#define FC_GRADE_E1_COUNT (4U)
#define FC_GROUP_E2 (20U)
#define FC_GRADE_E2_COUNT (37U)
#define FC_GROUP_T0 (32U)
#define FC_GRADE_T0_COUNT (32U)
#define FC_GROUP_E6 (60U)
#define FC_GRADE_E6_COUNT (43U)
#define FC_GROUP_COUNT (7U)
#define FC_GROUP_INDEX_SIZE (61U)
#define FC_SCAN_FEEDBACK_COUNT (5U)

extern const FC_DATABASE_INFO g_fcDatabaseInfo;
extern const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE];
extern const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE];
#if FC_SCAN_FEEDBACK_COUNT > 0U
extern const FC_ID g_fcScanFeedbackIds[FC_SCAN_FEEDBACK_COUNT];
#endif

extern uint16_t fc_deviceModelCode; /**< A1-00：设备型号代码；ECAT OD 2000-04h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_deviceSerialNumber; /**< A1-01：设备序列号；ECAT OD 2000-01h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareVersion; /**< A1-02：固件版本号；ECAT OD 2000-06h (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareBuildDate; /**< A1-03：固件编译日期；ECAT OD 2000-0Ah (STRING)；上位机扫描反馈。 */
extern uint32_t fc_firmwareBuildTime; /**< A1-04：固件编译时间；ECAT OD 2000-0Bh (STRING)；上位机扫描反馈。 */
extern uint32_t fc_parameterVersion; /**< A1-05：参数库版本；ECAT OD 未映射。 */
extern volatile uint16_t fc_controlAuthority; /**< A2-00：设备控制权；ECAT OD 未映射。 */
extern volatile uint16_t fc_canControlTimeoutMs; /**< A2-02：CAN 通信控制超时时间；ECAT OD 未映射。 */
extern volatile uint16_t fc_canStatusFeedbackRequest; /**< A2-04：CAN 状态反馈请求；ECAT OD 未映射。 */
extern volatile uint16_t fc_canStatusFeedbackPeriodMs; /**< A2-05：CAN 状态反馈周期；ECAT OD 未映射。 */
extern volatile uint16_t fc_eepromStatus; /**< A2-09：EEPROM 状态；ECAT OD 未映射。 */
extern volatile uint32_t fc_eepromStoreCommand; /**< A2-0A：EEPROM 参数保存命令；ECAT OD 未映射。 */
extern volatile uint32_t fc_eepromRestoreDefaultCommand; /**< A2-0B：恢复默认命令；ECAT OD 未映射。 */

extern const FC_ITEM g_fcTable[FC_ID_MAX];

#endif /* __F_FUNCCODE_GENERATED_H__ */
