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

- `code`：程序和上位机使用的稳定型号代码。
- `name`：便于显示的型号名称。
- `description`：型号或参数库适用范围说明。

生成代码通过 `FC_PARAMETER_VERSION_*`、`FC_DATABASE_MODEL_*` 宏和
`Fc_GetDatabaseInfo()` 提供这些信息。

## 参数字段

每个参数主要包含：

- `grade`：组内编号，从 0 连续排列。
- `type`：`U16`、`S16`、`U32`、`S32` 或 `F32`。
- `variable.name`：真实 C 参数变量名。
- `variable.storage`：`generated` 由生成文件定义；`external` 只生成 `extern` 声明，由其他模块定义。
- `variable.volatile`：是否生成 `volatile` 限定。
- `limits`：下限、上限和默认值。
- `attribute.point`：小数点位数，范围 0～7。
- `attribute.unit`：单位编码，范围 0～7。
- `attribute.effect_timing`：`real_time`、`after_stop` 或 `next_power_on`。
- `attribute.writable`：`read_write`、`stop_only` 或 `read_only`。
- `eeprom`：预留的持久化映射；当前 5 个测试参数均关闭保存。

JSON 的结构约束另见 `func_code_database.schema.json`。支持 JSON Schema 的编辑器可据此提示字段并检查格式。

## 增加参数

1. 在对应组的 `parameters` 末尾增加对象。
2. 保持 `grade` 从 0 连续排列。
3. 按版本规则更新 `database.parameter_version`。
4. 运行生成命令。
5. 运行 `--check` 和工程编译。

功能码业务 API 仍维护在 `f_funcCode.h/.c`，不会被生成器覆盖。
