#!/usr/bin/env python3
"""从 JSON 参数数据库生成 FuncCode C 配置代码。"""

from __future__ import annotations

import argparse
import json
import math
import re
import struct
import sys
from pathlib import Path
from typing import Any


TYPE_INFO = {
    "U8": {"c_type": "uint8_t", "fc_type": "FC_TYPE_U8", "value_macro": "FC_U8", "min": 0, "max": 0xFF, "size": 1},
    "S8": {"c_type": "int8_t", "fc_type": "FC_TYPE_S8", "value_macro": "FC_S8", "min": -0x80, "max": 0x7F, "size": 1},
    "U16": {"c_type": "uint16_t", "fc_type": "FC_TYPE_U16", "value_macro": "FC_U16", "min": 0, "max": 0xFFFF, "size": 2},
    "S16": {"c_type": "int16_t", "fc_type": "FC_TYPE_S16", "value_macro": "FC_S16", "min": -0x8000, "max": 0x7FFF, "size": 2},
    "U32": {"c_type": "uint32_t", "fc_type": "FC_TYPE_U32", "value_macro": "FC_U32", "min": 0, "max": 0xFFFFFFFF, "size": 4},
    "S32": {"c_type": "int32_t", "fc_type": "FC_TYPE_S32", "value_macro": "FC_S32", "min": -0x80000000, "max": 0x7FFFFFFF, "size": 4},
    "F32": {"c_type": "float32_t", "fc_type": "FC_TYPE_F32", "value_macro": "FC_F32", "min": None, "max": None, "size": 4},
}

EFFECT_ENUM = {
    "real_time": "FC_EFFECT_REAL_TIME",
    "after_stop": "FC_EFFECT_AFTER_STOP",
    "next_power_on": "FC_EFFECT_NEXT_POWER_ON",
    "reserved": "FC_EFFECT_RESERVED",
}

WRITABLE_ENUM = {
    "read_write": "FC_WRITABLE_READ_WRITE",
    "stop_only": "FC_WRITABLE_STOP_ONLY",
    "read_only": "FC_WRITABLE_READ_ONLY",
    "reserved": "FC_WRITABLE_RESERVED",
}

IDENTIFIER_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
GROUP_SYMBOL_RE = re.compile(r"^[A-Z][A-Z0-9_]*$")
ECAT_OD_RE = re.compile(r"^(?P<index>[0-9A-Fa-f]{4})-(?P<subindex>[0-9A-Fa-f]{2})[hH]$")
ECAT_TYPES = {"U8", "S8", "U16", "S16", "U32", "S32", "F32", "STRING"}

# E_EEPROM_XMC4 的 offset_address 使用字节偏移。0x000~0x7FF 由 EtherCAT
# SII 使用，0x800~0x8FF 保留给电机/传感器校准，0x900~0x90F 保留给
# 后续参数区头部；可持久化功能码从 0x910 开始自动排布。
FC_EEPROM_PARAMETER_START = 0x0910
FC_EEPROM_PARAMETER_END = 0x0F00  # 尾后地址，实际可用到 0x0EFF。


class ConfigError(ValueError):
    """参数数据库内容无效。"""


def fail(path: str, message: str) -> None:
    raise ConfigError(f"{path}: {message}")


def require_dict(value: Any, path: str) -> dict[str, Any]:
    if not isinstance(value, dict):
        fail(path, "必须是 JSON object")
    return value


def require_list(value: Any, path: str) -> list[Any]:
    if not isinstance(value, list):
        fail(path, "必须是 JSON array")
    return value


def require_string(value: Any, path: str) -> str:
    if not isinstance(value, str) or not value:
        fail(path, "必须是非空字符串")
    return value


def require_int(value: Any, path: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        fail(path, "必须是整数")
    if value < minimum or value > maximum:
        fail(path, f"必须位于 {minimum}..{maximum}")
    return value


def align_up(value: int, alignment: int) -> int:
    """按2的幂字节边界向上对齐。"""
    return (value + alignment - 1) & ~(alignment - 1)


def load_database(path: Path) -> dict[str, Any]:
    def reject_constant(value: str) -> None:
        raise ConfigError(f"JSON 不允许非有限数值 {value}")

    try:
        with path.open("r", encoding="utf-8") as stream:
            data = json.load(stream, parse_constant=reject_constant)
    except (OSError, json.JSONDecodeError) as exc:
        raise ConfigError(f"无法读取 {path}: {exc}") from exc
    return require_dict(data, "root")


def load_firmware_version(header_path: Path) -> dict[str, int]:
    """读取 ecat_def.h 的三个十进制版本宏；不执行任意 C 表达式。"""
    try:
        text = header_path.read_text(encoding="utf-8")
    except OSError as exc:
        raise ConfigError(f"无法读取版本来源 {header_path}: {exc}") from exc
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.DOTALL)
    version: dict[str, int] = {}
    for part in ("major", "minor", "patch"):
        name = f"DEVICE_SW_VERSION_FOR_CAN_{part}"
        definitions = re.findall(
            rf"^[ \t]*#[ \t]*define[ \t]+{name}\b([^\n]*)", text, re.MULTILINE)
        if len(definitions) != 1:
            fail(str(header_path), f"{name} 必须且只能定义一次")
        value = definitions[0].strip()
        if not re.fullmatch(r"0|[1-9][0-9]*", value):
            fail(name, "必须直接填写十进制整数，不带前导零、括号或 U/UL 后缀")
        version[part] = require_int(int(value), name, 0, 255)
    return version


def synchronize_firmware_version(input_path: Path,
                                 version: dict[str, int]) -> bool:
    """只替换 JSON 的版本对象，保留其他内容及原换行格式。"""
    try:
        original = input_path.read_bytes().decode("utf-8")
        replacement = '"firmware_version": { ' + ", ".join(
            f'"{part}": {version[part]}' for part in ("major", "minor", "patch")) + " }"
        updated, count = re.subn(
            r'"firmware_version"\s*:\s*\{[^{}]*\}', replacement, original)
        if count != 1:
            fail(str(input_path), "firmware_version 对象必须且只能出现一次")
        if updated == original:
            return False
        input_path.write_bytes(updated.encode("utf-8"))
        return True
    except (OSError, UnicodeError) as exc:
        raise ConfigError(f"无法同步 {input_path}: {exc}") from exc


def validate_value(value: Any, type_name: str, path: str) -> int | float:
    info = TYPE_INFO[type_name]
    if type_name != "F32":
        if isinstance(value, bool) or not isinstance(value, int):
            fail(path, f"{type_name} 必须使用整数")
        if value < info["min"] or value > info["max"]:
            fail(path, f"超出 {type_name} 范围")
        return value

    if isinstance(value, bool) or not isinstance(value, (int, float)):
        fail(path, "F32 必须使用数值")
    number = float(value)
    if not math.isfinite(number):
        fail(path, "F32 必须是有限数值")
    try:
        struct.pack("<f", number)
    except OverflowError as exc:
        fail(path, f"超出 F32 范围: {exc}")
    return number


def resolve_default_value(value: Any,
                          database: dict[str, Any],
                          path: str) -> Any:
    """解析参数默认值对数据库身份字段的引用。"""
    if not isinstance(value, str):
        return value

    if value == "$model.product_code":
        return database["model"]["product_code"]

    if value == "$model.serial_number":
        return database["model"]["serial_number"]

    if value == "$firmware_version":
        version = database["firmware_version"]
        for part in ("major", "minor", "patch"):
            if version[part] > 0xFF:
                fail(path, f"引用 $firmware_version 时 {part} 必须位于 0..255")
        return ((version["major"] << 24) |
                (version["minor"] << 16) |
                (version["patch"] << 8))

    if value == "$firmware_build.date":
        return database["firmware_build"]["date"]

    if value == "$firmware_build.time":
        return database["firmware_build"]["time"]

    if value == "$parameter_version":
        version = database["parameter_version"]
        for part in ("major", "minor", "patch"):
            if version[part] > 0xFF:
                fail(path, f"引用 $parameter_version 时 {part} 必须位于 0..255")
        return ((version["major"] << 16) |
                (version["minor"] << 8) |
                version["patch"])

    fail(path, f"未知默认值引用 {value}")


def validate_database(root: dict[str, Any]) -> dict[str, Any]:
    database = require_dict(root.get("database"), "database")
    if database.get("schema_version") != 1:
        fail("database.schema_version", "当前生成器只支持版本 1")

    version = require_dict(database.get("parameter_version"), "database.parameter_version")
    for part in ("major", "minor", "patch"):
        require_int(version.get(part), f"database.parameter_version.{part}", 0, 0xFFFF)

    firmware_version = require_dict(
        database.get("firmware_version"), "database.firmware_version")
    for part in ("major", "minor", "patch"):
        require_int(firmware_version.get(part),
                    f"database.firmware_version.{part}", 0, 0xFF)

    firmware_build = require_dict(
        database.get("firmware_build"), "database.firmware_build")
    require_int(firmware_build.get("date"),
                "database.firmware_build.date", 0, 99991231)
    require_int(firmware_build.get("time"),
                "database.firmware_build.time", 0, 235959)

    model = require_dict(database.get("model"), "database.model")
    require_int(model.get("product_code"), "database.model.product_code", 0, 0xFFFF)
    require_int(model.get("serial_number"), "database.model.serial_number", 0, 0xFFFFFFFF)
    for field in ("code", "name", "description"):
        require_string(model.get(field), f"database.model.{field}")
    require_string(database.get("description"), "database.description")

    groups = require_list(root.get("groups"), "groups")
    if not groups:
        fail("groups", "至少需要一个参数组")

    normalized_groups: list[dict[str, Any]] = []
    variable_names: set[str] = set()
    id_names: set[str] = set()
    group_numbers: set[int] = set()
    group_symbols: set[str] = set()
    ecat_od_names: set[str] = set()
    eeprom_ranges: list[tuple[int, int, str]] = []
    next_eeprom_offset = FC_EEPROM_PARAMETER_START

    for group_index, raw_group in enumerate(groups):
        group = require_dict(raw_group, f"groups[{group_index}]")
        symbol = require_string(group.get("symbol"), f"groups[{group_index}].symbol")
        if not GROUP_SYMBOL_RE.fullmatch(symbol):
            fail(f"groups[{group_index}].symbol", "必须是大写 C 标识符")
        number = require_int(group.get("number"), f"groups[{group_index}].number", 0, 0xFF)
        if symbol in group_symbols:
            fail(f"groups[{group_index}].symbol", "参数组符号重复")
        if number in group_numbers:
            fail(f"groups[{group_index}].number", "参数组编号重复")
        group_symbols.add(symbol)
        group_numbers.add(number)
        require_string(group.get("name"), f"groups[{group_index}].name")
        if not isinstance(group.get("description"), str):
            fail(f"groups[{group_index}].description", "必须是字符串")

        parameters = require_list(group.get("parameters"), f"groups[{group_index}].parameters")
        if not parameters:
            fail(f"groups[{group_index}].parameters", "参数组不能为空")

        normalized_parameters: list[dict[str, Any]] = []
        for parameter_index, raw_parameter in enumerate(parameters):
            base_path = f"groups[{group_index}].parameters[{parameter_index}]"
            parameter = require_dict(raw_parameter, base_path)
            grade = require_int(parameter.get("grade"), f"{base_path}.grade", 0, 0xFF)
            name = require_string(parameter.get("name"), f"{base_path}.name")
            if not isinstance(parameter.get("description"), str):
                fail(f"{base_path}.description", "必须是字符串")
            if ("hidden" in parameter) and not isinstance(parameter["hidden"], bool):
                fail(f"{base_path}.hidden", "必须是 boolean")
            if ("scan_feedback" in parameter) and not isinstance(parameter["scan_feedback"], bool):
                fail(f"{base_path}.scan_feedback", "必须是 boolean")
            if ("live_watch" in parameter) and not isinstance(parameter["live_watch"], bool):
                fail(f"{base_path}.live_watch", "必须是 boolean")

            ecat_od = parameter.get("ecat_od")
            ecat_type = parameter.get("ecat_type")
            if ecat_od is None:
                if ecat_type is not None:
                    fail(f"{base_path}.ecat_type", "ECAT OD 未映射时必须为 null")
                normalized_ecat_od = None
            else:
                ecat_od = require_string(ecat_od, f"{base_path}.ecat_od")
                ecat_od_match = ECAT_OD_RE.fullmatch(ecat_od)
                if ecat_od_match is None:
                    fail(f"{base_path}.ecat_od", "格式必须为四位索引-两位子索引h，例如 2001-00h")
                normalized_ecat_od = (
                    f"{ecat_od_match.group('index').upper()}-"
                    f"{ecat_od_match.group('subindex').upper()}h")
                if normalized_ecat_od in ecat_od_names:
                    fail(f"{base_path}.ecat_od", "ECAT OD 索引与子索引重复")
                ecat_od_names.add(normalized_ecat_od)
                ecat_type = require_string(ecat_type, f"{base_path}.ecat_type")
                if ecat_type not in ECAT_TYPES:
                    fail(f"{base_path}.ecat_type", f"未知 ECAT OD 类型 {ecat_type}")

            type_name = require_string(parameter.get("type"), f"{base_path}.type")
            if type_name not in TYPE_INFO:
                fail(f"{base_path}.type", f"不支持的数据类型 {type_name}")

            variable = require_dict(parameter.get("variable"), f"{base_path}.variable")
            variable_name = require_string(variable.get("name"), f"{base_path}.variable.name")
            if not IDENTIFIER_RE.fullmatch(variable_name):
                fail(f"{base_path}.variable.name", "必须是合法 C 标识符")
            if variable_name in variable_names:
                fail(f"{base_path}.variable.name", "变量名重复")
            variable_names.add(variable_name)
            if variable.get("storage") not in ("generated", "external"):
                fail(f"{base_path}.variable.storage", "必须是 generated 或 external")
            if not isinstance(variable.get("volatile"), bool):
                fail(f"{base_path}.variable.volatile", "必须是 boolean")
            storage = variable["storage"]
            if storage == "external":
                variable_expression = require_string(
                    variable.get("expression"), f"{base_path}.variable.expression")
                variable_include = variable.get("include")
                if variable_include is not None:
                    variable_include = require_string(
                        variable_include, f"{base_path}.variable.include")
            else:
                if "expression" in variable or "include" in variable:
                    fail(f"{base_path}.variable", "generated 变量不能提供 expression/include")
                variable_expression = None
                variable_include = None

            limits = require_dict(parameter.get("limits"), f"{base_path}.limits")
            lower = validate_value(limits.get("lower"), type_name, f"{base_path}.limits.lower")
            upper = validate_value(limits.get("upper"), type_name, f"{base_path}.limits.upper")
            default_path = f"{base_path}.limits.default"
            default_source = resolve_default_value(
                limits.get("default"), database, default_path)
            default = validate_value(default_source, type_name, default_path)
            if lower > upper:
                fail(f"{base_path}.limits", "lower 不能大于 upper")
            if default < lower or default > upper:
                fail(f"{base_path}.limits.default", "默认值不在上下限范围内")
            attribute = require_dict(parameter.get("attribute"), f"{base_path}.attribute")
            require_int(attribute.get("point"), f"{base_path}.attribute.point", 0, 7)
            require_int(attribute.get("unit"), f"{base_path}.attribute.unit", 0, 7)
            if attribute.get("effect_timing") not in EFFECT_ENUM:
                fail(f"{base_path}.attribute.effect_timing", "未知生效时序")
            if attribute.get("writable") not in WRITABLE_ENUM:
                fail(f"{base_path}.attribute.writable", "未知写权限")

            eeprom = require_dict(parameter.get("eeprom"), f"{base_path}.eeprom")
            if not isinstance(eeprom.get("save"), bool):
                fail(f"{base_path}.eeprom.save", "必须是 boolean")
            eeprom_index = eeprom.get("index")
            if eeprom_index is not None:
                require_int(eeprom_index, f"{base_path}.eeprom.index", 0, 0xFFFF)

            id_name = f"FC_ID_{symbol}_{grade:02X}"
            if id_name in id_names:
                fail(base_path, f"功能码 ID 重复: {id_name}")
            id_names.add(id_name)
            code = f"{symbol}-{grade:02X}"

            if eeprom["save"]:
                size = int(TYPE_INFO[type_name]["size"])
                alignment = min(size, 4)
                if eeprom_index is None:
                    start = align_up(next_eeprom_offset, alignment)
                    while True:
                        overlap = next((used_end for used_start, used_end, _used_code
                                        in eeprom_ranges
                                        if start < used_end and start + size > used_start), None)
                        if overlap is None:
                            break
                        start = align_up(overlap, alignment)
                    eeprom_index = start
                else:
                    start = int(eeprom_index)
                    if start % alignment != 0:
                        fail(f"{base_path}.eeprom.index",
                             f"{type_name} EEPROM 字节偏移必须按 {alignment} 字节对齐")
                end = start + size
                if start < FC_EEPROM_PARAMETER_START or end > FC_EEPROM_PARAMETER_END:
                    fail(f"{base_path}.eeprom.index",
                         f"EEPROM 字节范围 0x{start:04X}..0x{end - 1:04X} "
                         f"超出参数分区 0x{FC_EEPROM_PARAMETER_START:04X}.."
                         f"0x{FC_EEPROM_PARAMETER_END - 1:04X}")
                for used_start, used_end, used_code in eeprom_ranges:
                    if start < used_end and end > used_start:
                        fail(f"{base_path}.eeprom.index", f"与 {used_code} 的 EEPROM 空间重叠")
                eeprom_ranges.append((start, end, code))
                next_eeprom_offset = max(next_eeprom_offset, end)

            normalized = dict(parameter)
            normalized_eeprom = dict(eeprom)
            normalized_eeprom["index"] = eeprom_index
            normalized["eeprom"] = normalized_eeprom
            normalized["_id_name"] = id_name
            normalized["_code"] = code
            normalized["_ecat_od"] = normalized_ecat_od
            normalized["_ecat_type"] = ecat_type
            normalized["_type_info"] = TYPE_INFO[type_name]
            normalized["_variable_expression"] = variable_expression
            normalized["_variable_include"] = variable_include
            normalized["_values"] = {"lower": lower, "upper": upper, "default": default}
            normalized_parameters.append(normalized)

        normalized_parameters.sort(key=lambda item: item["grade"])
        actual_grades = [item["grade"] for item in normalized_parameters]
        expected_grades = list(range(len(normalized_parameters)))
        if actual_grades != expected_grades:
            fail(f"groups[{group_index}].parameters", f"grade 必须从 0 连续排列，当前为 {actual_grades}")

        normalized_group = dict(group)
        normalized_group["parameters"] = normalized_parameters
        normalized_groups.append(normalized_group)

    normalized_groups.sort(key=lambda item: item["number"])

    result = dict(root)
    result["groups"] = normalized_groups
    return result


def c_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=False)


def doxygen_text(value: str) -> str:
    return value.replace("*/", "* /").replace("\r", " ").replace("\n", " ")


def parameter_doxygen(parameter: dict[str, Any]) -> str:
    """生成包含功能码和 EtherCAT OD 的单行 Doxygen 文本。"""
    if parameter["_ecat_od"] is None:
        ecat_text = "ECAT OD 未映射"
    else:
        ecat_text = (f"ECAT OD {parameter['_ecat_od']} "
                     f"({parameter['_ecat_type']})")
    scan_text = "；上位机扫描反馈" if parameter.get("scan_feedback", False) else ""
    live_watch_text = "；上位机 Live Watch" if parameter.get("live_watch", False) else ""
    return (f"{parameter['_code']}：{doxygen_text(parameter['name'])}；"
            f"{ecat_text}{scan_text}{live_watch_text}。")


def c_literal(type_name: str, value: int | float) -> str:
    if type_name == "U8":
        return f"{int(value)}U"
    if type_name == "S8":
        return str(int(value))
    if type_name == "U16":
        return f"{int(value)}U"
    if type_name == "S16":
        return str(int(value))
    if type_name == "U32":
        return f"{int(value)}UL"
    if type_name == "S32":
        integer = int(value)
        if integer == -0x80000000:
            return "(-2147483647L - 1L)"
        return f"{integer}L"
    number = float(value)
    text = format(number, ".9g")
    if "e" not in text.lower() and "." not in text:
        text += ".0"
    return f"{text}f"


def default_literal(parameter: dict[str, Any]) -> str:
    if parameter["limits"]["default"] == "$firmware_version":
        return "FC_FIRMWARE_VERSION_VALUE"
    return c_literal(parameter["type"], parameter["_values"]["default"])


def value_initializer(parameter: dict[str, Any], field: str) -> str:
    type_name = parameter["type"]
    macro = parameter["_type_info"]["value_macro"]
    literal = (default_literal(parameter) if field == "default"
               else c_literal(type_name, parameter['_values'][field]))
    return f"{macro}({literal})"


def flatten_parameters(config: dict[str, Any]) -> list[tuple[dict[str, Any], dict[str, Any]]]:
    return [
        (group, parameter)
        for group in config["groups"]
        for parameter in group["parameters"]
    ]


def render_header(config: dict[str, Any], source_name: str) -> str:
    database = config["database"]
    version = database["parameter_version"]
    version_string = f"{version['major']}.{version['minor']}.{version['patch']}"
    firmware_build = database["firmware_build"]
    model = database["model"]
    parameters = flatten_parameters(config)
    scan_parameters = [
        parameter for _, parameter in parameters
        if parameter.get("scan_feedback", False)
    ]
    group_index_size = max(group["number"] for group in config["groups"]) + 1
    lines: list[str] = [
        "/**",
        " * @file f_funcCode_generated.h",
        " * @brief 由 FuncCodeGenerator 自动生成的参数数据库声明。",
        " *",
        f" * 数据源：{source_name}",
        " * 请勿手工修改本文件；应修改 JSON 后重新运行生成器。",
        " */",
        "",
        "#ifndef __F_FUNCCODE_GENERATED_H__",
        "#define __F_FUNCCODE_GENERATED_H__",
        "",
        '#include "../../SSC/Src/ecat_def.h"',
        "",
        f"#define FC_PARAMETER_VERSION_MAJOR       ({version['major']}U)",
        f"#define FC_PARAMETER_VERSION_MINOR       ({version['minor']}U)",
        f"#define FC_PARAMETER_VERSION_PATCH       ({version['patch']}U)",
        f"#define FC_PARAMETER_VERSION_STRING      {c_string(version_string)}",
        f"#define FC_DATABASE_PRODUCT_CODE         ({model['product_code']}U)",
        f"#define FC_DATABASE_SERIAL_NUMBER        ({model['serial_number']}UL)",
        "#define FC_FIRMWARE_VERSION_VALUE        DEVICE_SW_VERSION_FOR_CAN_VALUE",
        f"#define FC_FIRMWARE_BUILD_DATE           ({firmware_build['date']}UL)",
        f"#define FC_FIRMWARE_BUILD_TIME           ({firmware_build['time']}UL)",
        f"#define FC_DATABASE_MODEL_CODE           {c_string(model['code'])}",
        f"#define FC_DATABASE_MODEL_NAME           {c_string(model['name'])}",
        f"#define FC_DATABASE_MODEL_DESCRIPTION    {c_string(model['description'])}",
        f"#define FC_DATABASE_DESCRIPTION          {c_string(database['description'])}",
        "",
        "/** @brief 参数数据库版本和适用型号信息。 */",
        "typedef struct",
        "{",
        "\tuint16_t versionMajor;     /**< 主版本号。 */",
        "\tuint16_t versionMinor;     /**< 次版本号。 */",
        "\tuint16_t versionPatch;     /**< 修订版本号。 */",
        "\tuint16_t parameterCount;   /**< 参数总数。 */",
        "\tuint16_t productCode;      /**< CAN 扫描及参数库使用的设备型号代码。 */",
        "\tconst char *versionString; /**< 点分版本字符串。 */",
        "\tconst char *modelCode;     /**< 型号代码。 */",
        "\tconst char *modelName;     /**< 型号名称。 */",
        "\tconst char *modelDescription; /**< 型号说明。 */",
        "\tconst char *databaseDescription; /**< 参数库说明。 */",
        "} FC_DATABASE_INFO;",
        "",
        "/** @brief 功能码逻辑 ID，由 JSON 中的组号和 grade 生成。 */",
        "typedef enum",
        "{",
    ]

    for index, (_, parameter) in enumerate(parameters):
        assignment = " = 0" if index == 0 else ""
        lines.append(
            f"\t{parameter['_id_name']}{assignment}, /**< {parameter_doxygen(parameter)} */"
        )
    lines.extend([
        "\tFC_ID_MAX /**< 功能码数量，同时作为 ID 上边界。 */",
        "} FC_ID;",
        "",
    ])

    for group in config["groups"]:
        lines.extend([
            f"#define FC_GROUP_{group['symbol']} ({group['number']}U)",
            f"#define FC_GRADE_{group['symbol']}_COUNT ({len(group['parameters'])}U)",
        ])
    lines.extend([
        f"#define FC_GROUP_COUNT ({len(config['groups'])}U)",
        f"#define FC_GROUP_INDEX_SIZE ({group_index_size}U)",
        f"#define FC_SCAN_FEEDBACK_COUNT ({len(scan_parameters)}U)",
        "",
        "extern const FC_DATABASE_INFO g_fcDatabaseInfo;",
        "extern const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE];",
        "extern const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE];",
        "#if FC_SCAN_FEEDBACK_COUNT > 0U",
        "extern const FC_ID g_fcScanFeedbackIds[FC_SCAN_FEEDBACK_COUNT];",
        "#endif",
        "",
    ])

    for _, parameter in parameters:
        if parameter["variable"]["storage"] != "generated":
            continue
        qualifier = "volatile " if parameter["variable"]["volatile"] else ""
        c_type = parameter["_type_info"]["c_type"]
        lines.append(
            f"extern {qualifier}{c_type} {parameter['variable']['name']}; /**< {parameter_doxygen(parameter)} */"
        )

    lines.extend([
        "",
        "extern const FC_ITEM g_fcTable[FC_ID_MAX];",
        "",
        "#endif /* __F_FUNCCODE_GENERATED_H__ */",
        "",
    ])
    return "\n".join(lines)


def render_source(config: dict[str, Any], source_name: str) -> str:
    parameters = flatten_parameters(config)
    external_includes = list(dict.fromkeys(
        parameter["_variable_include"]
        for _, parameter in parameters
        if parameter["_variable_include"] is not None
    ))
    scan_parameters = [
        parameter for _, parameter in parameters
        if parameter.get("scan_feedback", False)
    ]
    lines: list[str] = [
        "/**",
        " * @file f_funcCode_generated.c",
        " * @brief 由 FuncCodeGenerator 自动生成的参数变量和描述表。",
        " *",
        f" * 数据源：{source_name}",
        " * 请勿手工修改本文件；应修改 JSON 后重新运行生成器。",
        " */",
        "",
        "#include \"h02_app\\f_funcCode.h\"",
    ]
    for include in external_includes:
        lines.append(f"#include {c_string(include)}")
    lines.extend([
        "",
        "const FC_DATABASE_INFO g_fcDatabaseInfo =",
        "{",
        "\t.versionMajor = FC_PARAMETER_VERSION_MAJOR,",
        "\t.versionMinor = FC_PARAMETER_VERSION_MINOR,",
        "\t.versionPatch = FC_PARAMETER_VERSION_PATCH,",
        "\t.parameterCount = (uint16_t)FC_ID_MAX,",
        "\t.productCode = FC_DATABASE_PRODUCT_CODE,",
        "\t.versionString = FC_PARAMETER_VERSION_STRING,",
        "\t.modelCode = FC_DATABASE_MODEL_CODE,",
        "\t.modelName = FC_DATABASE_MODEL_NAME,",
        "\t.modelDescription = FC_DATABASE_MODEL_DESCRIPTION,",
        "\t.databaseDescription = FC_DATABASE_DESCRIPTION",
        "};",
        "",
    ])

    for _, parameter in parameters:
        variable = parameter["variable"]
        if variable["storage"] != "generated":
            continue
        qualifier = "volatile " if variable["volatile"] else ""
        c_type = parameter["_type_info"]["c_type"]
        initial_value = default_literal(parameter)
        lines.extend([
            f"/** {parameter_doxygen(parameter)} */",
            f"{qualifier}{c_type} {variable['name']} = {initial_value};",
            "",
        ])

    lines.extend([
        "const FC_ITEM g_fcTable[FC_ID_MAX] =",
        "{",
    ])
    for parameter_index, (group, parameter) in enumerate(parameters):
        attr = parameter["attribute"]
        eeprom = parameter["eeprom"]
        if parameter["variable"]["storage"] == "external":
            variable_address = parameter["_variable_expression"]
        else:
            variable_address = f"&{parameter['variable']['name']}"
        eeprom_index = "FC_EEPROM_INDEX_NONE" if eeprom["index"] is None else f"0x{int(eeprom['index']):04X}U"
        comma = "," if parameter_index + 1 < len(parameters) else ""
        lines.extend([
            f"\t/** {parameter_doxygen(parameter)} */",
            f"\t[{parameter['_id_name']}] =",
            "\t{",
            f"\t\t.group = FC_GROUP_{group['symbol']},",
            f"\t\t.grade = {parameter['grade']}U,",
            f"\t\t.type = {parameter['_type_info']['fc_type']},",
            f"\t\t.pVar = {variable_address},",
            f"\t\t.lower = {value_initializer(parameter, 'lower')},",
            f"\t\t.upper = {value_initializer(parameter, 'upper')},",
            f"\t\t.init = {value_initializer(parameter, 'default')},",
            "\t\t.attribute = { .bits = {",
            f"\t\t\t.point = {attr['point']}U,",
            f"\t\t\t.unit = {attr['unit']}U,",
            f"\t\t\t.effectTiming = {EFFECT_ENUM[attr['effect_timing']]},",
            f"\t\t\t.writable = {WRITABLE_ENUM[attr['writable']]},",
            "\t\t\t.reserved = 0U",
            "\t\t} },",
            f"\t\t.dataLength = {parameter['_type_info']['size']}U,",
            f"\t\t.eepromIndex = {eeprom_index},",
            f"\t\t.saveEnable = {1 if eeprom['save'] else 0}U",
            f"\t}}{comma}",
            "",
        ])
    lines.extend([
        "};",
        "",
    ])

    if scan_parameters:
        lines.extend([
            "/** @brief 上位机扫描应反馈的参数 ID，顺序与 JSON 参数顺序一致。 */",
            "const FC_ID g_fcScanFeedbackIds[FC_SCAN_FEEDBACK_COUNT] =",
            "{",
        ])
        for index, parameter in enumerate(scan_parameters):
            comma = "," if index + 1 < len(scan_parameters) else ""
            lines.append(f"\t{parameter['_id_name']}{comma}")
        lines.extend([
            "};",
            "",
        ])

    lines.extend([
        "const FC_ID g_fcGroupBase[FC_GROUP_INDEX_SIZE] =",
        "{",
    ])
    for index, group in enumerate(config["groups"]):
        comma = "," if index + 1 < len(config["groups"]) else ""
        lines.append(f"\t[FC_GROUP_{group['symbol']}] = {group['parameters'][0]['_id_name']}{comma}")
    lines.extend([
        "};",
        "",
        "const uint16_t g_fcGroupParamCount[FC_GROUP_INDEX_SIZE] =",
        "{",
    ])
    for index, group in enumerate(config["groups"]):
        comma = "," if index + 1 < len(config["groups"]) else ""
        lines.append(f"\t[FC_GROUP_{group['symbol']}] = FC_GRADE_{group['symbol']}_COUNT{comma}")
    lines.extend([
        "};",
        "",
    ])
    return "\n".join(lines)


def write_if_changed(path: Path, content: str) -> bool:
    current = path.read_text(encoding="utf-8") if path.exists() else None
    if current == content:
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8", newline="\n")
    return True


def build_parser() -> argparse.ArgumentParser:
    script_dir = Path(__file__).resolve().parent
    project_root = script_dir.parents[1]
    parser = argparse.ArgumentParser(description="从 JSON 生成 FuncCode C 配置代码")
    parser.add_argument("--input", type=Path, default=script_dir / "func_code_database.json", help="参数数据库 JSON")
    parser.add_argument("--project-root", type=Path, default=project_root, help="工程根目录")
    parser.add_argument("--check", action="store_true", help="只检查版本同步及生成文件，不修改文件")
    parser.add_argument("--validate-only", action="store_true", help="只验证 JSON 及版本一致性，不修改文件")
    return parser


def main() -> int:
    args = build_parser().parse_args()
    try:
        input_path = args.input.resolve()
        project_root = args.project_root.resolve()
        root = load_database(input_path)
        source_version = load_firmware_version(project_root / "SSC" / "Src" / "ecat_def.h")
        database = require_dict(root.get("database"), "database")
        version_changed = database.get("firmware_version") != source_version
        if version_changed and (args.check or args.validate_only):
            message = ("database.firmware_version 与 ecat_def.h 不一致；"
                       "运行生成器（不加 --check/--validate-only）同步")
            if args.check:
                print(f"FuncCodeGenerator: OUT-OF-DATE: {message}", file=sys.stderr)
                return 1
            fail("database.firmware_version", message)
        database["firmware_version"] = source_version
        config = validate_database(root)
    except ConfigError as exc:
        print(f"FuncCodeGenerator: ERROR: {exc}", file=sys.stderr)
        return 2

    parameter_count = len(flatten_parameters(config))
    version = config["database"]["parameter_version"]
    firmware_version = config["database"]["firmware_version"]
    print(
        "FuncCodeGenerator: JSON valid; "
        f"version={version['major']}.{version['minor']}.{version['patch']}, "
        f"firmware={firmware_version['major']}.{firmware_version['minor']}.{firmware_version['patch']}, "
        f"model={config['database']['model']['code']}, parameters={parameter_count}"
    )
    if args.validate_only:
        return 0

    outputs = {
        project_root / "User" / "h02_app" / "f_funcCode_generated.h": render_header(config, input_path.name),
        project_root / "User" / "s02_app" / "f_funcCode_generated.c": render_source(config, input_path.name),
    }

    if args.check:
        stale = []
        for path, content in outputs.items():
            if not path.exists() or path.read_text(encoding="utf-8") != content:
                stale.append(path)
        if stale:
            for path in stale:
                print(f"FuncCodeGenerator: OUT-OF-DATE: {path}", file=sys.stderr)
            return 1
        print("FuncCodeGenerator: generated files are up to date")
        return 0

    if version_changed:
        try:
            synchronize_firmware_version(input_path, source_version)
        except ConfigError as exc:
            print(f"FuncCodeGenerator: ERROR: {exc}", file=sys.stderr)
            return 2
        print(f"FuncCodeGenerator: firmware version synchronized: {input_path}")

    for path, content in outputs.items():
        changed = write_if_changed(path, content)
        state = "updated" if changed else "unchanged"
        print(f"FuncCodeGenerator: {state}: {path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
