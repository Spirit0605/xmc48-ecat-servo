# XMC4800 EtherCAT SSC Servo

基于 Infineon XMC4800 的 EtherCAT 伺服驱动工程，集成 Beckhoff EtherCAT Slave Stack Code（SSC）与 CiA402 设备模型，用于电机 FOC 控制、位置/速度/转矩模式调试以及 TwinCAT 等 EtherCAT 主站联调。

当前工程版本来自 `ETHCAT_SSC_AUT_BASE_XMC48_Servo_V0.3.3` 系列，主要面向 XMC4800-E196x2048 / XMC4800-2048 目标芯片。

## 功能概览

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

1. 调用 `MainLoop()` 处理 EtherCAT SSC 主循环。
2. 通过 1 ms systick 触发 `Timer0_Event()`。
3. 执行 `Motor0_PosSetCmd()`、`Motor0_SpdSetCmd()`。
4. 根据 `Motor0_stcRunPar.u8Status` 执行 `Motor0_Start()` 或 `Motor0_Stop()`。
5. 保护、故障、调试采样等逻辑在应用层和中断中配合完成。

```mermaid
graph TD
    A["启动"] --> B["DAVE_Init<br/>硬件初始化"]
    B --> C["PWM_M0_TimerInit<br/>Motor0_InitPar"]
    C --> D["使能中断<br/>启动系统滴答定时器"]
    D --> E["启动PWM"]
    E --> F["主循环 while1"]
    
    F --> G{"Systick1msFlag<br/>== 1?"}
    G -->|是| H["Systick1msFlag = 0"]
    G -->|否| G
    
    H --> I["1ms定时器事件<br/>Timer0_Event"]
    I --> J["ADC后台通道读取"]
    J --> K["电机速度命令设置<br/>Motor0_SpdSetCmd"]
    K --> L{"电机状态<br/>== MOTOR_INIT?"}
    
    L -->|是| M["电机启动程序"]
    L -->|否| N{"电机状态<br/>== MOTOR_STOPPING?"}
    
    N -->|是| O["电机停止程序"]
    N -->|否| P["保持运行"]
    
    M --> Q{"testMT6816<br/>== 1?"}
    O --> Q
    P --> Q
    
    Q -->|是| R["读取MT6816<br/>角度传感器"]
    Q -->|否| S["Class B<br/>自诊断测试"]
    
    R --> S
    S --> F
    
    style F fill:#ff9999
    style I fill:#99ccff
    style M fill:#99ff99
    style O fill:#99ff99
```

#### PWM中断：
入口文件为`User/s03_user/isr.c`


```mermaid
graph TD
    A["ISR_Motor0MainCtrlHandler<br/>20kHz触发"] --> B["SPI读取角度<br/>MU128/MU200"]
    
    B --> C{"SPI空闲?"}
    C -->|是| D["SPI_MASTER_Transfer<br/>传输4字节"]
    C -->|否| E["跳过SPI"]
    
    D --> E
    E --> F["ADC_M0_ReadCurrentAd<br/>读取相电流"]
    
    F --> G["Motor0_CtrlProcess<br/>FOC控制核心"]
    G --> H["FOC算法执行<br/>-坐标变换<br/>-PI调节<br/>-SVPWM"]
    
    H --> I{"Class B<br/>自诊断?"}
    I -->|是| J["IEC60730_IntCntPro<br/>中断计数"]
    I -->|是| K["IEC60730_bist_test<br/>BIST测试"]
    I -->|否| L["计算FOC时间"]
    
    J --> L
    K --> L
    L --> M["ProbeScope_Sampling<br/>示波器采样（不用）"]
    M --> N["返回"]
    
    style A fill:#ff6666
    style G fill:#ffcc99
    style H fill:#ffcc99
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

#### 模式使用上的单位含义
- PP 模式
`0x6064`：反馈位置，单位为编码器位置计数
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

#### 当前模式到控制接口的大致对应关系：

| 模式 | CiA402 含义 | 底层接口 |
| --- | --- | --- |
| `PROFILE_POSITION_MODE` | PP 位置规划模式 | `Motor_SetPpTarget()` |
| `PROFILE_VELOCITY_MODE` | PV 速度规划模式 | `Motor_SetPvTarget()` |
| `CYCLIC_SYNC_POSITION_MODE` | CSP 周期同步位置 | `Motor_SetCspTarget()` |
| `CYCLIC_SYNC_VELOCITY_MODE` | CSV 周期同步速度 | `Motor_SetCsvTarget()` |
| `CYCLIC_SYNC_TORQUE_MODE` | CST 周期同步转矩 | `Motor_SetCstTarget()` |

ESI / XML 文件主要放在 `SSC/` 目录。TwinCAT 联调时，应选择与当前对象字典和 PDO 映射一致的 XML 文件，例如 `SSC/UNIONT_ECT_Cia402.xml` 或当前调试版本对应的 XML。

## 调试建议

- EtherCAT 联调优先确认从站能从 `INIT -> PREOP -> SAFEOP -> OP` 正常切换。
- 运行模式切换由 `0x6060` 触发，`motor_Ecat2Ctrl.c` 中会在模式变化时更新 `0x6061` 并执行对应初始化。
- 速度单位、位置 Q 格式和转矩到 Iq 的换算集中在 `motor_SetRunMode.c`，修改对象单位时需要同步检查这里。
- 故障映射入口为 `Motor_MapFaultToCia402()`，实际错误源来自 `Motor0_stcRunPar.u32ErrorType`。

## 常见修改点

- 电机参数、限幅、保护阈值：优先查看 `User/h02_app/` 和 `User/s02_app/` 下的初始化与保护模块。
- EtherCAT 对象字典：查看 `SSC/Src/objdef.*`、`SSC/Src/cia402appl.*` 和对应 XML/ESI 文件。
- PDO 映射：查看 `0x1600`、`0x1601`、`0x1602`、`0x1A00`、`0x1A01`、`0x1A02` 相关定义。
- 运行模式与底层控制映射：查看 `User/s02_app/motor_Ecat2Ctrl.c` 和 `User/s02_app/motor_SetRunMode.c`。
- 主循环与定时任务：查看 `User/s03_user/main.c`、`User/s02_app/timer_event.c`。

## 当前待办

以下是工程笔记中提到、仍需要结合实机继续验证的方向：

- 开发基于 XMC4800 EtherCAT 固件烧写的 bootloader 支持。
- 优化 PP 模式接近目标位置时的末端减速轨迹。
- 梳理模式切换时的初始化变量，避免运行中改写默认参数后无法恢复。
- 排查 EtherCAT `PREOP -> OP` timeout 问题。
- 排查 CSV 模式从运动回到 0 速时末端转速不停的问题。
- 完成通信协议手册，尤其是对象字典、PDO、SDO 和厂家自定义区说明。
- 将 CiA402 状态机流程与真实电机状态对应起来，例如上电、校准、正常运行、停机、故障。
- 改位置环输出转速斜坡规划，优化接近目标时的减速过程。且优化控制精度，把转速环目标值从 rpm 改为更高精度的单位（如Q8格式HZ）。
- 完善 `0x6072` 等参数默认值，避免关键参数默认为 0。
- 在 `0x2000` 厂家自定义区加入硬件、固件、参数版本等信息。

## 注意事项

- 本工程包含第三方 EtherCAT SSC 代码，使用时需遵守对应许可协议。
- `Debug/`、`settings/`、`.dep` 等文件可能随本地编译和调试环境变化，不建议作为代码评审重点。
- 部分算法或模块可能通过 `User/XMC4800ServoMotor.a` 封装，若只看到头文件没有源文件，优先确认是否由该静态库提供。
- 修改 DAVE APP 后重新生成代码可能覆盖 `Dave/Generated`，自定义逻辑尽量放在 `User/` 或明确的用户代码区域。

