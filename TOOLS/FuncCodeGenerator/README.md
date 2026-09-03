# FuncCode 参数代码生成工具

本工具把 `func_code_database.json` 作为功能码参数数据库的唯一数据源，自动生成：

- `User/h02_app/f_funcCode_generated.h`
- `User/s02_app/f_funcCode_generated.c`

生成文件包含参数版本、适用型号、功能码 ID、参数变量、参数描述表和组索引。生成文件请勿手工修改。

## 使用方法

在工程根目录执行：

```powershell
# 验证 JSON，不修改文件
py -3 TOOLS\FuncCodeGenerator\generate_func_code.py --validate-only

# 生成或更新 C 文件
py -3 TOOLS\FuncCodeGenerator\generate_func_code.py

# 检查生成文件是否与 JSON 一致，适合构建或 CI 使用
py -3 TOOLS\FuncCodeGenerator\generate_func_code.py --check
```

工具仅使用 Python 标准库，不需要安装第三方包。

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

`database.firmware_version` 按 `major.minor.patch.build` 保存固件版本，生成的
U32 编码依次占用 Bit[31:24]、Bit[23:16]、Bit[15:8] 和 Bit[7:0]。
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
- `ecat_od`：EtherCAT 对象字典索引和子索引，格式为 `2001-00h`；无对应对象时填 `null`。当前仅生成代码注释，不建立 OD 变量绑定。
- `ecat_type`：OD 原生类型；无 OD 时填 `null`。它与 CAN 功能码的 `type` 独立，因此 S8/U8 OD 可暂时通过 S16/U16 承载。
- `type`：`U16`、`S16`、`U32`、`S32` 或 `F32`。
- `variable.name`：真实 C 参数变量名。
- `variable.storage`：`generated` 由生成文件定义；`external` 只生成 `extern` 声明，由其他模块定义。
- `variable.volatile`：是否生成 `volatile` 限定。
- `limits`：下限、上限和默认值。
- `limits.default`：通常填写数值；也可引用 `$model.product_code`、`$model.serial_number`、`$firmware_version`、`$firmware_build.date`、`$firmware_build.time` 或 `$parameter_version`，避免重复维护。
- `attribute.point`：小数点位数，范围 0～7。
- `attribute.unit`：单位编码，范围 0～7。
- `attribute.effect_timing`：`real_time`、`after_stop` 或 `next_power_on`。
- `attribute.writable`：`read_write`、`stop_only` 或 `read_only`。
- `eeprom`：预留的持久化映射；当前参数均关闭保存。

JSON 的结构约束另见 `func_code_database.schema.json`。支持 JSON Schema 的编辑器可据此提示字段并检查格式。

## 增加参数

1. 在对应组的 `parameters` 末尾增加对象。
2. 保持同一组内的 `grade` 从 0 连续排列；不同组的 `number` 可以不连续。
3. 按版本规则更新 `database.parameter_version`。
4. 运行生成命令。
5. 运行 `--check` 和工程编译。

功能码业务 API 仍维护在 `f_funcCode.h/.c`，不会被生成器覆盖。
