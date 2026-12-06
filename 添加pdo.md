# 添加 PDO 映射条目指南

> 以 `0x2024`（Position Loop Out RPM）为例，展示从零添加一个 PDO 可映射对象的完整流程。

---

## 概览

添加一个 PDO 条目涉及 **4 个步骤**：

| 步骤 | 文件 | 作用 |
|------|------|------|
| 1 | `union402appl.h` | 定义对象字典条目 |
| 2 | `cia402appl.h` | 注册到对象字典 + 默认 PDO 映射 |
| 3 | `motor_Ecat2Ctrl.c` | 实时更新变量值 |
| 4 | `UNIONT_ECT_Cia402.xml` | ESI 描述（主站识别 PDO 布局） |

---

## 步骤 1：定义对象字典条目（`union402appl.h`）

```c
/* 0x2024 位置环输出转速(rpm)，PDO可映射 */
#ifdef _CiA402_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2024[] = {
   {DEFTYPE_INTEGER32, 32, ACCESS_READ}};              // INT32, 32bit, 只读
OBJCONST UCHAR OBJMEM aName0x2024[] = "Position Loop Out RPM\000\377";
#endif
UNION402_PROTO INT32 sPosOutRpm                           // 全局变量
#ifdef _CiA402_
= 0
#endif
;
```

**关键点**：
- 类型：`DEFTYPE_INTEGER32` → 32 位有符号整数
- 访问权限：`ACCESS_READ` → PDO 只能是 Tx（从站→主站），不能是 Rx
- 变量名 `sPosOutRpm` 会在后面步骤引用

---

## 步骤 2：注册对象字典 + 默认 PDO 映射（`cia402appl.h`）

### 2.1 注册到对象字典

在对象字典数组中添加：

```c
{NULL,NULL, 0x2024, {DEFTYPE_INTEGER32, 0 | (OBJCODE_VAR << 8)},
    asEntryDesc0x2024, aName0x2024, &sPosOutRpm, NULL, NULL, 0x0000},
```

### 2.2 添加到默认 PDO 映射

修改 `DefCiA402ObjectValues` 中的 `TOBJ1A00` 数组（TxPDO 0x1A00）：

```c
// 原来 (5 entries, 12 bytes):
{5, {0x60410010,0x60640020,0x606C0020,0x60610008,0x00000008, 0,0,0}},

// 加上 0x2021 + 0x2024 后 (7 entries, 20 bytes):
{7, {0x60410010,0x60640020,0x606C0020,0x60610008,0x00000008,
     0x20210020,0x20240020, 0}},
```

**PDO 条目编码格式**：`0xIIII00SS`
- `IIII` = 对象索引（如 `0x2024`）
- `SS` = 位宽（如 `0x20` = 32-bit）

---

## 步骤 3：实时更新变量值（`motor_Ecat2Ctrl.c`）

在主循环或 EtherCAT 处理函数中更新变量：

```c
sPosOutRpm = Motor0_stcPidQ15_PosReg.i32_Out;   // 位置环 PID 输出 (rpm)
```

---

## 步骤 4：更新 ESI XML（`UNIONT_ECT_Cia402.xml`）

在 `<TxPdo>` 段中添加新条目：

```xml
<TxPdo Fixed="false" Sm="3">
    <Index DependOnSlot="true">#x1a00</Index>
    <Name>Inputs</Name>
    <!-- ... existing entries ... -->

    <!-- 新增：0x2024 -->
    <Entry>
        <Index>#x2024</Index>
        <SubIndex>0</SubIndex>
        <BitLen>32</BitLen>
        <Name>Position Loop Out RPM</Name>
        <DataType>DINT</DataType>
    </Entry>
</TxPdo>
```

**同步更新 SM3 大小**：

```xml
<!-- 原来 12 bytes → 加上 4+4 bytes 后 20 bytes -->
<Sm DefaultSize="#x14" StartAddress="#x1400" ControlByte="#x20" Enable="1">Inputs</Sm>
```

> `0x14` = 20 bytes = 0x6041(2) + 0x6064(4) + 0x606C(4) + 0x6061(1) + pad(1) + 0x2021(4) + 0x2024(4)

---

## 补充说明

### PDO 位对齐规则

TxPDO/RxPDO 映射中各条目按顺序紧密排列，**自动字节对齐**。如果总位宽不是 8 的倍数，需加 padding 条目：

```xml
<Entry>
    <Index>0</Index>           <!-- Index=0 表示填充 -->
    <SubIndex>0</SubIndex>
    <BitLen>8</BitLen>
</Entry>
```

### 代码层 PdoConfig 必须为 true

确保 `ecat_def.h` 或 SSC Config XML 中没有禁用动态 PDO。当前工程 ESI 已启用：

```xml
<CoE SdoInfo="true" PdoAssign="true" PdoConfig="true" CompleteAccess="true" />
```

### 如果要加 RxPDO（主站→从站）

以 `0x1600` 为例，步骤相同，但变量需要 `ACCESS_READ` → `ACCESS_WRITE`（或 RW），并在 `<RxPdo>` 中而非 `<TxPdo>`。

---

## 当前 0x2024 状态

✅ **已完成所有 4 步**，`0x2024` 已经可以通过 PDO 实时读取位置环输出转速。TwinCAT 扫描到从站后会自动配置该映射。
