# XMC4800 EtherCAT SSC Servo 交接文档

| 项目 | 内容 | 日期 | 作者 |
| --- | --- | --- | --- |
| ECAT_MOTOR | V1.5 | 2026-06-25 |YQY.030035 && True_editor"Codex" |

工程文件位于：

```text
https://192.168.1.19/svn/软件专用/01 研发项目/01 具身智能产品线/HRS13 项目/02 开发库/02 性能软件/02 性能软件/Prj_8550_ecat
```

## 目录

- [1. 项目概览](#1-项目概览)
- [2. 快速上手](#2-快速上手)
- [3. 目录结构与代码分层](#3-目录结构与代码分层)
- [4. 系统启动与主循环](#4-系统启动与主循环)
- [5. FOC 电机控制链路](#5-foc-电机控制链路)
- [6. 运行模式与控制命令](#6-运行模式与控制命令)
- [7. EtherCAT 从站架构](#7-ethercat-从站架构)
- [8. CiA402 设备模型](#8-cia402-设备模型)
- [9. 对象字典、PDO 与 ESI](#9-对象字典pdo-与-esi)
- [10. FoE Bootloader / 远程升级](#10-foe-bootloader--远程升级)
- [11. 保护与故障处理](#11-保护与故障处理)
- [12. 调试方法](#12-调试方法)
- [13. 典型开发任务指南](#13-典型开发任务指南)
- [14. 当前遗留问题与优先级](#14-当前遗留问题与优先级)
- [15. 附录](#15-附录)

本文档面向后续接手本项目的嵌入式、电机控制和 EtherCAT 从站开发人员。文档目标不是替代代码注释或协议标准，而是帮助新人先建立项目全貌，知道工程如何打开、如何编译、如何上电验证，以及后续应该从哪些文件入手继续开发。

## 1. 项目概览

### 1.1 项目定位

本项目是基于 Infineon XMC4800 的 EtherCAT 伺服驱动固件工程，集成 Beckhoff EtherCAT Slave Stack Code（SSC）、CiA402 设备模型和电机 FOC 控制框架，用于实现伺服驱动器在 EtherCAT 主站下的位置、速度、转矩等控制模式。

当前工程不是单独的电机控制 demo，而是面向产品化伺服驱动形态的固件框架。它把 XMC4800 底层外设、FOC 电机控制、EtherCAT 实时通信、CiA402 对象字典、PDO/SDO、FoE 远程升级和客户硬件适配整合到同一套工程中。

### 1.2 项目目标

本项目的主要交付目标如下：

- 打通 EtherCAT 主站到驱动器底层控制的完整链路。
- 按 CiA402 标准实现控制字、状态字、模式切换、目标值下发和实际值反馈。
- 支持 PP、PV、CSP、CSV、CST 等常见伺服运行模式。
- 建立 FOC 控制链路，包括 PWM、ADC、电流环、速度环、位置环、限幅和保护逻辑。
- 支持 FoE / IAP Bootloader 远程固件升级流程。
- 形成对象字典、PDO/SDO、ESI XML、调试流程和风险项的工程文档。

### 1.3 当前工程状态

当前工程已经完成主体框架搭建，整体处于“功能基本打通，继续收敛实机稳定性、协议一致性和交付质量”的阶段。

已完成或基本完成的内容：

- XMC4800 平台基础工程已建立，DAVE 生成代码、XMCLib、CMSIS、启动文件和 IAR 工程已集成。
- EtherCAT SSC 从站框架已接入，包含 DAVE `ECAT_SSC` APP 和 SSC 源码。
- CiA402 基础对象字典和状态机已接入，支持标准控制字、状态字、模式选择和模式反馈。
- 主站可以通过 EtherCAT 对象下发目标位置、目标速度、目标转矩等控制量。
- PP、PV、CSP、CSV、CST 等模式到底层电机控制接口的映射关系已建立。
- 电机 FOC 控制链路已具备，包含 PWM、ADC、SVPWM、坐标变换、电流环、速度环、位置环、限幅和保护逻辑。
- FoE / Bootloader 功能已基本完成，支持通过 EtherCAT 下载升级固件，并由 Bootloader 搬运到 Application 分区。
- 部分故障检测与 CiA402 故障码映射已接入，底层错误可向主站转换反馈。

仍需继续收敛的内容：

- EtherCAT 主站退出后再次进入 OP 的稳定性和异常复现。
- 动态 PDO、ESI XML、对象字典和在线 SDO 读取结果的一致性。
- CiA402 状态机与真实电机上电、校准、使能、运行、停机、故障复位流程的进一步绑定。
- PP 模式轨迹规划、末端减速、低速控制精度和实机参数调试。
- 速度单位、位置环输出单位和末端机械量单位的进一步统一。

### 1.4 目标硬件与软件对象

目标 MCU：

- Infineon `XMC4800-E196x2048`
- 工程也面向 XMC4800-2048 系列目标芯片

主要硬件功能：

- 三相逆变功率级 PWM 输出
- ADC 电流采样和母线电压采样
- 角度传感器 / 编码器接口
- EtherCAT 从站通信接口
- 过流、过压、欠压、温度、缺相等保护链路

主要软件对象：

- FOC 电机控制
- CiA402 伺服对象模型
- EtherCAT SSC 从站协议栈
- CoE / SDO / PDO
- ESI XML
- FoE / IAP Bootloader

### 1.5 关键目录速览

新人接手时优先关注以下目录：

| 路径 | 作用 |
| --- | --- |
| `User/s03_user` | 主函数、中断、芯片初始化、用户接口配置。 |
| `User/s02_app` | 电机控制应用层，包含 FOC 主流程、保护、速度/位置控制、EtherCAT 到控制接口。 |
| `User/s01_module` | 算法模块，包含 SVPWM、PID、滤波、坐标变换等。 |
| `SSC/Src` | EtherCAT SSC、CoE、PDO/SDO、CiA402、FoE/BOOT 相关代码。 |
| `SSC/Bootloader` | FoE/Application 侧固件升级模块、测试记录和升级相关文档。 |
| `Dave/Generated` | DAVE 自动生成的外设初始化和底层驱动适配代码。 |
| `Libraries` | XMCLib、CMSIS、Newlib 等库文件。 |
| `ProbeScope` | 历史调试接口，当前主要调试方式更偏向 TwinCAT 和实机工具。 |

### 1.6 关键文件速览

| 文件 | 作用 |
| --- | --- |
| `User/s03_user/main.c` | 系统入口、主循环、EtherCAT 主循环调用、FoE 下载完成后的复位入口。 |
| `User/s03_user/isr.c` | FOC 中断、过流中断等中断服务函数。 |
| `User/s02_app/motor_ctrl.c` | FOC 控制主流程、电流/速度/位置环相关处理。 |
| `User/s02_app/motor_SetRunMode.c` | 本地控制模式、EtherCAT 控制目标到底层运行模式的接口。 |
| `User/s02_app/motor_Ecat2Ctrl.c` | CiA402 对象值到底层电机控制接口的映射。 |
| `SSC/Src/cia402appl.c` | CiA402 应用层、对象映射、状态机相关入口。 |
| `SSC/Src/cia402appl.h` | CiA402 对象字典、PDO mapping、对象结构体和默认值定义。 |
| `SSC/Src/ecat_def.h` | SSC 编译配置，如 FoE、BOOT、CoE、PDO 等功能开关。 |
| `SSC/Src/foeappl.c` | FoE 应用层回调，接收固件下载数据。 |
| `SSC/Bootloader/firmwareupdate_SSC.c` | FoE 固件接收、写 backup 分区、CRC 校验和下载完成标志。 |
| `SSC/Bootloader/flashprog.c` | XMC Flash 擦写、页缓存、CRC32 等底层工具。 |
| `SSC/UNIONT_ECT_Cia402.xml` | 当前主要使用的 ESI XML 文件。 |

### 1.7 当前开发重点

后续开发建议优先按以下顺序推进：

1. 先保证 EtherCAT 通信基础稳定，尤其是 PREOP、SAFEOP、OP 状态切换和主站退出后的恢复。
2. 再核对对象字典、PDO mapping、ESI XML 和在线 SDO 读取结果是否一致。
3. 然后继续收敛 CiA402 状态机与真实电机状态的绑定关系。
4. 在通信和状态机稳定后，再深入优化 PP/PV/CSP/CSV/CST 等模式下的控制效果。
5. 最后逐步处理速度单位、低速性能、编码器采样、SPI 中断/DMA 和更完整的故障诊断。

## 2. 快速上手

### 2.1 开发环境

推荐使用以下环境打开和构建工程：

| 工具 | 推荐版本 / 说明 |
| --- | --- |
| DAVE | DAVE 4.5，用于查看和生成 XMC4800 外设配置。 |
| IAR Embedded Workbench for ARM | IAR 8.40 或更高版本，用于编译和调试当前工程。 |
| TwinCAT | 用于 EtherCAT 主站扫描、加载 ESI、查看对象字典、调试 PDO/SDO 和 CiA402 状态。 |
| J-Link / IAR Debugger | 用于本地烧录、单步调试和观察变量。 |
| 示波器 / 电流探头 | 用于观察 PWM、相电流、母线电压、编码器 SPI、故障输入等硬件信号。 |
| FoE Master / TwinCAT FoE 功能 | 用于测试 EtherCAT 远程固件升级。 |

工程主要文件：

- IAR Workspace：`XMC4800ServoMotor.eww`
- IAR Project：`XMC4800ServoMotor.ewp`
- DAVE/Eclipse 工程：`.project`、`.cproject`
- 普通链接脚本：`XMC4800xxxxx2048.icf`
- IAP Application 链接脚本：`XMC4800xxxxx2048_IAP.icf`

### 2.2 第一次打开工程

推荐流程：

1. 使用 IAR 打开 `XMC4800ServoMotor.eww`。
2. 选择 `Debug` 配置。
3. 确认目标芯片为 `XMC4800-E196x2048`。
4. 检查 include path 是否指向当前仓库内目录，重点包括 `User`、`SSC`、`Dave/Generated`、`Libraries`。
5. 执行 `Project -> Make`，确认可以完整编译。
6. 若修改过 DAVE APP 配置，再回到 DAVE 中重新生成 `Dave/Generated`，然后回 IAR 编译。

构建成功后，常见输出文件位于：

```text
Debug/Exe/XMC4800ServoMotor.elf
```

### 2.3 烧录方式选择

本项目存在两种烧录/运行方式，新人必须先区分清楚。

#### 普通 Application 烧录

普通 Application 烧录适合早期调试或不启用 Bootloader 的场景。此时应用从普通 Application 地址运行，调试流程相对简单。

使用场景：

- 本地单步调试。
- 验证电机控制逻辑。
- 暂时不测试 FoE 远程升级。

注意事项：

- 普通烧录可能会覆盖 Bootloader 区域。
- 如果当前板子已经用于 FoE/IAP 验证，烧录前必须确认是否允许擦除 Bootloader。

#### IAP / FoE Application 烧录

IAP / FoE 模式下，Flash 被划分为 Bootloader、EEPROM emulation、Application、Backup 等区域。Bootloader 先运行，检查 backup 区是否存在新固件，必要时搬运到 Application 分区，然后跳转到应用。

使用场景：

- 验证 EtherCAT FoE 远程升级。
- 模拟客户现场远程维护。
- 验证断电重启后的固件搬运和版本切换。

注意事项：

- Bootloader 需要先烧入芯片起始区域。
- Application 必须按 IAP 地址链接和烧录，不能覆盖 Bootloader。
- FoE 下载文件末尾需要带官方流程一致的 CRC32。
- 烧录器设置中要避免全片擦除导致 Bootloader 被抹掉。

### 2.4 第一次上电前检查

新人第一次接板子时，不建议直接带电机闭环运行。建议先按以下顺序检查：

1. 确认电源、电机、编码器、EtherCAT 网线、调试器连接正确。
2. 确认功率级供电和控制板供电符合硬件要求。
3. 确认当前烧录的是普通 Application 还是 IAP Application。
4. 如果需要测试 FoE，确认 Bootloader 已经烧入且 Application 链接地址正确。
5. 上电后先不要给高风险控制命令，先观察 MCU 是否正常运行。
6. 在 TwinCAT 中扫描 EtherCAT 从站，确认能识别设备和 ESI。
7. 读取 `0x6040`、`0x6041`、`0x6060`、`0x6061` 等基础对象，确认对象字典可访问。
8. 确认当前从站可以从 INIT 进入 PREOP、SAFEOP、OP。
9. 在不带负载或低风险条件下，逐步验证电流采样、编码器角度、速度反馈和 PWM 输出。

### 2.5 新人第一天建议验证流程

第一天不要急着修改控制算法，建议先完成以下闭环验证：

1. **编译验证**
   - 使用 IAR 打开工程。
   - 编译 `Debug` 配置。
   - 确认无编译错误。

2. **烧录验证**
   - 明确本次使用普通 Application 还是 IAP Application。
   - 烧录后确认程序能运行到 `main()` 主循环。
   - 若使用 IAP，确认中断向量表和 Application 起始地址符合 IAP 配置。

3. **EtherCAT 识别验证**
   - 用 TwinCAT 扫描从站。
   - 加载正确 ESI XML。
   - 确认设备可以进入 PREOP。
   - 读取基础对象字典。

4. **EtherCAT OP 验证**
   - 使用当前固件实际支持的 PDO 配置。
   - 确认可以进入 SAFEOP 和 OP。
   - 若报 `0x001E Invalid input configuration`，优先检查主站 PDO/SM 尺寸是否和从站实际对象字典一致。
   - 若报 `0x001A Synchronization error`，先区分是主站退出阶段还是下一次进入 OP 阶段。

5. **电机反馈验证**
   - 观察编码器角度是否连续变化。
   - 观察速度反馈是否合理。
   - 观察 ADC 母线电压、电流采样是否符合实际。

6. **低风险控制验证**
   - 先验证停机状态、使能状态和故障状态反馈。
   - 再验证低速或小幅度位置/速度命令。
   - 不要在未确认角度方向、电流方向和限幅前直接大电流闭环运行。

7. **FoE 升级验证**
   - 仅在确认 Bootloader 和 IAP Application 烧录流程正确后进行。
   - 使用当前脚本生成 FoE bin。
   - 通过 TwinCAT/FoE Master 下载。
   - 下载完成后确认 MCU 复位、Bootloader 搬运、Application 正常启动。

### 2.6 常用调试入口

新人调试时可以优先从以下入口下断点或观察变量：

| 目标 | 推荐入口 |
| --- | --- |
| 主循环是否运行 | `User/s03_user/main.c` 的 `while(1)` |
| EtherCAT 主循环 | `MainLoop()` |
| FoE 下载完成复位 | `FWUPDATE_GetDownloadFinished()`、`FirmwareUpdate_ResetToBootloader()` |
| FOC 中断是否进入 | `ISR_Motor0MainCtrlHandler()` |
| FOC 控制主流程 | `Motor0_CtrlProcess()` |
| 速度环 / 位置环 | `Motor0_SpdReg1ms()`、`Motor0_SpdReg()`、`Motor0_PosReg()` |
| EtherCAT 目标值映射 | `CiA402_RealMotionControl()` |
| 运行模式切换 | `Motor0_SetRunMode()` |
| CiA402 状态机 | `CiA402_StateMachine()` |
| 对象字典和 PDO | `SSC/Src/cia402appl.h`、`SSC/Src/cia402appl.c` |

### 2.7 常见上手误区

- 不要只改 `cia402appl.h/c` 里的对象字典而忘记同步 ESI XML。
- 不要用主站侧的长 PDO 配置去匹配尚未暴露对应 subindex 的旧固件。
- 不要把普通 Application 和 IAP Application 的链接地址混用。
- 不要在 Bootloader 测试板上随意全片擦除。
- 不要在未确认编码器方向、电流方向和 PWM 相序前直接提高电流或速度。
- 不要把主站退出阶段的 `0x001A Synchronization error` 直接等同于下一次进 OP 失败根因。
- 不要只看 TwinCAT 显示的 ESI 对象树，还要用在线 SDO 读取确认从站实际固件暴露了哪些对象。

### 2.8 建议的交接资料阅读顺序

建议新人按以下顺序阅读本仓库文档和代码：

1. 先读本文档第 1、2 章，了解项目是什么、怎么打开、怎么跑。
2. 再读根目录 `README.md`，了解当前工程状态、风险项和测试结论。
3. 然后看 `User/s03_user/main.c` 和 `User/s03_user/isr.c`，理解主循环和 FOC 中断。
4. 接着看 `User/s02_app/motor_ctrl.c`、`motor_SetRunMode.c`、`motor_Ecat2Ctrl.c`，理解电机控制链路和 EtherCAT 命令如何进入控制层。
5. 再看 `SSC/Src/cia402appl.h/c`，理解 CiA402 对象字典、PDO 和状态机。
6. 最后看 `SSC/Bootloader` 下的 FoE / Bootloader 文档和测试记录，理解远程升级链路。

## 3. 目录结构与代码分层

本章用于回答两个问题：代码放在哪里，以及每一层代码负责什么。新人接手时不要一开始就从某个函数深挖到底，建议先按层理解工程边界，再进入具体模块。

### 3.1 顶层目录结构

当前工程顶层目录大致如下：

```text
.
├── Dave/
│   ├── Generated/          # DAVE 生成代码，包含 ECAT_SSC、PWM、ADC、TIMER 等 APP
│   └── Model/              # DAVE APP 配置与模型文件
├── Libraries/
│   ├── CMSIS/              # CMSIS 与 XMC4800 设备头文件
│   ├── Newlib/             # Newlib syscall 支持
│   └── XMCLib/             # Infineon XMC 外设库
├── SSC/
│   ├── Src/                # EtherCAT SSC、CoE、CiA402、FoE/BOOT 相关代码
│   ├── Bootloader/         # FoE / Application 侧固件升级模块和测试记录
│   └── *.xml / *.esp       # ESI XML、SSC 配置和参考文件
├── User/
│   ├── h01_module/         # 算法模块头文件
│   ├── s01_module/         # SVPWM、PID、滤波、坐标变换等算法实现
│   ├── h02_app/            # 电机控制应用层头文件
│   ├── s02_app/            # FOC、速度/位置、保护、EtherCAT 到控制映射
│   ├── h03_user/           # 硬件初始化、中断、用户接口头文件
│   ├── s03_user/           # main、ISR、chip init、customer interface
│   └── XMC4800ServoMotor.a # 历史封装库
├── ProbeScope/             # ProbeScope / VOFA 调试接口
├── Startup/                # GCC/DAVE 启动文件
├── IAR Startup/            # IAR 启动文件
├── Debug/                  # 构建输出目录
└── XMC4800ServoMotor.*     # IAR 工程、依赖和调试配置文件
```

### 3.2 代码分层总览

推荐把工程理解成五层：

| 层级 | 主要目录 | 职责 |
| --- | --- | --- |
| 硬件与外设层 | `Dave/Generated`、`Libraries`、`User/s03_user` | 时钟、GPIO、PWM、ADC、SPI、EtherCAT ESC、定时器和中断初始化。 |
| 电机控制算法层 | `User/s01_module`、`User/h01_module` | SVPWM、PID、坐标变换、滤波、限幅等通用算法。 |
| 电机控制应用层 | `User/s02_app`、`User/h02_app` | FOC 主流程、速度环、位置环、保护、运行模式、命令接口。 |
| EtherCAT 通信层 | `SSC/Src`、`Dave/Generated/ECAT_SSC` | EtherCAT 状态机、Mailbox、CoE、SDO、PDO、FoE、BOOT。 |
| CiA402 映射层 | `SSC/Src/cia402appl.*`、`User/s02_app/motor_Ecat2Ctrl.c` | 将 CiA402 对象和运行模式映射到底层电机控制接口。 |

这五层之间的典型数据方向如下：

```text
TwinCAT / EtherCAT Master
        ↓
EtherCAT SSC / CoE / PDO / SDO
        ↓
CiA402 对象字典和状态机
        ↓
motor_Ecat2Ctrl.c / motor_SetRunMode.c
        ↓
FOC 电流环 / 速度环 / 位置环
        ↓
SVPWM / PWM / 功率级 / 电机
```

反馈方向则相反：编码器、电流、电压、故障状态等底层数据会逐级回填到 CiA402 对象，例如实际位置、实际速度、实际转矩、状态字和错误码。

### 3.3 硬件与外设层

硬件与外设层负责让芯片和外设先正确工作。新人调试硬件问题时应优先看这一层。

关键目录和文件：

| 文件 / 目录 | 说明 |
| --- | --- |
| `Dave/Generated/DAVE.c`、`DAVE.h` | DAVE APP 初始化入口，`DAVE_Init()` 会调用各外设初始化。 |
| `Dave/Generated/ECAT_SSC` | DAVE 生成的 EtherCAT SSC 底层适配。 |
| `Dave/Generated/PWM_CCU8` | PWM CCU8 相关 DAVE 生成代码。 |
| `Dave/Generated/VADC_*` | ADC / VADC 相关 DAVE 生成代码。 |
| `User/s03_user/chip_init.c` | 用户侧芯片和外设初始化封装。 |
| `User/s03_user/isr.c` | FOC 中断、过流中断等 ISR 入口。 |
| `User/s03_user/main.c` | 系统初始化和主循环。 |

新人在这一层常见的排查点：

- PWM 是否真正启动，CCU8 时钟和周期是否正确。
- ADC 是否被正确触发，采样结果是否合理。
- EtherCAT ESC 是否初始化成功，主站是否能扫描到从站。
- 编码器 / SPI 是否有时钟、片选和数据返回。
- 过流、Trap、Kill 等保护输入是否会误触发。

### 3.4 电机控制算法层

算法层提供 FOC 需要的基础算法，原则上应尽量保持独立和可复用。

关键文件：

| 文件 | 说明 |
| --- | --- |
| `User/s01_module/svpwm.c`、`svpwm.h` | SVPWM / PWM 占空比计算。 |
| `User/s01_module/pid.c`、`pid.h` | PID / PI 调节器。 |
| `User/s01_module/coordinate_transform.c`、`coordinate_transform.h` | Clarke / Park 等坐标变换。 |
| `User/s01_module/filter.c`、`filter.h` | 一阶低通等滤波功能。 |
| `User/s01_module/math.c`、`math.h` | 数学辅助函数。 |

这一层的修改原则：

- 修改算法前先确认数据格式，例如 Q8、Q12、Q15、Q22。
- 不要在算法函数里直接耦合 EtherCAT 对象或主站逻辑。
- 涉及电流环、速度环、位置环稳定性的改动，需要低电压、低电流、低速度逐步验证。

### 3.5 电机控制应用层

应用层是电机控制开发最常进入的区域。它把目标值、运行模式、保护状态和底层 FOC 算法连接起来。

关键文件：

| 文件 | 说明 |
| --- | --- |
| `User/s02_app/motor_ctrl.c` | FOC 控制主流程，包含角度、采样、电流环、速度环、位置环等。 |
| `User/s02_app/motor_ctrlInit.c` | 电机控制参数和状态初始化。 |
| `User/s02_app/motor_SetRunMode.c` | 控制模式设置、上电校零、PP/PV/CSP/CSV/CST 等接口。 |
| `User/s02_app/motor_Ecat2Ctrl.c` | EtherCAT / CiA402 目标值到底层控制接口的转换。 |
| `User/s02_app/protect.c` | 母线电压、过流、堵转、缺相、温度等保护逻辑。 |
| `User/s02_app/position_set.c` | 位置命令和位置环相关处理。 |
| `User/s02_app/speed_set.c` | 速度命令和速度设定相关处理。 |
| `User/s02_app/timer_event.c` | 1 ms / 5 ms / 50 ms 等低优先级周期任务。 |

这一层的典型开发任务：

- 调整速度环或位置环参数。
- 修改运行模式下目标值如何下发。
- 增加 PP 轨迹规划、速度限幅、转矩限幅。
- 增加或修改保护策略。
- 处理模式切换时目标突变、猛转、积分残留等问题。

### 3.6 EtherCAT 通信层

EtherCAT 通信层负责从站协议、邮箱、对象访问和周期数据交换。新人开发 EtherCAT 功能时，必须同时关注固件对象字典和 ESI XML。

关键文件：

| 文件 | 说明 |
| --- | --- |
| `SSC/Src/ecat_def.h` | SSC 功能开关，如 CoE、FoE、BOOT、PDO 等。 |
| `SSC/Src/ecatslv.c`、`ecatslv.h` | EtherCAT 从站状态机和状态切换。 |
| `SSC/Src/mailbox.c`、`mailbox.h` | Mailbox 服务分发，CoE / FoE 等入口。 |
| `SSC/Src/ecatcoe.c`、`ecatcoe.h` | CoE 协议处理。 |
| `SSC/Src/sdoserv.c`、`sdoserv.h` | SDO 服务处理。 |
| `SSC/Src/objdef.c`、`objdef.h` | 对象字典访问和对象描述处理。 |
| `SSC/Src/ecatfoe.c`、`ecatfoe.h` | FoE 协议处理。 |
| `SSC/Src/foeappl.c`、`foeappl.h` | FoE 应用层回调。 |

这一层的典型问题：

- 主站能扫描到从站，但无法进入 SAFEOP 或 OP。
- PDO 长度与 SyncManager 长度不匹配。
- ESI XML 中显示的对象和固件在线 SDO 读取不一致。
- 主站写 PDO mapping 时返回 SDO abort。
- BOOT / FoE 下载状态切换不完整。

### 3.7 CiA402 应用映射层

CiA402 映射层是 EtherCAT 从站和电机控制之间的桥。它既要符合 CiA402 标准，又要反映真实电机状态。

关键文件：

| 文件 | 说明 |
| --- | --- |
| `SSC/Src/cia402appl.h` | CiA402 对象结构体、对象描述、PDO mapping、默认值。 |
| `SSC/Src/cia402appl.c` | CiA402 初始化、状态机、输入输出 PDO 映射、对象读写回调。 |
| `User/s02_app/motor_Ecat2Ctrl.c` | 将 CiA402 对象值转换为底层控制目标。 |
| `User/h02_app/motor_Ecat2Ctrl.h` | 反馈值和故障映射宏定义。 |

新人修改 CiA402 相关功能时应注意：

- `0x6040` / `0x6041` 是主站控制和状态反馈的核心。
- `0x6060` / `0x6061` 是模式设定和模式反馈的核心。
- `0x607A`、`0x60FF`、`0x6071` 分别对应目标位置、目标速度、目标转矩。
- `0x6064`、`0x606C`、`0x6077` 等实际值需要从真实电机状态回填。
- 修改对象字典后，应同步 C 代码、PDO mapping、默认值、ESI XML 和主站配置。

### 3.8 FoE / Bootloader 相关目录

FoE / Bootloader 功能分为两部分：协议侧在 `SSC/Src`，应用侧固件写入在 `SSC/Bootloader`。

关键文件：

| 文件 | 说明 |
| --- | --- |
| `SSC/Src/ecatfoe.c` | FoE 协议状态机。 |
| `SSC/Src/foeappl.c` | FoE 写请求、数据块接收和应用层回调。 |
| `SSC/Src/bootmode.c` | BOOT 状态相关回调。 |
| `SSC/Bootloader/firmwareupdate_SSC.c` | 接收 FoE 数据、写 backup、CRC 校验、设置下载完成标志。 |
| `SSC/Bootloader/flashprog.c` | Flash 擦写、写入、关闭和 CRC32 工具。 |
| `SSC/Bootloader/FoE/GenerateFoEImage.ps1` | 生成带 CRC32 的 FoE 下载文件。 |

这一块后续会在第 10 章单独展开。新人这里只需要先记住：FoE 下载不是直接覆盖正在运行的应用，而是先写 backup 分区，再复位进入 Bootloader，由 Bootloader 校验并搬运到 Application 分区。

### 3.9 新增功能时的改动边界

不同类型需求应优先改不同层：

| 需求 | 优先修改位置 |
| --- | --- |
| 调整电流环、速度环、位置环 | `User/s02_app/motor_ctrl.c`、`User/s01_module/pid.c` |
| 修改运行模式目标值 | `User/s02_app/motor_SetRunMode.c`、`motor_Ecat2Ctrl.c` |
| 新增保护逻辑 | `User/s02_app/protect.c` |
| 新增 SDO 对象 | `SSC/Src/cia402appl.h/c`，并同步 ESI XML |
| 修改 PDO 映射 | `SSC/Src/cia402appl.h/c`、ESI XML、TwinCAT 配置 |
| 修改 FoE 升级逻辑 | `SSC/Src/foeappl.c`、`SSC/Bootloader/firmwareupdate_SSC.c` |
| 修改底层外设配置 | DAVE APP、`Dave/Generated`、`User/s03_user/chip_init.c` |

## 4. 系统启动与主循环

本章用于说明固件从上电到进入主循环，再到周期性执行 EtherCAT 和电机控制任务的过程。新人调试“程序有没有跑起来”“为什么 EtherCAT 状态不变”“为什么电机控制不执行”时，应优先阅读本章。

### 4.1 启动入口

系统入口文件是：

```text
User/s03_user/main.c
```

典型启动顺序如下：

1. 芯片复位后进入启动文件，完成运行环境初始化。
2. 跳转到 `main()`。
3. `main()` 调用 `DAVE_Init()` 初始化 DAVE APP 和底层外设。
4. 初始化 EtherCAT / CiA402 相关对象。
5. 初始化 PWM、FOC 参数、角度传感器、系统定时器和中断。
6. 启动 CCU8 PWM 定时器。
7. 进入 `while(1)` 主循环。

### 4.2 `DAVE_Init()` 的作用

`DAVE_Init()` 是 DAVE 生成代码的总初始化入口，位于 `Dave/Generated/DAVE.c`。它会按 DAVE APP 配置初始化本工程使用的外设和中间件。

本项目中与 `DAVE_Init()` 相关的主要能力包括：

- 时钟和 CPU 控制相关配置。
- GPIO / DIGITAL_IO 初始化。
- VADC / ADC 相关配置。
- PWM_CCU8 相关配置。
- TIMER / SYSTIMER 相关配置。
- SPI_MASTER 相关配置。
- ECAT_SSC EtherCAT 从站底层配置。
- E_EEPROM_XMC4 等 DAVE APP 配置。

如果 `DAVE_Init()` 返回失败，程序会停在错误处理路径，不会继续进入正常主循环。因此新人遇到“程序没有跑起来”时，要先确认 `DAVE_Init()` 返回值。

### 4.3 启动阶段关键初始化

`DAVE_Init()` 成功后，主程序还会继续做应用层初始化。当前工程中需要重点关注以下动作：

| 初始化动作 | 作用 |
| --- | --- |
| `CiA402_Init()` | 初始化 CiA402 轴对象和对象字典相关状态。 |
| `APPL_GenerateMapping()` | 生成当前 PDO 输入 / 输出长度。 |
| `PWM_M0_TimerInit()` | 初始化电机 PWM 定时器相关参数。 |
| `Motor0_InitPar()` | 初始化电机控制参数、运行状态和控制环参数。 |
| 中断配置 | 使能 PWM 控制中断、Trap / 过流中断等。 |
| `SYSTIMER_StartTimer()` | 启动 1 ms 系统节拍。 |
| `PWM_M0_Start()` | 启动 CCU8 PWM 计数器。 |
| 编码器初始化 | 初始化 MU200 / MU128 等角度传感器接口。 |

这里要区分两件事：

- PWM 定时器启动不等于功率级一定发波，实际输出还受运行状态、保护状态、启动流程和 PWM 输出使能控制。
- CiA402 初始化完成不等于 EtherCAT 已经进入 OP，主站状态切换仍由 EtherCAT SSC 状态机和主站配置决定。

### 4.4 主循环结构

主循环是一个永久 `while(1)`。它同时承担 EtherCAT 协议栈运行、FoE 下载完成检测、1 ms 低优先级任务调度和电机启停状态机处理。

主循环核心任务如下：

1. 调用 `MainLoop()` 处理 EtherCAT SSC 协议栈。
2. 检查 FoE 固件下载是否完成。
3. 根据 1 ms 标志执行低优先级周期任务。
4. 下发位置 / 速度命令。
5. 执行运行模式任务。
6. 根据电机状态调用 `Motor0_Start()` 或 `Motor0_Stop()`。

可以把主循环简化理解为：

```text
while (1)
{
    MainLoop();                         // EtherCAT SSC
    check FoE download finished;         // FoE / Bootloader

    if (1ms flag)
    {
        background ADC;
        Timer0_Event();
        Motor0_PosSetCmd();
        Motor0_SpdSetCmd();
        Motor0_SetRunMode();
        Motor0_Start() / Motor0_Stop();
    }
}
```

### 4.5 EtherCAT 主循环 `MainLoop()`

`MainLoop()` 是 EtherCAT SSC 的核心循环入口。主循环每轮都会先调用它，用于处理：

- EtherCAT 状态机。
- Mailbox 通信。
- CoE / SDO 请求。
- PDO 输入输出数据交换。
- FoE 数据分发。
- 主站状态切换请求。

因此，如果 `MainLoop()` 长时间不被调用，EtherCAT 主站可能无法正常完成状态切换或周期通信。

调试建议：

- 若 TwinCAT 扫描不到从站，先看底层 ESC 和硬件链路。
- 若能扫描但无法进 PREOP / SAFEOP / OP，重点看 `MainLoop()`、`ecatslv.c`、`mailbox.c`、PDO 长度和 ESI 配置。
- 若 SDO 能读写但 PDO 不对，重点看 `APPL_GenerateMapping()`、`APPL_InputMapping()`、`APPL_OutputMapping()` 和 ESI XML。

### 4.6 FoE 下载完成后的复位流程

当前工程已接入 FoE / Bootloader 升级流程。主循环中会检查：

```text
FWUPDATE_GetDownloadFinished()
```

如果 FoE 固件下载完成，主循环会调用：

```text
FirmwareUpdate_ResetToBootloader()
```

该流程的作用是复位 MCU，让 Bootloader 在下一次启动时检查 backup 分区，并在 CRC 校验通过后把新固件搬运到 Application 分区。

需要注意：

- FoE 下载完成标志来自 `SSC/Bootloader/firmwareupdate_SSC.c`。
- 下载完成后的状态切换触发点与 `APPL_StopMailboxHandler()` 相关。
- Application 复位后不是自己搬运固件，而是由 Bootloader 完成搬运。
- 如果下载后不复位，要检查下载完成标志是否置位、`APPL_StopMailboxHandler()` 是否被调用、主循环是否还在运行。

### 4.7 1 ms 系统节拍

系统通过 SYSTIMER 产生 1 ms 节拍。节拍中断会置位：

```text
Systick1msFlag
```

主循环检测到该标志后清零，并执行一组低优先级周期任务。这些任务不在 FOC PWM 中断里执行，主要用于慢速监控、保护、命令更新和状态机处理。

1 ms 周期中主要执行：

- 后台 ADC 读取。
- `Timer0_Event()`。
- `Motor0_PosSetCmd()`。
- `Motor0_SpdSetCmd()`。
- `Motor0_SetRunMode()`。
- `Motor0_Start()` / `Motor0_Stop()` 状态处理。

### 4.8 `Timer0_Event()` 的作用

`Timer0_Event()` 位于：

```text
User/s02_app/timer_event.c
```

它负责低优先级周期任务调度，内部会按 1 ms、5 ms、50 ms 等节拍执行不同任务。

典型任务包括：

- 速度环 1 ms 任务。
- 速度滤波。
- 停机计时。
- 母线电压保护。
- 上电校零相关处理。
- 软件过流 / 缺相状态清除。
- 功率故障清除。
- LED 告警。
- 温度保护。

调试时要注意：`Timer0_Event()` 不是 FOC 主中断。它适合放低频任务，不适合放必须在 PWM 周期内精确执行的电流环计算。

### 4.9 电机启停状态机

当前主循环会根据 `Motor0_stcRunPar.u8Status` 判断是否调用启动或停机流程：

| 状态 | 主循环动作 |
| --- | --- |
| `MOTOR_INIT` | 调用 `Motor0_Start()` |
| `MOTOR_STOPPING` | 调用 `Motor0_Stop()` |
| 其他状态 | 保持当前状态 |

这套状态机是原电机控制框架的一部分。后续把 CiA402 状态机与真实电机状态绑定时，应优先确认这套原有状态机已经做了哪些初始化和清理，避免在 CiA402 状态切换中重复初始化或漏掉必要清理。

### 4.10 FOC 中断与主循环的关系

FOC 控制主流程不在主循环中直接执行，而是在 PWM 控制中断中执行。入口是：

```text
User/s03_user/isr.c
ISR_Motor0MainCtrlHandler()
```

FOC 中断中主要执行：

- 按当前扇区读取相电流。
- 更新当前控制模式。
- 调用 `Motor0_CtrlProcess()` 执行 FOC 主流程。
- 可选执行 ClassB 检查。
- 记录 FOC 耗时估计值。
- 可选执行 ProbeScope 采样。

主循环和 FOC 中断的关系可以理解为：

```text
主循环 / 1ms 任务：更新目标值、模式、保护和状态
FOC PWM 中断：按高频周期执行采样、闭环控制和 PWM 更新
```

不要把耗时较长的通信、Flash 写入、复杂字符串处理或低频监控任务放到 FOC 中断中。FOC 中断应尽量保持确定性和短耗时。

### 4.11 当前未启用或弱启用的功能

当前工程中有些功能保留了代码，但不是当前主要启用路径：

| 功能 | 当前状态 |
| --- | --- |
| 软件看门狗 | `WATCHDOG_Start()` 和 `Watchdog_Handler()` 相关逻辑处于注释或未启用状态。 |
| ClassB / IEC60730 | 总开关当前为关闭状态，相关代码路径保留。 |
| ProbeScope / VOFA | 代码保留，但当前主要调试方式更偏向 TwinCAT 和实机测量。 |
| 部分 SPI 角度读取路径 | 代码中存在历史注释和调试痕迹，调试前应确认当前实际使用的角度读取路径。 |

新人不要看到代码存在就默认功能已启用。判断一个功能是否启用，应同时看宏定义、初始化流程、工程文件是否编译、运行时是否被调用。

### 4.12 启动与主循环排查清单

遇到系统不运行、EtherCAT 不通信或电机不响应时，可以按以下顺序排查：

1. `DAVE_Init()` 是否返回成功。
2. 程序是否进入 `while(1)` 主循环。
3. `MainLoop()` 是否持续执行。
4. `Systick1msFlag` 是否每 1 ms 置位。
5. `Timer0_Event()` 是否被调用。
6. `ISR_Motor0MainCtrlHandler()` 是否进入。
7. `Motor0_CtrlProcess()` 是否执行。
8. `Motor0_stcRunPar.u8Status` 当前处于什么状态。
9. 是否存在 `Motor0_stcRunPar.u32ErrorType` 故障。
10. EtherCAT 是否进入 OP，PDO 是否在周期更新。
11. CiA402 目标值是否进入 `CiA402_RealMotionControl()`。
12. `motor_Ecat2Ctrl.c` 是否把目标值传给底层控制接口。

### 4.13 本章关键结论

- `main.c` 负责系统初始化、EtherCAT 主循环、FoE 完成检测和 1 ms 低优先级任务。
- `MainLoop()` 必须持续运行，否则 EtherCAT 状态机和邮箱通信会异常。
- FOC 高频控制在 `ISR_Motor0MainCtrlHandler()` 中，不在主循环中。
- 1 ms 任务负责慢速命令、保护、状态机和模式处理。
- FoE 下载完成后，Application 复位进入 Bootloader，由 Bootloader 搬运固件。
- 判断功能是否启用时，要同时看宏定义、初始化、工程编译项和实际调用路径。

## 5. FOC 电机控制链路

本章用于说明电机控制从采样到发波的完整链路。新人后续要调电流环、速度环、位置环、SVPWM、编码器或保护逻辑时，应先理解本章。

### 5.1 FOC 控制入口

当前 FOC 高频控制入口位于：

```text
User/s03_user/isr.c
ISR_Motor0MainCtrlHandler()
```

该中断由 PWM 控制节拍触发，是电机控制最核心的实时入口。它主要执行：

1. 读取相电流采样值。
2. 更新当前控制模式。
3. 调用 `Motor0_CtrlProcess()` 执行 FOC 主流程。
4. 记录 FOC 耗时估计值。
5. 在宏启用时执行 ClassB 检查和 ProbeScope 采样。

新人调试“电机为什么不动”时，第一步应确认这个中断是否持续进入；如果中断不进，后续电流环、速度环、位置环都不会执行。

### 5.2 FOC 主流程

FOC 主流程位于：

```text
User/s02_app/motor_ctrl.c
Motor0_CtrlProcess()
```

从代码结构看，可以把一次 FOC 控制周期理解为：

```text
PWM 中断触发
    ↓
读取当前相电流
    ↓
读取 / 更新角度传感器数据
    ↓
计算速度和电角度
    ↓
执行位置环、速度环、电流环相关处理
    ↓
坐标变换
    ↓
SVPWM / PWM 比较值更新
    ↓
等待下一个 PWM 周期
```

其中，电流环是最高实时性路径，必须跟随 PWM 控制周期执行；速度环和位置环虽然也在控制链路内，但其更新频率和限幅逻辑需要结合当前代码实际调用位置理解。

### 5.3 采样链路

采样链路主要涉及以下内容：

| 模块 | 作用 |
| --- | --- |
| `ADC_M0_ReadCurrentAd()` | 在 PWM 中断中按当前扇区读取相电流。 |
| `Adc_M0_CurrentCalculate()` | 根据 ADC 结果计算当前电流量。 |
| 后台 ADC 读取 | 在 1 ms 主循环任务中读取母线电压等慢速量。 |
| `protect.c` | 使用电压、电流、温度等量进行保护判断。 |

电流采样和母线电压采样的实时性要求不同：

- 相电流采样与 FOC 强相关，应跟随 PWM 周期。
- 母线电压、温度等慢速量通常放在 1 ms、5 ms 或 50 ms 任务中处理。

调试建议：

- 如果电流环异常，先确认 ADC offset、采样窗口、扇区选择和电流方向。
- 如果保护误触发，先确认采样值是否真实反映硬件电压 / 电流。
- 不要在不确认采样方向和电流比例系数前提高电流限幅。

### 5.4 角度与速度链路

角度和速度是 FOC 闭环运行的基础。当前工程中角度传感器数据会进入 `Motor0_stcAngleSensor` 相关结构体，并用于电角度、机械角度和速度计算。

典型路径如下：

```text
编码器 / 角度传感器
    ↓
读取原始角度
    ↓
机械角度 / 多圈角度处理
    ↓
速度计算
    ↓
电角度线性化 / 校正
    ↓
FOC 坐标变换和位置反馈
```

常见关键变量：

| 变量 | 说明 |
| --- | --- |
| `Motor0_stcAngleSensor.i32MechAngleValue` | 机械位置反馈，常用于位置实际值。 |
| `Motor0_stcAngleSensor.i32Q8_SpeedCalculateHz` | 角度传感器计算得到的速度。 |
| `Motor0_stcRunPar.i32Q8_EstimWmHz` | FOC 内部使用的速度估计值。 |
| `Motor0_stcRunPar.i32Q22_ElecAngle` | FOC 使用的电角度。 |

调试角度问题时，建议依次确认：

1. 原始角度是否随电机转动连续变化。
2. 机械角度方向是否符合控制方向。
3. 电角度与相序是否匹配。
4. 速度反馈是否抖动或符号错误。
5. 上电校零是否成功。

### 5.5 坐标变换与 SVPWM

FOC 依赖坐标变换和 SVPWM 生成最终 PWM 输出。

相关文件：

| 文件 | 说明 |
| --- | --- |
| `User/s01_module/coordinate_transform.c` | Clarke / Park 等坐标变换相关实现。 |
| `User/s01_module/svpwm.c` | SVPWM 占空比计算。 |
| `User/s02_app/motor_ctrl.c` | 调用坐标变换、电流环和 PWM 更新的主流程。 |

控制链路可以简化为：

```text
三相电流 Iu/Iv/Iw
    ↓
Clarke / Park
    ↓
Id / Iq
    ↓
电流 PI
    ↓
Vd / Vq
    ↓
反 Park / SVPWM
    ↓
PWM 比较值 U/V/W
```

SVPWM 或坐标变换相关问题常见表现：

- 电机抖动或无力。
- 电流波形畸变。
- 某一相占空比异常。
- 方向与目标相反。
- 低速不稳定或高负载下失稳。

修改这部分前应优先保留可回退版本，并用低压、限流、小速度验证。

### 5.6 电流环

电流环是 FOC 最内层闭环，主要控制 `Id` 和 `Iq`。

常见变量：

| 变量 | 说明 |
| --- | --- |
| `Motor0_stcIdqRef.i32Q8_Xd` | d 轴电流目标。 |
| `Motor0_stcIdqRef.i32Q8_Xq` | q 轴电流目标。 |
| `Motor0_stcPidQ12_IdReg` | d 轴电流 PI 参数和状态。 |
| `Motor0_stcPidQ12_IqReg` | q 轴电流 PI 参数和状态。 |

转矩控制最终通常会转换为 `Iq` 目标，因此 CST 模式、电流限幅、转矩限幅都与 q 轴电流链路相关。

调试建议：

- 先确认电流采样 offset 正确。
- 再确认电流方向和坐标变换方向。
- 然后调电流环 PI。
- 最后再开放速度环或位置环。

### 5.7 速度环

速度环主要位于：

```text
User/s02_app/motor_ctrl.c
Motor0_SpdReg()
Motor0_SpdReg1ms()
```

当前工程中速度环相关处理包含：

- 速度反馈滤波。
- 速度 PI 参数更新。
- 多段 PID / 参数线性插值相关逻辑。
- 速度输出限幅。
- 速度环输出作为电流环 `Iq` 目标的一部分。

速度环典型链路：

```text
目标速度
    ↓
速度误差
    ↓
速度 PI
    ↓
限幅 / 功率限制
    ↓
Iq 目标
    ↓
电流环
```

调试速度环时应优先确认：

- 目标速度单位是否和内部单位一致。
- 速度反馈方向是否正确。
- 速度反馈滤波是否过慢或过快。
- 速度 PI 输出是否被限幅。
- 是否存在位置环或 EtherCAT 模式覆盖速度目标。

#### 5.7.1 速度指令输入与加减速斜坡

速度命令进入速度 PI 前，并不是直接使用主站或位置环给出的瞬时命令，而是经过 `Motor0_SpdReg1ms()` 做 1 ms 周期的目标速度斜坡处理。该设计的目的，是限制速度目标变化率，避免目标速度阶跃直接进入速度 PI，造成电流冲击、机械冲击或位置模式下的突变。

当前速度斜坡相关入口和变量：

| 环节 | 变量 / 函数 | 格式 / 单位 | 说明 |
| --- | --- | --- | --- |
| 原始速度命令 | `Motor0_stcRunPar.i32CmdSpdRpm` | Q0 rpm | 有符号速度命令。速度模式下来自 `Set_Spd`，位置模式下来自位置环输出。 |
| 速度命令限幅 | `i32CmdSpdRpmMax` / `i32CmdSpdRpmMin` | Q0 rpm | 在 `speed_set.c` 中对 `i32CmdSpdRpm` 做绝对值限幅。 |
| 速度命令换算 | `Motor0_stcRunPar.i32Q8_CmdSpdHz` | Q8 Hz | `i32CmdSpdRpm * 256 / 60`，rpm 转 Hz 后放大 256 倍。 |
| 斜坡使能 | `Motor0_stcRunPar.u8ChangeSpeedEn` | bool | 为 1 时按加减速斜坡更新目标；为 0 时目标速度直接跟随命令。 |
| 斜坡内部状态 | `Motor0_stcRunPar.i32Q22_TargetSpeedWmHz` | Q22 Hz | 用更高精度保存斜坡累加目标。 |
| 速度环目标 | `Motor0_stcRunPar.i32Q8_TargetSpeedWmHz` | Q8 Hz | 速度 PI 实际使用的目标速度。 |
| 加速步进 | `Motor0_stcRunPar.i32Q22_TargetWmIncTs` | Q22 Hz / ms | 每 1 ms 允许增加的速度目标量。 |
| 减速步进 | `Motor0_stcRunPar.i32Q22_TargetWmDecTs` | Q22 Hz / ms | 每 1 ms 允许减小的速度目标量。 |
| 目标转速镜像 | `Motor0_stcRunPar.i32TargetSpdRpm` | Q0 rpm | `i32Q8_TargetSpeedWmHz * 60 >> 8`，供 rpm 侧逻辑观察或限幅使用。 |

正常未触发功率/速度限速时，斜坡逻辑如下：

```text
i32CmdSpdRpm
    ↓  rpm * 256 / 60
i32Q8_CmdSpdHz
    ↓  与 i32Q8_TargetSpeedWmHz 比较
如果命令目标更高：i32Q22_TargetSpeedWmHz += i32Q22_TargetWmIncTs
如果命令目标更低：i32Q22_TargetSpeedWmHz -= i32Q22_TargetWmDecTs
如果差值小于一个步进：直接贴合 i32Q8_CmdSpdHz
    ↓  Q22 >> 14
i32Q8_TargetSpeedWmHz
    ↓
Motor0_SpdReg() 速度 PI
```

这里的 `>> 14` 来自 Q 格式差异：斜坡内部使用 Q22 Hz，速度 PI 目标使用 Q8 Hz，`22 - 8 = 14`。因此：

```text
i32Q8_TargetSpeedWmHz = i32Q22_TargetSpeedWmHz >> 14
i32Q22_TargetSpeedWmHz = i32Q8_CmdSpdHz << 14
```

加减速参数的来源和含义：

| 变量 | 设置位置 | 量纲说明 |
| --- | --- | --- |
| `ui_M0_f32SpdAccHz` / `ui_M0_f32SpdDecHz` | 初始化参数 | Hz/s，即每秒允许变化的机械转速频率。 |
| `i32Q22_TargetWmIncTs = Q22(ui_M0_f32SpdAccHz / 1000)` | `motor_ctrlInit.c` | 1 ms 周期下的加速步进，单位 Q22 Hz/ms。 |
| `i32Q22_TargetWmDecTs = Q22(ui_M0_f32SpdDecHz / 1000)` | `motor_ctrlInit.c` | 1 ms 周期下的减速步进，单位 Q22 Hz/ms。 |
| PP 模式 `acc / dec` | `Motor_SetPpTarget*()` | 外部传入通常按 rpm/s，代码中先 `/60` 转为 Hz/s，再 `/1000` 得到每 ms 步进。 |

功率/速度限速参与时，`Motor0_SpdReg1ms()` 会先调用：

```text
Motor_PowerSpdLimt(...)
```

然后根据限速模式选择目标来源：

| 场景 | 目标来源 | 说明 |
| --- | --- | --- |
| `u8PowerSpdLimitEn == 0` | `i32Q8_CmdSpdHz` | 未启用功率限速，按命令速度做加减速斜坡。 |
| `u8PowerSpdLimitMode == POWER_LIMIT_BY_CURRENT_DOWN` | `i32Q8_CmdSpdHz` | 功率限制通过降低电流上限处理，速度目标仍按命令斜坡跟随。 |
| 速度下降限速模式 | `Motor0_stcPowerSpdLimit.i32Q8_TargetSpdHz` | 功率限制器输出新的 Q8 Hz 目标速度，斜坡会向该限速目标靠近。 |
| `u8ChangeSpeedEn == 0` | `i32Q8_CmdSpdHz` | 不做斜坡，`i32Q8_TargetSpeedWmHz` 直接等于命令速度。 |

当前代码里有一个需要重点验证的风险点：功率限速分支中存在 `u32CmdSpdRpm` 和 `i32TargetSpdRpm` 的比较。`u32CmdSpdRpm` 是 `ABS(i32CmdSpdRpm)`，负转速时符号信息已经丢失，因此反向运行或负转速限速切换时可能出现目标突变。后续调试反向转动、CSV/CSP 反向运动或 PP 反向轨迹时，应重点观察：

- `i32CmdSpdRpm`
- `u32CmdSpdRpm`
- `i32Q8_CmdSpdHz`
- `i32Q22_TargetSpeedWmHz`
- `i32Q8_TargetSpeedWmHz`
- `i32TargetSpdRpm`
- `Motor0_stcPowerSpdLimit.i32Q8_TargetSpdHz`
- `u8Mode1TargetSpdLimitFlg`

验证斜坡是否正确时，不要只看 `i32CmdSpdRpm`。真正进入速度 PI 的目标是 `i32Q8_TargetSpeedWmHz`，它才是和 `i32Q8_EstimWmHzf` 做差得到 `TempSpeedError` 的变量。

### 5.8 位置环

位置环主要位于：

```text
User/s02_app/motor_ctrl.c
Motor0_PosReg()
```

位置环典型链路：

```text
目标位置
    ↓
位置反馈
    ↓
位置误差
    ↓
位置环输出速度目标
    ↓
速度环
    ↓
电流环
```

当前 PP / CSP 等位置类模式会最终影响位置目标。需要特别注意的是：

- 位置环输出一般会进入速度链路。
- 如果目标位置在模式切换时突然变化，电机可能出现猛转。
- 因此模式切换时通常需要把目标值初始化为当前实际位置。
- PP 模式还需要轨迹规划，不能只把最终目标直接塞给位置环。

#### 5.8.1 位置环到速度环的量纲传递

当前位置类控制的有效路径可以按“位置对象 -> Q19 机械位置 -> Q15 位置误差 -> rpm 速度命令 -> Q8 Hz 速度目标 -> Q8 电流目标”理解。

典型数据路径如下：

```text
EtherCAT 0x607A Target Position
    ↓
Motor_SetPpTarget() / Motor_SetCspTarget()
    ↓
Set_MechPos
    ↓
FOC_POS 分支
    ↓
Motor0_stcPosSet.i32PosAngleTargetValue
    ↓
Motor0_PosReg()
    ↓
Motor0_stcPidQ15_PosReg.i32_Out
    ↓
Motor0_stcRunPar.i32CmdSpdRpm
    ↓
speed_set.c 速度命令限幅与换算
    ↓
Motor0_stcRunPar.i32Q8_CmdSpdHz
    ↓
Motor0_SpdReg1ms()
    ↓
Motor0_stcRunPar.i32Q8_TargetSpeedWmHz
    ↓
Motor0_SpdReg()
    ↓
Motor0_stcIdqRef.i32Q8_Xq
```

关键变量、单位和格式：

| 环节 | 变量 / 对象 | 当前格式 | 量纲说明 |
| --- | --- | --- | --- |
| EtherCAT 目标位置 | `0x607A Target Position` / `axis->Objects.objTargetPosition` | `INT32`，当前代码按 Q19 机械位置使用 | 1 圈 = `524288` = `2^19`。 |
| PP/CSP 入口 | `Set_MechPos` | `float` | `TargetPosition / 524288.0f`，单位为机械圈数，`1.0` 表示 1 圈。 |
| 位置环目标 | `Motor0_stcPosSet.i32PosAngleTargetValue` | Q19 | 由 `Q19(Set_MechPos)` 得到，单位为机械位置。 |
| 位置反馈 | `Motor0_stcAngleSensor.i32MechAngleValue` | Q19 | 机械实际位置，需和目标位置使用同一零点、方向和圈数定义。 |
| 位置误差 | `TempPosError` | Q15 机械圈 | 当前代码为 `(target_q19 - actual_q19) / Q4(1)`，即 Q19 右移 4 位得到 Q15。注意代码旁注里“Q19→Q8”的说法不应作为当前量纲依据。 |
| 位置 PI 参数 | `Motor0_stcPidQ15_PosReg.i32QN_Kp/Ki` | Q15 | 初始化位于 `motor_ctrlInit.c`，`Pid_Pos(..., 15)` 按 Q15 参数计算。 |
| 位置环输出 | `Motor0_stcPidQ15_PosReg.i32_Out` | Q0 rpm | 当前有效代码把该输出赋给 `Motor0_stcRunPar.i32CmdSpdRpm`，因此后级按有符号 rpm 速度命令解释。 |
| 速度命令 | `Motor0_stcRunPar.i32CmdSpdRpm` | Q0 rpm | 有符号转速命令，正负号表示方向；随后会做最大/最小转速限幅。 |
| 无符号速度命令 | `Motor0_stcRunPar.u32CmdSpdRpm` | Q0 rpm | `ABS(i32CmdSpdRpm)`，用于部分限幅/状态逻辑。负转速场景要注意符号信息已经丢失。 |
| 速度命令 Hz | `Motor0_stcRunPar.i32Q8_CmdSpdHz` | Q8 Hz | `i32CmdSpdRpm * 256 / 60`，即 rpm 转 rps/Hz 后左移 8 位。 |
| 斜坡内部目标 | `Motor0_stcRunPar.i32Q22_TargetSpeedWmHz` | Q22 Hz | 速度斜坡内部累加量；转换到 Q8 时使用 `>> 14`，因为 Q22 到 Q8 相差 14 bit。 |
| 速度环目标 | `Motor0_stcRunPar.i32Q8_TargetSpeedWmHz` | Q8 Hz | 速度 PI 的闭环目标。 |
| 速度反馈 | `Motor0_stcRunPar.i32Q8_EstimWmHzf` | Q8 Hz | 由 `i32Q8_SpeedCalculateHz` 滤波得到，和速度目标同量纲。 |
| 速度误差 | `TempSpeedError` | Q8 Hz | `i32Q8_TargetSpeedWmHz - i32Q8_EstimWmHzf`。 |
| 速度 PI 输出 | `Motor0_stcPidQ15_SpdReg.i32_Out` | Q8 电流 / Iq 目标 | 赋给 `Motor0_stcIdqRef.i32Q8_Xq`，进入电流环。 |

需要特别注意两点：

1. `Motor0_PosReg()` 中有一行被注释掉的替代路径：`i32Q8_CmdSpdHz = -Motor0_stcPidQ15_PosReg.i32_Out`。这表示历史上曾考虑让位置环直接输出 Q8 Hz，并因为编码器方向差异取反；但当前生效路径是写 `i32CmdSpdRpm`，再由 `speed_set.c` 统一换算到 Q8 Hz。
2. 因为位置环输出当前被解释为 rpm，所以位置 PI 输出限幅 `i32_OutMax/i32_OutMin` 也应按 rpm 配置。`Motor_SetPpTarget()`、`Motor_PpApplySpeedLimit()` 中对 `Motor0_stcPidQ15_PosReg` 输出限幅的设置，应和 `ProfileVelocity`、`ui_M0_i32SpdRpmMax` 的单位保持一致。

当前代码中已经存在 `Motor_SetPpTarget0()`、`Motor_SetPpTarget1()` 等 PP 轨迹规划实验函数，用于和旧 `Motor_SetPpTarget()` 做对比验证。新人接手时不要直接认为实验函数已经是最终产品路径，应先确认当前 `motor_Ecat2Ctrl.c` 实际调用的是哪个接口。

### 5.9 限幅与保护

FOC 控制不是只靠环路输出，还必须经过限幅和保护约束。

相关文件：

| 文件 | 说明 |
| --- | --- |
| `User/s02_app/limitation.c` | 电流、速度、功率等限幅相关逻辑。 |
| `User/s02_app/power_speed_limitation.c` | 功率和速度限制相关处理。 |
| `User/s02_app/protect.c` | 过压、欠压、过流、堵转、缺相、温度等保护。 |

常见保护方向：

- DC 母线过压 / 欠压。
- 软件过流。
- 硬件过流 / Trap。
- 堵转、失步、缺相。
- IPM 或功率级温度异常。

调试控制效果时，不要只看 PI 输出，也要同时看限幅和保护状态。如果环路输出一直达不到目标，可能不是 PID 问题，而是限幅、保护或状态机没有允许输出。

### 5.10 FOC 调试建议

建议按以下顺序调试：

1. 确认 PWM 输出频率和死区正确。
2. 确认 ADC 电流采样值和方向正确。
3. 确认编码器角度、机械角度、电角度正确。
4. 低电压低电流验证电流环。
5. 再验证速度环。
6. 再验证位置环。
7. 最后接入 EtherCAT 模式下的目标值下发。

遇到异常时，优先判断问题属于哪一类：

| 现象 | 优先怀疑方向 |
| --- | --- |
| 电流波形异常 | ADC、相序、坐标变换、SVPWM。 |
| 电机抖动 | 角度方向、电角度、相序、电流环参数。 |
| 速度反向 | 编码器方向、速度反馈符号、目标单位。 |
| 位置猛转 | 目标位置初始化、模式切换、位置单位。 |
| 无输出 | 状态机、保护、PWM 使能、控制模式。 |
| EtherCAT 目标无效 | CiA402 模式、PDO 映射、`motor_Ecat2Ctrl.c` 调用路径。 |

## 6. 运行模式与控制命令

本章说明 EtherCAT / CiA402 目标值如何进入底层电机控制。新人要修改 PP、PV、CSP、CSV、CST 等模式时，应重点阅读本章。

### 6.1 控制命令入口

EtherCAT 主站下发的控制命令通常先进入 CiA402 对象字典，然后由应用层映射到底层电机控制接口。

典型链路如下：

```text
EtherCAT Master
    ↓
PDO / SDO 写入 CiA402 对象
    ↓
CiA402_StateMachine()
    ↓
CiA402_RealMotionControl()
    ↓
Motor_SetXxxTarget()
    ↓
Motor0_SetRunMode() / FOC 控制链路
```

核心文件：

| 文件 | 作用 |
| --- | --- |
| `SSC/Src/cia402appl.c` | CiA402 状态机和对象映射。 |
| `User/s02_app/motor_Ecat2Ctrl.c` | 根据 CiA402 模式调用不同底层控制接口。 |
| `User/s02_app/motor_SetRunMode.c` | 实现 PP/PV/CSP/CSV/CST 等模式的底层目标设置。 |

### 6.2 当前支持的 CiA402 模式

当前主要支持或已建立映射关系的模式如下：

| CiA402 模式 | 宏定义 | 底层接口 | 说明 |
| --- | --- | --- | --- |
| PP | `PROFILE_POSITION_MODE` | `Motor_SetPpTarget()` | 位置规划模式。 |
| PV | `PROFILE_VELOCITY_MODE` | `Motor_SetPvTarget()` | 速度规划模式。 |
| CSP | `CYCLIC_SYNC_POSITION_MODE` | `Motor_SetCspTarget()` | 周期同步位置模式。 |
| CSV | `CYCLIC_SYNC_VELOCITY_MODE` | `Motor_SetCsvTarget()` | 周期同步速度模式。 |
| CST | `CYCLIC_SYNC_TORQUE_MODE` | `Motor_SetCstTarget()` | 周期同步转矩模式。 |

注意：代码中可能还保留 VL、TQ、HM 等 CiA402 标准模式定义或注释，但新人应以当前 `CiA402_RealMotionControl()` 和 `0x6502 Supported Drive Modes` 的实际支持情况为准。

### 6.3 关键 CiA402 对象

运行模式和控制命令主要依赖以下对象：

| 对象 | 名称 | 用途 |
| --- | --- | --- |
| `0x6040` | Controlword | 主站控制字，用于状态切换、使能、故障复位等。 |
| `0x6041` | Statusword | 从站状态字，用于反馈 CiA402 状态和运行标志。 |
| `0x6060` | Modes of Operation | 主站设定运行模式。 |
| `0x6061` | Modes of Operation Display | 从站反馈当前实际运行模式。 |
| `0x607A` | Target Position | 目标位置。 |
| `0x60FF` | Target Velocity | 目标速度。 |
| `0x6071` | Target Torque | 目标转矩。 |
| `0x6064` | Position Actual Value | 实际位置。 |
| `0x606C` | Velocity Actual Value | 实际速度。 |
| `0x6077` | Torque Actual Value | 实际转矩。 |
| `0x6078` | Current Actual Value | 实际电流。 |
| `0x607F` | Max Profile Velocity | 最大速度限制。 |
| `0x6081` | Profile Velocity | PP/PV 规划速度。 |
| `0x6083` | Profile Acceleration | 加速度。 |
| `0x6084` | Profile Deceleration | 减速度。 |
| `0x6502` | Supported Drive Modes | 当前支持的驱动模式位图。 |

### 6.4 模式切换逻辑

模式切换主要由 `0x6060` 触发。当前工程中，`motor_Ecat2Ctrl.c` 会比较：

```text
objModesOfOperationDisplay
objModesOfOperation
```

当两者不一致时，说明主站请求了新的运行模式。当前逻辑会尝试先停机或完成必要处理，再更新 `objModesOfOperationDisplay`，并把目标位置、目标速度等初始化为当前实际值，减少模式切换瞬间目标突变。

模式切换时必须注意：

- 不要直接把新模式目标值立刻下发到控制环。
- 位置模式切换时应避免目标位置和实际位置差距过大。
- 速度模式切换时应避免速度目标突变。
- 转矩模式切换时应确认电流限幅和速度保护。
- 模式切换应与 CiA402 状态机一致，不要绕过 `0x6040/0x6041` 的控制流程。

### 6.5 PP 模式

PP 模式使用对象：

- `0x607A`：目标位置。
- `0x6081`：规划速度。
- `0x6083`：加速度。
- `0x6084`：减速度。

当前默认路径为：

```text
PROFILE_POSITION_MODE
    ↓
Motor_SetPpTarget()
    ↓
位置目标 / 位置环
```

当前代码中还存在：

```text
Motor_SetPpTarget0()
Motor_SetPpTarget1()
```

这些是 PP 轨迹规划实验接口，用于和旧 `Motor_SetPpTarget()` 做实机对比。接手时需要确认当前实际调用路径，不要在未验证前直接替换产品路径。

PP 模式后续重点：

- 建立稳定的梯形 / 三角速度轨迹规划。
- 让位置环追踪规划中的中间目标，而不是只追最终目标。
- 正确使用 `0x6081/0x6083/0x6084`。
- 做好末端减速和目标到达判断。

### 6.6 PV 模式

PV 模式使用对象：

- `0x60FF` 或相关速度目标对象。
- `0x6083`：加速度。
- `0x6084`：减速度。

当前路径为：

```text
PROFILE_VELOCITY_MODE
    ↓
Motor_SetPvTarget()
    ↓
速度目标 / 速度环
```

PV 模式重点是速度单位、速度限幅、加减速斜坡和实际速度反馈。调试时应确认主站速度单位和内部速度单位是否一致。

### 6.7 CSP 模式

CSP 模式使用周期同步位置目标，主站周期性下发目标位置。

当前路径为：

```text
CYCLIC_SYNC_POSITION_MODE
    ↓
Motor_SetCspTarget()
    ↓
位置目标 / 位置环
```

CSP 模式重点：

- 主站周期必须稳定。
- PDO 映射必须正确。
- 目标位置单位必须和内部位置单位一致。
- 从站状态字中 `Drive follows command` 等标志应与实际状态匹配。
- 若使用 DC 同步，应确认 Sync0 / SyncManager / OP 状态切换稳定。

### 6.8 CSV 模式

CSV 模式使用周期同步速度目标，主站周期性下发目标速度。

当前路径为：

```text
CYCLIC_SYNC_VELOCITY_MODE
    ↓
Motor_SetCsvTarget()
    ↓
速度目标 / 速度环
```

CSV 模式重点：

- 速度单位和方向。
- 主站周期抖动对速度目标的影响。
- 速度环参数和限幅。
- 实际速度 `0x606C` 是否按主站期望单位反馈。

### 6.9 CST 模式

CST 模式使用周期同步转矩目标。当前工程中转矩目标会换算为 `Iq` 相关目标，并会结合最大转矩、电流限幅等处理。

当前路径为：

```text
CYCLIC_SYNC_TORQUE_MODE
    ↓
Target Torque / Torque Offset / Max Torque
    ↓
Iq 目标换算
    ↓
Motor_SetCstTarget()
    ↓
电流环
```

CST 模式风险更高，调试时必须注意：

- 转矩到电流的换算系数。
- `Iq` 限幅。
- 速度保护。
- 过流保护。
- 电机空载和带载表现差异。

不要在未确认限幅和保护有效前直接提高 CST 目标。

### 6.10 目标值和实际值反馈

`CiA402_RealMotionControl()` 会将底层反馈写回 CiA402 对象，例如：

- 实际位置。
- 实际速度。
- 实际转矩。
- 实际电流。
- 故障状态。
- 目标到达标志。

反馈路径大致为：

```text
底层电机状态
    ↓
Motor_GetPosition()
Motor_GetVelocity()
Motor_GetTorque()
Motor_GetCurrent()
    ↓
CiA402 对象
    ↓
PDO / SDO 反馈给主站
```

调试时若 TwinCAT 显示实际值不变，需要判断：

- 底层变量是否变化。
- `CiA402_RealMotionControl()` 是否被调用。
- 对象是否被映射进 TxPDO。
- 主站是否周期读取该 PDO。

### 6.11 运行模式开发注意事项

新增或修改运行模式时，建议按以下步骤：

1. 确认 CiA402 标准对象和模式定义。
2. 在 `0x6502` 中确认该模式是否声明支持。
3. 在 `CiA402_RealMotionControl()` 中添加或修改模式分支。
4. 在 `motor_SetRunMode.c` 中实现底层目标设置接口。
5. 确认目标值、实际值和单位换算。
6. 同步 PDO mapping 和 ESI XML。
7. 用 TwinCAT 先 SDO 验证，再 PDO 周期验证。
8. 最后上电机做低风险实机验证。

### 6.12 本章关键结论

- `motor_Ecat2Ctrl.c` 是 EtherCAT 目标值进入电机控制层的关键桥梁。
- `0x6060` 决定运行模式，`0x6061` 反馈实际模式。
- PP、PV、CSP、CSV、CST 各自对应不同底层接口。
- 修改模式时必须同时考虑对象字典、PDO、ESI、单位换算和状态机。
- 转矩模式风险最高，必须确认电流限幅和保护有效。

## 7. EtherCAT 从站架构

本章说明 EtherCAT 从站协议栈在当前工程中的结构。新人开发 EtherCAT 功能时，要同时看 SSC 代码、CiA402 应用层、ESI XML 和主站配置，不能只改其中一处。

### 7.1 总体结构

当前 EtherCAT 从站由以下部分组成：

```text
EtherCAT Master
    ↓
EtherCAT ESC / DAVE ECAT_SSC
    ↓
SSC 从站协议栈
    ↓
Mailbox / CoE / FoE
    ↓
对象字典 / PDO / SDO
    ↓
CiA402 应用层
    ↓
电机控制应用层
```

关键目录：

| 目录 | 作用 |
| --- | --- |
| `Dave/Generated/ECAT_SSC` | DAVE 生成的 XMC EtherCAT 底层适配。 |
| `SSC/Src` | Beckhoff SSC 源码、CoE、FoE、CiA402 应用层。 |
| `SSC/*.xml` | ESI XML 文件，用于主站识别从站能力。 |

外部参考资料目录：

```text
https://192.168.1.19/svn/研发部/01 研发项目/01 具身智能产品线/HRS11项目/01 项目文档/06_手册与资料开发/ECAT_相关文档
```

其中 `自拟pdo协议参数说明\ECAT驱动器通讯协议及参数说明+226ca756-dbb5-4123-99ac-4c40f63a40cc.md` 是后续 EtherCAT 自定义协议开发的主要参考资料。该文档更偏“对外通讯协议说明”，包含自定义 PDO、Vendor SDO、参数缩放、错误码和启动流程；本交接文档更偏“当前固件工程如何实现和如何排查”。开发时应两者对照，不能只看协议文档或只看代码。

### 7.2 EtherCAT 状态机

EtherCAT 从站状态主要包括：

| 状态 | 说明 |
| --- | --- |
| INIT | 初始化状态，通常不能进行邮箱通信。 |
| PREOP | 预运行状态，Mailbox / SDO 可用，PDO 通常未运行。 |
| SAFEOP | 安全运行状态，输入 PDO 可用，输出仍受限制。 |
| OP | 运行状态，周期 PDO 正常交换。 |
| BOOT | Boot / FoE 下载状态，用于固件升级。 |

状态切换主要在 `SSC/Src/ecatslv.c` 中处理，应用层会通过 `APPL_StartMailboxHandler()`、`APPL_StopMailboxHandler()`、`APPL_StartInputHandler()`、`APPL_StartOutputHandler()` 等函数参与状态转换。

调试状态切换时，要重点关注：

- AL Status Code。
- SyncManager 配置。
- PDO 输入 / 输出长度。
- DC 同步状态。
- 应用层 start / stop handler 返回值。

### 7.3 `MainLoop()` 的职责

`MainLoop()` 是 EtherCAT SSC 的主循环入口，主程序每轮循环都调用它。

它负责：

- 处理 ESC 事件。
- 处理状态机切换。
- 处理 Mailbox 请求。
- 分发 CoE / FoE 服务。
- 处理 PDO 输入输出同步。
- 调用应用层输入输出映射函数。

如果 EtherCAT 状态机不动，首先确认 `MainLoop()` 是否被持续执行。

### 7.4 Mailbox、CoE、SDO

Mailbox 用于非周期通信，CoE / SDO 基于 Mailbox 实现对象字典访问。

相关文件：

| 文件 | 作用 |
| --- | --- |
| `SSC/Src/mailbox.c` | Mailbox 服务分发。 |
| `SSC/Src/ecatcoe.c` | CoE 协议处理。 |
| `SSC/Src/sdoserv.c` | SDO 上传、下载、Info 服务处理。 |
| `SSC/Src/objdef.c` | 对象字典访问。 |

SDO 主要用于：

- 读取对象字典。
- 修改参数。
- 读取或修改 PDO mapping。
- 验证固件实际暴露的对象是否和 ESI 一致。

如果要开发或核对厂家自定义 SDO，可参考外部资料 `ECAT驱动器通讯协议及参数说明...md` 的第 2 章：

| 资料章节 | 可查信息 | 适用开发场景 |
| --- | --- | --- |
| `2.1 对象字典8001` | 关节参数、PID、编码器、保护阈值、减速比、扭矩系数等可读写并可保存到 Flash 的参数。 | 设计掉电保存参数、参数标定、客户侧参数表。 |
| `2.2 对象字典8003` | 可执行命令，如设置模式、启动、停止、保存参数、清错、校准、跳转 boot。 | 开发 SDO 命令接口、调试 app 跳 boot、做产测命令。 |
| `2.3 对象字典8005` | 运行状态、母线电压、温度、电流、软件状态字、版本号、诊断计数等。 | 开发只读诊断对象、主站监控页面、故障定位。 |
| `2.4 对象字典8007` | 字符串类参数，如 SN 等。 | 开发设备身份信息、序列号写入和读取。 |

调试建议：

- TwinCAT 对象树不一定等于固件真实对象，必要时用在线 SDO 读取确认。
- 若 SDO 返回 `Subindex does not exist`，说明固件当前对象字典没有暴露该 subindex。
- 若 SDO 返回 PDO mapping 相关 abort，优先检查对象访问权限、subindex 0 写入流程和映射项数量。

### 7.5 PDO 与周期数据

PDO 是 EtherCAT 周期通信的核心。当前工程中 CiA402 相关 PDO mapping 主要在：

```text
SSC/Src/cia402appl.h
SSC/Src/cia402appl.c
```

常见 PDO mapping 对象：

| 对象 | 说明 |
| --- | --- |
| `0x1600`、`0x1601`、`0x1602` | RxPDO mapping，主站到从站。 |
| `0x1A00`、`0x1A01`、`0x1A02` | TxPDO mapping，从站到主站。 |
| `0x1C12` | RxPDO Assign。 |
| `0x1C13` | TxPDO Assign。 |

核心函数：

| 函数 | 作用 |
| --- | --- |
| `APPL_GenerateMapping()` | 计算当前 PDO 输入 / 输出长度。 |
| `APPL_InputMapping()` | 将从站数据打包到输入 PDO，发送给主站。 |
| `APPL_OutputMapping()` | 从输出 PDO 中解析主站下发的数据。 |

如果主站配置的 PDO 长度和从站 `APPL_GenerateMapping()` 计算长度不一致，就可能无法进入 SAFEOP 或 OP。

如果要开发自定义 PDO 或核对客户协议中的 PD/CSV/CSP 周期数据，可参考外部资料 `ECAT驱动器通讯协议及参数说明...md` 的第 1 章：

| 资料章节 | 可查信息 | 适用开发场景 |
| --- | --- | --- |
| `1.1 PDO映射` | 自定义 RxPDO / TxPDO mapping 索引，如 `0x1601/0x1602/0x1603/0x1622`、`0x1A00/0x1A01/0x1A02/0x1A20/0x1A21/0x1A22`。 | 设计或核对 ESI 中的 PDO 列表、主站 PDO 配置。 |
| `1.2 PD模式PDO定义` | `0x6001/0x7001` 中 PD 模式反馈和目标参数的位宽、缩放关系。 | 开发 PD 模式紧凑 PDO、核对打包/解包、做主站协议适配。 |
| `1.3 CSV模式PDO定义` | `0x6002/0x7002` 的速度模式周期数据。 | 开发 CSV 模式 PDO 或排查速度目标/反馈异常。 |
| `1.4 CSP模式PDO定义` | `0x6003/0x7003` 的位置模式周期数据。 | 开发 CSP 模式 PDO 或排查位置目标/反馈异常。 |
| `1.5 其他PDO定义` | `0x6022/0x7022` 通讯延迟测试对象。 | 做 EtherCAT 通讯延迟测试和主站周期性能验证。 |

### 7.6 SyncManager 与 OP 问题

EtherCAT 从站进入 OP 前，主站和从站必须在 SyncManager、PDO 长度、过程数据方向等方面达成一致。

常见错误：

| 现象 | 可能原因 |
| --- | --- |
| `0x001E Invalid input configuration` | 主站 PDO / SM 配置和从站实际对象字典不一致。 |
| SAFEOP 到 OP timeout | DC 同步、首帧输出、SM 事件、应用层状态条件未满足。 |
| OP 后 PDO 数据不更新 | PDO 映射错误、主站周期未运行、WKC 异常。 |
| SDO 能读但 PDO 不对 | 对象存在，但未正确映射到 PDO 或 ESI 不一致。 |

当前项目中，客户现场曾出现主站退出后再次进入 OP 异常的现象。后续排查时，应重点抓：

- `bDcRunning`
- `bEcatFirstOutputsReceived`
- `bSmSyncSequenceValid`
- `i16WaitForPllRunningCnt`
- 首帧输出 PDO
- WKC 变化
- DC Sync0 时序

### 7.7 ESI XML 的作用

ESI XML 是主站识别从站对象、PDO、默认配置和模块信息的重要依据。当前主要文件包括：

```text
SSC/UNIONT_ECT_Cia402.xml
SSC/UNIONT_ECT_Cia402_V26052200_FoE_Open.xml
```

具体使用哪个 ESI，应以当前测试固件和主站配置为准。

修改对象字典或 PDO 后，通常需要同步：

- C 侧对象结构体。
- C 侧对象描述。
- 默认值。
- PDO mapping。
- `0x1C12/0x1C13` assign。
- ESI XML 中对象、PDO、模块、RevisionNo 等信息。

不要只修改固件或只修改 XML。两者不一致时，最常见的问题是 TwinCAT 显示正常但在线写入失败，或者在线对象存在但主站按 ESI 配置后无法进入 OP。

还要注意 EEPROM / SII 与 ESI 的一致性。TwinCAT 通常更依赖本地安装的 ESI XML 来识别设备，而 IgH EtherCAT Master 更常通过从站 EEPROM / SII 读取设备身份、Mailbox、CoE/FoE 能力和部分配置。如果 `SSC/Src/ecat_def.h`、`SSC/Src/eeprom.h` 和 `SSC/UNIONT_ECT_Cia402.xml` 中的 VendorId、ProductCode、RevisionNo、Mailbox 协议、FoE/BOOT、EEPROM Size 等字段不一致，就可能出现 TwinCAT 读取到的 ESI 信息和 IgH 从 EEPROM 读取到的信息不一致，进而导致扫描结果、对象能力、FoE 能力或进入 OP 的表现不同。

当前工程提供了 `SSC/Tools/Sync-EepromWithEcatDef.ps1` 用于对齐这些字段。该脚本的目的不是修改业务对象或 PDO 内容，而是让 `eeprom.h` 和 ESI XML 中与 `ecat_def.h` 强相关的基础配置保持一致，避免 IgH 从 EEPROM 读取的 ESI/SII 信息与 TwinCAT 基于 XML 看到的信息不一致。

### 7.8 FoE / BOOT 状态

当前工程已打开 FoE / BOOT 支持，相关文件包括：

| 文件 | 作用 |
| --- | --- |
| `SSC/Src/ecatfoe.c` | FoE 协议处理。 |
| `SSC/Src/foeappl.c` | FoE 应用层下载回调。 |
| `SSC/Src/bootmode.c` | BOOT 状态相关接口。 |
| `SSC/Bootloader/firmwareupdate_SSC.c` | 固件数据写入和 CRC 校验。 |

FoE 只在 BOOT 相关状态下进行固件下载。下载完成后，应用侧设置完成标志，主循环复位进入 Bootloader，由 Bootloader 处理固件迁移。

### 7.9 EtherCAT 调试建议

建议按以下顺序排查 EtherCAT 问题：

1. 确认主站能扫描到从站。
2. 确认加载的是与当前固件匹配的 ESI。
3. 用 SDO 读取基础对象，如 `0x1000`、`0x1018`、`0x6040`、`0x6041`、`0x6060`。
4. 读取 PDO mapping 对象，确认 subindex 数量和映射项。
5. 确认 `0x1C12/0x1C13` assign 对象。
6. 检查主站配置的 SM2 / SM3 长度。
7. 再尝试进入 SAFEOP 和 OP。
8. 若失败，记录 AL Status Code 和主站日志。

### 7.10 本章关键结论

- EtherCAT 通信是否稳定，不只取决于代码，也取决于 ESI 和主站配置。
- `MainLoop()` 是 SSC 的生命线，必须持续执行。
- PDO 长度、SyncManager 和 ESI 不一致会直接影响 SAFEOP / OP。
- 修改对象字典后必须同步 ESI XML。
- 在线 SDO 读取结果比离线 XML 更能反映当前固件真实状态。

## 8. CiA402 设备模型

本章说明当前工程中的 CiA402 设备模型。新人要理解 EtherCAT 伺服控制，必须先理解 `0x6040`、`0x6041`、`0x6060`、`0x6061` 这几个核心对象。

### 8.1 CiA402 在本项目中的位置

CiA402 位于 EtherCAT 通信层和电机控制层之间。它负责把通用伺服驱动标准对象转换为本项目内部控制接口。

典型链路：

```text
EtherCAT PDO / SDO
    ↓
CiA402 对象字典
    ↓
CiA402_StateMachine()
    ↓
CiA402_RealMotionControl()
    ↓
Motor_SetXxxTarget()
    ↓
FOC 控制
```

关键文件：

| 文件 | 说明 |
| --- | --- |
| `SSC/Src/cia402appl.h` | 对象定义、状态字宏、控制字宏、模式宏、PDO mapping。 |
| `SSC/Src/cia402appl.c` | 状态机、对象映射、PDO 输入输出、应用回调。 |
| `User/s02_app/motor_Ecat2Ctrl.c` | CiA402 到实际电机控制的映射。 |

### 8.2 控制字 `0x6040`

`0x6040 Controlword` 是主站控制驱动器状态的核心对象。主站通过它发出：

- Shutdown
- Switch on
- Enable operation
- Disable operation
- Disable voltage
- Quick stop
- Fault reset

当前相关宏定义在：

```text
SSC/Src/cia402appl.h
```

调试时要确认：

- 主站写入的控制字是否进入对象字典。
- `CiA402_StateMachine()` 是否处理该控制字。
- 状态字 `0x6041` 是否按预期变化。
- 底层电机状态是否真的执行了对应动作。

### 8.3 状态字 `0x6041`

`0x6041 Statusword` 是从站反馈当前驱动器状态的核心对象。它用于告诉主站当前是否：

- Not ready to switch on
- Switched on disabled
- Ready to switch on
- Switched on
- Operation enabled
- Quick stop active
- Fault reaction active
- Fault
- Voltage enabled
- Target reached
- Drive follows command
- Internal limit active

新人应特别注意：状态字不能只“按主站期望返回”，最终应逐步和真实电机状态绑定。例如真实功率级未使能时，不应轻易反馈为完全 Operation enabled。

### 8.4 运行模式 `0x6060 / 0x6061`

`0x6060 Modes of Operation` 是主站请求的运行模式，`0x6061 Modes of Operation Display` 是从站实际确认的运行模式。

当前常用模式：

| 值 | 模式 | 说明 |
| --- | --- | --- |
| `1` | PP | Profile Position。 |
| `3` | PV | Profile Velocity。 |
| `8` | CSP | Cyclic Synchronous Position。 |
| `9` | CSV | Cyclic Synchronous Velocity。 |
| `10` | CST | Cyclic Synchronous Torque。 |

当前工程在 `CiA402_RealMotionControl()` 中处理模式切换。当 `0x6060` 和 `0x6061` 不一致时，代码会执行模式切换处理，并在合适时更新 `0x6061`。

### 8.5 Supported Drive Modes `0x6502`

`0x6502 Supported Drive Modes` 用于告诉主站当前驱动器支持哪些 CiA402 模式。当前代码中有默认支持模式宏：

```text
CIA402_SUPPORTED_DRIVE_MODES_DEFAULT
```

新增或关闭某个模式时，除了改 `CiA402_RealMotionControl()` 分支，还要同步 `0x6502`，否则主站可能认为该模式不可用，或固件声明支持但实际没有实现。

### 8.6 CiA402 状态机

状态机入口：

```text
SSC/Src/cia402appl.c
CiA402_StateMachine()
```

它根据当前状态字、控制字和内部状态执行 CiA402 状态转换。

典型状态流：

```text
Not ready to switch on
    ↓
Switched on disabled
    ↓
Ready to switch on
    ↓
Switched on
    ↓
Operation enabled
```

异常状态流：

```text
Fault reaction active
    ↓
Fault
    ↓
Fault reset
    ↓
Switched on disabled
```

后续需要继续完善的是：把这些 CiA402 状态与真实电机状态绑定。例如：

- 上电初始化完成后才能进入合适状态。
- 校零未完成时不能随意使能运行。
- 保护触发后应进入故障状态。
- 故障复位应清理底层错误并重新进入可控状态。

### 8.7 `CiA402_StateMachine()` 机制与实机状态匹配

`CiA402_StateMachine()` 当前由 EtherCAT 应用循环周期调用，核心职责是根据主站写入的 `0x6040 Controlword`、当前内部状态 `i16State` 和部分 option code，更新 CiA402 状态并最终写回 `0x6041 Statusword`。

当前代码的主要机制可以按以下顺序理解：

1. 遍历 `LocalAxes[]` 中已激活的轴。
2. 读取当前 `objStatusWord` 和 `objControlWord`。
3. 清除旧的 CiA402 状态位和 `remote` 位。
4. 如果存在 `u16PendingOptionCode`，说明 Quick stop、Shutdown、Disable operation、Fault reaction 等动作还没完成，本轮先不继续普通状态切换。
5. 在 EtherCAT 已进入 OP 且状态低于 `Ready to switch on` 时，代码会跳到 `STATE_READY_TO_SWITCH_ON` 附近。
6. 根据 `i16State` 和 `0x6040` 的命令位判断是否执行状态跃迁，例如 Shutdown、Switch on、Enable operation、Disable voltage、Quick stop、Fault reset。
7. 根据新的 `i16State` 设置 `bBrakeApplied`、`bHighLevelPowerApplied`、`bAxisFunctionEnabled`、`bConfigurationAllowed` 等内部标志。
8. 根据这些内部标志组合 `0x6041` 状态字，并写回 `objStatusWord`。

简化后的链路如下：

```text
0x6040 Controlword
    ↓
CiA402_StateMachine()
    ↓
i16State 状态跃迁
    ↓
bBrakeApplied / bHighLevelPowerApplied / bAxisFunctionEnabled
    ↓
0x6041 Statusword
    ↓
CiA402_RealMotionControl() 再根据这些标志决定是否下发电机目标
```

这套逻辑目前能让主站看到一个基本符合 CiA402 的状态变化，但它还没有完整等价于真实伺服系统状态。也就是说，目前 `0x6041` 更像“协议状态机计算出的状态”，还不是“真实硬件、电机状态机、抱闸和保护链路全部确认后的状态”。

当前主要差距如下：

| 差距 | 当前现象 | 应达到的状态 |
| --- | --- | --- |
| 上电条件未充分参与状态判断 | EtherCAT 到 OP 后，状态机可能较快进入 `Ready to switch on`。 | 应确认系统初始化、母线电压、编码器、参数加载、FOC 基础条件满足后，才允许进入可使能状态。 |
| `0x6040` 触发的动作多为协议变量切换 | 代码中 `motor_enable()`、`motor_disable()` 等真实动作仍是注释或未接入。 | 主站给 Shutdown / Switch on / Enable operation 后，从站应先请求真实电机状态机执行上电、预充、PWM 准备、闭环准备等动作，再确认状态。 |
| `bBrakeApplied` 还没有接到真实抱闸输出 | `motor_Ecat2Ctrl.c` 中仍有“还没有抱闸，先放着”的注释，`Motor_SetBrake(axis->bBrakeApplied)` 未真正启用。 | `bBrakeApplied` 应驱动真实抱闸控制或至少和抱闸状态机同步，抱闸未释放时不能直接报告可运行。 |
| `bHighLevelPowerApplied` 不等于真实功率级状态 | 目前主要由 CiA402 状态直接赋值。 | 应由真实功率级/PWM/驱动芯片状态反向确认，例如母线正常、PWM 允许、驱动无故障。 |
| `bAxisFunctionEnabled` 不等于真实闭环已使能 | `Operation enabled` 时直接置位。 | 应在电机状态机确认已进入可控运行、目标初始化完成、模式切换完成后再置位。 |
| 停机、Quick stop、Disable operation 斜坡动作未真正实现 | `CiA402_TransitionAction()` 中多处仍是 warning / stub，实际返回很快。 | 应根据 `0x605A/0x605B/0x605C/0x605E` 选择停机方式，调用真实减速停机、自由停机、动态制动或抱闸流程，完成后再切状态。 |
| Fault reset 还未完整闭环到底层故障清除 | 收到 `0x6040` Fault reset 后可切到 `Switch on disabled`，但底层错误是否清除仍需额外确认。 | 应先执行底层清错，确认 `u32ErrorType`、驱动故障、编码器故障、保护条件均恢复，再退出 Fault。 |
| 模式切换与 CiA402 状态机还未完全统一 | `CiA402_RealMotionControl()` 里已做“切模式前先停机”的处理，但它在状态机之后执行，和 `0x6041` 状态确认还没有形成完整握手。 | 状态机、模式切换、停机完成、目标值锁存和 `0x6061` 更新应形成明确顺序。 |

后续要实现的目标是：主站写入 `0x6040` 后，从站不能只按控制字“立刻改状态字”，而应先判断当前系统是否真实满足该状态需要的条件。例如主站请求 Enable operation 时，从站应检查是否已上电、无故障、编码器正常、抱闸释放、PWM 允许、FOC 闭环准备完成；如果还没满足，就执行对应任务并保持在合理的中间状态；只有真实状态到位后，才上报正确的 `0x6041`。

建议新人按以下步骤完善：

1. 先整理一张“CiA402 状态”和“本项目电机状态”的对应表，例如 `Switch on disabled` 对应 PWM 关闭/抱闸抱住，`Switched on` 对应功率级准备但轴功能未运行，`Operation enabled` 对应闭环可接受目标。
2. 在 `motor_Ecat2Ctrl.h/c` 或独立适配文件中增加一层 CiA402 到电机状态机的适配接口，不要让 `CiA402_StateMachine()` 直接散落调用大量底层变量。建议接口包括 `Motor_Cia402CanReady()`、`Motor_Cia402RequestPowerOn()`、`Motor_Cia402IsPowerOn()`、`Motor_Cia402RequestEnable()`、`Motor_Cia402IsEnabled()`、`Motor_Cia402RequestStop()`、`Motor_Cia402IsStopped()`、`Motor_Cia402RequestFaultReset()` 等。
3. 修改 `CiA402_StateMachine()` 的状态跃迁条件：不要只看 `0x6040` 命令位，还要看上述适配接口返回的真实状态。动作未完成时保持当前状态或设置 pending，不要提前上报下一状态。
4. 把 `bBrakeApplied`、`bHighLevelPowerApplied`、`bAxisFunctionEnabled` 改成由真实动作结果驱动，至少要和 PWM 使能、停机完成、抱闸释放/抱住、故障状态建立一致关系。
5. 实现 `CiA402_TransitionAction()` 中 Quick stop、Shutdown、Disable operation、Fault reaction 的真实停机动作，不同 option code 对应不同停机策略，动作完成后再清 `u16PendingOptionCode`。
6. 完善 Fault reset：收到 Fault reset 后先调用底层清错流程，确认保护源消失、错误位清零、电机状态机可重新启动，再让 CiA402 从 Fault 退回 `Switch on disabled`。
7. 增加调试观测量：同时记录 `0x6040`、`0x6041`、`i16State`、`u16PendingOptionCode`、`Motor0_stcRunPar.u8Status`、`u32ErrorType`、PWM 使能、抱闸状态、模式 `0x6060/0x6061`，这样能判断是协议状态没动，还是实机动作没完成。
8. 用 TwinCAT 按标准控制字序列逐步验证：Shutdown、Switch on、Enable operation、Disable operation、Quick stop、Disable voltage、Fault reset，每一步都对照真实 PWM、抱闸、电机状态和 `0x6041`。

完成这部分后，`0x6041` 才能从“协议模拟状态”升级为“真实驱动器状态反馈”。这是后续客户主站稳定控制、故障处理和现场安全策略的关键工作。

### 8.8 CiA402 应用控制 `CiA402_RealMotionControl()`

函数位置：

```text
User/s02_app/motor_Ecat2Ctrl.c
CiA402_RealMotionControl()
```

该函数主要负责：

- 更新实际位置、实际速度、实际转矩、实际电流。
- 检查底层电机故障，并映射到 CiA402 错误。
- 处理运行模式切换。
- 根据当前模式调用对应底层目标接口。
- 更新目标到达、Drive follows command 等状态位。

这是新人理解“EtherCAT 命令怎么变成电机动作”的第一入口。

### 8.9 实际值反馈

当前实际值反馈主要通过 `motor_Ecat2Ctrl.h` 中的宏或函数接口获取：

| 反馈 | 来源 |
| --- | --- |
| 实际位置 | `Motor_GetPosition()` |
| 实际速度 | `Motor_GetVelocity()` |
| 实际转矩 | `Motor_GetTorque()` |
| 实际电流 | `Motor_GetCurrent()` |
| 故障状态 | `Motor_HasFault()` |

这些值会写入 CiA402 对象，并通过 TxPDO 或 SDO 被主站读取。

调试建议：

- 如果主站看到实际位置不变，先看 `Motor_GetPosition()` 的底层变量是否变化。
- 如果实际速度符号不对，先确认编码器方向和单位换算。
- 如果实际转矩不合理，先确认 `Iq` 到转矩的换算系数。
- 如果故障不反馈，检查 `Motor_HasFault()` 和 `Motor_MapFaultToCia402()`。

### 8.10 故障与错误映射

底层故障主要来自：

```text
Motor0_stcRunPar.u32ErrorType
```

CiA402 错误映射入口：

```text
Motor_MapFaultToCia402()
CiA402_LocalError()
```

后续应继续完善故障映射表，让常见硬件和控制故障能被主站明确识别，例如：

- 过压。
- 欠压。
- 软件过流。
- 硬件过流。
- 编码器异常。
- 堵转 / 失步。
- 缺相。
- 温度异常。

### 8.11 对象字典、PDO 与状态机的一致性

CiA402 开发最容易出错的地方是只改一处。正确做法是同时确认：

| 内容 | 需要确认 |
| --- | --- |
| 对象结构体 | `CiA402Objects` 是否有对应字段。 |
| 对象描述 | `TSDOINFOENTRYDESC` 类型、位宽、访问权限是否正确。 |
| 对象字典表 | `ApplicationObjDic` 是否包含该对象。 |
| 默认值 | `DefCiA402ObjectValues` 是否初始化合理。 |
| PDO mapping | 是否需要映射进 RxPDO 或 TxPDO。 |
| ESI XML | 主站侧对象、PDO、默认值是否同步。 |
| 应用逻辑 | 是否真正参与状态机或控制映射。 |

### 8.12 CiA402 调试建议

建议用以下顺序调试 CiA402：

1. 用 SDO 读取 `0x6040/0x6041/0x6060/0x6061`。
2. 手动写 `0x6040`，观察 `0x6041` 是否按状态机变化。
3. 写 `0x6060` 切换模式，观察 `0x6061` 是否更新。
4. 写目标位置 / 速度 / 转矩，观察 `CiA402_RealMotionControl()` 是否进入对应分支。
5. 确认底层 `Motor_SetXxxTarget()` 是否被调用。
6. 确认实际值对象是否反馈。
7. 再映射到 PDO 做周期控制。

不要一开始就直接用复杂 PLC 程序调试。先用 SDO 和简单 PDO 验证基本链路，会少走很多弯路。

### 8.13 本章关键结论

- CiA402 是 EtherCAT 主站和电机控制之间的标准接口层。
- `0x6040/0x6041` 负责状态控制和状态反馈。
- `0x6060/0x6061` 负责运行模式设定和确认。
- `CiA402_RealMotionControl()` 是目标值进入电机控制的关键函数。
- 状态字应逐步绑定真实电机状态，不能长期停留在“主站发什么就回什么”的假状态。
- 修改 CiA402 对象时必须同步对象字典、PDO、ESI 和应用逻辑。

## 9. 对象字典、PDO 与 ESI

本章说明对象字典、PDO 和 ESI XML 的维护方法。EtherCAT 从站开发中，最容易出现的问题不是某一处代码写错，而是固件对象字典、PDO 映射、ESI XML 和主站配置四者不一致。

### 9.1 三者关系

可以把三者理解为：

| 内容 | 位置 | 作用 |
| --- | --- | --- |
| 对象字典 | `SSC/Src/cia402appl.h/c` | 固件真实支持的 SDO/PDO 对象。 |
| PDO mapping | `0x1600/0x1601/0x1602`、`0x1A00/0x1A01/0x1A02` | 周期数据中传输哪些对象。 |
| ESI XML | `SSC/*.xml` | 主站离线识别从站能力、对象、PDO 和默认配置。 |

主站最终是否能进入 OP，取决于它配置的 PDO/SyncManager 是否与从站实际对象字典一致。ESI 显示正常，不代表在线固件真的支持；在线 SDO 能读到，才代表当前运行固件真实暴露了该对象。

### 9.2 对象字典关键文件

对象字典主要位于：

```text
SSC/Src/cia402appl.h
SSC/Src/cia402appl.c
SSC/Src/union402appl.h
```

其中：

- `cia402appl.h`：定义 CiA402 对象结构体、entry description、对象名、PDO mapping 默认值和对象字典表。
- `cia402appl.c`：实现对象绑定、PDO 输入输出映射、状态机和应用回调。
- `union402appl.h`：当前厂家自定义对象相关定义。

新增对象时，通常至少要检查：

1. 对象结构体是否新增字段。
2. entry description 类型、位宽、访问权限是否正确。
3. 对象名是否定义。
4. `ApplicationObjDic[]` 是否加入对象。
5. 默认值是否初始化。
6. 是否需要 SDO 写回调或读回调。
7. 是否需要映射进 PDO。
8. ESI XML 是否同步。

厂家自定义对象开发时，建议先查外部资料 `ECAT驱动器通讯协议及参数说明...md` 第 2 章，再回到 `union402appl.h`、`cia402appl.h/c` 和 ESI 中落地。尤其是 `0x8001`、`0x8003`、`0x8005`、`0x8007` 这几类对象，应先确认协议文档中的 subindex、数据类型、缩放因子、单位、读写属性和保存策略，再写固件对象字典。

### 9.3 常用 CiA402 对象

当前项目中最常用的 CiA402 对象如下：

| 对象 | 名称 | 方向 | 说明 |
| --- | --- | --- | --- |
| `0x6040` | Controlword | Rx | 主站控制字。 |
| `0x6041` | Statusword | Tx | 从站状态字。 |
| `0x6060` | Modes of Operation | Rx | 主站设定模式。 |
| `0x6061` | Modes of Operation Display | Tx | 从站反馈实际模式。 |
| `0x607A` | Target Position | Rx | 目标位置。 |
| `0x60FF` | Target Velocity | Rx | 目标速度。 |
| `0x6071` | Target Torque | Rx | 目标转矩。 |
| `0x6064` | Position Actual Value | Tx | 实际位置。 |
| `0x606C` | Velocity Actual Value | Tx | 实际速度。 |
| `0x6077` | Torque Actual Value | Tx | 实际转矩。 |
| `0x6078` | Current Actual Value | Tx | 实际电流。 |
| `0x607F` | Max Profile Velocity | Rx/SDO | 最大速度。 |
| `0x6081` | Profile Velocity | Rx/SDO | PP/PV 规划速度。 |
| `0x6083` | Profile Acceleration | Rx/SDO | 加速度。 |
| `0x6084` | Profile Deceleration | Rx/SDO | 减速度。 |
| `0x6502` | Supported Drive Modes | Tx/SDO | 支持模式位图。 |

对象方向不是绝对的，具体取决于对象访问权限和 PDO 映射。判断实际方向时，应查看 `TSDOINFOENTRYDESC`、PDO mapping 和 ESI XML。

### 9.4 PDO mapping 对象

当前主要 PDO mapping 对象如下：

| 对象 | 类型 | 说明 |
| --- | --- | --- |
| `0x1600` | RxPDO mapping | 主站到从站，常用于组合位置/速度/模式等目标对象。 |
| `0x1601` | RxPDO mapping | CSP 相关 RxPDO。 |
| `0x1602` | RxPDO mapping | CSV 相关 RxPDO。 |
| `0x1A00` | TxPDO mapping | 从站到主站，常用于组合状态字、实际位置、实际速度等。 |
| `0x1A01` | TxPDO mapping | CSP 相关 TxPDO。 |
| `0x1A02` | TxPDO mapping | CSV 相关 TxPDO。 |
| `0x1C12` | RxPDO Assign | 当前启用哪些 RxPDO。 |
| `0x1C13` | TxPDO Assign | 当前启用哪些 TxPDO。 |

每个 PDO mapping entry 通常是 32 bit，格式为：

```text
Index:SubIndex:BitLength
```

例如：

```text
0x60400010
```

表示 `0x6040:00`，长度 16 bit。

如果任务涉及 `0x6001/0x7001`、`0x6002/0x7002`、`0x6003/0x7003` 等自定义紧凑 PDO，不要直接套用 CiA402 标准对象位宽，应先参考外部资料第 1.2~1.4 节确认每个 subindex 的位宽、缩放和打包顺序，再同步修改 `APPL_InputMapping()`、`APPL_OutputMapping()` 和 ESI。

### 9.5 修改 PDO 的基本步骤

修改 PDO 时建议按以下步骤：

1. 在固件中修改 `0x160x` 或 `0x1A0x` 默认 mapping。
2. 确认 `MAX_PDO_ENTRIES` 是否足够。
3. 修改 `APPL_GenerateMapping()`，确保输入 / 输出长度计算正确。
4. 修改 `APPL_InputMapping()` 和 `APPL_OutputMapping()`，确保数据打包和解析顺序正确。
5. 修改 `0x1C12/0x1C13` 默认 assign。
6. 同步 ESI XML 中的 PDO、默认 mapping、bit length 和模块信息。
7. 编译并烧录固件。
8. 用在线 SDO 读取 `0x160x/0x1A0x` 的 subindex，确认当前实物固件已生效。
9. 再让主站按同样 mapping 进入 SAFEOP / OP。

不要只修改 XML 后就在 TwinCAT 中测试；如果固件没有暴露对应 subindex，主站仍会失败。

### 9.6 ESI XML 维护原则

ESI XML 主要放在 `SSC/` 目录。TwinCAT 或 IgH 主站都可能依赖它确定从站对象和 PDO 配置。

修改 ESI 时至少同步：

- VendorId、ProductCode、RevisionNo。
- 对象字典中对象名称、类型、位宽、默认值。
- 对象访问权限。
- PDO 可映射标志。
- RxPDO / TxPDO 列表。
- `0x1C12/0x1C13` 默认 PDO assign。
- 模块 ID、F030/F050 等模块化设备信息。

如果只是临时调试，可以复制一个新的 XML 文件，文件名中带上调试目的，例如 `*_OLD_PDOMAPPING.xml` 或 `*_FoE_Open.xml`，避免覆盖当前主线 XML。

### 9.7 EEPROM / SII 与 `ecat_def.h` 对齐脚本

当前工程有一个专门的对齐脚本：

```text
SSC/Tools/Sync-EepromWithEcatDef.ps1
```

配套文件：

| 文件 | 说明 |
| --- | --- |
| `SSC/Tools/Sync-EepromWithEcatDef.ps1` | PowerShell 脚本入口，推荐日常使用。 |
| `SSC/Tools/Sync-EepromWithEcatDef.c` | 对齐逻辑的 C 源码参考。 |
| `SSC/Tools/Sync-EepromWithEcatDef.exe` | 已编译工具。 |
| `SSC/Src/ecat_def.h` | 基准配置来源。 |
| `SSC/Src/eeprom.h` | 从站 EEPROM / SII 数据数组。 |
| `SSC/UNIONT_ECT_Cia402.xml` | 默认同步的 ESI XML。 |

该脚本的核心目的是：以 `ecat_def.h` 为基准，同步 `eeprom.h` 和 ESI XML 中的基础 EtherCAT 设备信息，避免 IgH 从 EEPROM 读取到的 SII/ESI 信息与 TwinCAT 根据 XML 读取到的信息不一致。

脚本当前会重点对齐：

- `VENDOR_ID`
- `PRODUCT_CODE`
- `REVISION_NUMBER`
- `SERIAL_NUMBER`
- Mailbox protocol 位，如 CoE、FoE、EoE、SoE。
- CoE details，如 SDO Info、PDO Assign、PDO Config、Complete Access。
- BootStrap mailbox 配置。
- `ESC_EEPROM_SIZE`
- `PREOPTIMEOUT`
- `SAFEOP2OPTIMEOUT`
- ESI 中的 `ConfigData`、`BootStrap`、`Mailbox`、`0x1018 Identity` 默认值等相关字段。

推荐用法：

```powershell
powershell -ExecutionPolicy Bypass -File .\SSC\Tools\Sync-EepromWithEcatDef.ps1 -WhatIf
```

先使用 `-WhatIf` 查看将要修改哪些字段，确认无误后再正式执行：

```powershell
powershell -ExecutionPolicy Bypass -File .\SSC\Tools\Sync-EepromWithEcatDef.ps1
```

如果当前使用的不是默认 ESI，可以显式指定路径：

```powershell
powershell -ExecutionPolicy Bypass -File .\SSC\Tools\Sync-EepromWithEcatDef.ps1 -EsiPath .\SSC\UNIONT_ECT_Cia402_V26052200_FoE_Open.xml
```

注意事项：

- 该脚本只负责对齐基础 EtherCAT 设备信息，不负责自动生成或校验全部对象字典、PDO mapping 和应用层对象逻辑。
- 修改 `ecat_def.h` 中 Vendor/Product/Revision、FoE/BOOT、Mailbox、EEPROM size、状态切换超时等配置后，应运行该脚本。
- 修改 ESI 中对象字典或 PDO 后，仍需人工核对 `cia402appl.h/c`、ESI、在线 SDO 和主站配置。
- 运行脚本后要检查 `eeprom.h` 和 XML diff，确认改动符合预期，再重新编译、烧录并分别用 TwinCAT 和 IgH 验证。

### 9.8 在线 SDO 验证

在线验证比看 XML 更可靠。常用验证方式：

```text
读取 0x1600:00，确认 subindex 数量
读取 0x1600:01~N，确认每个 mapping entry
读取 0x1A00:00，确认 subindex 数量
读取 0x1A00:01~N，确认每个 mapping entry
读取 0x1C12 / 0x1C13，确认当前 assign
读取 0x6502，确认支持模式
```

如果读取高 subindex 返回：

```text
0x06090011: Subindex does not exist
```

说明当前在线固件没有暴露该 subindex。此时应优先确认是否烧录了正确固件，而不是继续怀疑主站配置。

### 9.9 当前 PDO 相关风险

当前项目历史测试中出现过以下情况：

- 本地代码已将 PDO mapping 容量扩展到 10 项。
- 但某次在线实物读取 `0x1600/0x1A00` 时，高 subindex 仍返回不存在。
- 说明当时实物运行的不是包含 10 项 PDO mapping 的固件，或在线设备不是预期版本。
- 使用比当前在线固件更长的 PDO 配置时，主站可能在 `PREOP -> SAFEOP` 报 `0x001E Invalid input configuration`。

因此后续验证长 PDO 或动态 PDO 时，必须先完成：

1. 烧录确认版本的新固件。
2. 在线读取对象字典确认 subindex 已存在。
3. 再让主站按新 PDO 配置进入 OP。

### 9.10 本章关键结论

- 对象字典、PDO、ESI XML 和主站配置必须一致。
- 在线 SDO 读取结果比离线 XML 更能代表当前固件真实状态。
- 修改 PDO 后必须同步 `APPL_GenerateMapping()`、输入输出映射和 ESI。
- `0x001E Invalid input configuration` 优先查 PDO/SM 尺寸和对象字典一致性。
- 新增对象不能只加对象字典条目，还要考虑默认值、访问权限、PDO、ESI 和应用逻辑。

## 10. FoE Bootloader / 远程升级

本章说明当前 FoE / Bootloader 远程升级链路。新人接手固件升级功能时，应先理解 Flash 分区和双工程关系，再进行 FoE 下载测试。

### 10.1 总体架构

当前升级方案是 Bootloader + Application 双阶段架构：

```text
Bootloader
    ↓ 上电先运行
检查 backup 区是否有新固件
    ↓
有新固件且 CRC 正确 -> 搬运到 Application 区
    ↓
跳转 Application
    ↓
Application 运行 EtherCAT / CiA402 / FOC
    ↓
主站通过 FoE 下载新固件到 backup 区
    ↓
Application 复位回 Bootloader
```

FoE 下载不会直接覆盖正在运行的 Application。它先写 backup 分区，再由 Bootloader 在复位后完成搬运。

### 10.2 关键文件

| 文件 | 作用 |
| --- | --- |
| `SSC/Src/ecatfoe.c` | FoE 协议状态机。 |
| `SSC/Src/foeappl.c` | FoE 写请求和数据块回调。 |
| `SSC/Src/bootmode.c` | BOOT 状态接口。 |
| `SSC/Bootloader/firmwareupdate_SSC.c` | 应用侧固件下载、写 backup、CRC 校验、下载完成标志。 |
| `SSC/Bootloader/flashprog.c` | Flash 擦写、写入、关闭、CRC32。 |
| `SSC/Bootloader/FoE/GenerateFoEImage.ps1` | 根据 raw bin 生成末尾带 CRC32 的 FoE 镜像。 |
| `XMC4800xxxxx2048_IAP.icf` | IAR IAP Application 链接配置。 |

相关测试记录：

| 文件 | 说明 |
| --- | --- |
| `SSC/Bootloader/Test_log_FoE.md` | FoE / Bootloader 测试记录。 |
| `SSC/Bootloader/Test_log_PreOP.md` | EtherCAT PREOP/OP 相关测试记录。 |
| `SSC/Bootloader/IgH_SSH_Test_Manual.md` | IgH 命令行测试手册。 |

### 10.3 Flash 分区概念

远程升级必须区分以下区域：

| 区域 | 作用 |
| --- | --- |
| Bootloader 区 | 上电先运行，负责检查和搬运新固件。 |
| EEPROM emulation 区 | EtherCAT EEPROM / SII 或参数模拟 EEPROM 相关区域。 |
| Application 区 | 当前伺服应用固件运行区域。 |
| Backup 区 | FoE 下载时临时存放新固件。 |
| Metadata 页 | 记录新固件长度等信息，供 Bootloader 判断是否需要搬运。 |

具体地址以当前 Bootloader 工程和 IAP 链接脚本为准。新人不要凭印象手改地址，应同时核对 Bootloader、Application linker 和 Flash 写入模块。

### 10.4 普通烧录与 IAP 烧录区别

普通烧录：

- 适合本地调试。
- 可能从普通应用起始地址运行。
- 可能覆盖 Bootloader。

IAP 烧录：

- Application 必须链接到 IAP 应用区。
- Bootloader 保留在起始区。
- 烧录 Application 时不能全片擦除 Bootloader。
- 用于 FoE 远程升级验证。

如果 IAP Application 地址错误，常见现象包括：

- Bootloader 跳转后不运行。
- 中断向量表异常。
- IAR debug 时出现栈指针异常。
- FoE 下载看似成功但重启后应用不工作。

### 10.5 FoE 镜像生成

FoE 下载文件需要末尾追加官方流程一致的 CRC32。当前脚本位于：

```text
SSC/Bootloader/FoE/GenerateFoEImage.ps1
```

典型流程：

1. 编译 IAP Application，生成 raw binary。
2. 使用 `GenerateFoEImage.ps1` 生成 FoE 镜像。
3. 确认输出文件大小、payload 大小和 CRC32。
4. 用 TwinCAT 或 IgH FoE 工具写入从站。

不要直接把普通 bin 当作 FoE 文件下载，Bootloader 侧 CRC 校验可能失败。

### 10.6 FoE 下载流程

典型下载流程：

```text
主站切入 BOOT / FoE 状态
    ↓
FoE Write 请求
    ↓
foeappl.c 调用 FWUPDATE_StartDownload()
    ↓
连续接收 FoE 数据块
    ↓
FWUPDATE_Data() 写 backup 分区
    ↓
最后一包到达
    ↓
FLASHPROG_Close() + CRC32 校验
    ↓
写 metadata
    ↓
切回 INIT / 停止 mailbox
    ↓
FWUPDATE_StateTransitionInit() 置位下载完成标志
    ↓
主循环检测到完成标志并复位
    ↓
Bootloader 搬运新固件
```

### 10.7 已验证情况

历史测试中，FoE / Bootloader 主流程曾通过全擦 Flash 后复测验证：

- 全擦内部 Flash。
- 重新烧入 Bootloader。
- 烧入 IAP Application。
- 通过 FoE 写入新镜像。
- 读取 `0x6502` 从 `0x385` 变化到 `0x3A5`。
- 说明 Bootloader 已完成固件迁移，新 Application 生效。

但也出现过反向写入失败、设备下载后重新枚举异常、FoE protocol error 等现象。因此当前判断是：主链路已打通，但仍需要多轮上电、断电、不同版本和异常流程回归。

### 10.8 常见问题

| 现象 | 可能原因 | 排查方向 |
| --- | --- | --- |
| FoE 下载 CRC 错误 | FoE bin 未按官方 CRC 流程生成 | 重新运行 `GenerateFoEImage.ps1`。 |
| 下载后不复位 | 下载完成标志未置位 | 查 `FWUPDATE_StateTransitionInit()`、`APPL_StopMailboxHandler()`。 |
| 重启后应用不运行 | IAP 地址、Bootloader 跳转、向量表异常 | 查 linker、map、启动地址。 |
| 下载后设备消失 | 应用未启动、卡在 Bootloader、链路未恢复 | 断电重上电、读 `0x6502`、检查枚举。 |
| FoE 写入返回 protocol error | 状态、文件名、密码、数据块或 mailbox 处理异常 | 查 FoE 状态机和主站日志。 |
| 新固件未生效 | backup 未写入、metadata 未写、Bootloader 未搬运 | 查 backup、metadata、Bootloader 日志或标志。 |

### 10.9 FoE 测试建议

推荐测试顺序：

1. 先用 J-Link / IAR 确认 Bootloader + IAP Application 能正常启动。
2. 读取 `0x6502` 或版本对象，记录当前应用版本。
3. 生成带不同 `0x6502` 或版本标记的 FoE 镜像。
4. 用 FoE 写入。
5. 等待复位和重新枚举。
6. 重新读取 `0x6502` 或版本对象。
7. 断电重上电后再次确认版本。
8. 反向写入旧版本，验证回退能力。

### 10.10 本章关键结论

- FoE 下载写 backup，Bootloader 负责搬运，不是在线覆盖当前 Application。
- Application 必须使用 IAP 链接地址。
- FoE bin 必须追加正确 CRC32。
- 验证 FoE 是否成功，最好用 `0x6502` 或版本对象做可观察标记。
- 当前主链路已打通，但仍需要异常断电、反向升级和多版本回归。

## 11. 保护与故障处理

本章说明保护和故障处理路径。新人调试电机不发波、突然停机、状态字进入 Fault 时，应重点阅读本章。

### 11.1 保护模块位置

主要保护逻辑位于：

```text
User/s02_app/protect.c
User/h02_app/protect.h
```

相关辅助模块：

| 文件 | 说明 |
| --- | --- |
| `limitation.c` | 限幅相关逻辑。 |
| `power_speed_limitation.c` | 功率和速度限制。 |
| `adc_sample.c` | ADC 采样和电压电流计算。 |
| `motor_ctrl.c` | FOC 中调用部分实时保护和限幅。 |
| `timer_event.c` | 低频保护任务调度。 |

### 11.2 当前保护类型

当前工程涉及的保护方向包括：

- DC 母线过压。
- DC 母线欠压。
- 软件过流。
- 硬件过流 / Trap / Kill。
- 堵转 / 失步。
- 缺相。
- IPM / 功率级温度异常。
- 功率限制 / 速度限制。
- 通信断联后的控制状态处理仍需进一步完善。

不同保护的实时性不同。过流、Trap 等需要高实时性；温度、母线电压等可以放在低频周期中处理。

### 11.3 故障变量

底层故障常用变量：

```text
Motor0_stcRunPar.u32ErrorType
Motor0_stcRunPar.u32ErrorTypeBack
```

这些变量会影响：

- 电机状态机。
- PWM 输出使能。
- 停机逻辑。
- CiA402 错误反馈。
- 主站是否看到 Fault。

如果电机不响应，应优先检查当前是否已有故障位。

### 11.4 硬件过流 / Trap

硬件过流通常通过 PWM Kill / Trap 链路快速关断输出。相关入口在：

```text
User/s03_user/isr.c
ISR_Motor0OverCurrentHandler()
```

调试时要确认：

- 硬件过流输入引脚电平是否正确。
- Trap / Kill 模式是否配置正确。
- 过流触发后 PWM 是否真正关断。
- 错误位是否置位。
- 故障复位流程是否能清除错误并重新启动。

### 11.5 CiA402 故障映射

CiA402 故障映射入口：

```text
Motor_HasFault()
Motor_MapFaultToCia402()
CiA402_LocalError()
```

当前仍需继续完善底层错误到 CiA402 标准错误码的映射关系。理想状态下，主站不仅看到 Fault，还能通过错误码判断故障类型。

建议后续建立一张故障映射表：

| 底层错误 | CiA402 错误码 | 处理方式 |
| --- | --- | --- |
| 过压 | 待定义 | 停机、禁止使能。 |
| 欠压 | 待定义 | 停机或禁止使能。 |
| 软件过流 | 待定义 | 快速停机。 |
| 硬件过流 | 待定义 | 立即关断 PWM。 |
| 编码器异常 | 待定义 | 禁止闭环运行。 |
| 温度异常 | 待定义 | 降额或停机。 |

外部资料 `ECAT驱动器通讯协议及参数说明...md` 第 3.3 节列出了当前自定义错误码定义，包括 `MC_OVER_VOLT`、`MC_UNDER_VOLT`、`MC_DRIVE_OVER_TEMP`、`MC_MOTOR_OVER_TEMP`、`MC_ENC_ERROR`、`MC_ECAT_ERROR`、`MC_STEP_ERROR` 以及关节/编码器初始化类错误。后续完善 CiA402 fault 映射时，应优先用该表作为底层错误码来源，再决定映射到哪个 CiA402 标准错误码和 `0x603F Error Code`。

### 11.6 故障复位

CiA402 中故障复位通过 `0x6040` 的 Fault reset 位触发。但底层故障是否真正清除，还取决于：

- 保护源是否已经恢复正常。
- 底层错误位是否清除。
- 电机状态机是否允许重新启动。
- PWM 是否允许重新使能。
- 校零或传感器状态是否正常。

不要只清 `0x6041` 的 Fault 状态位。如果底层错误仍存在，状态字清了也会再次进入 Fault。

### 11.7 通信断联保护

当前风险项中仍需重点处理 EtherCAT 通信断联后的控制状态。建议后续明确以下策略：

- OP 退出时是否立即停止输出。
- SM watchdog 触发时是否清目标值。
- Link down 时是否进入安全停机。
- 主站重新进入 OP 时是否要求重新使能。
- 断联后位置/速度/转矩目标是否保持、清零或按斜坡停机。

这部分关系到现场安全，建议在 CiA402 状态机、EtherCAT 状态回退和电机状态机之间建立明确约束。

### 11.8 保护调试建议

排查保护问题时建议按顺序：

1. 读取 `u32ErrorType`。
2. 判断是实时保护还是低频保护触发。
3. 查看对应采样量是否真实异常。
4. 确认保护阈值来自哪里。
5. 确认故障触发后 PWM 是否按预期关断。
6. 确认 CiA402 状态是否进入 Fault。
7. 测试 Fault reset 后是否可以恢复。

### 11.9 本章关键结论

- 保护状态会直接影响电机是否发波和 CiA402 是否进入 Fault。
- 过流 / Trap 属于高实时性保护，必须确认硬件关断链路可靠。
- 故障复位不能只改状态字，还要清底层真实故障。
- 通信断联后的安全停机策略仍是后续重要风险项。

## 12. 调试方法

本章整理当前项目常用调试方法。新人接手时，建议先学会用 TwinCAT/IgH 看协议状态，再用 IAR 和示波器看控制链路。

### 12.1 调试工具分工

| 工具 | 用途 |
| --- | --- |
| IAR Debugger | 单步调试、观察变量、烧录本地固件。 |
| TwinCAT | 扫描从站、加载 ESI、看对象字典、调试 PDO/SDO/CiA402。 |
| IgH EtherCAT Master | 命令行复现、在线 SDO 读取、日志抓取。 |
| 示波器 | PWM、相电流、编码器 SPI、故障输入、Sync 信号。 |
| 电流探头 / 功率分析仪 | 电流波形、纹波、效率和响应。 |
| ProbeScope / VOFA | 历史变量观察接口，当前不是主调试方式。 |

### 12.2 EtherCAT 调试

建议顺序：

1. 扫描从站。
2. 确认 ESI 与固件版本匹配。
3. 读取基础对象。
4. 读取 PDO mapping。
5. 检查 `0x1C12/0x1C13`。
6. 尝试进入 PREOP、SAFEOP、OP。
7. 若失败，记录 AL Status Code 和主站日志。

常用判断：

- 扫描不到：先查硬件链路、PHY、ESC。
- PREOP 失败：查 mailbox、EEPROM、基础配置。
- SAFEOP 失败：查 PDO/SM 输入输出配置。
- OP 失败：查 DC、first output、SM watchdog、应用状态条件。

### 12.3 CiA402 调试

建议先用 SDO 单步验证：

1. 读 `0x6041` 看初始状态。
2. 写 `0x6040` 做状态切换。
3. 写 `0x6060` 切模式。
4. 读 `0x6061` 确认模式生效。
5. 写目标位置 / 速度 / 转矩。
6. 看 `CiA402_RealMotionControl()` 是否进入对应分支。
7. 看实际值对象是否更新。

不要一开始就用复杂 PLC 程序直接跑全流程。先用简单对象读写验证链路更快。

### 12.4 FOC 调试

FOC 调试建议从低风险项开始：

1. PWM 频率、死区、互补输出。
2. ADC offset 和电流方向。
3. 编码器角度和电角度。
4. 电流环。
5. 速度环。
6. 位置环。
7. EtherCAT 模式控制。

调试时应同时观察：

- 目标值。
- 反馈值。
- 环路误差。
- PI 输出。
- 限幅状态。
- 故障状态。
- PWM 输出。

### 12.5 FOC 耗时 `FocTimeCost`

当前代码中 `FocTimeCost` 用于粗略观察 FOC 中断耗时。它读取的是 CCU8 触发定时器当前计数值，更接近“从该 CCU8 周期起点到当前代码位置”的估算，不一定严格等于 ISR 入口到出口耗时。

如果需要精确测量 FOC ISR 耗时，建议：

- 在 ISR 入口和出口分别读取计数做差。
- 或用 GPIO 翻转后通过示波器测量脉宽。

不要简单把 `FocTimeCost` 当作绝对 ISR 执行时间，除非已确认计数起点和时钟频率。

### 12.6 FoE 调试

FoE 调试建议：

1. 先确认 Bootloader + IAP Application 本地烧录可启动。
2. 读版本标志，例如 `0x6502`。
3. 生成不同版本 FoE bin。
4. 执行 FoE 写入。
5. 等待复位和重新枚举。
6. 再读版本标志。
7. 查看 `SSC/Bootloader/Test_log_FoE.md` 对照历史现象。

### 12.7 调试记录规范

建议每次实机调试记录：

- 日期。
- 分支 / commit。
- 烧录方式。
- ESI 文件。
- 主站类型和版本。
- 拓扑连接。
- 从站位置。
- 关键对象读取结果。
- 复现步骤。
- 日志和结论。

当前工程中已有 `Test_log_PreOP.md`、`Test_log_FoE.md` 等记录，后续应继续沿用这种方式。

## 13. 典型开发任务指南

本章给出常见开发任务的操作路径。新人开发前应先判断任务属于电机控制、CiA402、EtherCAT、FoE 还是文档/配置类。

### 13.1 新增 SDO 对象

步骤：

1. 在对象结构体中新增字段。
2. 定义 entry description。
3. 定义对象名。
4. 加入对象字典表。
5. 设置默认值。
6. 如需特殊处理，添加读写回调。
7. 若需要主站显示，同步 ESI XML。
8. 用在线 SDO 读取验证。

注意：只读诊断对象和可写参数对象要区分。可写且需要掉电保存的对象，还要接入 Flash / EEPROM 保存机制。

参考资料：

- 新增 `0x8001` 参数对象时，参考外部资料第 2.1 节，重点核对缩放因子、单位、是否保存到 Flash。
- 新增 `0x8003` 命令对象时，参考外部资料第 2.2 节，重点核对命令执行前置条件，例如停机、无故障、参数口令等。
- 新增 `0x8005` 诊断对象时，参考外部资料第 2.3 节，重点核对只读/读写属性、实时数据来源和数据宽度。
- 新增 `0x8007` 字符串对象时，参考外部资料第 2.4 节，重点核对长度、编码和掉电保存策略。

### 13.2 修改 PDO 映射

步骤：

1. 修改 `0x160x/0x1A0x` mapping。
2. 修改 `APPL_GenerateMapping()`。
3. 修改 `APPL_InputMapping()` / `APPL_OutputMapping()`。
4. 修改 ESI XML。
5. 烧录固件。
6. 在线读取 PDO mapping。
7. 主站按相同 mapping 进入 OP。

常见错误是 XML 已经改长，但在线固件仍是短 PDO，导致主站配置和从站对象字典不一致。

参考资料：修改 PD/CSV/CSP 自定义 PDO 时，先看外部资料第 1 章，确认 `0x160x/0x1Axx` 索引、`0x600x/0x700x` 数据对象、subindex 顺序、位宽和比例系数；再修改固件 mapping、ESI XML 和主站配置。若是通讯延迟测试相关 PDO，参考第 1.5 节的 `0x6022/0x7022`。

### 13.3 新增或修改运行模式

步骤：

1. 确认 CiA402 模式值。
2. 更新 `0x6502` 支持模式。
3. 在 `CiA402_RealMotionControl()` 添加分支。
4. 在 `motor_SetRunMode.c` 实现底层接口。
5. 确认目标值和实际值单位。
6. 确认状态字标志。
7. 同步 PDO 和 ESI。
8. 用 SDO 验证，再用 PDO 周期验证。

参考资料：如果新增或调整 PD、CSV、CSP、自定义开环速度等客户协议模式，参考外部资料第 2.2 节 `0x8003:01 设置模式` 中的模式编号说明，并结合第 1.2~1.4 节核对对应模式的 PDO 数据定义。CiA402 标准模式值和客户自定义模式编号不要混用，代码中需要明确转换边界。

### 13.4 调整 PID 参数

步骤：

1. 确认是电流环、速度环还是位置环。
2. 找到参数来源。
3. 确认 Q 格式。
4. 低风险条件下调试。
5. 观察输出是否被限幅。
6. 记录调参结果。

不要在速度环或位置环不稳定时盲目改电流环，先确定异常属于哪一级环路。

参考资料：需要把 PID 参数开放给主站或做参数保存时，参考外部资料第 2.1 节 `0x8001` 中的电流环、速度环、位置环参数定义，并核对当前固件内部参数类型和缩放关系。

### 13.5 添加保护逻辑

步骤：

1. 确认保护源来自 ADC、GPIO、状态变量还是通信状态。
2. 判断实时性要求。
3. 高实时性保护放中断或高频路径，低实时性保护放周期任务。
4. 设置错误位。
5. 处理 PWM 输出和停机方式。
6. 映射到 CiA402 Fault。
7. 设计故障复位条件。

参考资料：保护阈值和故障码可参考外部资料第 2.1 节的过压、欠压、过温等阈值参数，以及第 3.3 节的错误码定义。开发时需要把“阈值来源”“底层错误位”“CiA402 Fault/错误码”“主站可读诊断对象”四者同时闭环。

### 13.6 修改 FoE 升级流程

步骤：

1. 确认 Bootloader 和 Application linker。
2. 修改 FoE 接收或 Flash 写入逻辑。
3. 重新生成 FoE bin。
4. 做本地烧录验证。
5. 做 FoE 写入验证。
6. 做断电重启验证。
7. 做回退版本验证。

不要直接在客户现场测试未验证过的 FoE 流程。

### 13.7 修改 ESI

步骤：

1. 复制当前 XML 做备份。
2. 修改对象、PDO、RevisionNo 或模块信息。
3. 如果修改了 `ecat_def.h` 相关基础配置，先运行 `SSC/Tools/Sync-EepromWithEcatDef.ps1 -WhatIf` 查看 EEPROM/ESI 对齐结果。
4. 确认无误后运行 `SSC/Tools/Sync-EepromWithEcatDef.ps1`，同步 `eeprom.h` 和 ESI 中的基础设备信息。
5. 检查 XML 和 `eeprom.h` diff，确认 Vendor/Product/Revision、Mailbox、FoE/BOOT、BootStrap、EEPROM size 等字段符合预期。
6. 在 TwinCAT 中重新加载 ESI。
7. 删除旧设备缓存或重新扫描。
8. 用 IgH 从 EEPROM 读取 SII/ESI 信息，对照 TwinCAT 看到的 XML 信息。
9. 在线 SDO 对照固件真实对象。
10. 进入 OP 验证。

注意：`Sync-EepromWithEcatDef.ps1` 的目的，是避免 IgH 从 EEPROM 读取的 ESI/SII 信息与 TwinCAT 读取的 ESI XML 信息不一致。它不是对象字典和 PDO 的完整生成器，修改 PDO 或对象后仍要按第 9 章的步骤人工核对。

### 13.8 文档更新

任何涉及以下内容的代码改动，都应同步文档：

- 对象字典。
- PDO mapping。
- ESI XML。
- FoE / Bootloader 流程。
- Flash 分区。
- 运行模式。
- 故障和保护。
- 已知风险和测试结论。

## 14. 当前遗留问题与优先级

本章汇总当前仍需关注的开发事项。具体进度以根目录 `README.md` 风险评估表和各测试日志为准。

### 14.1 高优先级

| 项目 | 当前判断 | 建议动作 |
| --- | --- | --- |
| EtherCAT 主站 warm restart 后恢复 | 客户现场仍有 OP timeout / SAFEOP ERROR 风险 | 继续做拓扑、DC、PHY/link、first output、SM watchdog 复现和诊断。 |
| CiA402 状态机真实绑定 | 当前仍需和真实电机状态进一步对应 | 绑定上电、校准、使能、运行、停机、故障和复位。 |
| 通信断联安全处理 | OP 退出、link down、SM watchdog 后策略需明确 | 设计断联停机、目标清理和重新使能流程。 |
| 速度单位和低速精度 | 客户端速度单位和内部 Q 格式仍需统一 | 将速度链路梳理为更高精度单位，例如 Q8 Hz。 |
| 掉电数据保存 | 参数、校准、版本信息需要持久化 | 设计 Flash 模拟 EEPROM 数据结构、CRC、版本和异常断电策略。 |

### 14.2 中优先级

| 项目 | 当前判断 | 建议动作 |
| --- | --- | --- |
| PP 轨迹规划 | 已有实验函数，仍需实机闭环确认 | 完善梯形/三角规划、末端减速、到位判断。 |
| Vendor 对象调参 | `0x2000~0x3FFF` 仍需系统化 | 区分只读诊断、实时参数、持久化参数。 |
| 故障映射表 | 当前只完成部分映射 | 建立底层故障到 CiA402 错误码表。 |
| FoE 回归 | 主链路通过，但异常流程仍需测 | 多版本、反向升级、异常断电、重复下载回归。 |

### 14.3 低优先级或长期优化

| 项目 | 当前判断 | 建议动作 |
| --- | --- | --- |
| SPI 中断 / DMA | 当前可先使用现有读取路径 | 后续优化采样实时性和 CPU 占用。 |
| ProbeScope / VOFA | 当前不是主要调试方式 | 如需要再整理使用说明。 |
| ClassB / 看门狗 | 当前未启用 | 量产前再按安全需求评估开启。 |

### 14.4 优先级建议

建议后续按以下顺序推进：

1. 先解决 EtherCAT OP 恢复和对象/PDO/ESI 一致性。
2. 再完善 CiA402 状态机和通信断联安全策略。
3. 然后统一速度/位置单位和低速控制精度。
4. 接着做掉电保存和 Vendor 参数闭环。
5. 最后优化 PP 轨迹、FoE 回归和控制性能。

## 15. 附录

本章收集新人常查的信息。后续可继续补充为表格化协议手册。

### 15.1 常用文件索引

| 类型 | 文件 |
| --- | --- |
| 主函数 | `User/s03_user/main.c` |
| 中断 | `User/s03_user/isr.c` |
| FOC 主流程 | `User/s02_app/motor_ctrl.c` |
| 运行模式 | `User/s02_app/motor_SetRunMode.c` |
| EtherCAT 到控制映射 | `User/s02_app/motor_Ecat2Ctrl.c` |
| 保护 | `User/s02_app/protect.c` |
| CiA402 | `SSC/Src/cia402appl.c`、`SSC/Src/cia402appl.h` |
| EtherCAT 配置 | `SSC/Src/ecat_def.h` |
| FoE | `SSC/Src/foeappl.c`、`SSC/Src/ecatfoe.c` |
| Bootloader 应用侧 | `SSC/Bootloader/firmwareupdate_SSC.c`、`SSC/Bootloader/flashprog.c` |
| ESI | `SSC/UNIONT_ECT_Cia402.xml` |
| EEPROM / ESI 对齐工具 | `SSC/Tools/Sync-EepromWithEcatDef.ps1` |

### 15.2 常用对象速查

| 对象 | 说明 |
| --- | --- |
| `0x6040` | Controlword |
| `0x6041` | Statusword |
| `0x6060` | Modes of Operation |
| `0x6061` | Modes of Operation Display |
| `0x6064` | Position Actual Value |
| `0x606C` | Velocity Actual Value |
| `0x6071` | Target Torque |
| `0x6077` | Torque Actual Value |
| `0x6078` | Current Actual Value |
| `0x607A` | Target Position |
| `0x607F` | Max Profile Velocity |
| `0x6081` | Profile Velocity |
| `0x6083` | Profile Acceleration |
| `0x6084` | Profile Deceleration |
| `0x60FF` | Target Velocity |
| `0x6502` | Supported Drive Modes |

### 15.3 常用 PDO 对象

| 对象 | 说明 |
| --- | --- |
| `0x1600` | RxPDO mapping |
| `0x1601` | CSP RxPDO mapping |
| `0x1602` | CSV RxPDO mapping |
| `0x1A00` | TxPDO mapping |
| `0x1A01` | CSP TxPDO mapping |
| `0x1A02` | CSV TxPDO mapping |
| `0x1C12` | RxPDO Assign |
| `0x1C13` | TxPDO Assign |

### 15.4 常见错误码和现象

| 现象 / 错误 | 优先排查 |
| --- | --- |
| `0x06090011 Subindex does not exist` | 当前在线固件没有该 subindex，确认是否烧录新固件。 |
| `0x001E Invalid input configuration` | PDO/SM 尺寸、ESI、对象字典不一致。 |
| `0x001A Synchronization error` | 区分主站退出阶段还是下一次进 OP 阶段，检查 DC / Sync。 |
| SAFEOP -> OP timeout | DC、first output、SM watchdog、应用层输出条件。 |
| FoE CRC 错误 | FoE bin 未按正确 CRC 流程生成。 |
| FoE 后版本不变 | backup、metadata、Bootloader 搬运或复位流程异常。 |
| 电机不发波 | 状态机、保护、PWM 使能、运行模式、目标值。 |
| 电机猛转 | 位置目标初始化、模式切换、编码器方向、单位换算。 |

### 15.5 常用 Q 格式和单位

当前工程存在多种定点格式，修改前必须确认单位：

| 格式 / 单位 | 常见用途 |
| --- | --- |
| Q8 | 电流、转矩、部分速度内部量。 |
| Q12 | 部分 PID、滤波或角度表相关量。 |
| Q15 | 速度 PI 参数、位置 PI 参数，以及位置环中的位置误差中间量。位置误差当前由 Q19 位置差除以 `Q4(1)` 得到。 |
| Q19 | 机械位置 / 编码器位置相关量，1 圈 = `2^19` = `524288`。EtherCAT `0x607A` 当前也按该格式进入 PP/CSP 位置链路。 |
| Q22 | 电角度相关量。 |
| Q22 Hz | 速度斜坡内部累加量，例如 `i32Q22_TargetSpeedWmHz`、`i32Q22_TargetWmIncTs`、`i32Q22_TargetWmDecTs`。`TargetWmIncTs/DecTs` 是 1 ms 步进量，转换到 Q8 Hz 时右移 14 位。 |
| rpm | 部分速度命令和反馈仍使用，位置环当前输出到 `i32CmdSpdRpm` 时按 Q0 rpm 解释。 |
| Hz / Q8 Hz | 速度环内部目标和反馈的主要单位，`rpm -> Q8 Hz` 的换算为 `rpm * 256 / 60`。 |

不要只看变量名判断单位，应回到赋值和换算位置确认。

### 15.6 建议保留的测试记录

每次交付或重要改动后建议记录：

- 当前分支和 commit。
- 固件版本或 `0x6502` 标志。
- 使用的 ESI XML。
- 主站类型和版本。
- 拓扑。
- PDO mapping 在线读取结果。
- 是否能进入 OP。
- 电机运行模式测试结果。
- FoE 升级测试结果。
- 异常现象和日志。

### 15.7 新人接手后的建议路线

建议新人按以下节奏接手：

1. 第一天：编译、烧录、TwinCAT 扫描、SDO 读取。
2. 第二天：看主循环、FOC 中断、速度/位置反馈。
3. 第三天：验证 PP/PV/CSP/CSV/CST 中至少一个简单模式。
4. 第四天：读对象字典、PDO、ESI，并用在线 SDO 对照。
5. 第五天：理解 FoE / Bootloader，并做一次受控升级验证。
6. 之后再进入具体开发任务，例如状态机、PDO、速度单位或 PP 轨迹优化。

### 15.8 外部 EtherCAT 参考资料索引

参考资料根目录：

```text
https://192.168.1.19/svn/研发部/01 研发项目/01 具身智能产品线/HRS11项目/01 项目文档/06_手册与资料开发/ECAT_相关文档
```

当前可重点参考：

```text
https://192.168.1.19/svn/研发部/01 研发项目/01 具身智能产品线/HRS11项目/01 项目文档/06_手册与资料开发/ECAT_相关文档/自拟pdo协议参数说明/ECAT驱动器通讯协议及参数说明+226ca756-dbb5-4123-99ac-4c40f63a40cc.md
```

| 开发内容 | 建议参考章节 | 可获得的信息 | 应同步核对的工程位置 |
| --- | --- | --- | --- |
| 自定义 PDO 映射 | 第 1.1 节 | RxPDO / TxPDO 索引、PD/CSV/CSP/延迟测试 mapping。 | `SSC/Src/cia402appl.h/c`、ESI XML、TwinCAT PDO 配置。 |
| PD 模式周期数据 | 第 1.2 节 | `0x6001/0x7001` 的参数、位宽、比例系数。 | `APPL_InputMapping()`、`APPL_OutputMapping()`、电机控制目标接口。 |
| CSV 模式周期数据 | 第 1.3 节 | `0x6002/0x7002` 的速度目标和反馈定义。 | CSV 模式分支、速度单位换算、ESI。 |
| CSP 模式周期数据 | 第 1.4 节 | `0x6003/0x7003` 的位置目标和反馈定义。 | CSP 模式分支、位置单位换算、ESI。 |
| 通讯延迟测试 | 第 1.5 节 | `0x6022/0x7022` 当前时间读写对象。 | 延迟测试对象、主站测试脚本、PDO 周期验证。 |
| 可保存参数 | 第 2.1 节 | `0x8001` 参数表、缩放、单位、保护阈值、PID、编码器参数。 | `union402appl.h`、参数保存模块、Flash / EEPROM 设计。 |
| SDO 命令接口 | 第 2.2 节 | `0x8003` 设置模式、启动、停止、保存、清错、校准、app 跳 boot。 | SDO 写回调、状态机、Bootloader 跳转保护条件。 |
| 诊断与状态对象 | 第 2.3 节 | `0x8005` 运行状态、电压、温度、电流、软件状态字、版本号、错误计数。 | 诊断对象、状态回填、主站监控界面。 |
| 字符串/身份信息 | 第 2.4 节 | `0x8007` 字符串类参数和 SN。 | 设备身份对象、SN 写入、掉电保存。 |
| 参数和错误码 | 第 3 章 | PD 参数范围、扭矩限值、底层错误码和编码器错误码。 | 保护模块、CiA402 fault 映射、错误码文档。 |
| PD 启动流程 | 第 4 章 | PreOP、PDO 映射、通过 `0x8003:02` 启动电机的流程。 | TwinCAT 调试步骤、产测脚本、上位机控制流程。 |

使用这些资料时要注意：外部协议文档描述的是期望对外接口，工程代码和在线 SDO 读取结果代表当前固件真实实现。若三者不一致，应先记录差异，再决定是修代码、修 ESI，还是更新协议文档。
