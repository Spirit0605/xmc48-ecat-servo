# UNION DRIVE CAN 协议说明

## 1. 文档依据

本文档根据 [`can-tools-V1.sym`](can-tools-V1.sym)、已确认的扫描规则以及本次
确认的 Live Watch 扩展整理。固定监控参数来自唯一数据库
`TOOLS/FuncCodeGenerator/func_code_database.json`。

源文件属性：

| 项目 | 值 |
|---|---|
| `FormatVersion` | `5.0` |
| `Title` | `scan` |
| CAN 帧类型 | `J1939PG` |
| 帧长度 | 参数/反馈帧 8 Byte；Live Watch 无专用启动/续租帧，请求经 `RC_Para` 写入 `M0-05` 参数 |

源文件中的信号起始位置和长度均以 bit 表示。bit 0 是 Byte 0 的最低位；多字节
参数按源文件注释采用 little-endian。

## 2. 已定义帧汇总

| 名称 | CAN ID | DLC | 周期 | 方向/用途 |
|---|---:|---:|---:|---|
| `Scan_Motors` | `0x1820FF00` | 8 | 1200 ms | 上位机广播扫描请求 |
| `FB_Status` | `0x0C12FEFE` | 8 | 100 ms | 设备状态反馈 |
| `RC_Para` | `0x18200500` | 8 | 未定义 | 上位机向示例地址 `SA=0x05` 发送参数请求 |
| `FB_Para` | `0x18210005` | 8 | 未定义 | 示例地址 `SA=0x05` 返回参数响应 |
| `FB_LiveWatch` | `0x18230005` | 8 | 1 ms | 示例地址 `SA=0x05` 每次返回一个固定监控参数 |

### 2.1 协议替换范围

本协议为 CAN 应用层的完整替换，不兼容旧协议。固件最终只保留下列功能：

1. `Scan_Motors`：广播扫描请求。
2. `RC_Para`：本机参数读、写和恢复默认值。
3. `FB_Para`：参数处理结果反馈及扫描地址反馈。
4. `FB_Status`：设备状态周期反馈。
5. `FB_LiveWatch`：固定数据库参数的实时轮询反馈；启动/续租通过 `RC_Para`
   写入数据库参数 `M0-05` 完成，不定义专用请求帧。

凡是未出现在 `can-tools-V1.sym` 中的旧 CAN 帧、命令字、响应格式和自动反馈
模式均废弃。设备收到旧协议 ID 时必须保持静默，不返回兼容应答；上位机也不得
继续发送旧协议命令。

底层 XMC CAN Node、发送队列、错误计数和中断入口属于驱动能力，不是旧应用层
协议，予以保留。旧协议删除是删除其 ID、枚举、解析分支、响应构造和周期任务，
不是删除底层 CAN 外设驱动。

### 2.2 软件分层与依赖方向

协议解析、参数数据库和 XMC CAN 外设采用单向依赖。协议层只使用功能码库公开的
`group + grade + datatype + RW + Raw_Data` 接口，不访问 `FC_ITEM`、参数变量或
电机控制变量：

```text
rc_can_xmc.c                 CAN MO、中断、收发队列
       │
       ▼
rc_can_protocol.c            解析/构造 RC_CAN 线协议
       │
       ▼
Fc_Access()                  group/grade/type/RW/rawData 单一入口
       │
       ▼
f_funcCode.c                 查找、属性检查、类型转换及真实变量访问
```

CAN 协议只把帧中的五个参数字段交给 `Fc_Access()`，不执行功能码 ID 查找、
联合体转换、范围检查或属性检查。修改 CAN 控制器或 MO 配置时只修改
`rc_can_xmc.c`；参数实际变量、存储地址和检查规则均由功能码库负责。RC_CAN
参数协议不包含旧 CAN 电机控制桥。

`RC_Para` 和 `FB_Para` 中的 `0x05` 是源文件给出的示例设备地址。根据这两个
示例 ID，可得到参数帧 ID 的地址替换形式：

```c
#define RC_CAN_ID_RC_PARA(da_)  (0x18200000UL | ((uint32_t)(da_) << 8))
#define RC_CAN_ID_FB_PARA(sa_)  (0x18210000UL |  (uint32_t)(sa_))
#define RC_CAN_ID_FB_LIVE_WATCH(sa_) (0x18230000UL |  (uint32_t)(sa_))
```

即参数请求帧中的目标地址位于 ID 的 Bit[15:8]，参数/FB_LiveWatch 响应帧中的
设备源地址位于 ID 的 Bit[7:0]。服务字段与地址字段不重叠。

## 3. 枚举定义

### 3.1 EtherCAT 状态 `EcatState`

| 值 | 名称 |
|---:|---|
| 0 | `INIT` |
| 1 | `PreOP` |
| 2 | `SafeOP` |
| 3 | `OP` |

### 3.2 驱动状态 `DriveState`

| 值 | 名称 |
|---:|---|
| 0 | `Enable` |
| 1 | `Disable` |
| 2 | `Fault` |

### 3.3 产品代码 `Product_Code`

| 值 | 名称 |
|---:|---|
| 1111 | `XMC75` |
| 1112 | `XMC30` |
| 1113 | `XMC4800_SERVO_TEST` |

该枚举已在源文件中声明，但当前 4 个帧均未引用它。

### 3.4 控制命令 `Ctrl`

| 值 | 名称 |
|---:|---|
| 0 | `Disable` |
| 1 | `Enable` |
| 2 | `Forward` |
| 3 | `Reverse` |
| 4 | `FaultReset` |
| 5 | `SoftReset` |

该枚举已在源文件中声明，但当前 4 个帧均未引用它。

### 3.5 参数状态 `Para_statu`

| 值 | 名称 |
|---:|---|
| 0 | `OK` |
| 1 | `INVALID_PARAMETER` |
| 2 | `INVALID_OPERATION` |
| 3 | `TYPE_MISMATCH` |
| 4 | `OUT_OF_RANGE` |
| 5 | `READ_ONLY` |
| 6 | `STOP_REQUIRED` |
| 7 | `SAVE_FAILED` |
| 8 | `INVALID_OPERATION` |
| 9 | `Busy` |
| 10 | `Internal_Error` |

值 2 和值 8 在源文件中都命名为 `INVALID_OPERATION`。本文档保持原定义，不对
其中任意一个值重新解释。

### 3.6 参数数据类型 `data_type`

| 值 | 名称 | 原始数据有效位数 |
|---:|---|---:|
| 0 | `NONE` | 由具体操作决定 |
| 1 | `U16` | 16 |
| 2 | `S16` | 16 |
| 3 | `U32` | 32 |
| 4 | `S32` | 32 |
| 5 | `F32` | 32 |

### 3.7 参数操作 `RW`

| 值 | 名称 | 含义 |
|---:|---|---|
| 0 | `Read` | 读取参数 |
| 1 | `Write` | 写入参数 |
| 2 | `Reset` | 恢复参数默认值 |
| 3 | 未定义 | 保留 |

### 3.8 保存位置 `EEPROM`

| 值 | 名称 | 含义 |
|---:|---|---|
| 0 | `RAM` | 只修改 RAM |
| 1 | `EEPROM` | 写入并保存到 EEPROM |

### 3.9 运动模式 `MotionMode`

| 值 | 名称 |
|---:|---|
| 0 | `Current` |
| 1 | `Velocity` |
| 2 | `Position` |
| 3 | `Profile Velocity` |
| 4 | `Profile Position` |

### 3.10 运动反馈开关 `Motion_Feedback`

| 值 | 名称 |
|---:|---|
| 0 | `Motion Feedback Enable` |
| 1 | `Status Feedback Enable` |

该枚举已在源文件中声明，但当前 4 个帧均未引用它。

### 3.11 控制权来源 `ControlSource`

| 值 | 名称 |
|---:|---|
| 0 | `NOT` |
| 1 | `CAN` |
| 2 | `EtherCAT` |
| 3 | 未定义 |

## 4. 扫描请求 `Scan_Motors`

```text
CAN ID    : 1820FF00h
Type      : J1939PG
DLC       : 8
```

数据区：

| Byte | Bit | 字段 | 类型 | 说明 |
|---:|---:|---|---|---|
| 0~7 | 0~63 | `Var1` | U64 | 忽略，发送端建议填充为 0 |

设备只根据扩展 CAN ID `0x1820FF00` 判断扫描请求，不解析 8 Byte 数据区。

### 4.1 返回 CAN Node 地址

每个设备收到 `Scan_Motors` 后，通过已有的 `FB_Para` 参数响应帧返回
`A2-01：CAN Node 地址`，不增加专用扫描响应帧。

假设设备 SA 为 `0x05`，响应如下：

```text
CAN ID : 18210005h
DLC    : 8
DATA   : 02 01 00 01 05 00 00 00
```

| Byte | 值 | 说明 |
|---:|---:|---|
| 0 | `02` | A2 组编号 |
| 1 | `01` | CAN Node 地址参数编号 |
| 2 | `00` | 保留 |
| 3 | `01` | `datatype=U16`，`Status=OK` |
| 4~5 | `05 00` | CAN Node 地址，U16 little-endian |
| 6~7 | `00 00` | U16 参数未使用的高 16 bit |

响应 CAN ID 的低 8 bit 与 `Raw_Data` 中的 CAN Node 地址必须一致。上位机使用
返回的 `A2-01` 参数值建立本次扫描的设备地址列表。

### 4.2 扫描后的基础信息读取

扫描流程固定为：

```text
上位机发送 Scan_Motors 广播帧
               │
               ▼
设备忽略请求帧的 8 Byte 数据区
               │
               ▼
每个设备通过 FB_Para 返回 A2-01 CAN Node 地址
               │
               ▼
上位机获得设备地址列表
               │
               ▼
对每个 SA 单播读取 A0 基础信息参数
               │
               ▼
返回型号、序列号、固件版本、编译信息、参数库版本
```

当前 `RW` 枚举没有“整组读取”操作，因此“读取 A0 基础信息组”是指上位机按照
参数数据库中的 grade，逐个发送 `RC_Para.Read`，不能发送一个未定义的组读取
操作码。对 SA=`NN` 的设备读取某个 A0 参数时：

```text
CAN ID : 1820NN00h
DATA   : 01 GG 00 00 00 00 00 00
```

其中 `GG` 是该 A0 参数在参数数据库中的 grade。需要读取的基础信息为：

- 设备型号；
- 设备序列号；
- 固件版本；
- 固件编译日期和编译时间；
- 参数库版本。

## 5. 参数请求 `RC_Para`

示例设备地址为 `0x05`：

```text
CAN ID : 18200500h
Type   : J1939PG
DLC    : 8
```

### 5.1 位布局

```text
 Byte 0       Byte 1       Byte 2       Byte 3                         Byte 4~7
┌────────────┬────────────┬────────────┬────────┬──────┬──────┬──────┬────────────────┐
│ group      │ grade      │ Reserved   │datatype│ RW   │ Save │ Rsvd │ Raw_Data       │
│ 8 bit      │ 8 bit      │ 8 bit      │ 4 bit  │2 bit │1 bit │1 bit │ 32 bit         │
└────────────┴────────────┴────────────┴────────┴──────┴──────┴──────┴────────────────┘
 Bit 0         Bit 8        Bit 16       Bit 24   28     30     31      Bit 32
```

| Bit | 字段 | 长度 | 说明 |
|---:|---|---:|---|
| 0~7 | `group` | 8 | 参数组编号 |
| 8~15 | `grade` | 8 | 组内参数编号 |
| 16~23 | `Reserved` | 8 | 固定为 0 |
| 24~27 | `datatype` | 4 | 见 `data_type` |
| 28~29 | `RW` | 2 | 见 `RW` |
| 30 | `Save_to_EEPROM` | 1 | 见 `EEPROM` |
| 31 | `Reserved_Type` | 1 | 固定为 0 |
| 32~63 | `Raw_Data` | 32 | 32 bit 原始位模式，little-endian |

### 5.2 位域定义

```c
/** 参数请求控制字节，对应 Byte 3。 */
typedef union
{
    uint8_t all;

    struct
    {
        uint8_t datatype         : 4; /**< Bit[3:0] 参数数据类型。 */
        uint8_t RW               : 2; /**< Bit[5:4] Read/Write/Reset。 */
        uint8_t Save_to_EEPROM   : 1; /**< Bit[6] 0=RAM，1=EEPROM。 */
        uint8_t Reserved_Type    : 1; /**< Bit[7] 保留，固定为 0。 */
    } bit;

} CAN_RC_PARA_CONTROL;

#pragma pack(push, 1)

/** RC_Para 的 8 Byte 数据区。 */
typedef union
{
    uint8_t data[8];

    struct
    {
        uint8_t             group;      /**< Byte 0：参数组编号。 */
        uint8_t             grade;      /**< Byte 1：组内参数编号。 */
        uint8_t             Reserved;   /**< Byte 2：固定为 0。 */
        CAN_RC_PARA_CONTROL control;    /**< Byte 3：请求控制位域。 */
        uint32_t            Raw_Data;   /**< Byte 4~7：原始数据。 */
    } field;

} CAN_RC_PARA_DATA;

#pragma pack(pop)

typedef char CAN_RC_PARA_DATA_SIZE_CHECK[
    (sizeof(CAN_RC_PARA_DATA) == 8U) ? 1 : -1];
```

使用示例：

```c
CAN_RC_PARA_DATA frame = {0};

frame.field.group                    = group;
frame.field.grade                    = grade;
frame.field.control.bit.datatype     = datatype;
frame.field.control.bit.RW           = rw;
frame.field.control.bit.Save_to_EEPROM = saveToEeprom;
frame.field.Raw_Data                 = rawData;
```

参数由 `(group << 8) | grade` 定位。`U16/S16` 只使用 `Raw_Data` 的低 16 bit；
`U32/S32/F32` 使用全部 32 bit，其中 `F32` 保存 IEEE-754 单精度原始位模式。

源文件把 `grade` 绑定了 `/e:data_type` 显示枚举，但字段名称及注释仍表示参数
编号。本文档将其解释为参数编号，不把它解释成第二个数据类型字段。

## 6. 参数响应 `FB_Para`

示例设备地址为 `0x05`：

```text
CAN ID : 18210005h
Type   : J1939PG
DLC    : 8
```

### 6.1 位布局

```text
 Byte 0       Byte 1       Byte 2       Byte 3                 Byte 4~7
┌────────────┬────────────┬────────────┬────────────┬────────────┬────────────────┐
│ group      │ grade      │ Reserved   │ datatype   │ Status     │ Raw_Data       │
│ 8 bit      │ 8 bit      │ 8 bit      │ 4 bit      │ 4 bit      │ 32 bit         │
└────────────┴────────────┴────────────┴────────────┴────────────┴────────────────┘
 Bit 0         Bit 8        Bit 16       Bit 24       Bit 28       Bit 32
```

| Bit | 字段 | 长度 | 说明 |
|---:|---|---:|---|
| 0~7 | `group` | 8 | 参数组编号 |
| 8~15 | `grade` | 8 | 组内参数编号 |
| 16~23 | `Reserved` | 8 | 固定为 0 |
| 24~27 | `datatype` | 4 | 实际参数类型 |
| 28~31 | `Status` | 4 | 见 `Para_statu` |
| 32~63 | `Raw_Data` | 32 | 32 bit 原始位模式，little-endian |

### 6.2 位域定义

```c
/** 参数响应结果字节，对应 Byte 3。 */
typedef union
{
    uint8_t all;

    struct
    {
        uint8_t datatype : 4; /**< Bit[3:0] 实际参数类型。 */
        uint8_t Status   : 4; /**< Bit[7:4] 参数处理状态。 */
    } bit;

} CAN_FB_PARA_RESULT;

#pragma pack(push, 1)

/** FB_Para 的 8 Byte 数据区。 */
typedef union
{
    uint8_t data[8];

    struct
    {
        uint8_t            group;      /**< Byte 0：参数组编号。 */
        uint8_t            grade;      /**< Byte 1：组内参数编号。 */
        uint8_t            Reserved;   /**< Byte 2：固定为 0。 */
        CAN_FB_PARA_RESULT result;     /**< Byte 3：响应结果位域。 */
        uint32_t           Raw_Data;   /**< Byte 4~7：原始数据。 */
    } field;

} CAN_FB_PARA_DATA;

#pragma pack(pop)

typedef char CAN_FB_PARA_DATA_SIZE_CHECK[
    (sizeof(CAN_FB_PARA_DATA) == 8U) ? 1 : -1];
```

使用示例：

```c
CAN_FB_PARA_DATA frame = {0};

frame.field.group                = group;
frame.field.grade                = grade;
frame.field.result.bit.datatype  = datatype;
frame.field.result.bit.Status    = status;
frame.field.Raw_Data             = rawData;
```

上述位域顺序按当前 IAR ARM/XMC48 little-endian 工程定义：位域从 Byte 3 的最低位
向最高位分配。C 语言没有规定不同编译器必须采用相同的位域顺序；若上位机使用
其他编译器，必须验证 Byte 3 的实际结果与第 5.1、6.1 节一致，不能直接假定结构
体布局相同。

请求和响应均没有 `transaction` 字段。上位机必须串行管理同一设备的参数请求，
或者在后续协议定义中另行增加并发请求匹配机制；当前文件不能支持同一设备多个
未完成请求的可靠乱序匹配。

## 7. 状态反馈 `FB_Status`

```text
CAN ID    : 0C12FEFEh
Type      : J1939PG
DLC       : 8
CycleTime : 100 ms
```

### 7.1 位布局

| Bit | 字段 | 长度 | 枚举/缩放 | 物理值 |
|---:|---|---:|---|---|
| 0~1 | `ECATstatus` | 2 | `EcatState` | 原始值 |
| 2~3 | `DriveState` | 2 | `DriveState` | 原始值 |
| 4~11 | `BUSV` | 8 | 单位 V | 原始值 |
| 12~19 | `TEMP1` | 8 | offset = -50 | `raw - 50` |
| 20~31 | `MotorCurrent` | 12 | factor = 0.1 A | `raw * 0.1 A` |
| 32~35 | `MotionMode` | 4 | 源文件未绑定枚举 | 原始值 |
| 36~47 | `Current` | 12 | factor = 0.1 | `raw * 0.1` |
| 48~49 | `ControlSource` | 2 | `ControlSource` | 原始值 |
| 50~63 | 未定义 | 14 | — | 接收端不应解释 |

注意：源文件虽然声明了 `MotionMode` 枚举，但 `FB_Status.MotionMode` 信号没有
使用 `/e:MotionMode` 绑定。本文档不擅自补充该绑定。

## 8. Live Watch 固定参数监控

### 8.1 启动与续租请求

Live Watch 不定义专用的启动/续租 CAN 帧。上位机通过现有 `RC_Para.Write`
向目标设备写入参数 `M0-05（Live Watch 启动/续租请求）= 1` 即可启动或续租：

```text
CAN ID : 0x1820NN00   （NN 为目标设备 SA）
DLC    : 8
DATA   : 10 05 00 11 01 00 00 00
```

其中 Byte 0~1 为 `group=0x10`、`grade=0x05`（即 `M0-05`），Byte 3 的低 4 bit
为 `datatype=U16`、Bit[5:4] 为 `RW=Write`，Byte 4~7 为写入值 `1`。设备通过
现有 `FB_Para` 返回处理结果。写入成功后，参数处理路径直接触发请求并把租期
恢复为 1000 ms：

- 未运行时：启动 Live Watch，并从固定列表第一个参数开始；
- 已运行时：续租，不打断当前轮询顺序。

请求触发后 `M0-05` 自动清 0，`M0-08（Live Watch 累计请求数）` 加 1。上位机
应至少每 1000 ms 续租一次（推荐 500 ms）。连续 1000 ms 未收到续租请求后，
设备发送完本租期最后一个周期帧并自动停止。协议不定义单独的停止命令。
上位机可通过周期反馈流或 `RC_Para.Read` 读取 `M0-06`（运行状态）与 `M0-07`
（剩余租期）确认启动/续租是否生效。

固件通过 `rc_can_protocol.h` 中 `RC_CAN_LIVE_WATCH_REQUEST_GROUP/GRADE` 识别
该命令参数；若数据库调整 M0 组号或 grade，必须同步修改这两个常量。

### 8.2 周期反馈

启用期间，设备每 1 ms 返回一个固定参数，多个参数按数据库顺序循环：

```text
CAN ID = 0x182300NN   （NN 为设备 SA）
DLC    = 8
```

| Byte | 字段 | 说明 |
|---:|---|---|
| 0 | `group` | 数据库参数组编号 |
| 1 | `grade` | 组内参数编号 |
| 2 | `sequence` | 每发一帧加 1，8 bit 自然回绕 |
| 3 Bit[3:0] | `datatype` | 与第 3.6 节及 `FC_DATA_TYPE` 数值一致 |
| 3 Bit[7:4] | `status` | 与第 3.5 节及 `FC_*` 返回值一致 |
| 4~7 | `Raw_Data` | 32 bit little-endian；S16/U16 使用低 16 bit |

### 8.3 固定监控参数与上位机解析

固定列表只维护在参数数据库中，参数项使用 `live_watch: true` 声明。生成器自动
生成 `g_fcLiveWatchParameters[]` 的 `group + grade` 列表；协议层逐项调用
`Fc_Access(group, grade, FC_TYPE_NONE, FC_ACCESS_READ, 0, ...)`，不访问真实变量
地址。当前参数库版本为 1.3.0，列表如下：

| 顺序 | 功能码 | datatype | 含义与解析方式 |
|---:|---|---|---|
| 0 | `M0-00` | S32 | 编码器单圈原始计数；一圈为 524288 count |
| 1 | `M0-01` | S32 | 多圈机械实际位置，Q19 圈；圈=`raw/524288`，度=`raw*360/524288` |
| 2 | `M0-02` | S32 | 机械目标位置，Q19 圈；解析同 `M0-01` |
| 3 | `M0-03` | S32 | 电机实际机械速度，Q8 Hz；Hz=`raw/256`，rpm=`raw*60/256` |
| 4 | `M0-04` | S32 | 电机目标机械速度，Q8 Hz；解析同 `M0-03` |
| 5 | `M0-06` | U16 | Live Watch 运行状态；0=停止，1=运行中 |
| 6 | `M0-07` | U16 | Live Watch 剩余租期；单位 ms，启动/续租后为 1000 并逐 ms 递减 |
| 7 | `M0-08` | U32 | Live Watch 累计请求数；设备已成功触发的启动/续租请求次数 |

因此每 1 ms 产生一帧，而每个参数每 8 ms 更新一次。`M0-05` 是写入式命令参数，
不标记 `live_watch`，因此不会出现在周期流中。上位机必须先按 `datatype` 把
`Raw_Data` 解释为有符号或无符号值，再应用表中的 Q 格式换算。

## 9. Message Object 配置与过滤

设备使用两个独立的接收 Message Object。这里的“RX MO 1”和“RX MO 2”表示
逻辑用途，不限定 XMC4800 的物理 `CAN_MOxx` 编号；实际编号由 DAVE 分配。

| 逻辑 MO | 类型 | 基准 ID / 掩码 | 用途 |
|---|---|---:|---|
| RX MO 1 | Extended 29 bit RX | `RC_CAN_ID_RC_PARA(localSa)` / `0x1FFFFFFF` | 本机参数请求 |
| RX MO 2 | Extended 29 bit RX | `RC_CAN_ID_RC_PARA(0xFFU)` / `0x1FFFFFFF` | 广播扫描请求 |

### 9.1 本机定向参数 MO

```c
can_mo_type    = XMC_CAN_MO_TYPE_RECMSGOBJ;
can_identifier = RC_CAN_ID_RC_PARA(localSa);
can_id_mask    = 0x1FFFFFFFUL;  /* 29 位全部精确匹配。 */
can_id_mode    = XMC_CAN_FRAME_TYPE_EXTENDED_29BITS;
can_ide_mask   = 1U;            /* IDE 也必须匹配。 */
can_data_length = 8U;
```

当 `localSa=0x05` 时，该 MO 只接收：

```text
18200500h
```

### 9.2 广播参数 MO

```c
can_mo_type    = XMC_CAN_MO_TYPE_RECMSGOBJ;
can_identifier = RC_CAN_ID_RC_PARA(0xFFU);
can_id_mask    = 0x1FFFFFFFUL;
can_id_mode    = XMC_CAN_FRAME_TYPE_EXTENDED_29BITS;
can_ide_mask   = 1U;
can_data_length = 8U;
```

该 MO 只接收：

```text
1820FF00h
```

当前协议中 `0x1820FF00` 就是 `Scan_Motors`。广播 MO 收到该 ID 后直接触发
第 4 章的扫描响应，忽略数据区内容。

### 9.3 过滤结果

以下示例假设 `localSa=0x05`：

| 接收到的帧 | 本机 MO | 广播 MO | 结果 |
|---:|:---:|:---:|---|
| `0x18200500` Extended | 接收 | 拒绝 | 处理本机 `RC_Para` |
| `0x1820FF00` Extended | 拒绝 | 接收 | 返回 `A2-01` |
| `0x18200600` Extended | 拒绝 | 拒绝 | 其他设备请求，硬件丢弃 |
| `0x18210005` Extended | 拒绝 | 拒绝 | 参数响应，不是设备请求 |
| `0x00000500` Standard | 拒绝 | 拒绝 | IDE 不匹配 |

本机 MO 与广播 MO 的 `can_id_mask=0x1FFFFFFF` 均要求扩展 ID 的 29 bit 全部
相等；`can_ide_mask=1` 要求 IDE 位也相等。Live Watch 没有专用请求帧，因此
`0x1822xxxx` 不会命中任何 RX MO。其他 Service、DA 或 SA 的帧不会进入参数
接收中断。旧协议帧也不会命中这两个 RX MO，应由硬件直接丢弃，不再进入软件
兼容分支。

### 9.4 DAVE 配置要求

两个 MO 必须在 DAVE 中配置为 Receive Message Object，并满足：

```text
Frame type       = Extended 29 bit
Data length      = 8
Acceptance mask  = 0x1FFFFFFF
IDE mask         = 1
RX event         = Enable
RX service line  = 两个 MO 可使用同一条接收中断服务线
```

当前实现使用 `CAN_NODE_0_LMO_04` 作为本机参数 RX MO，并将原先未使用的
`CAN_NODE_0_LMO_03` 在 `RC_CAN_XMC_Init()` 中重新配置为广播扫描 RX MO。
两个 MO 都使用同一个接收中断服务线。不要直接手工修改
`Dave/Generated/CAN_NODE/can_node_conf.c`，否则重新生成 DAVE 代码时会被覆盖；
运行时重配置集中放在 `rc_can_xmc.c` 中。

发送 MO 与这两个 RX MO 分离，现有 `CAN_NODE_0_LMO_02` 可继续作为参数响应和
状态反馈的发送 MO。

### 9.5 接收中断分流

两个 RX MO 可以共用同一个 ISR，但必须分别检查各自的 `RX_PENDING`：

```c
if (LocalParamRxMoPending() != 0U)
{
    /* 读取本机 MO，并按第 5 章解析 RC_Para。 */
    RC_CAN_ProcessLocalParameterRequest();
}

if (BroadcastParamRxMoPending() != 0U)
{
    /* 不解析 DATA，返回 A2-01 CAN Node 地址。 */
    RC_CAN_ProcessScanRequest();
}
```

接收帧后仍应执行软件检查：

- DLC 必须等于 8；
- 本机参数帧的 `Reserved` 和 `Reserved_Type` 必须为 0；
- `datatype`、`RW` 和 `Save_to_EEPROM` 必须为已定义值；
- `group + grade` 必须能在功能码数据库中定位参数。

广播 MO 已由硬件精确限定为扫描 ID，因此广播路径不再检查 `group/grade`，而是
固定返回 `A2-01`。

### 9.6 本机地址变化

CAN Node 地址变化时，广播 MO 保持不变，只更新本机定向参数 MO：

```c
XMC_CAN_MO_ResetStatus(local_rx_mo,
                        XMC_CAN_MO_RESET_STATUS_MESSAGE_VALID);

XMC_CAN_MO_SetExtendedID(local_rx_mo);
XMC_CAN_MO_SetIdentifier(local_rx_mo,
                         RC_CAN_ID_RC_PARA(newSa));
XMC_CAN_MO_SetAcceptanceMask(local_rx_mo, 0x1FFFFFFFUL);
XMC_CAN_MO_AcceptOnlyMatchingIDE(local_rx_mo);

XMC_CAN_MO_ResetStatus(local_rx_mo,
                        XMC_CAN_MO_RESET_STATUS_RX_PENDING |
                        XMC_CAN_MO_RESET_STATUS_NEW_DATA |
                        XMC_CAN_MO_RESET_STATUS_MESSAGE_LOST);

XMC_CAN_MO_SetStatus(local_rx_mo,
                      XMC_CAN_MO_SET_STATUS_MESSAGE_VALID);
```

更新过滤器前应先校验 `newSa` 的合法范围。更新期间先清除 Message Valid，避免
MO 在 ID 和掩码尚未全部更新时接收错误帧。

## 10. 当前文件未定义的协议内容

以下内容不能仅凭 `can-tools-V1.sym` 实现，必须先在该源文件或后续协议版本中
补充定义：

1. 多设备同时响应扫描时的错峰发送规则。
2. 相同 CAN Node 地址设备的检测方法。
3. 目标设备选择和新地址写入流程。
4. A1 各基础信息参数的具体 grade 和数据类型；这些由参数数据库定义。
5. 参数组读取、分页或多帧传输方式。
6. 参数请求流水号、响应匹配及幂等重试规则。
7. `FB_Status` ID 中目标地址和源地址的动态替换规则。

在上述字段写入 `can-tools-V1.sym` 之前，固件和上位机都不应各自推测一种格式，
否则会产生两个不兼容的协议实现。
