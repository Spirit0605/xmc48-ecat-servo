# FuncCode 功能码库设计与 API 说明

## 1. 文档范围

本文说明当前工程中 FuncCode 功能码参数库的设计、数据结构、公共 API、CAN 测试协议及扩展约束。

当前版本属于功能验证阶段，已实现：

- U16、S16、U32、S32、F32 五种数据类型；
- `group + grade` 无遍历定位功能码 ID；
- 不连续 RAM 参数变量的统一读写；
- 参数上下限检查及浮点 NaN 检查；
- 16 位属性字及在线写权限检查；
- CAN 参数写入、参数读取和属性字读取；
- 单个参数及全部参数恢复默认值；
- JSON 参数数据库、结构校验和 C 代码自动生成；
- 参数库版本号与适用型号信息查询。

当前尚未实现 EEPROM 保存、停机待生效队列和再次上电生效参数的暂存。

## 2. 相关文件

| 文件 | 作用 |
|---|---|
| `TOOLS/FuncCodeGenerator/func_code_database.json` | 参数、版本、型号和属性的唯一数据源 |
| `TOOLS/FuncCodeGenerator/func_code_database.schema.json` | JSON Schema，供编辑器提示和结构校验 |
| `TOOLS/FuncCodeGenerator/generate_func_code.py` | JSON 校验及 C 代码生成工具 |
| `TOOLS/FuncCodeGenerator/README.md` | 生成工具使用和字段说明 |
| `User/h02_app/f_funcCode.h` | 数据类型、属性字、描述项、错误码及稳定公共 API 声明 |
| `User/h02_app/f_funcCode_generated.h` | 自动生成的版本、型号、ID、变量和参数表声明 |
| `User/s02_app/f_funcCode.c` | 查找、权限检查、读写和复位 API 实现 |
| `User/s02_app/f_funcCode_generated.c` | 自动生成的参数变量、描述表、组索引和数据库信息 |
| `User/s03_user/rv_can_slave.c` | CAN 参数读写协议接入和属性检查调用 |
| `XMC4800ServoMotor.ewp` | IAR 工程文件，包含功能码库源文件 |

`f_funcCode_generated.h/.c` 禁止手工修改；修改参数时应编辑 JSON 后重新生成。

## 3. 总体设计

参数配置和运行时访问分为两层：

```text
func_code_database.json
          │
          ▼
generate_func_code.py
          │
          ├── f_funcCode_generated.h：版本、型号、ID 和声明
          └── f_funcCode_generated.c：真实变量、描述表和组索引
                            │
                            ▼
                   f_funcCode.c 公共 API
```

功能码 ID、真实变量地址和 EEPROM 地址是三个独立概念：

```text
CAN group + grade
        │
        ▼
    Fc_FindId()
        │
        ▼
      FC_ID
        │
        ▼
  g_fcTable[ID]
        │
        ├── type / lower / upper / init
        ├── attribute
        ├── eepromIndex（当前未启用）
        └── pVar ─────────► 独立真实参数变量
```

真实变量不要求连续，也不要求具有相同位宽。控制算法可以直接访问真实变量；通信和参数管理代码通过参数描述表访问。

禁止把 `FC_ID` 当作 RAM 偏移，也禁止把 `pVar` 指针值写入 EEPROM。

## 4. 数据模型

### 4.1 参数数据类型 `FC_DATA_TYPE`

| 枚举 | C 类型 | CAN 数据长度 |
|---|---|---:|
| `FC_TYPE_U16` | `uint16_t` | 2 字节 |
| `FC_TYPE_S16` | `int16_t` | 2 字节 |
| `FC_TYPE_U32` | `uint32_t` | 4 字节 |
| `FC_TYPE_S32` | `int32_t` | 4 字节 |
| `FC_TYPE_F32` | `float32_t` | 4 字节 |

参数描述项的 `type` 必须与 `pVar` 指向变量的真实 C 类型一致。类型不一致会导致错误解释、越界访问或未定义行为。

### 4.2 通用参数值 `FC_VALUE`

```c
typedef union
{
    uint16_t  u16;
    int16_t   s16;
    uint32_t  u32;
    int32_t   s32;
    float32_t f32;
} FC_VALUE;
```

调用者必须根据参数描述项的 `type` 使用对应成员。例如，S32 参数必须通过 `value.s32` 传递。

### 4.3 逻辑参数 ID `FC_ID`

当前 ID：

```c
FC_ID_F0_00 = 0
FC_ID_F0_01
FC_ID_F0_02
FC_ID_F0_03
FC_ID_F0_04
FC_ID_MAX
```

同一参数组的 ID 必须连续。当前 F0 组使用：

```text
id = FC_ID_F0_00 + grade
```

`Fc_FindId()` 会同时检查 group、grade、表范围、描述项中的 group/grade 以及 `pVar`，避免错误映射。

### 4.4 参数库版本与适用型号

参数数据库在 JSON 中维护三段式版本和型号说明：

```json
"parameter_version": { "major": 1, "minor": 0, "patch": 0 },
"model": {
  "code": "XMC4800_SERVO_TEST",
  "name": "XMC4800 EtherCAT Servo",
  "description": "UNION DRIVE XMC4800 EtherCAT 伺服驱动器功能码测试参数库"
}
```

生成代码提供 `FC_PARAMETER_VERSION_*`、`FC_DATABASE_MODEL_*` 宏，以及运行时只读对象 `g_fcDatabaseInfo`。上位机可用型号代码和参数版本判断参数表是否匹配。

## 5. 16 位属性字

### 5.1 位域布局

```text
15                        10 9       8 7       6 5       3 2       0
┌──────────────────────────┬─────────┬─────────┬─────────┬─────────┐
│ reserved                 │writable │ effect  │ unit    │ point   │
│ 6 bit                    │ 2 bit   │ 2 bit   │ 3 bit   │ 3 bit   │
└──────────────────────────┴─────────┴─────────┴─────────┴─────────┘
```

对应定义：

```c
typedef struct
{
    uint16_t point        : 3; /* Bit[2:0]   */
    uint16_t unit         : 3; /* Bit[5:3]   */
    uint16_t effectTiming : 2; /* Bit[7:6]   */
    uint16_t writable     : 2; /* Bit[9:8]   */
    uint16_t reserved     : 6; /* Bit[15:10] */
} FC_ATTRIBUTE_BITS;

typedef union
{
    uint16_t all;
    FC_ATTRIBUTE_BITS bits;
} FC_ATTRIBUTE;
```

`FC_ATTRIBUTE` 必须为 2 字节，头文件中已有编译期大小检查。

目标工程按 IAR ARM 低位到高位的位域分配方式使用该联合体。通信时发送 `attribute.all`，代码判断时访问 `attribute.bits`。

等效编码关系为：

```text
attribute.all = point
              | (unit         << 3)
              | (effectTiming << 6)
              | (writable     << 8)
              | (reserved     << 10)
```

`reserved` 必须初始化为 0。

### 5.2 生效时序

| 值 | 枚举 | 含义 | 当前实现 |
|---:|---|---|---|
| 0 | `FC_EFFECT_REAL_TIME` | 写入成功后实时生效 | 允许在线写入 |
| 1 | `FC_EFFECT_AFTER_STOP` | 停机后生效 | 运行中拒绝，停机时写入 |
| 2 | `FC_EFFECT_NEXT_POWER_ON` | 再次上电后生效 | 因 EEPROM 未实现，在线写入返回错误 |
| 3 | `FC_EFFECT_RESERVED` | 保留 | 拒绝在线写入 |

当前“停机生效”没有待生效缓存，因此不是“运行时接收、停机后自动应用”，而是“运行时拒绝、停机时重新发送并写入”。

### 5.3 写权限

| 值 | 枚举 | 含义 |
|---:|---|---|
| 0 | `FC_WRITABLE_READ_WRITE` | 任何状态均可读写，但仍受生效时序限制 |
| 1 | `FC_WRITABLE_STOP_ONLY` | 运行中只读，停机时可写 |
| 2 | `FC_WRITABLE_READ_ONLY` | 始终只读 |
| 3 | `FC_WRITABLE_RESERVED` | 保留，按只读处理 |

参数的有符号属性不再重复存入属性字，直接通过 `FC_DATA_TYPE` 判断。

## 6. 参数描述项 `FC_ITEM`

```c
typedef struct
{
    uint16_t group;
    uint16_t grade;
    FC_DATA_TYPE type;
    volatile void *pVar;
    FC_VALUE lower;
    FC_VALUE upper;
    FC_VALUE init;
    FC_ATTRIBUTE attribute;
    uint16_t eepromIndex;
    uint16_t saveEnable;
} FC_ITEM;
```

| 字段 | 说明 |
|---|---|
| `group` | 参数组编号，例如 F0 为 0 |
| `grade` | 组内编号，例如 F0-03 为 3 |
| `type` | 真实变量的数据类型 |
| `pVar` | 指向真实参数变量，可指向任意合法静态存储地址 |
| `lower` | 静态最小值 |
| `upper` | 静态最大值 |
| `init` | 默认值 |
| `attribute` | 16 位属性字 |
| `eepromIndex` | EEPROM 16 位字索引；当前均为 `0xFFFF` |
| `saveEnable` | EEPROM 保存使能；当前均为 0 |

## 7. 当前参数

| 功能码 | ID | 类型 | 真实变量 | 下限 | 上限 | 默认值 | 属性字 | 生效时序 | 写权限 |
|---|---|---|---|---:|---:|---:|---:|---|---|
| F0-00 | `FC_ID_F0_00` | U16 | `fc_motorCtrlMode` | 0 | 2 | 0 | `0x0140` | 停机生效 | 停机可写 |
| F0-01 | `FC_ID_F0_01` | U16 | `fc_presetFrq` | 0 | 60000 | 5000 | `0x000A` | 实时生效 | 可读写 |
| F0-02 | `FC_ID_F0_02` | S32 | `fc_position` | -100000000 | 100000000 | 0 | `0x0000` | 实时生效 | 可读写 |
| F0-03 | `FC_ID_F0_03` | U32 | `fc_encoderResolution` | 1 | `0xFFFFFFFF` | 131072 | `0x0080` | 再上电生效 | 可读写 |
| F0-04 | `FC_ID_F0_04` | F32 | `fc_currentLimit` | 0.0 | 100.0 | 10.0 | `0x0000` | 实时生效 | 可读写 |
| N0-00 | `FC_ID_N0_00` | U16 | `fc_productCode` | 0 | 65535 | `$model.product_code` | `0x0200` | 实时生效 | 只读 |
| N0-01 | `FC_ID_N0_01` | U32 | `fc_parameterVersion` | 0 | `0x00FFFFFF` | `$parameter_version` | `0x0200` | 实时生效 | 只读 |

N0 的协议组号为 255，用于保存上位机校验所需的隐藏身份参数。组号允许稀疏分配，因此 F0 的组号 0 与 N0 的组号 255 可以同时通过 `Fc_FindId()` 直接定位。

`$model.product_code` 和 `$parameter_version` 由生成器从数据库顶部元信息解析，版本值编码为 `major<<16 | minor<<8 | patch`，无需在身份参数中再次手工填写数值。

F0-01 的 `point=2`、`unit=1`，所以属性字为：

```text
2 | (1 << 3) = 0x000A
```

## 8. API 返回码

| 返回值 | 宏 | 含义 |
|---:|---|---|
| 0 | `FC_OK` | 成功 |
| -1 | `FC_ERR_ARGUMENT` | ID、指针或参数无效 |
| -2 | `FC_ERR_RANGE` | 数值越界或浮点值为 NaN |
| -3 | `FC_ERR_TYPE` | 类型无效或不支持 |
| -5 | `FC_ERR_NOT_FOUND` | group/grade 对应参数不存在 |
| -6 | `FC_ERR_READ_ONLY` | 参数只读 |
| -7 | `FC_ERR_STATE` | 当前运行状态不允许写入或生效 |
| -8 | `FC_ERR_EFFECT_TIMING` | 再上电生效或保留时序，当前在线流程不支持 |

## 9. 公共 API

### 9.1 `Fc_GetDatabaseInfo`

```c
const FC_DATABASE_INFO *Fc_GetDatabaseInfo(void);
```

返回参数库版本、参数数量、型号代码、型号名称和说明。返回对象只读且在程序整个生命周期内有效。

### 9.2 `Fc_GetItem`

```c
const FC_ITEM *Fc_GetItem(FC_ID id);
```

根据逻辑 ID 返回描述项。ID 越界或 `pVar == NULL` 时返回 `NULL`。

该接口只返回描述信息，不读取真实参数值。

### 9.3 `Fc_FindId`

```c
int16_t Fc_FindId(uint16_t group, uint16_t grade, FC_ID *id);
```

将 `group + grade` 转换为逻辑 ID。成功返回 `FC_OK` 并写入 `*id`。

示例：

```c
FC_ID id;

if (Fc_FindId(0U, 2U, &id) == FC_OK)
{
    /* id == FC_ID_F0_02 */
}
```

### 9.4 `Fc_Find`

```c
const FC_ITEM *Fc_Find(uint16_t group, uint16_t grade);
```

直接返回 `group + grade` 对应的描述项；不存在时返回 `NULL`。

### 9.5 `Fc_CheckWriteAccess`

```c
int16_t Fc_CheckWriteAccess(FC_ID id, uint8_t isRunning);
```

根据 `attribute.bits.writable` 和 `attribute.bits.effectTiming` 检查当前是否允许在线写入。

```c
uint8_t isRunning;

isRunning = (Motor0_stcRunPar.u8Status == MOTOR_STOP) ? 0U : 1U;
result = Fc_CheckWriteAccess(id, isRunning);
```

注意：该函数只检查访问属性，不检查待写值的上下限。

### 9.6 `Fc_Read`

```c
int16_t Fc_Read(FC_ID id, FC_VALUE *value);
```

根据 `type` 解引用 `pVar`，将真实变量的当前值写入 `FC_VALUE`。

```c
FC_VALUE value;

if (Fc_Read(FC_ID_F0_02, &value) == FC_OK)
{
    int32_t position = value.s32;
}
```

### 9.7 `Fc_Write`

```c
int16_t Fc_Write(FC_ID id, const FC_VALUE *value);
```

根据参数类型检查 `lower/upper`，检查通过后写入 `pVar` 指向的真实变量。

浮点参数额外拒绝 NaN。

```c
FC_VALUE value;
int16_t result;

value.f32 = 12.5f;
result = Fc_Write(FC_ID_F0_04, &value);
```

重要：`Fc_Write()` 本身不检查 `writable` 和 `effectTiming`。外部在线写入流程必须先调用 `Fc_CheckWriteAccess()`。这样保留了初始化、内部维护和恢复默认值时直接写入的能力。

完整在线写入示例：

```c
FC_ID id;
FC_VALUE value;
uint8_t isRunning;

if (Fc_FindId(group, grade, &id) != FC_OK)
{
    return FC_ERR_NOT_FOUND;
}

isRunning = (Motor0_stcRunPar.u8Status == MOTOR_STOP) ? 0U : 1U;
if (Fc_CheckWriteAccess(id, isRunning) != FC_OK)
{
    return FC_ERR_STATE;
}

value.u16 = 100U;
return Fc_Write(id, &value);
```

### 9.8 `Fc_Reset`

```c
int16_t Fc_Reset(FC_ID id);
```

通过 `Fc_Write(id, &item->init)` 将一个参数恢复为默认值，不检查在线写权限属性。

### 9.9 `Fc_ResetAll`

```c
void Fc_ResetAll(void);
```

遍历全部 ID 并恢复默认值。当前实现忽略单项复位返回值。

## 10. CAN 参数协议

### 10.1 通用规则

- CAN ID：当前电机 `MotorID`；
- 多字节整数：大端；
- S16/S32：二进制补码；
- F32：IEEE 754 单精度原始位，大端发送；
- `group` 和 `grade` 当前各占 1 字节；
- 写请求使用控制模式 6（配置模式）；
- 读请求使用控制模式 7（查询模式）。

### 10.2 写参数命令 `0x60`

请求格式：

```text
Byte0    0xC0：不要求应答；0xC1：要求应答
Byte1    0x60
Byte2    group
Byte3    grade
Byte4..  参数值
```

| 参数类型 | DLC | 数据位置 |
|---|---:|---|
| U16/S16 | 6 | Byte4～Byte5 |
| U32/S32/F32 | 8 | Byte4～Byte7 |

要求应答时返回类型 4：

```text
Byte0    0x80～0x9F，低 5 位为当前电机紧凑故障码
Byte1    0x60
Byte2    0x01 写入成功；0x00 写入失败
DLC      3
```

当前 CAN 应答只返回成功/失败，不区分越界、只读、运行状态和生效时序错误。详细原因只存在于内部 API 返回码中。

示例——停机状态写 F0-00 为 2：

```text
发送：C1 60 00 00 00 02
成功：8x 60 01
失败：8x 60 00
```

示例——写 F0-02 为 -100000：

```text
-100000 = 0xFFFE7960
发送：C1 60 00 02 FF FE 79 60
```

示例——写 F0-04 为 10.5f：

```text
10.5f = 0x41280000
发送：C1 60 00 04 41 28 00 00
```

F0-03 为“再次上电生效”，当前没有 EEPROM 暂存，所以在线写请求返回失败。

### 10.3 读参数值命令 `0x60`

请求：

```text
Byte0    0xE0
Byte1    0x60
Byte2    group
Byte3    grade
DLC      4
```

U16/S16 应答：

```text
Byte0    0xA0～0xBF，低 5 位为当前电机紧凑故障码
Byte1    0x60
Byte2    group
Byte3    grade
Byte4～5 参数值
DLC      6
```

U32/S32/F32 应答：

```text
Byte0    0xA0～0xBF
Byte1    0x60
Byte2    group
Byte3    grade
Byte4～7 参数值
DLC      8
```

示例——读取 F0-00：

```text
发送：E0 60 00 00
若值为2，返回：Ax 60 00 00 00 02
```

### 10.4 读属性字命令 `0x61`

请求：

```text
Byte0    0xE0
Byte1    0x61
Byte2    group
Byte3    grade
DLC      4
```

应答：

```text
Byte0    0xA0～0xBF
Byte1    0x61
Byte2    group
Byte3    grade
Byte4    attribute.all 高字节
Byte5    attribute.all 低字节
DLC      6
```

示例：

```text
读取 F0-00：E0 61 00 00 → Ax 61 00 00 01 40
读取 F0-03：E0 61 00 03 → Ax 61 00 03 00 80
```

对于不存在的 group/grade，当前查询流程不构造应答。

## 11. CAN 写入调用链

```text
RV_CAN_Slave_Process()
        │
        ▼
RV_ProcessResponseMode()
        │ 控制模式 6
        ▼
RV_ProcessConfig()
        │ 命令 0x60
        ▼
RV_FuncCodeWrite()
        ├── Fc_FindId(group, grade)
        ├── Fc_GetItem(id)
        ├── Fc_CheckWriteAccess(id, isRunning)
        ├── 按 type 解析大端 CAN 数据
        └── Fc_Write(id, &value)
                ├── 范围检查
                └── 写入 pVar 指向的真实变量
```

## 12. 增加新参数

参数定义现在以 JSON 为准。增加新参数时完成以下步骤：

1. 在 `func_code_database.json` 的对应组末尾增加参数；
2. 保证同一组内的 `grade` 从 0 连续排列；不同组号允许不连续；
3. 选择 `generated` 自动定义变量，或用 `external` 映射其他模块的已有变量；
4. 确保 `type` 与真实 C 变量类型一致，并填写上下限、默认值和属性；
5. 按兼容性影响更新 `database.parameter_version`；
6. 运行生成命令，再进行 CAN 合法值、越界值、运行状态和属性字测试。

```powershell
py -3 TOOLS\FuncCodeGenerator\generate_func_code.py
py -3 TOOLS\FuncCodeGenerator\generate_func_code.py --check
```

生成器会检查字段类型、数值范围、默认值、组号唯一性、组内 grade 连续性、C 标识符重复及 EEPROM 地址冲突，并自动更新 `FC_ID`、组索引和 `g_fcTable`。

## 13. EEPROM 扩展原则

真实参数 RAM 不连续不会影响 EEPROM。EEPROM 应逐项序列化，不应复制 `g_fcTable` 或保存 `pVar`。

推荐流程：

```text
保存：FC_ID → Fc_Read() → 按 type 序列化 → eepromIndex
加载：eepromIndex → 按 type 反序列化 → 范围检查 → Fc_Write()
```

正式实现还应增加：

- magic；
- 数据库版本；
- CRC；
- EEPROM 地址冲突检查；
- Flash 写次数控制和批量提交；
- 掉电中断保护；
- `FC_EFFECT_NEXT_POWER_ON` 参数的暂存与启动加载。

## 14. 当前限制

1. EEPROM 尚未启用，所有 `saveEnable` 为 0；
2. “停机生效”没有待生效队列，运行中写入直接失败；
3. “再次上电生效”没有 EEPROM 暂存，在线写入直接失败；
4. CAN 写应答只有成功/失败，没有详细错误码；
5. 非法功能码读取目前没有错误应答；
6. `unit` 只有 3 位编码字段，具体单位编码表尚未定义；
7. 位域原始布局以当前 IAR ARM 工具链为目标，移植到其他编译器时必须重新验证 `attribute.all`；
8. 当前参数仍为功能验证数据，正式接入算法前需要替换变量和范围定义。

## 15. 测试建议

每个参数至少覆盖：

- group/grade 查找；
- 合法最小值、合法最大值和默认值；
- 小于下限和大于上限；
- U16/S16/U32/S32/F32 的 CAN 大端编解码；
- 停机与运行状态下的写权限；
- 实时、停机、再次上电三种生效时序；
- 参数值查询；
- `attribute.all` 查询；
- 浮点 NaN 拒绝；
- 恢复默认值。

当前主机侧协议测试已覆盖 CAN 写入、CAN 读取、属性读取、运行状态拒绝、再次上电时序拒绝以及 16/32 位整数和浮点编解码。
