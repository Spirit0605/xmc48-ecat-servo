# FuncCode 参数代码生成工具

本工具把 `func_code_database.json` 作为功能码参数数据库的数据源（固件版本以
`SSC/Src/ecat_def.h` 的三个数字宏为准），自动生成：

- `User/h02_app/f_funcCode_generated.h`
- `User/s02_app/f_funcCode_generated.c`

生成文件包含参数版本、适用型号、功能码 ID、参数变量、参数描述表和组索引。生成文件请勿手工修改。

## 使用方法

在工程根目录执行：

```powershell
# 验证 JSON 及固件版本一致性，不修改文件
py -3 TOOLS\FuncCodeGenerator\generate_func_code.py --validate-only

# 从 ecat_def.h 同步 JSON 固件版本，并生成或更新 C 文件
py -3 TOOLS\FuncCodeGenerator\generate_func_code.py

# 检查版本同步及生成文件，适合构建或 CI 使用（不修改文件）
py -3 TOOLS\FuncCodeGenerator\generate_func_code.py --check
```

工具仅使用 Python 标准库，不需要安装第三方包。

版本同步回归测试：`py -3 TOOLS\FuncCodeGenerator\test_firmware_version.py`。
测试使用临时副本；若安装了 Clang，还会校验版本字符串、长度及 CAN 数值宏的 C 编译结果。

## 数据库信息

`database.parameter_version` 是参数库版本号：

- `major`：不兼容的参数布局或协议变化。
- `minor`：向后兼容地增加参数或能力。
- `patch`：说明、默认值或兼容性修正。

`database.model` 用于说明参数库适用型号：

- `product_code`：设备产品数字编码，可通过生成的数据库信息读取。
- `serial_number`：设备数值序列号，当前测试阶段可填写 0。
- `code`：程序和上位机使用的稳定型号代码。
- `name`：便于显示的型号名称。
- `description`：型号或参数库适用范围说明。

固件版本只需修改 `SSC/Src/ecat_def.h` 中的三个宏：

```c
#define DEVICE_SW_VERSION_FOR_CAN_major 0
#define DEVICE_SW_VERSION_FOR_CAN_minor 0
#define DEVICE_SW_VERSION_FOR_CAN_patch 3
```

每段使用 `0..255` 十进制整数，不带前导零、括号或 `U/UL` 后缀。
EtherCAT `0x100A` 的版本字符串和长度、`0x2000:06` 的固件版本字符串、
CAN `A1-02` 的变量初值和参数默认值都引用这三个宏，不需分别修改。
随后运行生成器，再重新编译固件；生成器同步 JSON 的版本对象，保留其余内容。
`--check` 和 `--validate-only` 发现 JSON 与头文件不同会报错，不会写文件。
参数库版本、EtherCAT Identity 修订号和日期型固件版本保持独立。

`database.firmware_version` 按 `major.minor.patch` 保存同步后的固件版本，
U32 编码依次占用 Bit[31:24]、Bit[23:16]、Bit[15:8]，Bit[7:0] 保留为 0。
例如 `0.0.3` 编码为 `0x00000300`；保留原 CAN 字节布局，不再配置 `build` 字段。
`database.firmware_build.date/time` 分别使用 `YYYYMMDD` 和 `HHMMSS` 数值格式；
它们是 CAN 扫描用编码，不替代 ECAT `2000-0Ah/0Bh` 中的 `__DATE__/__TIME__`
字符串。

生成代码通过 `FC_PARAMETER_VERSION_*`、`FC_DATABASE_MODEL_*` 宏和
`Fc_GetDatabaseInfo()` 提供这些信息。

## 参数字段

每个参数主要包含：

- `grade`：组内编号，从 0 连续排列。
- `group.number`：0～255 的协议组号；不同组不要求连续，例如可同时使用 0 和 255。
- `hidden`：可选的隐藏参数标记，供上位机或后续导出工具过滤，不影响固件通过 CAN 访问。
- `scan_feedback`：可选布尔值；为 `true` 时声明该参数属于上位机扫描反馈数据集，并进入生成的 `g_fcScanFeedbackIds[]`。扫描帧打包仍由 CAN 协议层实现。
- `ecat_od`：EtherCAT 对象字典索引和子索引，格式为 `2001-00h`；无对应对象时填 `null`。它用于生成注释，实际变量绑定由 `variable` 字段决定。
- `ecat_type`：OD 原生类型；无 OD 时填 `null`。它与功能码的 `type` 独立；真实变量为 8 位时可直接使用 `U8/S8`。
- `type`：`U8`、`S8`、`U16`、`S16`、`U32`、`S32` 或 `F32`。
  生成器同时在 `FC_ITEM.dataLength` 中写入对应的字节数：8位类型为1、16位类型为2、32位及F32为4。
- `variable.name`：参数的稳定逻辑名称；`generated` 时也是生成的 C 变量名。
- `variable.storage`：`generated` 表示由生成文件声明和定义变量；`external` 表示直接复用工程中的已有变量，不再重复定义。
- `variable.expression`：仅 `external` 使用，填写地址表达式，例如 `&g_rv_motor.motor_id` 或 `&LocalAxes[0].Objects.objStatusWord`。
- `variable.include`：`external` 可选字段，填写地址表达式所需的头文件，例如 `cia402appl.h`；生成源文件会自动包含并去重。
- `variable.volatile`：`generated` 变量是否生成 `volatile` 限定；外部变量的限定由其原始声明决定。
- `limits`：下限、上限和默认值。
- `limits.default`：通常填写数值；也可引用 `$model.product_code`、`$model.serial_number`、`$firmware_version`、`$firmware_build.date`、`$firmware_build.time` 或 `$parameter_version`，避免重复维护。
- `attribute.point`：小数点位数，范围 0～7。
- `attribute.unit`：单位编码，范围 0～7。
- `attribute.effect_timing`：`real_time`、`after_stop` 或 `next_power_on`。
- `attribute.writable`：`read_write`、`stop_only` 或 `read_only`。
- `eeprom.save`：设为 `true` 时启用持久化映射。若 `index` 为 `null`，生成器会从
  E_EEPROM_XMC4 参数分区 `0x0910` 开始，按参数数据宽度和自然对齐自动分配字节偏移。
- `eeprom.index`：可选的显式 E_EEPROM_XMC4 字节偏移，可直接作为
  `E_EEPROM_XMC4_WriteArray()` 的 `offset_address`；自动分配时保持 `null` 即可。
  参数只能使用 `0x0910~0x0EFF`，生成器会检查对齐、越界和地址重叠。

JSON 的结构约束另见 `func_code_database.schema.json`。支持 JSON Schema 的编辑器可据此提示字段并检查格式。

## 增加参数

1. 在对应组的 `parameters` 末尾增加对象。
2. 保持同一组内的 `grade` 从 0 连续排列；不同组的 `number` 可以不连续。
3. 按版本规则更新 `database.parameter_version`。
4. 运行生成命令。
5. 运行 `--check` 和工程编译。

功能码业务 API 仍维护在 `f_funcCode.h/.c`，不会被生成器覆盖。

外部变量必须与功能码 `type` 的符号和宽度一致；`UINT8/INT8` OD 可分别使用
`U8/S8` 直接绑定真实变量。8 位值仍通过通信帧的 32 位 `Raw_Data` 字段传输。
为保持现有线协议兼容，`U8/S8` 的数据类型编码追加为 6/7，原有
`U16/S16/U32/S32/F32` 编码 1～5 不变。
