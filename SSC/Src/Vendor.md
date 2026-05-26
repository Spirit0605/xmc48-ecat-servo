# Vendor 对象维护说明

本文说明当前工程中厂家自定义对象的调试入口、添加/删减步骤，以及后续建议补充的对象清单。

## Debug 观察入口

当前上位机看到的 `0x2000 Vendor Device Information` 数据存放在 [cia402appl.h](./cia402appl.h) 的 `CiA402Objects` 结构体成员中：

```c
TOBJ2000 sVendorDeviceInfo;
```

SDO 对象字典当前指向 `DefCiA402ObjectValues.sVendorDeviceInfo`，因此在 XMC / IAR debug 时，可直接在 Watch 窗口观察或临时修改：

```c
DefCiA402ObjectValues.sVendorDeviceInfo
DefCiA402ObjectValues.sVendorDeviceInfo.acSerialNumber
DefCiA402ObjectValues.sVendorDeviceInfo.acDeviceAlias
DefCiA402ObjectValues.sVendorDeviceInfo.acHardwareVersion
DefCiA402ObjectValues.sVendorDeviceInfo.acProductModel
DefCiA402ObjectValues.sVendorDeviceInfo.acFirmwareVersion1
DefCiA402ObjectValues.sVendorDeviceInfo.acFirmwareVersion2
DefCiA402ObjectValues.sVendorDeviceInfo.acParameterVersion
DefCiA402ObjectValues.sVendorDeviceInfo.acEepromVersion
DefCiA402ObjectValues.sVendorDeviceInfo.acProtocolVersion
DefCiA402ObjectValues.sVendorDeviceInfo.acFirmwareBuildDate
DefCiA402ObjectValues.sVendorDeviceInfo.acFirmwareBuildTime
```

这些字段是 RAM 中的对象值。当前 `0x2000` 在 SDO 中定义为只读，所以上位机不能通过 SDO 写入；debug 中修改只影响本次运行，断电或复位后会回到 `UNION402_*_DEFAULT` 默认值。若以后需要永久保存，应从 EEPROM/Flash/出厂配置读取后再填充 `DefCiA402ObjectValues.sVendorDeviceInfo`。

`0x2000` 的对象描述在 [union402appl.h](./union402appl.h) 中：

```c
TOBJ2000
asEntryDesc0x2000
aName0x2000
```

对象字典入口在 [cia402appl.h](./cia402appl.h) 的 `ApplicationObjDic[]` 中：

```c
{NULL,NULL, 0x2000, {DEFTYPE_RECORD, 11 | (OBJCODE_REC << 8)}, asEntryDesc0x2000, aName0x2000, &DefCiA402ObjectValues.sVendorDeviceInfo, NULL, NULL, 0x0000 },
```

## 添加 Vendor 对象步骤

### 在现有 `0x2000` 中增加子项

1. 在 [union402appl.h](./union402appl.h) 中增加字符串长度宏和默认值宏。
2. 在 `TOBJ2000` 中按子索引顺序增加字段。
3. 在 `asEntryDesc0x2000[]` 中增加对应的类型、bit 长度和访问权限。
4. 在 `aName0x2000[]` 中增加子项名称。
5. 在 `DefCiA402ObjectValues.sVendorDeviceInfo` 初始化列表中增加默认值，并更新 `u16SubIndex0`。
6. 在 [cia402appl.h](./cia402appl.h) 的 `ApplicationObjDic[]` 中更新 `0x2000` 的最大子索引数量。
7. 同步修改 ESI XML：更新 `DT2000` 的 `BitSize`、各 `SubItem` 的 `BitOffs`、`0x2000` 对象的 `BitSize`、`SubIndex 000` 默认值和新增子项默认值。
8. 重新编译固件，重新导入 ESI，在上位机中通过 SDO 读取验证。

### 新增一个独立 Vendor 对象

1. 在 [union402appl.h](./union402appl.h) 中新增对象结构体、变量、EntryDesc 和名称。
2. 在 [cia402appl.h](./cia402appl.h) 的 `ApplicationObjDic[]` 中增加对象字典入口。
3. 在 ESI XML 中新增对应 `DataType` 和 `Object`。
4. 如果对象写入会触发控制动作，需要增加专用 Write 回调函数做范围检查、状态检查和动作触发。
5. 如果对象需要断电保存，需要接入 EEPROM/Flash 保存和上电恢复流程。
6. 编译后用上位机验证 SDO 读写权限、默认值、异常写入返回值和复位后行为。

### 删除 Vendor 对象或子项

1. 删除 [union402appl.h](./union402appl.h) 中对应字段、EntryDesc、名称和默认值。
2. 更新 `u16SubIndex0`、对象最大子索引和初始化列表。
3. 同步删除或调整 ESI XML 中的 `DataType`、`Object`、`SubItem`、`BitOffs` 和默认值。
4. 搜索确认没有代码继续引用被删除的字段或对象。
5. 编译后验证上位机对象字典刷新正常，被删除对象读取应返回不存在。

## 当前已定义对象清单

### 控制相关对象

当前暂未新增厂家自定义控制对象。控制字、状态字、目标位置、目标速度、模式切换等仍使用 CiA402 标准对象，例如 `0x6040`、`0x6041`、`0x6060`、`0x607A`、`0x60FF`。

### 厂商版本信息相关对象

| 索引 | 子索引 | 名称 | 访问 | 当前来源 |
|---|---:|---|---|---|
| `0x2000` | `0x00` | Vendor Device Information 子项数量 | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.u16SubIndex0` |
| `0x2000` | `0x01` | Serial number | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acSerialNumber` |
| `0x2000` | `0x02` | Device alias | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acDeviceAlias` |
| `0x2000` | `0x03` | Hardware version | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acHardwareVersion` |
| `0x2000` | `0x04` | Product model | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acProductModel` |
| `0x2000` | `0x05` | Firmware version 1 | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acFirmwareVersion1` |
| `0x2000` | `0x06` | Firmware version 2 | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acFirmwareVersion2` |
| `0x2000` | `0x07` | Parameter version | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acParameterVersion` |
| `0x2000` | `0x08` | EEPROM version | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acEepromVersion` |
| `0x2000` | `0x09` | Communication protocol version | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acProtocolVersion` |
| `0x2000` | `0x0A` | Firmware build date | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acFirmwareBuildDate` |
| `0x2000` | `0x0B` | Firmware build time | RO | `DefCiA402ObjectValues.sVendorDeviceInfo.acFirmwareBuildTime` |

## 后续建议添加对象清单

### 控制相关对象

以下对象可参考其他厂商的对象字典规划，是否加入需结合实际控制需求确认。建议先做只读/只写动作前的状态约束，再开放给客户。

| 建议索引 | 名称 | 访问建议 | 说明 |
|---|---|---|---|
| `0x20C2` | 基本控制设定 | RW | 放置基础控制开关位，例如使能策略、运行策略、保留功能开关。 |
| `0x20D9` | 高级控制设定 | RW | 放置高级控制功能开关，避免和基础控制混在一起。 |
| `0x2123` | 应用控制开关 | RW | 用于应用层功能启停，例如特殊流程、调试功能开关。 |
| `0x21A0` | STO 动作选择码 | RW | 定义 STO 或安全输入触发后的动作策略。 |
| `0x2195` ~ `0x219C` | 故障停止选项 | RW | 定义不同故障下的停机动作、减速方式和恢复策略。 |
| `0x219F` | 主电源监控选择码 | RW | 定义母线/主电源监控是否启用及触发策略。 |
| `0x21B0` | EtherCAT 通讯设定 | RW | 放置 EtherCAT 通讯相关厂商设置。 |
| `0x21B1` | EtherCAT SM2 事件丢失次数上限 | RW | 作为 SyncManager 事件丢失容忍阈值。 |
| `0x21B2` | EtherCAT 别名 | RW | 若需要通过对象字典维护别名，可在此接入 EEPROM 保存。 |
| `0x21C6` | 调节器基本控制 | RW | 放置速度环、位置环、电流环等调节器启用/限制策略。 |
| `0x21D6` | CiA402 设定 1 | RW | 放置 402 状态机或模式行为相关厂商选项。 |
| `0x21D9` | CiA402 设定 2 | RW | 作为 402 设定扩展对象。 |
| `0x21E3` | 电流环控制设定 | RW | 放置电流环控制策略、限幅或保护相关选项。 |

### 厂商版本信息相关对象

以下内容当前多数已有默认字符串，但还未全部接入真实出厂数据或非易失存储。

| 建议位置 | 名称 | 访问建议 | 说明 |
|---|---|---|---|
| `0x2000:01` | 序列号 | RO | 后续应从 EEPROM/Flash 或产测写入区读取。 |
| `0x2000:03` | 硬件版本 | RO | 后续应与硬件 BOM、板卡版本或出厂配置绑定。 |
| `0x2000:07` | 参数版本 | RO | 后续应与参数表 CRC、参数文件版本或出厂参数批次绑定。 |
| `0x2000:08` | EEPROM 版本 | RO | 后续应反映 EEPROM 数据结构版本。 |
| `0x2000:0C` | Bootloader version | RO | 建议新增，用于远程升级问题定位。 |
| `0x2000:0D` | Application CRC | RO | 建议新增，用于确认当前运行固件完整性。 |
| `0x2000:0E` | Firmware image type | RO | 建议新增，用于区分 debug/release、boot/application 等镜像类型。 |
| `0x2000:0F` | Manufacture date | RO | 建议新增，用于售后追溯。 |
