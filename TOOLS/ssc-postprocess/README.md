# SSC 生成后整理工具

当前接入范围和完整操作顺序见 [迁移说明](../../docs/ssc-migration-stage1.md)。

以本次 SSC Tool 导出的 outputs/ssc_tool_export 为输入，在工程根目录预览、应用或检查：

~~~powershell
python tools/ssc-postprocess/prepare.py --generated-dir outputs/ssc_tool_export --diff
python tools/ssc-postprocess/prepare.py --generated-dir outputs/ssc_tool_export --write
python tools/ssc-postprocess/prepare.py --generated-dir outputs/ssc_tool_export --check
~~~

目录中应包含 Src/DexaServoDriveObjects.h、Src/eeprom.h 和 DexaServoDrive.xml；也接受三份文件平铺。缺失或同名候选不唯一时会停止。省略 --generated-dir 时，只整理当前工程目标目录中的现有文件。

工具只写 SSC/Generated/DexaServoDriveObjects.h、按 RevisionNo 命名的 ESI 和 SSC/Generated/eeprom.h，不复制生成的空应用模板，不替换手写状态机或 SSC 核心。

原始导出仍叫 DexaServoDrive.xml。整理后的 ESI 名称取自 XML 的 Device/Type/@RevisionNo：#x00000003 → SSC/DexaServoDrive_V0x3.xml，#x0000000A → SSC/DexaServoDrive_V0xA.xml。只去掉修订号前导零，不改 ProductCode、RevisionNo 或固件版本。eeprom.h 顶部来源注释同步使用这个名字。PrmGen 自动读取唯一的一份修订版；若 SSC 中保留多份修订版，使用 Run-PrmGen.ps1 -EsiPath 指定文件，后处理则明确传入 --generated-dir。新修订版不会覆盖或删除旧修订版文件。

处理内容仅为 PDO 默认条目压紧及 SI0、去除零位空项；字节对齐及每方向 68 字节检查；检查导出文件中登记的回调有实际定义；从整理后的 ESI 调用官方库重新生成 SII，并核对默认 PDO 映射。PDO 条目内容与顺序、对象存储容量和访问权限均保留；头文件与 ESI 内容不一致时停止。

设备身份、设备名、固件版本、FoE、Bootstrap、对象集合（包括 10F0）及读写回调均以本次导出文件为准。脚本不再读取任何 ecat_def.h，不依赖 DEVICE_SW_VERSION_FOR_CAN_*，也不按旧工程补协议、删对象或给 2010/2013/2018 填写回调。若需要这些业务回调，应在 Excel/SSC Tool 中明确配置后重新导出。

变量存储由 SSC/Src/ssc_dictionary.c 唯一定义 _DEXA_SERVO_DRIVE_；回调实现在 SSC/Src/cia402appl.c 和 User/Parameter/PrmSsc.c。源码只参与检查，工具不会修改。

所有内容转换、检查成功后才应用；备份位于 backups/时间戳，检测并发编辑会停止，替换失败会回滚。退出码 0=成功或已一致，--check 返回 1=需要整理，2=输入或工具错误。

需要 Python 3.9+、Windows PowerShell 5.1 和 SSC Tool 的 ET9300Utilities.dll；安装位置不同可传 --tool-root。回归命令：

~~~powershell
python -m unittest discover -s TOOLS/ssc-postprocess -p test_prepare.py
~~~
