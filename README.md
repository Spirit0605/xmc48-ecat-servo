# XMC4800 EtherCAT SSC Servo

基于 Infineon XMC4800 的 EtherCAT 伺服驱动工程，集成 Beckhoff EtherCAT Slave Stack Code（SSC）与 CiA402 设备模型，用于电机 FOC 控制、位置/速度/转矩模式调试以及 TwinCAT 等 EtherCAT 主站联调。

当前工程版本来自 `ETHCAT_SSC_AUT_BASE_XMC48_Servo_V0.3.3` 系列，主要面向 XMC4800-E196x2048 / XMC4800-2048 目标芯片。

文档面向公司内部开发人员指导快速上手

## 项目定位与交付目标

本工程不是单独的电机控制 demo，而是面向伺服驱动产品形态的固件框架。项目目标是把 XMC4800 底层外设、FOC 电机控制、EtherCAT 实时通信、CiA402 标准对象模型和客户硬件适配整合到同一套工程中，逐步形成可联调、可验证、可交付、可维护的 EtherCAT 伺服驱动固件。

当前阶段的核心目标包括： 

- 打通 EtherCAT 主站到驱动器底层控制的完整链路。(基本完成)
- 按 CiA402 标准完成控制字、状态字、模式切换、目标值下发和实际值反馈。(基本完成)
- 支持位置、速度、转矩等典型伺服控制模式。(完成)
- 将协议状态机与真实电机状态逐步绑定，包括上电、校准、使能、运行、停机、故障和故障复位。(进行中)
- 形成对象字典、PDO/SDO、厂家自定义对象和调试流程的工程文档。(进行中)

## 当前工程状态

当前工程已经完成主体框架搭建，重点从“功能接入”进入到“实机稳定性、协议一致性和交付质量收敛”阶段。

已完成或基本打通的内容：

- XMC4800 平台基础工程已建立，DAVE 生成代码、XMCLib、CMSIS、启动文件和 IAR 工程已集成。
- EtherCAT SSC 从站框架已接入，工程包含 `ECAT_SSC` DAVE APP 和 SSC 源码。
- CiA402 基础对象字典和状态机已接入，支持标准控制字、状态字、模式选择和模式反馈。
- 主站可以通过 EtherCAT 对象下发目标位置、目标速度、目标转矩等控制量。
- PP、PV、CSP、CSV、CST 等模式到底层控制接口的映射关系已建立。
- 电机 FOC 控制链路已经具备，包括 PWM、ADC、电流环、速度环、位置环、限幅和保护逻辑。
- 已接入部分故障检测与 CiA402 故障码映射，底层错误可向主站转换反馈。
- ProbeScope / VOFA 等调试接口已保留，便于实机观察控制变量和运行状态。(已淘汰现在用TwinCAT监控)

## 当前重点问题与测试结论

| 分类 | 当前内容 |
| --- | --- |
| 客户现场现象 | mapping 功能已具备，正常情况下可进入 OP；但主站退出而模组不断电时，再次从 PREOP / SAFEOP 进入 OP 可能出现 timeout，模组重新上电后恢复正常。 |
| 客户主站背景 | IgH 1.5.3；同一总线上存在其他品牌模组，其他模组可正常恢复。 |
| 当前排查原则 | 优先确认从站对象字典、PDO 定义、SyncManager 尺寸、DC 配置与主站实际读取结果是否一致，再判断状态机无法进入 OP 的真正原因。 |

| 项目 | 当前状态 | 结论 |
| --- | --- | --- |
| PDO mapping 容量修改 | 本地代码已将 `SSC/Src/cia402appl.h` 中 PDO mapping 对象容量从 8 项提升到 10 项，包含 `MAX_PDO_ENTRIES`、统一 PDO entry description、默认 PDO map 初始化数组。 | 代码侧已完成容量扩展。 |
| 在线从站固件状态 | 2026-06-11 使用树莓派 `192.168.1.112` / IgH 1.6.9 测试，当前在线 `UNIONT_Cia402` 仍未暴露 10 个 PDO mapping subindex。 | 当前实物尚未运行包含 `MAX_PDO_ENTRIES=10` 的新固件，或在线设备不是该版本。 |
| SDO 读取结果 | `0x1600/0x1A00` 在 subindex 6 以后返回 `0x06090011: Subindex does not exist`；`0x1602/0x1A02` 在 subindex 3 以后返回同样错误。 | 10 项 PDO mapping 尚未在当前在线固件上生效。 |
| UNIONT_Cia402 当前配置 | 当前位于 `0:2`；主站读取到当前启用 PDO 为 `0x1602/0x1A02`，SM2/SM3 各 6 byte。 | 使用当前实际 PDO 配置可进入 OP。 |
| ZeroErr Driver 当前配置 | 当前位于 `0:1`；使用 DC 配置时可能出现 `Slave did not sync after 5000 ms`，但随后仍可进入 SAFEOP 和 OP。 | DC 同步等待偏长，但不是 `SAFEOP -> OP timeout`。 |
| 长 PDO 配置失败 | 使用与当前从站对象字典不一致的长 PDO 配置时，会在 `PREOP -> SAFEOP` 阶段被拒绝，并报 `0x001E Invalid input configuration`。 | 属于主站 PDO/SM 尺寸与从站实际对象字典不匹配，不能作为客户 OP timeout 的有效复现。 |
| 主站退出后的 `0x001A` | 主站应用退出后偶发 `0x001A Synchronization error`，在 `UNIONT_Cia402` 和 `ZeroErr Driver` 上都观察到过。 | 更像是周期同步停止后的退出阶段现象；只要下一次仍能进 OP，不能直接认定为恢复失败根因。 |

| 当前未复现项 | 结果 |
| --- | --- |
| 客户描述的 `SAFEOP -> OP` 阶段 `Timeout while setting state OP` | 在树莓派 IgH 1.6.9 环境下尚未复现。 |
| `UNIONT_Cia402` 当前实际 PDO 配置进入 OP | 可进入 OP。 |
| `ZeroErr Driver` 调换连接顺序后进入 OP | 虽有 DC 同步等待偏长，但仍可进入 OP。 |

| 下一步排查项 | 重点动作 |
| --- | --- |
| 验证 10 项 PDO mapping 是否真正生效 | 烧录包含 `MAX_PDO_ENTRIES=10` 修改的新固件后，重新用 IgH 读取 `0x1600/0x1A00` 的 subindex 6~10。 |
| 若复现 `SAFEOP -> OP timeout` | 抓从站进入 OP 前的内部条件：`bDcRunning`、`bEcatFirstOutputsReceived`、`bSmSyncSequenceValid`、`i16WaitForPllRunningCnt`、首帧输出 PDO、WKC 变化和 DC Sync0 时序。 |
| 若出现 `0x001E Invalid input configuration` | 优先比较主站配置的 PDO entry、SM2/SM3 byte size 与从站 SDO 读取到的 PDO map 是否一致。 |
| 若出现 `0x001A Synchronization error` | 先区分它发生在主站退出阶段还是下一次进入 OP 阶段；退出阶段的 `0x001A` 不一定是恢复失败根因。 |

| 文档 | 用途 |
| --- | --- |
| `SSC/Bootloader/Test_log_PreOP.md` | PREOP / OP 复现与对比测试记录。 |
| `SSC/Bootloader/IgH_SSH_Test_Manual.md` | 树莓派 IgH SSH 命令行测试手册。 |
| `SSC/Bootloader/Test_log_FoE.md` | FoE / Bootloader 相关测试记录。 |

## 功能概览

- USB CDC 直连调试：支持设备握手、参数读写/保存、状态监视，配套 Dexa Drive Tool V3.1.0；协议和使用方法见 [`TOOLS/USBProtocol/README.md`](TOOLS/USBProtocol/README.md)。
- EtherCAT 从站通信，使用 DAVE `ECAT_SSC` APP 生成的底层适配代码。
- CiA402 伺服对象模型与状态机，入口位于 `SSC/Src/cia402appl.c`。
- 支持 PP、PV、CSP、CSV、CST 等常见驱动模式的目标值下发与底层控制接口转换。
- 电机 FOC 控制框架，包含 PWM、ADC、SVPWM、坐标变换、PID、限幅、保护、速度/位置命令处理等模块。
- 角度传感器、上电校准、故障映射和保护逻辑调试接口。
- ProbeScope / VOFA 调试支持。

## 开发环境

推荐使用仓库中已有的工程文件打开和构建：

- DAVE：DAVE 4.5
- IAR：IAR Embedded Workbench for ARM 8.40 或更高版本
- 目标器件：Infineon `XMC4800-E196x2048`
- 输出产物：`Debug/Exe/XMC4800ServoMotor.elf`

工程同时包含 DAVE/Eclipse 工程文件和 IAR 工程文件：

- DAVE/Eclipse：`.project`、`.cproject`
- IAR Workspace：`XMC4800ServoMotor.eww`
- IAR Project：`XMC4800ServoMotor.ewp`

## 目录结构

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
│   ├── Src/                # EtherCAT SSC 与 CiA402 应用代码
│   └── *.xml / *.esp       # ESI、对象字典和 SSC 参考配置
├── User/
│   ├── h01_module/         # 底层算法模块头文件
│   ├── s01_module/         # SVPWM、PID、滤波、坐标变换等算法实现
│   ├── h02_app/            # 电机控制应用层头文件
│   ├── s02_app/            # 速度、位置、保护、EtherCAT 到控制映射等应用实现
│   ├── h03_user/           # 硬件初始化、中断、用户接口头文件
│   ├── s03_user/           # main、ISR、chip init、customer interface
│   └── XMC4800ServoMotor.a # 部分封装库
├── ProbeScope/             # ProbeScope / VOFA 调试接口
├── Startup/                # GCC/DAVE 启动文件
├── IAR Startup/            # IAR 启动文件
├── Debug/                  # 构建输出目录
└── XMC4800ServoMotor.*     # IAR 工程、依赖和调试配置文件
```

## 代码框架大纲

工程代码可以按四层理解。

**硬件与外设驱动层**

该层负责芯片启动、时钟、外设初始化、中断、PWM、ADC、SPI、GPIO、EtherCAT ESC 等基础能力，主要由 `Dave/Generated`、`Libraries`、`Startup`、`IAR Startup` 和 `User/s03_user` 中的初始化代码组成。

**电机控制算法层**

该层负责把控制目标转换为实际 PWM 输出，包含 SVPWM、坐标变换、PID、电流环、速度环、位置环、滤波、限幅和保护等模块，主要位于 `User/s01_module`、`User/h01_module`、`User/s02_app` 和 `User/h02_app`。

**EtherCAT 通信层**

该层负责从站协议栈、对象字典、PDO、SDO、SyncManager、ESI XML 和主站周期数据交换，主要位于 `SSC/Src`、`Dave/Generated/ECAT_SSC` 和 `SSC` 下的 XML/ESP 配置文件。

**CiA402 应用映射层**

该层负责把 CiA402 标准对象映射到底层电机控制接口。例如主站写入 `0x6060` 切换模式，写入 `0x607A` 下发目标位置，写入 `0x60FF` 下发目标速度，固件内部再转换为 FOC 控制目标。关键文件包括 `SSC/Src/cia402appl.c`、`User/s02_app/motor_Ecat2Ctrl.c` 和 `User/s02_app/motor_SetRunMode.c`。

## 构建方法

### 使用 IAR

1. 打开 `XMC4800ServoMotor.eww`。
2. 选择 `Debug` 配置。
3. 确认目标芯片为 `XMC4800-E196x2048`。
4. 执行 `Project -> Make`。
5. 构建成功后，固件输出在 `Debug/Exe/XMC4800ServoMotor.elf`。

注意：`XMC4800ServoMotor.ewp` 中仍保留了一些历史绝对路径 include 配置，但前面的 `$PROJ_DIR$` 相对路径已经覆盖当前工程所需的主要 include 目录。若在新电脑上打开后报 include 路径错误，优先检查 IAR 的 include path 是否指向本仓库内的 `SSC`、`User`、`Dave/Generated`、`Libraries`。

### 使用 DAVE

1. 在 DAVE 4.5 中通过 `File -> Import -> Existing Projects into Workspace` 导入本目录。
2. 如修改 DAVE APP 配置，先重新生成 `Dave/Generated`。
3. 编译前确认 `Libraries`、`SSC`、`User`、`Dave/Generated` 都在 include path 中。

## 主程序流程

入口文件为 `User/s03_user/main.c`。

#### 启动阶段：

1. 调用 `DAVE_Init()` 初始化 DAVE APP 和外设。
2. 调用 `CiA402_Init()` 初始化 CiA402 轴对象。
3. 调用 `APPL_GenerateMapping()` 生成 PDO 映射大小。
4. 初始化 PWM、FOC 参数、角度传感器、系统定时器和中断。
5. 启动 CCU8 PWM 定时器。

#### 主循环：

1. 每轮循环先调用 `MainLoop()`，处理 EtherCAT SSC 协议栈、邮箱、状态机和周期数据交换。
2. 检查 `FWUPDATE_GetDownloadFinished()`，如果 FoE 固件下载已经完成，则调用 `FirmwareUpdate_ResetToBootloader()` 复位并进入 Bootloader 处理固件迁移。
3. 当前软件看门狗未启用，`WATCHDOG_Start()` 和 `Watchdog_Handler()` 处于注释状态；主循环中保留的 `WATCHDOG_Service()` 逻辑通常不会被触发。ClassB/IEC60730 当前总开关也为 `FALSE`。
4. `SysTickTimer_Handler()` 每 1 ms 置位 `Systick1msFlag`，主循环检测到该标志后清零，并执行后台 ADC 读取、`Timer0_Event()`、位置/速度命令下发和电机启停状态机。
5. `Timer0_Event()` 内部按 1 ms、5 ms、50 ms 节拍执行低优先级任务，包括速度环 1 ms 任务、速度滤波、停机计时、母线电压保护、上电校零、过流/缺相清除、功率故障清除、LED 告警和温度保护等。
6. 主循环每个 1 ms 周期还会调用 `Motor0_PosSetCmd()`、`Motor0_SpdSetCmd()` 和 `Motor0_SetRunMode()`；其中 `Motor0_SetRunMode()` 负责当前运行模式任务，例如上电校零或后续运行模式处理。
7. 如果 `Motor0_stcRunPar.u8Status` 为 `MOTOR_INIT`，主循环调用 `Motor0_Start()`；如果为 `MOTOR_STOPPING`，主循环调用 `Motor0_Stop()`；其他状态保持当前运行状态。

```mermaid
flowchart TD
    A["上电复位"] --> B["DAVE_Init<br/>初始化 DAVE APP 和外设"]
    B --> C["CiA402_Init<br/>初始化 CiA402 轴对象"]
    C --> D["APPL_GenerateMapping<br/>生成当前 PDO 输入/输出长度"]
    D --> E{"DAVE_Init<br/>是否成功?"}
    E -->|否| Z["停在错误 while"]
    E -->|是| F["关中断<br/>PWM_M0_TimerInit<br/>Motor0_InitPar"]
    F --> G["使能 PWM/Trap 中断<br/>再开全局中断"]
    G --> H["启动 1ms SYSTIMER<br/>启动 CCU8 PWM"]
    H --> I["初始化 MU200/MU128 角度传感器<br/>ProbeScope 当前关闭"]
    I --> J["主循环 while(1)"]

    J --> K["MainLoop<br/>处理 EtherCAT SSC"]
    K --> L{"FoE 下载完成?"}
    L -->|是| M["FirmwareUpdate_ResetToBootloader<br/>复位进入 Bootloader"]
    L -->|否| N["看门狗当前未启用<br/>ClassB 当前关闭"]
    N --> O{"Systick1msFlag == 1?"}
    O -->|否| J
    O -->|是| P["清 Systick1msFlag<br/>100ms 空闲事件计数"]
    P --> Q["ADC_M0_ReadBackGroundChannel<br/>读取后台 ADC"]
    Q --> R["Timer0_Event<br/>执行 1ms/5ms/50ms 低优先级任务"]
    R --> S["Motor0_PosSetCmd<br/>Motor0_SpdSetCmd"]
    S --> T{"Motor0_stcRunPar.u8Status"}
    T -->|MOTOR_INIT| U["Motor0_Start"]
    T -->|MOTOR_STOPPING| V["Motor0_Stop"]
    T -->|其它| W["保持当前状态"]
    U --> X["Motor0_SetRunMode<br/>执行上电校零/运行模式任务"]
    V --> X
    W --> X
    X --> Y["返回主循环"]
    Y --> J

    style J fill:#ff9999
    style R fill:#99ccff
    style U fill:#99ff99
    style V fill:#99ff99
```

#### PWM中断：
入口文件为`User/s03_user/isr.c`

当前 `FocTimeCost` 用于粗略观察 FOC 控制中断耗时。代码在中断末尾读取 `PWM_CCU8_M0_Trigger` 的当前计数值，并记录运行期间观察到的最大值：

```c
FocTimeCostTemp = XMC_CCU8_SLICE_GetTimerValue(PWM_CCU8_M0_Trigger.ccu8_slice_ptr);
if(FocTimeCost < FocTimeCostTemp) FocTimeCost = FocTimeCostTemp;
```

当前 XMC4800 配置下 `PWM_FREQUENCY_Hz = 72000000`，因此可按以下方式粗略换算：

```text
耗时(s)  = FocTimeCost / 72000000
耗时(us) = FocTimeCost / 72
```

注意：该值是读取 CCU8 触发定时器当前计数得到的估算值，更接近“从该 CCU8 周期起点到当前代码位置的计数”，不一定严格等于 ISR 入口到出口耗时。如果需要精确测量 FOC ISR 自身耗时，应在中断入口和出口分别读取计数做差，或通过 GPIO 翻转后用示波器测量。


```mermaid
flowchart TD
    A["ISR_Motor0MainCtrlHandler<br/>PWM 控制中断触发"] --> B["ADC_M0_ReadCurrentAd<br/>按当前扇区读取相电流"]
    B --> C["Motor0_SetCtrlMode<br/>更新电机控制状态"]
    C --> D["Motor0_CtrlProcess<br/>执行 FOC 控制核心"]
    D --> E["电流环/速度环/位置环相关处理<br/>坐标变换、PI 调节、SVPWM 输出"]
    E --> F["ClassB 当前关闭<br/>IEC60730 检查不参与编译"]
    F --> G["记录 FOC 最大耗时<br/>FocTimeCost"]
    G --> H["ProbeScope 当前关闭<br/>不执行 ProbeScope_Sampling"]
    H --> I["返回"]

    style A fill:#ff6666
    style D fill:#ffcc99
    style E fill:#ffcc99
```

## EtherCAT / CiA402

CiA402 相关代码主要在：

- `SSC/Src/cia402appl.c`
- `SSC/Src/cia402appl.h`
- `SSC/Src/ecat_def.h`
- `User/s02_app/motor_Ecat2Ctrl.c`
- `User/s02_app/motor_SetRunMode.c`

常用对象：

| Index | 名称 | 说明 |
| --- | --- | --- |
| `0x6040` | Controlword | 主站控制字 |
| `0x6041` | Statusword | 从站状态字 |
| `0x6060` | Modes of Operation | 运行模式设定 |
| `0x6061` | Modes of Operation Display | 当前模式反馈 |
| `0x6064` | Position Actual Value | 实际位置 |
| `0x606C` | Velocity Actual Value | 实际速度 |
| `0x6071` | Target Torque | 目标转矩 |
| `0x6072` | Max Torque | 最大转矩 |
| `0x6077` | Torque Actual Value | 实际转矩 |
| `0x6078` | Current Actual Value | 实际电流 |
| `0x607A` | Target Position | 目标位置 |
| `0x6081` | Profile Velocity | 轮廓速度 |
| `0x6083` | Profile Acceleration | 加速度 |
| `0x6084` | Profile Deceleration | 减速度 |
| `0x60FF` | Target Velocity | 目标速度 |
| `0x6502` | Supported Drive Modes | 支持的驱动模式 |

#### 模式使用及其所需对象的单位含义

目前`0x6502 == 0x385 `，对应支持的驱动模式如下。
- PP 模式
`0x6064`：反馈位置，单位为编码器位置计数（Q19多圈计数）
`0x606C`：反馈速度，单位为 rpm
`0x607A` ：目标位置，单位为编码器位置计数
`0x6081`：轮廓速度，单位为 rpm
`0x6083`：轮廓加速度，单位为 rpm/s
`0x6084`：轮廓减速度，单位为 rpm/s
- PV 模式
`0x606C`：反馈速度，单位为 rpm
`0x60FF`：目标速度，单位为 rpm
`0x6083`：轮廓加速度，单位为 rpm/s
`0x6084`：轮廓减速度，单位为 rpm/s
- CSP 模式
`0x607A`：目标位置，单位为编码器位置计数
- CSV 模式
`0x60FF`：目标速度，单位为 rpm
- CST 模式
`0x6071`：目标转矩，单位为 Q8格式 Nm
`0x6077`：实际转矩，单位为 Q8格式 Nm，Iq电流乘以电机转矩常数得到
`0x6078`：实际电流，单位为 Q8格式 A
`0x6072` 的最大转矩在 CST 模式下也可以理解为电流限幅值，单位换算为 mA 时需要乘以电机转矩常数（例如 0.1 Nm/A 则乘以 10）。

#### 当前模式到控制接口的大致对应关系：

| 模式 | CiA402 含义 | 底层接口 |
| --- | --- | --- |
| `PROFILE_POSITION_MODE` | PP 位置规划模式 | `Motor_SetPpTarget()` |
| `PROFILE_VELOCITY_MODE` | PV 速度规划模式 | `Motor_SetPvTarget()` |
| `CYCLIC_SYNC_POSITION_MODE` | CSP 周期同步位置 | `Motor_SetCspTarget()` |
| `CYCLIC_SYNC_VELOCITY_MODE` | CSV 周期同步速度 | `Motor_SetCsvTarget()` |
| `CYCLIC_SYNC_TORQUE_MODE` | CST 周期同步转矩 | `Motor_SetCstTarget()` |

ESI / XML 文件主要放在 `SSC/` 目录。TwinCAT 联调时，应选择与当前对象字典和 PDO 映射一致的 XML 文件，例如 `SSC/UNIONT_ECT_Cia402.xml` 或当前调试版本对应的 XML。

## 调试与验证建议

- EtherCAT 联调优先确认从站能从 `INIT -> PREOP -> SAFEOP -> OP` 正常切换。
- 运行模式切换由 `0x6060` 触发，`motor_Ecat2Ctrl.c` 中会在模式变化时更新 `0x6061` 并执行对应初始化。
- 速度单位、位置 Q 格式和转矩到 Iq 的换算集中在 `motor_SetRunMode.c`，修改对象单位时需要同步检查这里。
- 故障映射入口为 `Motor_MapFaultToCia402()`，实际错误源来自 `Motor0_stcRunPar.u32ErrorType`。
- 实机验证时建议先验证通信状态切换，再验证 CiA402 控制字流程，最后逐步打开 PP、PV、CSP、CSV、CST 等运行模式。
- 如果主站状态和电机实际状态不一致，优先检查 `0x6041` 状态字、`LocalAxes[0].i16State`、`Motor0_stcRunPar.u8Status` 和故障标志之间的对应关系。

## 常见修改点

- 电机参数、限幅、保护阈值：优先查看 `User\s03_user\customer_interface.c` 及将其变量引用的`User/h02_app/` 和 `User/s02_app/` 下的初始化与保护模块。
主要包括

| 没定 |  |  |  |
| --- | --- | --- | --- |
| xxx | xxx | xxx | xxx |

- EtherCAT 对象字典：查看 `SSC/Src/cia402appl.c`、`SSC/Src/cia402appl.h` 和对应 XML/ESI 文件 `SSC\UNIONT_ECT_Cia402.xml`。配置相关可查看 `SSC\Src\ecat_def.h`
- PDO 映射：查看 `0x1600`、`0x1601`、`0x1602`、`0x1A00`、`0x1A01`、`0x1A02` 相关定义（现已实现可变PDO映射，但还需要添加OD的话需要）。
- 运行模式与底层控制映射：查看 `User/s02_app/motor_Ecat2Ctrl.c` 和 `User/s02_app/motor_SetRunMode.c`。

| 功能函数 | 目的 | 作用 | 调用的关键变量 |
| --- | --- | --- | --- |
| xxx | xxx | xxx | xxx |

- 主循环与定时任务：查看 `User/s03_user/main.c`、`User/s02_app/timer_event.c`。（要加一个检测定时任务丢包检测的功能）
- 环路相关 
- 剩下的晚点再写

## 风险评估

当前主要风险集中在协议一致性、实机状态闭环、固件升级闭环和关键模式稳定性上.

| 编号 | 风险项 | 状态 | 优先级 | 完成度 | 影响 | 当前判断 | 后续处理 | 备注 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R-01 | Bootloader 功能添加 | 基本完成 | 比较高 | 95% | 影响客户现场固件升级、远程维护和问题闭环效率 | 已完成 bootloader 烧录流程、Application IAP 链接、ESI/FoE 接入和官方一致的 FoE bin CRC 生成；实机验证断电重启后可从 backup 迁移新固件 | 继续做多次上电、异常断电和不同固件版本回归，确认复位/迁移稳定性 | 来自问题日志 5.13；属于交付能力增强项 |
| R-02 | PP 模式轨迹规划器末端轨迹优化 | 基本完成 | 高 | 85% | 影响定位平滑性、到位体验和目标接近阶段的控制稳定性 | 已明确末端降速优化方向，尚未完成完整实机闭环 | 优化接近目标时的减速曲线，检查位置规划、速度限幅和末端速度收敛逻辑 | 来自问题日志 5.13；对应 PP 模式实机体验 |
| R-03 | 初始化相关变量保留 | 完成 | 中 | 100% | 影响模式切换后的参数一致性，可能导致控制状态无法回到默认值 | 程序运行中修改当前状态后，切换模式重新初始化时部分变量可能不会恢复默认状态 | 保持初始变量值，梳理模式切换初始化路径，避免运行态参数污染默认参数 | 来自问题日志 5.13；与模式切换稳定性相关 |
| R-04 | EtherCAT `PREOP -> OP` timeout | 基本没完成 | 高 | 0% | 影响主站进入 OP、周期通信和客户联调进度 | 当前存在 `PREOP -> OP` 超时风险；可能与状态转换时序、PDO/ESI/SyncManager 配置或版本差异有关 | 检查状态转换超时时间并调整配置，回溯旧版本确认是否存在同类问题，解决后更新固件返回客户验证 | 来自问题日志 5.13；README 原判断中提到的 PDO/ESI 方向需继续验证 |
| R-05 | CSV 转速环 0 速问题 | 完成 | 高 | 100% | 影响速度模式可控性和安全性，0 速命令下仍可能存在末端转速 | 本地验证现象与客户描述不一致，当前工程侧先判定该问题已解决 | 后续若客户现场再次稳定复现，再重新打开该项并按实机现象定位速度命令、限幅和积分状态 | 来自问题日志 5.13；当前按本地验证结果关闭 |
| R-06 | 通信协议手册编写 | 未开始 | 中 | 0% | 影响客户联调、内部交接和后续维护 | 当前对象字典、PDO、SDO、控制流程和厂家自定义对象说明仍分散在代码和笔记中 | 编写详细通信协议与指令映射文档，覆盖对象字典、PDO/SDO、状态字、控制字和厂家自定义区 | 来自问题日志 5.13；建议和 README/协议文档同步维护 |
| R-07 | CiA402 状态机流程对应 | 进行中 | 高 | 20% | 影响主站状态判断、故障处理和驱动器行为一致性 | Bootloader 相关复位流程已接入；完整 402 状态与真实电机上电、校准、运行、停机、故障状态绑定仍未完成 | 对照电机实际状态完善 402 状态机流程，绑定真实上电、校准、使能、运行、停机、故障复位状态 | 来自问题日志 5.13；当前备注为“现在的都是假的，发啥传回啥” |
| R-08 | 参数默认值修改 | 完成 | 中 | 100% | 影响出厂配置、客户联调和对象参数可用性 | `0x6072`、`0x607F`、`0x6080`、`0x6081`、`0x6083`、`0x6084`、`0x6085` 已具备默认值；PDO 激活后被主站过程数据覆盖属于 RxPDO 写入行为；| 后续按具体型号和客户配置继续维护默认参数表 | 来自问题日志 5.13；后续可和模组寄存器/配置工具建立对应关系 |
| R-09 | 厂商自定义区版本信息 | 基本完成 | 中 | 80% | 影响版本管理、售后定位、远程升级和参数追溯 | ESI 和工程 RevisionNo 已统一到 `0x26052200`；已新增 `0x2000 Vendor Device Information`，可通过 SDO 读取序列号、设备别名、硬件版本、产品型号、固件版本、参数版本、EEPROM/协议版本和编译时间信息 | 后续把序列号、硬件版本、参数版本等默认常量接入真实 EEPROM/Flash 或出厂配置来源，并形成客户协议说明 | 来自问题日志 5.13；后续支持离厂后的远程固件更新 |
| R-10 | 旋转方向极性矫正 | 进行中 | 低 | 50% | 影响编码器方向、电机方向一致性，以及相线接反时的运行方向一致性 | 已增加校零异常判据，用于识别相序反向和角度上溢/下溢导致的校零失败；自动极性修正未闭环 | 如项目继续要求该能力，需设计方向辨识和极性修正流程；若暂不做，需要明确冻结原因 | 来自问题日志 5.13；5.12 备注中提到张工说暂不处理 |
| R-11 | 每次切换位置环的时候执行一次“把目标位置赋值为当前位置”来防止切换模式后飞车 | 未开始 | 低 | 0% | 目的是每次切换到位置模式不让他强拉 |  | 建议一下客户每次切位置模式前先读取当前角度作为目标值 |  |
| R-12 | 上电校准修改成没有强拖的模式 | 进行中 | 高 | 30% | 为了带抱闸以后电机不用强拖就能算出电角度的差值 | 已补充 0 度矫正和校零异常判据；无强拖、带抱闸方案以及 eEEPROM/Flash 保存还未完成 | 前五次上电记录下对的电角度差值存进eEEPROM(flash)里，后续只打六脉冲通过判断扇区来解决编码器机械角度偏差11.25°是往那边偏的问题，判断完成就补偿过去就行 |  |
| R-13 | 低俗性能差 | 进行中 | 高 | 60% | 影响系统响应速度和控制精度 | 速度环已加入多段 PID 和 Q8 阈值，代码侧功能已接入，实机参数效果还需继续调试 | 做多段PID吧 | 还是太高雅了 |
| R-14 | 编码器上下电角度偏问题 | 未开始 | 高 | 0% |  |  | 尝试一下给编码器发送RESET_ABZ指令会怎么样 |  |
| R-15 | 最大转速尝试放开 | 进行中 | 低 | 10% |  | 已列为尝试项 | 开过调制、五段式、弱磁都行，尝试性的东西，能上上不能上算了 |  |
| R-16 | 位置环输出格式精度提高到8bit/rpm或8bit/hz | 进行中 | 低 | 20% |  | 已在速度环阈值中使用 Q8 整型思路，位置环输出格式还未单独完成 | 改一下控制量的格式为HZQ8 |  |
| R-17 | 自动辨识调参 | 未开始 | 低 | 0% |  |  |  |  |
| R-18 | 停机完成有概率卡在STOPPING状态 | 已完成 | 高 | 100% |  | 当前记录为已完成，后续只保留回归观察 | 把1ms的指令下发丢到main里面和Stop状态机放一起，把上电校准丢到1ms调度单独跑 |  |
| R-19 | theta角度获取在变换后面 | 已完成 | 高 | 100% | 导致变换的值取1是上个周期的角度 | 已完成角度获取顺序相关检查，风险项关闭 | 查看两个变换入口处的角度是不是一致的 |  |
| R-20 | SPI阻塞式读取可能影响实时性能 | 未开始 | 低 | 0% | SPI 当前未使用中断或 DMA，阻塞式等待读取完成可能影响实时性能 | 当前仍是阻塞式读取，未完成中断/DMA 改造 | 评估是否改成中断读取或 DMA，并验证实时性影响 |  |
| R-21 | 客户端触发当前末端机械角度置0 | 未开始 | 高 | 0% | 客户端需要一个功能把当前末端机械角度设置为 0 | 当前还没有提供给客户端触发的置零对象或接口 | 增加客户端可触发的对象/命令，通过偏移量方式把当前末端机械角度作为新的 0 点 |  |
| R-22 | 速度环单位修改 | 未开始 | 高 | 0% | EtherCAT 客户端速度单位需要从电机端转速改为末端转速，且内部控制分辨率不足会影响低速控制精度 | 当前客户端速度单位仍按电机端转速理解，程序内部位置环输出仍需从 Q0 rpm 调整为 Q8 Hz | 将 EtherCAT 速度单位改为末端转速，定义 `2^19 bit = 1 rps`；程序内部将位置环输出从 Q0 rpm 换成 Q8 Hz，提高速度单位分辨率和控制精度 |  |
| R-23 | 掉电数据保存功能（emulate-eeprom相当于flash） | 未开始 | 高 | 0% | 参数、校准数据、版本信息和客户配置掉电后需要可靠保存，否则会影响上电恢复和现场维护 | 当前还没有统一的掉电保存接口，emulate-eeprom 本质仍是使用 Flash 区域模拟 EEPROM | 设计 Flash 模拟 EEPROM 的数据结构、擦写策略、CRC/版本校验和异常断电保护流程，并接入需要持久化的参数 |  |
| R-24 | 上电把模式设为Disturbed Clock（DC-Synchron模式） | 未开始 | 高 | 0% | 目前上电为SM-Synchron模式 |   | 合并完分支后改一版来 |  |
| R-25 | eeprom与ESI同步，通过igh_FoE更新固件有配置未对齐的问题 | 未开始 | 高 | 0% | 目前 |   | 解决方法：扩展eeprom对齐脚本 |  |
| R-26 | 上电矫零时，上下溢点判定需特殊处理 | 未开始 | 低 | 0% | 目前上电若对齐则报失败 |   | 问题不大 |  |
| R-27 | 位置控制软件限位 | 未开始 | 低 | 0% | 目前没加，然后有 |   |  |  |

## 后续计划与待办

以下是根据风险项提到、仍需要结合实机继续验证的方向：
5.15代码审查会议记录
1.	过欠压确认时间
2.	确认软过流是否在中断，以及判断标准
3.	模式切换是做限幅还是重新初始化？
4.	代码配置逻辑文档（时序，采样窗口等运行逻辑）编写
5.	转速计算算法时间测试
6.	编码器数据读取处理方式（现在读SPI库时间长）
7.	PWM周期时序规划
8.	状态机编写（有时间去写）
9.	TheTA角度生成应该先计算角度，再做位置变化（现在逻辑反了）
10.	速度环和位置环是否为整数倍（需要下去审查）
11.	环路输出限幅度需要放在一个位置
12.	需要增加母线前馈
13.	发波是5段式还是7段式，需要改7段式吗？
14.	EtherCAT通信下发指令没有实现，没有通过402状态机（现在是进入到运行状态）。
15.	EtherCAT通信发送周期测试，通信负载率，丢包率测试。
16.	环路标幺化。
17.	代码标准化。
18.	首先架构，思路（已完成这部分），后续分模块 中断，发波，管脚配置，功能实现


### 0 通信与状态机稳定

- 排查 EtherCAT `PREOP -> OP` timeout 问题。
- 对齐对象字典、PDO 映射、ESI XML、SyncManager 和过程数据长度。
- 将 CiA402 状态机流程与真实电机状态对应起来，例如上电、校准、正常运行、停机、故障和故障复位。

### 1 关键模式实机表现

- 优化 PP 模式接近目标位置时的末端减速轨迹。
- 改位置环输出转速斜坡规划，优化接近目标时的减速过程。
- 优化控制精度，把转速环目标值从 rpm 改为更高精度的单位，例如 Q8 格式 Hz。
- 排查 CSV 模式从运动回到 0 速时末端转速不停的问题。

### 2 参数、故障和文档

- 梳理模式切换时的初始化变量，避免运行中改写默认参数后无法恢复。
- 完善 `0x6072` 等参数默认值，避免关键参数默认为 0。
- 在 `0x2000` 厂家自定义区加入硬件、固件、参数版本等信息。
- 完成通信协议手册，尤其是对象字典、PDO、SDO 和厂家自定义区说明。

### 3 交付能力增强

- 开发基于 XMC4800 EtherCAT 固件烧写的 bootloader 支持。

## 其他开发相关注意事项

- 本工程包含第三方 EtherCAT SSC 代码，使用时需遵守CIA402通用协议的定义和规则，厂商自拟部分另算。
- 部分算法或模块可能通过 `User/XMC4800ServoMotor.a` 封装，若只看到头文件没有源文件，优先确认是否由该静态库提供。
- 修改 DAVE APP 后重新生成代码可能覆盖 `Dave/Generated`，自定义逻辑尽量放在 `User/` 或明确的用户代码区域。
- 需要将工程中的XMC4800xxxxx2048.icf链接脚本文件中的内存地址和大小修改为适配当前使用的芯片型号，具体操作为在IAR界面中打开工程选项（Options for node "Project name in IAR xxx"），在Category中选择Linker，在Linker选项卡中选择Config并将Linker configuration file中的Override Default选项勾选并将文件替换为工程中的.icf，可避免烧录后无法启动或运行异常。
