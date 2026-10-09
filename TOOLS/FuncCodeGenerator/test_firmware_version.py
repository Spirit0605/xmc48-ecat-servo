"""Firmware version source, generation and read-only checks (no motor required)."""

from __future__ import annotations

import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

import generate_func_code as generator


PROJECT_ROOT = Path(__file__).resolve().parents[2]
SCRIPT = Path(generator.__file__).resolve()
DATABASE = PROJECT_ROOT / "TOOLS/FuncCodeGenerator/func_code_database.json"
HEADER = PROJECT_ROOT / "SSC/Src/ecat_def.h"


class FirmwareVersionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory(prefix="firmware-version-test-")
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.header = self.root / "SSC/Src/ecat_def.h"
        self.header.parent.mkdir(parents=True)
        self.header.write_bytes(HEADER.read_bytes())
        self.database = self.root / "database.json"
        self.database.write_bytes(DATABASE.read_bytes())

    def set_version(self, major: int, minor: int, patch: int) -> None:
        text = self.header.read_text(encoding="utf-8")
        for part, value in zip(("major", "minor", "patch"), (major, minor, patch)):
            text, count = re.subn(
                rf"(#define\s+DEVICE_SW_VERSION_FOR_CAN_{part}\s+)\d+",
                lambda match: match[1] + str(value), text)
            self.assertEqual(count, 1)
        self.header.write_text(text, encoding="utf-8")

    def run_generator(self, *options: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, str(SCRIPT), "--input", str(self.database),
             "--project-root", str(self.root), *options],
            capture_output=True, text=True, encoding="utf-8", errors="replace")

    def test_existing_project_and_defaults(self) -> None:
        version = generator.load_firmware_version(HEADER)
        root = generator.load_database(DATABASE)
        self.assertEqual(root["database"]["firmware_version"], version)
        config = generator.validate_database(root)
        source = generator.render_source(config, DATABASE.name)
        self.assertIn("fc_firmwareVersion = FC_FIRMWARE_VERSION_VALUE;", source)
        self.assertIn(".init = FC_U32(FC_FIRMWARE_VERSION_VALUE)", source)
        self.assertIn("FC_FIRMWARE_VERSION_VALUE        DEVICE_SW_VERSION_FOR_CAN_VALUE",
                      generator.render_header(config, DATABASE.name))
        vendor = (PROJECT_ROOT / "SSC/Src/union402appl.h").read_text(encoding="utf-8")
        self.assertRegex(vendor, r"#define\s+UNION402_FW_VERSION2_DEFAULT\s+DEVICE_SW_VERSION\b")

    def test_sync_preserves_other_data_and_line_endings(self) -> None:
        self.set_version(1, 20, 123)
        before_bytes = self.database.read_bytes()
        before = json.loads(before_bytes)
        result = self.run_generator()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        after_bytes = self.database.read_bytes()
        after = json.loads(after_bytes)
        self.assertEqual(after["database"].pop("firmware_version"),
                         {"major": 1, "minor": 20, "patch": 123})
        before["database"].pop("firmware_version")
        self.assertEqual(before, after)
        self.assertEqual(before_bytes.count(b"\r\n"), after_bytes.count(b"\r\n"))
        packed = generator.resolve_default_value(
            "$firmware_version", json.loads(after_bytes)["database"], "test")
        self.assertEqual(packed, 0x01147B00)
        result = self.run_generator("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        snapshot = self.database.read_bytes()
        self.assertEqual(self.run_generator().returncode, 0)
        self.assertEqual(self.database.read_bytes(), snapshot)

    def test_mismatch_read_only(self) -> None:
        self.set_version(2, 3, 4)
        snapshot = self.database.read_bytes()
        self.assertEqual(self.run_generator("--check").returncode, 1)
        self.assertEqual(self.run_generator("--validate-only").returncode, 2)
        self.assertEqual(self.database.read_bytes(), snapshot)
        self.assertFalse((self.root / "User").exists())

    def test_invalid_header_is_rejected_without_writes(self) -> None:
        original = self.header.read_text(encoding="utf-8")
        for value in ("256", "-1", "3U", "03", "(1 + 2)"):
            with self.subTest(value=value):
                text = re.sub(r"(#define\s+DEVICE_SW_VERSION_FOR_CAN_patch\s+)\d+",
                              lambda match: match[1] + value, original)
                self.header.write_text(text, encoding="utf-8")
                with self.assertRaises(generator.ConfigError):
                    generator.load_firmware_version(self.header)
                snapshot = self.database.read_bytes()
                self.assertEqual(self.run_generator().returncode, 2)
                self.assertEqual(self.database.read_bytes(), snapshot)
        for text in (original + "\n#define DEVICE_SW_VERSION_FOR_CAN_patch 4\n",
                     original.replace("DEVICE_SW_VERSION_FOR_CAN_patch    3",
                                      "REMOVED_PATCH    3")):
            self.header.write_text(text, encoding="utf-8")
            with self.assertRaises(generator.ConfigError):
                generator.load_firmware_version(self.header)

    def test_invalid_database_is_not_rewritten(self) -> None:
        self.set_version(1, 2, 3)
        root = generator.load_database(self.database)
        root["groups"][0]["parameters"][0]["limits"]["upper"] = -1
        self.database.write_text(json.dumps(root), encoding="utf-8")
        snapshot = self.database.read_bytes()
        self.assertEqual(self.run_generator().returncode, 2)
        self.assertEqual(self.database.read_bytes(), snapshot)
        self.assertFalse((self.root / "User").exists())

    @unittest.skipUnless(shutil.which("clang"), "clang unavailable")
    def test_c_macros_and_generated_header(self) -> None:
        stub_dir = self.root / "stubs"
        stub_dir.mkdir()
        for name in ("stdlib.h", "string.h", "xmc_common.h"):
            (stub_dir / name).write_text("/* Host syntax-test stub. */\n", encoding="utf-8")
        generated_header = self.root / "User/h02_app/f_funcCode_generated.h"
        generated_header.parent.mkdir(parents=True)
        vendor = (PROJECT_ROOT / "SSC/Src/union402appl.h").read_text(encoding="utf-8")
        alias = re.search(r"^#define\s+UNION402_FW_VERSION2_DEFAULT[^\n]*",
                          vendor, re.MULTILINE)[0]
        for version in ((0, 0, 3), (1, 20, 123), (255, 255, 255)):
            with self.subTest(version=version):
                self.set_version(*version)
                root = generator.load_database(self.database)
                root["database"]["firmware_version"] = dict(zip(
                    ("major", "minor", "patch"), version))
                config = generator.validate_database(root)
                generated_header.write_text(generator.render_header(config, "database.json"),
                                            encoding="utf-8")
                packed = (version[0] << 24) | (version[1] << 16) | (version[2] << 8)
                version_string = ".".join(map(str, version))
                source = f'''
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef int FC_ITEM;
#include "{generated_header.as_posix()}"
{alias}
_Static_assert(DEVICE_SW_VERSION_FOR_CAN_VALUE == 0x{packed:08X}UL, "CAN packing");
_Static_assert(FC_FIRMWARE_VERSION_VALUE == 0x{packed:08X}UL, "CAN alias");
_Static_assert(DEVICE_SW_VERSION_LEN == {len(version_string)}, "string length");
_Static_assert(__builtin_strcmp(DEVICE_SW_VERSION, "{version_string}") == 0, "ECAT string");
_Static_assert(__builtin_strcmp(UNION402_FW_VERSION2_DEFAULT, DEVICE_SW_VERSION) == 0, "vendor alias");
uint32_t fc_firmwareVersion = FC_FIRMWARE_VERSION_VALUE;
struct {{ uint32_t init; }} parameter = {{ .init = FC_FIRMWARE_VERSION_VALUE }};
char software_version[] = DEVICE_SW_VERSION;
'''
                result = subprocess.run(
                    [shutil.which("clang"), "-std=c11", "-fsyntax-only", "-nostdinc",
                     "-I", str(stub_dir), "-x", "c", "-"], input=source,
                    capture_output=True, text=True)
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
