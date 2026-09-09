# XMC4800 EtherCAT 关节电机工程交接

> 最后核对：2026-09-08（9.08A版本及PP修改；旧章节仍需按源码逐项核对）
> 工程：`ETHCAT_SSC_AUT_BASE_XMC48_Servo_V0.3.3`
> 当前软件版本：`9.08A`
> 本文件描述当前代码事实；历史细节通过 Git、`note.txt` 和专项文档查询。

---

## 1. 当前结论

本工程基于 Infineon XMC4800、Beckhoff SSC V5.13 和 CiA 402，电机控制采用编码器 FOC。

PP、PV、CSP、CSV、CST 已能运行，但当前还不能称为完整、量产成熟的 CiA 402 协议栈：

1. 固件默认 PDO 与现有 8.17A ESI XML 不一致；8.18C ESI 尚待生成并对齐。
2. Quick Stop、Shutdown、Disable Operation、Fault Reaction 仍调用 SSC 桩函数，没有真实减速行为。
3. PP 已接入 New set-point / Set-point acknowledge 标准握手；Halt bit8、bit9 和 0x60F2 仍未实现。
4. Homing 和机械零点标定未实现。
5. 标准PP主体修改曾通过 IAR 全量编译；8.26A新增的抱闸保持/安全锁闸、电流限幅和PP分档nudge仍需重新编译并完成实机回归。
6. 60 V、30 Nm、PV 高速波形仍在复测中。

当前代码适合继续研发验证，不应直接作为量产发布版本。

---

## 2. 当前硬件与工程配置

| 项目 | 当前值 |
|---|---|
| MCU | XMC4800-E196x2048 |
| IDE | IAR EWARM 8.40+ / DAVE 4.5 |
| EtherCAT | Beckhoff SSC V5.13 |
| 协议 | CiA 402、CoE、FoE |
| 同步 | 仅 DC；FreeRun 未支持 |
| 当前电机 | `MOTOR_TYPE=1`，额定输出 75 Nm |
| 减速比 | 49:1 |
| 编码器 | MU128 多圈 + MU200 19-bit 单圈 |
| PWM 死区 | 0.07 μs，约 69.4 ns，面向 GaN |
| EEPROM | 数据区 4096 B，实际 Flash block 8192 B |

关键配置位置：

- `User/define.h`：`MOTOR_TYPE=1`、`BK_HARDWRAD_ENABLE=0U`、`TorqueSensorEnable=0U`
- `User/s03_user/customer_interface.c`：FOC、速度环、保护参数
- `Dave/Generated/E_EEPROM_XMC4/e_eeprom_xmc4_conf.h`：EEPROM 大小

---

## 3. EtherCAT 身份与版本

以 `SSC/Src/ecat_def.h` 为准：

| 对象 | 当前值 |
|---|---:|
| 0x1000 Device Type | `0x00000402` |
| 0x1008 Device Name | `UNIONT_Cia402` |
| 0x1009 Hardware Version | `1.0` |
| 0x100A Software Version | `9.08A` |
| 0x1018:01 Vendor ID | `0x00001555` |
| 0x1018:02 Product Code | `0x00004800` |
| 0x1018:03 Revision | `0x00000001` |
| 0x1018:04 Serial Number | `0` |

### 3.1 8.18C 当前改动

- PP/CSP 接入 0x607D 软件位置限位。
- CST 接入 0x6080 最大速度限制。
- 0x6080 默认值改为 3300 rpm。
- CST 使用带积分记忆的速度监管器，将同向驱动转矩约束在 3000 rpm 附近；3300 rpm 为硬上限。
- 0x6062/0x6063 实时更新。
- 0x6065/0x6066 跟随误差监控及 0x8611 映射。
- PV 的 Vq 限流门槛恢复为 75%。

这些改动已纳入后续软件版本；Revision 仍保持 `0x00000001`。

### 3.2 8.20A CSP/PV 低速控制经验

- 30 Nm CSP 到位后剧烈左右震荡的关键回归点已确认：`ui_M0_f32spdKp_pos` 在 8.12F 从 `0.8` 降到 `0.2`，造成位置模式内层速度环阻尼不足。
- 30 Nm 恢复 `ui_M0_f32spdKp_pos=0.8f` 后，实机确认 CSP 到位剧烈抖动消失；75 Nm 分支仍保持 `0.2f`，不随本次调整。
- 位置外环当前使用 `Kp=0.4f`、`Ki=0.001f`；`PosKp2/PosKi2` 目前只用于监控，没有切换进实际位置控制。
- PV 低速波动的一个关键原因是旧增益调度按实际转速在 30‑404 rpm 之间变化：低速稳态仍使用启动低增益，而且转速波动会反向调制 PI 增益。
- `Spd_PID_para_Linear()` 现改为按“当前斜坡目标速度/最终设定速度”插值。无论 PV 设定是 50、100 还是 400 rpm，斜坡到达后都使用完整运行 `Kp/Ki`；减速和换向保持完整增益以保证制动。
- 低速速度环滤波下限保持 `15 Hz`。曾试图降至 `5 Hz`，但过度滤波会增加相位滞后，不作为当前解决方案。
- 0x606C 当前上传整数 rpm，而速度环内部使用 Q8 Hz（约 `0.234375 rpm/LSB`）；评估控制精度应优先观察 `i32Q8_TargetSpeedWmHz` 和 `i32Q8_EstimWmHzf`，不要只看整数 `i32SpdRpmLpf/0x606C`。

8.20A 重点回归：30 Nm PV 低速稳态波动、正反转和换向，以及 CSP 到位保持是否仍无剧烈抖动。

### 3.3 8.20B 电角度寻相与掉电保存

- 电角度偏置保存在 EEPROM 数据区 `0x0800`，有效范围为 `0 < offset <= Q22(1)`。
- 原实现把寻相结果写入 EEPROM RAM 缓冲区后立即读回，却忽略 `E_EEPROM_XMC4_UpdateFlashContents()` 返回值；RAM读回相等不能证明物理Flash已经写入。
- 8.20B 改为寻相通过后先更新运行时偏置，待电机确认进入 `MOTOR_STOP` 后再刷新Flash；只有Flash API返回成功且RAM缓冲区一致，才把寻相状态置为 `MOTOR_ELEC_ALIGN_VALID` 并重新允许控制。
- 上电初始化原先先执行 `Motor0_AngleSensorInit()`，随后才从Flash恢复偏置，只更新了 `ui_M0_i32AngleSenOffsetAngleCW`，导致界面显示值正确而运行中的角度换算仍可能使用旧值。现在读取Flash后同步更新 `Motor0_stcAngleFactor.i32Q22_OffsetElecAngleCW` 和 `i32Q22_OffsetElecAngle`。
- `AngleSensor_ElecAngleLinear()`会依据 `Motor0_stcRunPar.u8RunDir`选择CW/CCW计算公式和偏置。基础初始化明确执行 `u8RunDir = ui_M0_u8RunDir`；寻相过程不再额外强制修改运行方向。
- MU200/MU128的SPI配置已核实为 `SPI_MASTER_TRANSFER_MODE_DIRECT`，传输调用为阻塞式，本轮没有修改SPI读取链路。
- IAR Debug完整编译结果：0错误、21个既有警告。

实机回归时，在电机轴不动条件下比较寻相后与重新上电后的以下变量：

- `MU200`
- `Motor0_stcAngleSensor.i32AngleSensorValue`
- `Motor0_stcAngleSensor.i32Q22_ElecAngleCal`
- `ui_M0_i32AngleSenOffsetAngleCW`
- `Motor0_stcAngleFactor.i32Q22_OffsetElecAngleCW`
- `Motor0_stcRunPar.u8RunDir`

重点验证：寻相一次并保存后，旋转、停机、彻底断电再上电，无需二次寻相即可正反向正常控制。

### 3.4 8.25A PP握手、状态字与保护核对经验

- PP只在 Controlword bit4 出现 `0→1` 时接收新设定点；bit5选择立即替换/正常排队，bit6选择绝对/相对位置。当前只缓存一个等待命令。
- 普通绝对位置推荐：`0x000F → 写0x607A/0x6081/0x6083/0x6084 → 0x001F → 等bit12=1 → 0x000F → 等bit12=0`。
- 绝对位置立即替换使用 `0x002F → 0x003F`，但前提是 `0x6061=1`、驱动已 Operation enabled、抱闸已释放，并且程序至少在bit4为0时执行过一个有效PP周期。若首次真正进入PP控制时已经是 `0x003F`，初始化会把bit4记为高电平，不会误认为出现了上升沿。
- 模式切换完成时程序会把 `0x607A`同步为当前位置；必须先等待 `0x6061=1`，再写目标位置。如果0x6040已映射RxPDO，TwinCAT CoE Online中的SDO写入可能被周期PDO立即覆盖。
- PP接收命令时快照轨迹参数，速度为 `min(0x6081, 0x607F, 0x6080, 驱动内部最大转速)`；当前0x6080默认3300 rpm。位置或速度被钳位时设置Statusword bit11。
- Statusword是“状态机低位+附加状态位”，不能直接比较完整数值。统一使用 `0x6041 & 0x006F`判断状态：`0x0021/0x0023/0x0027`分别对应 Ready to switch on / Switched on / Operation enabled。
- TwinCAT显示的十进制 `1569` 等于 `0x0621`：其中 `0x0021`是CiA402状态，`0x0200`是bit9 Remote，`0x0400`是bit10 Target reached，因此收到1569是写入Controlword 6后的正常结果。
- 软件保护使能核对：母线、瞬时过流、堵转、IPM/电机温度和I²t门控有效；8.25A补上缺相保护的 `u8LoseEnFlg`检查，并让平均电流过流与瞬时过流共同受 `u8SwOcEnFlg`控制。
- `ui_M0_u8UartProtectEn`目前只有配置声明，没有通信超时判定实现；设为1不会形成通信丢失保护，不可把它视为已实现功能。
- 当前为双电阻电流采样。上电PWM启动前等待约10 ms，再对U/W通道各取256次平均；两路都必须在 `2048±150` ADC码（约1.529～1.771 V）内，否则置位 `ERROR_ADOFFSET`并约4 s后重试。
- ADC偏置判据只用于启动自检，不是运行中的偏置漂移监控。按当前采样参数，±150码约等于75 Nm的±6.0 A或30 Nm的±3.0 A零点误差，只能识别严重偏置、断线或运放饱和。

### 3.5 8.26A PV封波后重新使能瞬间超速修复

- 已实机确认解决：PV运行中封波，在封波期间修改0x60FF后重新使能，速度环不再瞬间给出异常高速目标。回归场景包括`250 → 封波 → 1500 rpm`和`1500 → 封波 → -1500 rpm`。
- 根因一：模式切换曾把`objVelocityActualValue`写回`objTargetVelocity(0x60FF)`，导致速度环短时使用异常实际速度，直至主站下一周期重新覆盖目标。当前禁止驱动改写0x60FF。
- 根因二：重新使能时速度PI和斜坡不能继承旧状态，也不能强制从0开始；当前清除旧PI状态，并以重新使能瞬间的实际速度`i32Q8_EstimWmHzf`作为斜坡起点，再按0x6083/0x6084过渡到新给定。
- 根因三：功率限速链路曾把Q8 rpm的`u32CmdSpdRpm`与Q0 rpm量直接比较，并且按速度降功率模式输出始终为正方向。当前比较统一为Q0 rpm绝对值，限速目标每周期立即跟随主站速度命令符号，负转速换向不再短时沿旧方向加速。
- 0x6060尚未选择有效运动模式时，即使Controlword已经完成`6 → 7 → 15`，驱动也保持停止且不启动松闸；有效模式生效后才进入对应控制链路。
- 回归时同时观察`0x60FF`、`i32Q8_CmdSpdHz`、`i32Q8_TargetSpeedWmHz`、`i32Q8_EstimWmHzf`和速度PI输出，防止后续修改重新引入符号或Q格式混用。

### 3.6 8.28A 力矩传感器双通道失准确认

- 两通道固定相差达到204 ADC码即视为一次失配。
- 连续10次失配（约10 ms）才置`TorqueSensor.u8ChannelMismatch=1`和`TorqueSensor.u8Valid=0`。
- 已失准后，连续10次正常采样才恢复有效；恢复确认期间不更新力矩值。
- 力传量程为±60 Nm，零点为1.65 V；`TorqueSensorEnable=1`时，CST保留原Iq前馈并允许力传做最大约50%的有限斜率比例修正。目标转矩或有效力传实测值任一超过60 Nm后改用Iq，二者都降至55 Nm才恢复力传修正。力传无效时平滑退回原CST，宏为0时控制路径与原CST一致。

### 3.7 8.31A EtherCAT掉线抱闸请求修复

- 抱闸请求改由周期执行的CiA402应用状态维护，不再依赖DC运动控制继续运行。
- OP输出停止时立即撤销EtherCAT松闸请求，避免OP→SAFEOP或通信中断后残留松闸状态。
- 正常合闸先使用零速控制主动减速，连续低速确认后切入当前位置保持；机械抱闸保持150 ms后才关闭电流环。
- 故障状态不强行建立保持力矩，仍按安全停机和低速合闸流程处理。
- 保留CAN/EtherCAT控制权隔离、有效运动模式判定以及原有低速合闸时序。
- 本次只修改内部控制逻辑，EtherCAT对象和PDO布局未变化，Revision保持`0x00000001`。

### 3.8 9.07A 启动调整与故障恢复经验

历史测试：75 Nm曾临时将瞬时软件过流阈值设为5 A，该测试值已撤销。当前参数见下方9.08A记录，不要按本节历史值恢复参数。

2026-09-07最终方案：按用户要求删除75 Nm PV启动200 ms积分辅助，包括触发接口、计时变量和乘2逻辑。仅在75 Nm参数分支将`ui_M0_f32spdKi`从0.0002改为0.0004、`ui_M0_f32spdKi_start`从0.00005改为0.0001，继续使用原有增益调度。30 Nm参数、位置模式专用Ki和电流环Ki未改；公共启动初始化会使用新的75 Nm启动Ki。该调整也影响75 Nm共用速度参数的CAN速度及CST限速接管，不再仅限PV首次启动。版本保持9.07A，实机需核对首次满载启动、稳态波动、制动和换向；观察`Motor0_stcPidQ15_SpdReg.i32QN_Ki`确认实际Q15增益。

本轮经验与验证状态：

- 已实机确认：无抱闸配置下，CAN停用流程等待不存在的合闸条件会持续发出停机命令，导致EtherCAT故障复位后`7 → 15`再次进入`STOP_MODE`。无抱闸时将合闸等待视为满足后恢复正常。
- Fault Reset请求已锁存，收到128后清零不会取消等待停机的请求；完成后仍需按状态依次执行`6 → 7 → 15`。
- 堵转门槛统一为30 rpm，恢复窗口清零累计，保持速度误差50 rpm、电流大于4 A和500 ms条件；150 rpm满载误报改善及真实堵转保护仍待实测。
- 首次启动PI从零建立输出，而保持使能再次起动可能保留负载电流。75 Nm满载标定约24.3 A，30 Nm约10.25 A，相同启动Ki不代表相同响应。此前斜坡中反复清除PI小数余量的问题已移除；200 ms辅助已撤销，当前75 Nm使用提高后的速度Ki参数，尚未获得实机通过结论。
- 比较波形时统一时基、指令触发和陪测负载施加时刻，同时记录速度目标/反馈、Iq给定/反馈；单张相电流图不能区分电流建立慢与电流环跟随异常。
- 9.07A仅更新软件版本及内部控制，版本字符串仍为5字符，Revision、PDO布局和EEPROM分区保持不变。旧bin需重新构建，并重新生成FoE镜像，不能只重命名。

### 3.9 9.08A PP定位与末段收敛排查

- 2026-09-08实际源码参数：75 Nm运行/CAN/启动电流上限40 A、瞬时软件过流55 A、平均过流45 A；30 Nm对应27/30/25 A。此前临时60/70/50 A已不在当前源码中，本轮仅记录现状，不恢复参数。当前抱闸和力矩传感器宏均为0。
- 现场为75 Nm、MU128在49:1减速器输出端，位置Q19一圈524288码；速度环反馈来自电机侧。200码约0.137°，1000码约0.687°。
- 分清三个位置：主站最终目标、PP内部虚拟给定、MU128反馈。位置环使用`i32PosAngleTargetValue - i32MechAngleValue`，除4后计算PI；0x6064是同源反馈经过机械零点转换的副本，不应跨坐标直接比较。
- 已确认的方向锁死路径：目标24000、实际约20820但规划方向仍为-1，两次钳位使内部给定退回实际位置。已增加越过目标后重新规划方向，反向运动时复用减速流程。该修复未单独解决全部抖动和慢收敛。
- ±1/±2功能保留；终点变化不超过4码时只更新终点，不重启轨迹。到位不再反复清位置积分；反向减速结束保留速度PI保持电流。离开到位窗口清到位标志；新目标、模式切换和故障的复位逻辑仍保留。
- 末段删除固定500码提前减速量，改用剩余距离的连续制动速度上限，仍按6083/6084加减速；虚拟给定保留不足1 rpm的精度，并按“规划速度减位置积分”反推P项，反向减速同样处理。这几项修改后用户仍报告6～7秒收敛，不能记为已解决。
- 本轮最新确认：PP把MU128输出轴距离与电机侧rpm/rpm/s混算，遗漏49:1。已在距离限速、短行程峰值速度和剩余距离制动速度中复用`OVelo2Ivelo_Factor`换算到电机圈数。未限幅时相应平方根速度约为旧值7倍，但不能据此断言实机耗时缩短7倍；仍受配置速度上限约束。
- 虚拟给定反推的Kp已经定义了“输出轴位置误差→电机rpm”的关系，此处不重复乘49；本轮不改PI增益、到位窗口、PDO或EEPROM分区。
- IAR Live Watch逐项刷新可能跨周期，不能仅凭P=-31、I=0、Out=0的混合截图断言PI计算错误。已加入`Motor0_stcPositionTrace`单次快照，state写1请求、2完成、3采集中；冻结记录位置PI计算结果和速度环执行后的指令。不依赖暂停带载电机采样。
- 验证状态：完成数值边界检查及IAR编译；尚未收到49:1修正后的实机结果。需先低速轻载，再逐步验证重载长短行程、正反向、越过目标回纠、200码残差和到位抖动。编译通过不代表定位性能通过；不能宣称量产验证完成。
- 版本更新为9.08A，字符串仍为5字符；Revision保持不变。旧ELF/bin不会因改版本字符串自动更新，FoE镜像需重新生成。

### 3.10 9.08A功率限流恢复修正（2026-09-08，实机待验证）

- 用户报告同样52 Nm负载，直接使能可达61 RPM，加载56 Nm后减回52 Nm只能54 RPM，重新6→7→15恢复。该现象指向可复位的控制状态，但不能仅据此确认全部根因。
- 确认`POWER_LIMIT_BY_CURRENT_DOWN`功率PI输出为Q8电流，原Ki使用Q0安培量程，缺少256倍换算。按1 ms调用、每10次更新和20 W误差，原40 A配置每秒仅恢复约0.078 A，与数十秒恢复现象相符。
- Ki改为按已初始化的Q8输出上限计算，保留原设计200次更新走完全量程（最大误差时约2秒）。同时初始化输出值和更新计数器。30/75 Nm共用这一单位修正；速度下降功率模式Ki未改。数值检查覆盖27/40 A上下限，未改变功率阈值、过流阈值、速度PI或Vq降流。
- 限流收紧和释放都会加快，不能保证整机2秒恢复；实际功率误差小于20 W时更慢。需先轻载再逐步加载，复测功率波动、加减载转速和实际Iq，不能为验证而取消保护。

### 3.11 dq电压矢量限幅与电流环抗饱和（2026-09-08，未发版，实机待验证）

现象与定位（IAR Watch 复核）：

- 现场一帧显示 Id 给定 0 A、实际 Id≈+6.87 A，Vd 输出与 Vd 下限都钉在 −18.64 V，
  即 d 轴电流 PI 已要求最大允许负电压仍不能把 Id 压回 0。
- 旧代码在 `limitation.c` 把 d 轴电压固定限制为总电压额度的 50%
  （`VdUseRate=0.50`，Id PI 的 `OutMax/OutMin=±Vs*0.5`），q 轴用 `√(Vs²−Vdf²)` 求
  余量。d 轴负向需求超过 50% 额度时无法继续加压，内层电流环已跟踪异常，因此只改
  外层速度环（此前已做 Vq 降流 + 速度 PI 抗饱和）效果有限。
- `VsUseRate=Q12(2/π*ratio*VsUseBoost)`，`ratio=1.0`、`VsUseBoost=1.25` 时
  Vs≈0.796*Vbus，已超过六步方波理论极限 2/π≈0.637，属于“虚增电压额度”：
  控制器按不可能达到的电压积分，实际由 SVPWM 截顶，形成隐式电流环饱和。

当前清理状态（2026-09-09）：已删除临时对比开关和旧实现，固定使用 d 轴优先限幅。
已删除 `Motor0_u8VdqLimitFlag`、`Motor0_u8SpdVoltageLimited` 观测变量、
PP 单次快照 `Motor0_stcPositionTrace` 及其类型；这些名字不再可用于 Watch。
速度抗饱和所需的内部 q 轴限幅方向仍保留。保护、环路参数及硬件配置不变。

实施记录（下述开关和观测变量为清理前的历史设计，以本段当前状态为准）：

1. `define.h`：新增 `DQ_VOLTAGE_VECTOR_LIMIT 1U`。
2. `limitation.c`：
   - `CV0_LimitCtrl`：计算 Vs(Q8) 后存入 `CV0_stcLimit.i32Q8_VsUse` 供电流环读取。
     新方案下 d、q 两个电流 PI 的 `OutMax/OutMin` 都放宽为 ±Vs，不再给 d 轴固定
     50%；`VqMax=√(Vs²−Vdf²)` 仍保留为“当前 d 轴占用后 q 轴剩余电压”的 1ms 估计，
     供调试和可选旧 Vq 降额使用，不再是 q 轴 PI 的硬限幅。
   - `CV0_LimitInit`：新方案下 `VsUseRate=Q12(2/π*ratio)`，不再乘 1.25 boost。
3. `motor_ctrl.c`（电流环 `Motor0_CtrlProcess`，`u8IpdDoingFlag==0` 分支）：
   - 2026-09-09：实测等比缩放后 Id 仍为 +10～12 A，速度未恢复，不能判定已解决。
     改为 d 轴优先：Vd 钳位到 ±Vs，Vq 钳位到 ±√(Vs²−Vd²)，不再一起削弱 Vd。
     开方向下取整；预算无效或超出开方范围时输出归零。
     每周期仍有平方运算，q 超限时开方，20 kHz 中断耗时需实测。
   - 把限幅后的电压指令回写 Id/Iq PI 的 `Out/OutPre`，仅被限幅的轴清除积分小数余量，
     避免仅 q 饱和时反复清除 d 轴的小积分增量。
     这是软件指令抗饱和，不代表已测得逆变器实际输出电压。
   - 仅 `u8IpdDoingFlag=1` 跳过本段；启动闭环同样受新限幅影响，必须回归验证。
   - `Motor0_u8VdqLimitFlag` 表示最近一次电流控制周期是否触发矢量限幅，
     仅由电流控制周期更新；Watch 可能漏掉短脉冲，建议用连续采样观察。

注意/边界：

- 这是软件电压预算分配和抗饱和，不能凭空增加硬件电压。
  2/π 是六步基波理论上限，当前 SVM 库是否实现该能力仍未核实，不能视为实际可用电压保证。
  当前 d 轴优先可能减少 q 轴可用电压，仍不能保证电压不足时达到目标速度；实机恢复待验证。
  若实机确认在满母线电压下 d、q 都已顶满但仍掉速，说明确实到达逆变器电压极限，
  应评估弱磁/母线电压/转速降额，而不是继续放大软件限幅。
- 去 boost 后 Vs 从约 0.796*Vbus 回落到约 0.637*Vbus，单轴（q 高速）电压上限下降；
  是否影响满载 3000 rpm 需实机核对，必要时评估弱磁。
- 代码内仍有 `ui_M0_f32VsUseBoost=1.25f`，仅当 `DQ_VOLTAGE_VECTOR_LIMIT=0` 的旧路径
  使用；新路径不使用，不能据此判断当前 Vs 含 boost。
- 速度环此前加入的“下游电压饱和暂停速度积分”（`Motor0_u8SpdVoltageLimited`）保留；
  新路径按上一电流周期 q 轴被压缩的方向或 q 轴独自用满预算判断，不再依赖滤波 VqMax。
  仍要求速度误差、Iq 跟随误差同向且启动完成；位置分支不改，需一并回归。

实机验证重点（先轻载低速再逐级加载）：

- Id 能否被压回 0、Vd 是否不再长期钉死下（上）限；
- `Motor0_u8VdqLimitFlag` 持续为 1 的区间是否与掉速/迟滞区间对应；
- 对比 `DQ_VOLTAGE_VECTOR_LIMIT=0/1` 在 2000/3000 rpm、加减载、正反方向下的
  `Motor0_stcIdq.i32Q8_Xd/Xq`、`CV0_stcLimit.i32Q8_Vdf/Vqf/VqMax/VsUse`、
  `Motor0_stcVdqRef.i32Q8_Xd/Xq`、0x2021/0x2025/0x2040 与 0x606C。
- 完成 IAR 全量编译与 FoE 镜像更新；不能只重命名旧 bin。

### 3.12 发版规则

- 仅内部算法变化：递增 0x100A。
- PDO、对象类型、SyncManager 或外部接口变化：软件版本和 Revision 都要递增。
- `ecat_def.h`、ESI 和 EEPROM/SII 的 Vendor ID、Product Code、Revision 必须一致。

---

## 4. 支持的 CiA 402 模式

| 模式 | 6060 | 实现入口 | 状态 |
|---|---:|---|---|
| PP | 1 | `Motor_SetPpTarget1()` | 已实现，梯形轨迹 |
| PV | 3 | `Motor_SetPvTarget()` | 已实现 |
| CSP | 8 | `Motor_SetCspTarget()` | 已实现 |
| CSV | 9 | `Motor_SetCsvTarget()` | 已实现 |
| CST | 10 | `Motor_SetCstTarget()` | 已实现 |
| VL | 2 | — | 未启用 |
| Profile Torque | 4 | — | 未启用 |
| Homing | 6 | — | 未实现、0x6502 未声明 |

标准使能序列：

```text
ControlWord 6 -> 7 -> 15
```

直接从未使能状态写 15 不保证进入 Operation Enabled。

---

## 5. CiA 402 对象量纲

| 对象 | 单位/基准 |
|---|---|
| 0x607A / 0x6062 / 0x6063 / 0x6064 | 电机轴 Q19；524288 = 1 圈 |
| 0x60FF / 0x606C | 电机轴 rpm |
| 0x6071 / 0x6077 | 输出端额定转矩的千分比；当前75 Nm |
| 0x6078 | 内部 Q8 电流有效值；标准倍率仍需规范 |

```text
输出圈数 = 0x6064 / 524288 / 49
输出转速 = 0x606C / 49
输出转矩 = 0x6077 / 1000 * 75 Nm
```

当前 `Iq2Torque_Factor=3.086`，测功机标定约24.3 A对应75 Nm；30 Nm分支仍为2.9255、约10.25 A对应30 Nm。

---

## 6. 当前固件默认 PDO

权威来源：`SSC/Src/cia402appl.h` 的 `DefCiA402ObjectValues`。

### 6.1 RxPDO 0x1600，10 项，184 bit

| # | 映射 | 对象 |
|---:|---:|---|
| 1 | `0x60400010` | Control Word |
| 2 | `0x607A0020` | Target Position |
| 3 | `0x60FF0020` | Target Velocity |
| 4 | `0x60810020` | Profile Velocity |
| 5 | `0x60710010` | Target Torque |
| 6 | `0x60B20010` | Torque Offset |
| 7 | `0x60720010` | Max Torque |
| 8 | `0x60600008` | Mode of Operation |
| 9 | `0x60980008` | Homing Method；HM 未实现 |
| 10 | `0x00000008` | padding |

### 6.2 TxPDO 0x1A00，10 项，232 bit

| # | 映射 | 对象 |
|---:|---:|---|
| 1 | `0x603F0010` | Error Code |
| 2 | `0x60410010` | Status Word |
| 3 | `0x606C0020` | Velocity Actual |
| 4 | `0x60640020` | Position Actual |
| 5 | `0x60770010` | Torque Actual |
| 6 | `0x60780010` | Current Actual |
| 7 | `0x60610008` | Mode Display |
| 8 | `0x20210020` | Iq Reference |
| 9 | `0x20250020` | Speed Loop Output |
| 10 | `0x20400020` | Iq Loop Vq Output |

### 6.3 发版阻断：ESI 不一致

`SSC/UNIONT_ECT_Cia402_8.17A_20260817.xml` 的激活 PDO 与上述固件布局不同。例如 XML 的 0x1600 未激活 0x6081/0x6098，TxPDO 也未完整对齐三个调试对象。

修正 XML、复核 SM2/SM3 长度并通过 TwinCAT/IgH 实测前，不得将当前固件与该 XML 配套发布。

---

## 7. 运动限制

### 7.1 0x607D 软件位置限位

- PP/CSP 目标在进入电机控制前钳制到 0x607D:01～02。
- 默认仍为 `-2000000000～2000000000` Q19，实际等同未配置机械行程。
- 越界时 StatusWord bit11 置位，bit10 按钳制后的目标判断。
- 机械零点未标定前不可直接写入量产行程。

### 7.2 0x6080 最大电机速度

- 默认 3300 rpm，单位为电机轴 rpm。
- 当前只接入 CST。
- 监管目标为 3000 rpm，2980 rpm 进入；进入后一直保持监管，直到转矩指令归零、反向、退出 CST/使能或控制权切换，避免阈值附近反复退出和恢复满转矩。
- 监管段不再使用独立自建 PI；达到阈值后切入工程现有、已经调试过的 PV 速度环，以 3000 rpm 为目标。切入前将速度 PI 输出预置为当前 CST Iq，减小模式切换冲击。
- 速度环负责计算维持 3000 rpm 所需的正向负载转矩以及超速时的反向制动力矩；CST 最大转矩和温度降额仍通过电流环最终限幅。
- 速度 PI 的 `OutMax/OutMin` 还会按当前 0x6071 换算后的 Iq 动态钳制，因此实际维持/制动转矩不得超过主站给定转矩的绝对值；给定不足时允许掉速。
- 3300 rpm 仍作为 0x6080 配置上限，但不再采用“到点瞬间满反向制动”的硬切换；该硬切换曾导致实机疯狂加减速，已撤销。
- 主站本来给出的反向/制动转矩不受监管器削弱，并会退出监管状态。
- 从 CST 保速退出时清零共享速度 PI 的 `OutPre/Out/Iout/E0/E1` 和使能边沿状态，防止后续进入 PP/CSP 时继承保速转矩造成启动过冲。
- 所有 PP/CSP 入口在 `Set_CtrlMode != FOC_POS` 时一次性复位位置 PI 和共享速度 PI；连续位置周期不复位，避免从任意速度/转矩模式继承内环输出。
- PP1 由规划速度反推虚拟位置目标时使用 `speed × 4 × 32768 / Kp`，与 `Motor0_PosReg` 的位置误差 `/Q2(1)` 对齐；旧实现的 `×8` 会使每次新 PP 目标的 P 项速度约为规划值 2 倍并产生启动过冲。
- PP 运动中收到反向新目标时不再立即翻转速度命令：先按 0x6084 将旧方向规划速度降至 0，等待实际速度进入 ±5 rpm，再清内外环状态并按 0x6083 向新方向启动。
- 介入时 StatusWord bit11 置位。
- PV/CSV 尚未统一强制使用 0x6080；当前软件最大速度仍为 4400 rpm。

### 7.3 8.26A PP分档目标微调

- 保留8.12F的有效思路，但只调整驱动内部规划目标，不直接修改主站写入的0x607A。
- PP命令处于活动且尚未到位时，根据“已接受目标与实际位置”的绝对误差分档：`3000～6000`计数沿运动方向偏移`2`计数，`500～3000`计数偏移`1`计数；误差小于`500`或大于`6000`时恢复原目标。
- 误差跨过`6000/3000/500`边界时才重建一次内部轨迹，不允许每个控制周期重复重建。
- 此逻辑不改变标准PP的Controlword bit4新设定点触发、bit5立即切换、bit6相对位置、Statusword bit12应答、命令排队以及相对位置基准。
- 微调后的内部目标仍受0x607D软件位置限位约束；到位判断和跟随误差使用用户机械零点坐标。

### 7.4 PV 的 Vq 限流

- 该“Vq 附加降流”（Vq 75%～100% 时按比例压低 IqRef 上限）当前由 `VQ_IQ_LIMIT_ENABLE`
  宏控制（默认 0=关闭，置 1 恢复原逻辑）。关闭只解除这一层附加 Iq 降流，总电流、
  功率限流和电压限幅/矢量限幅仍生效，不关闭过流保护。
- Vq ≤ VqMax 的 75%：不压低 IqRef。
- Vq 75%～100%：IqRef 上限从 100% 线性降到 25%。
- 仅限制正向驱动，反向再生制动不限制。
- 60 V 满载效果仍需复测。

### 7.5 功率限制

- 使能：1
- 模式：`POWER_LIMIT_BY_CURRENT_DOWN`
- 功率目标：400 W
- 超功率：450 W 持续 60 s 报故障

功率 PI 会动态修改速度环电流上限。PV 出现低频锯齿包络时，应对比关闭功率限制后的波形。

---

## 8. 跟随误差

- 0x6062：位置环内部需求；PP 为轨迹虚拟目标，CSP 为限位后目标。
- 0x6063：内部实际位置。
- PP/CSP 中，`|6062-6064| > 6065` 持续超过 6066 ms 后锁存故障。
- 内部故障位：`ERROR_FOLLOWING=0x00020000`。
- 0x603F 映射：`0x8611`。
- 超出窗口期间 StatusWord bit13 置位。
- 当前 0x6065=0、0x6066=0，任一为 0 时关闭。

量产默认窗口必须通过最大加减速和最大负载实测后确定。

---

## 9. StatusWord 当前语义

| 位 | 当前用途 |
|---:|---|
| bit 7 | Warning |
| bit 8 | 厂家自定义：抱闸状态 |
| bit 9 | Remote |
| bit 10 | 位置模式到位；非位置模式当前置 1 |
| bit 11 | 温度降额、位置限位或 CST 限速 |
| bit 12 | 当前按 Drive follows command；PP 标准握手未完成 |
| bit 13 | PP/CSP 跟随误差超窗 |

常见值仅作参考，必须优先按位解析：

| 十进制 | 典型含义 |
|---:|---|
| 561 | Ready to switch on + Remote |
| 563 | Switched on + Remote |
| 5687 | Operation enabled + Remote + Target reached |
| 8 | Fault |

---

## 10. 保护配置

| 保护 | 默认 | 参数/说明 |
|---|---:|---|
| DC 过压/欠压 | 开 | 80/30 V；50/200 ms；恢复延时 2 s |
| 紧急过压/欠压 | 开 | 65/18 V；需复核与普通阈值的优先级 |
| 软件峰值过流 | 开 | 30 A，连续 3 次确认 |
| 软件平均过流 | 开 | 25 A |
| 硬件过流 | 硬件 | 锁存策略需与 Fault Reset 再核对 |
| 堵转 | 开 | 30 rpm、4 A、连续500 ms |
| 缺相 | 开 | 2-shunt；窗口约 0.41 s，多窗口确认 |
| IPM 温度 | 开 | 90 ℃警告/降额，100 ℃故障，最低 50% |
| 电机温度 | 关 | NTC 未标定；120/110 ℃参数仅预留 |
| I²t | 开 | RatedIq 10.25 A，Trip 208 s，冷却 300 s |
| 功率超限 | 开 | 400 W + 50 W，60 s |
| 跟随误差 | 默认关 | 6065/6066 都非零后启用 |
| UART 通信丢失 | 关 | 预留 |

堵转检测入口已统一量纲：`i32CmdSpdRpm`先由Q8右移为Q0 rpm，再与Q0的`i32SpdRpmLpf`计算绝对跟随误差；正反转使用同一判据。跟随误差、电流或位置条件任一不成立时清除本轮速度堵转累计，要求异常连续成立后才置位`ERROR_LOCK`。

75 Nm电机在150 rpm满载运行时曾出现`ERROR_LOCK`：原实际转速门槛100 rpm会把重载掉速误认为转子堵死，而且10 ms窗口恢复后计数仅递减，间断低速仍可能长期累积。现已将两种电机的实际堵转转速门槛统一改为30 rpm，并在任一10 ms窗口恢复到门槛以上时清零累计；速度误差50 rpm、电流4 A和连续500 ms条件保持不变。实机需继续验证真堵转保护时间和150 rpm满载不误报。

新增故障时必须同步检查内部故障位、恢复策略、0x603F、StatusWord 和 Fault Reset。

Fault Reset（`0x6040` bit7，即128）使用上升沿锁存请求，并等待底层进入`MOTOR_STOP`后才完成；因此主站写入128后可正常清零，不会因停机尚未完成而丢失请求。停机期间CiA402保持Fault，避免上层已显示Operation Enabled，而底层仍为`STOP_MODE/NONE_MODE`。复位完成后回到Switch On Disabled，再按`6 → 7 → 15`重新使能；同一次持续高电平不会反复复位，也不再无Fault Reset命令直接跳回Operation Enabled。

无抱闸配置（`BK_HARDWRAD_ENABLE=0`）下，`Motor_BrakeIsEngaged()`与`Motor_BrakeIsReleased()`均将对应等待条件视为已满足。否则CAN共享停用状态会永久等待不存在的抱闸合上，并持续调用`Motor_CommandStop()`，表现为EtherCAT故障复位后在`7 → 15`时又从`RUN_MODE`退回`STOP_MODE`。该修复已经实机验证，`128 → 0 → 6 → 7 → 15`可以重新运行；有抱闸配置仍按实际抱闸状态判断。

---

## 11. 编码器校准与 Flash

| 偏移 | 内容 |
|---:|---|
| 0x000～0x7FF | EtherCAT SII |
| 0x800～0x803 | 电角度偏移 |
| 0x804～0x80F | 机械零点记录（魔数、Q19偏移、偏移反码） |
| 0x810～0x811 | 力矩传感器`i16RawAdc`零点 |
| 0x812～0xFFF | 预留 |

当前流程：

1. 首次上电偏移无效时执行电角度强拖校准。
2. 5 个位置，每位置 3 次，共 15 点；`Set_Ud=622`。
3. 写 0x800 后调用 `E_EEPROM_XMC4_UpdateFlashContents()`。
4. `sVerifyOffset` 用于写后读回。
5. 上电读到 `0 < offset <= Q22(1)` 时跳过校准。

这是电角度偏移，不是机械零点。0x6064 尚不能保证对应关节机械零位，0x6091/0x6092 也未实现。

机械零点 EEPROM 框架已建立，并已接入 EtherCAT 位置坐标；CAN 暂未接入：

- `Motor0_MechZeroInit()`：上电读取并验证记录。
- `Motor0_MechZeroSaveCurrent()`：仅允许电机已停、速度在 ±1 rpm、无故障时，将当前 `i32MechAngleValue` 保存为零点；刷新 Flash 后读回验证。
- IAR Debug写入方式：在 Watch 中将 `Motor0_u8MechZeroSaveCmd` 写为 `1`，1 ms任务会自动清零该命令并调用保存函数；查看 `Motor0_u8MechZeroWriteOk==1` 和 `Motor0_u8MechZeroValid==1` 确认成功。
- `Motor0_MechZeroClear()`：清除持久化记录。
- `Motor0_MechZeroRawToUser()` / `Motor0_MechZeroUserToRaw()`：封装原始位置和用户零点坐标之间的双向换算，并带 int32 饱和保护。
- IAR 中观察 `Motor0_i32MechZeroOffsetQ19`、`Motor0_u8MechZeroValid` 和 `Motor0_u8MechZeroWriteOk`。

记录只保留魔数 `MZ01`、偏移和偏移反码校验；空白或掉电半写不会被当成有效机械零点。保存/清除接口统一返回 `1=成功、0=失败`。

力矩传感器零点通过Debug置`TorqueSensorZeroSaveCmd=1`保存；仅在电机停止、无故障、力传数据有效且ADC处于0～4095时执行。写入成功后`TorqueSensorZeroWriteOk=1`，并立即将所保存的`TorqueSensor.i16RawAdc`用于`TorqueSensor.fZeroOffset`；上电校验记录有效后自动恢复，否则使用默认1.65 V零点。

力传零点附近设置±3 ADC码死区（约±0.09 Nm）；进入死区时`TorqueSensor.fTorqueNm`直接清零，超出死区后继续使用原比例换算和一阶低通滤波。

力传两个ADC通道来自同一个±60 Nm传感器。当前硬件ADC方向与电机正转矩方向相反，换算时通过`TORQUE_SENSOR_DIRECTION=-1.0f`统一到电机转矩坐标系；ADC原值和零点保持不变。两通道固定差值达到204 ADC码，或任一通道持续接近ADC上下限，并连续出现10次时，置`TorqueSensor.u8ChannelMismatch=1`、`TorqueSensor.u8Valid=0`并停止更新力矩。EtherCAT CST、CAN转矩模式和CAN MIT共用同一转矩入口及`Iq2Torque_Factor`，原Iq目标仍是主控制量，力传仅提供最大50%的比例修正；目标转矩或有效力传实测值任一绝对值超过60 Nm后退出力传修正，二者都降至55 Nm才恢复。三种模式均复用3000 rpm监管和最终电流限幅。失效或超量程后修正量均平滑回零；0x6077同步回退到Iq估算值。CAN纯电流模式仍按A直接给Iq，不叠加力传修正。

EtherCAT 机械零点坐标的接入规则：

- 编码器、FOC 和位置控制器内部继续使用原始位置，不改变原控制闭环。
- 0x6064（位置实际值）、0x6063（内部位置实际值）和 0x6062（位置需求值）均换算为用户机械零点坐标。
- PP/CSP 的 0x607A 目标和 0x607D 软件位置限位使用用户坐标；目标进入位置控制器前再换回原始坐标。
- 跟随误差、Target reached 和 PP nudge 均在用户坐标中计算，避免混用两套坐标。
- 转换集中在 `motor_Ecat2Ctrl.c` 的 EtherCAT 边界，CAN 当前保持原行为。

DAVE 重新生成后必须确认：

```c
E_EEPROM_XMC4_DATA_BLOCK_SIZE = 4096U
E_EEPROM_XMC4_ACTUAL_FLASH_BLOCK_SIZE = 8192U
```

EEPROM 容量必须分层理解，不能把三个数机械地全部改成 4096：

- `E_EEPROM_XMC4_DATA_BLOCK_SIZE=4096` 是 MCU Flash 中完整的 EEPROM 仿真数据区。
- `ESC_EEPROM_SIZE=0x800` 是 SSC 管理的 EtherCAT SII 区，仅 2048 B。
- ESI XML 的 `<Eeprom><ByteSize>` 必须为 `2048`，与 SSC 一致；不能填 4096，否则 TwinCAT 会尝试访问为校准数据保留的后半区。
- TwinCAT 的 `ERROR WRITING EEPROM AT AUTO INC ADDRESS 0x0` 中，`Auto Inc Address 0x0` 是从站自动递增地址，不是 EEPROM 内部偏移 0。若最终可写入但仍报错，优先核对 ESI/SSC 容量、EEPROM 控制状态及写入超时。

在 `ControlWord 6→7→15`、`ModeOfOperation=3` 的 Operation Enabled 状态下重新校准时，PV 指令曾在每个 EtherCAT 周期调用 `Motor_SetPvTarget()`，覆盖校准所需的 `VPos`，造成强拖校准异常。当前约束为：

- `sElecCalib!=0` 或 `Set_RunMode` 为校准/退出停机状态时，`CiA402_RealMotionControl()` 不再下发 PP/PV/CSP/CSV/CST 运动指令。
- 校准完成后必须等停机流程真正结束、`Set_RunMode==0`，才能清除 `sElecCalib` 并恢复 CiA 402 运动接管。
- 推荐实机操作仍是先把目标速度置 0，再触发电角度校准。

### 11.1 抱闸管理器

原实现由主循环中的 `BK_CTRL()` 根据 `sBrakeCtrl || g_u8BkCtrl` 直接写 `BK_IO`。这会使通信层请求直接变成硬件动作，无法完成运行中安全减速、低速锁闸和机械动作延时。当前代码已改为：

- `sBrakeCtrl` 仅表示请求：`1=请求释放`，`0=请求锁紧`；实际 GPIO 只能由 `Motor_BrakeManager1ms()` 操作。
- 抱闸管理器由 1 ms 任务调用，状态包括锁紧、松闸准备、松闸等待、已释放、减速锁闸和锁闸保持。
- 松闸时序当前为：请求释放 → 等待50 ms → `BK_IO`拉高 → 等待100 ms → 才允许运动指令。
- 锁闸时序当前为：屏蔽运动指令并调用`Motor_CommandStop()` → 编码器实时速度连续50 ms处于±30 rpm → `BK_IO`拉低 → 继续保持停机150 ms。500 ms只用于判断等待过长，不再触发高速强制锁闸。
- CAN 有控制权时使用 `sBrakeCtrl`；EtherCAT 有控制权时使用 CiA 402 的 `bBrakeApplied` 请求，避免两个接口直接抢写 GPIO。
- CAN 锁闸请求在电机旋转时允许受理，由状态机完成减速后锁闸；CAN 松闸仍要求电机已停、无故障且 EtherCAT 未处于 Operation Enabled。
- CAN `0x84` 查询返回状态机实际输出状态，不再简单回显请求值。
- EtherCAT StatusWord bit8 由 `Motor_BrakeIsReleased()`生成；锁紧及松闸/锁闸过渡阶段为0，进入 `MOTOR_BRAKE_RELEASED` 后才为1。
- EtherCAT请求松闸时先锁存一次当前机械位置并进入位置保持；功率级或位置环未接管时，50 ms励磁计时不会推进，`BK_IO`保持锁紧。FOC和位置环就绪并持续励磁50 ms后才输出松闸，随后等待机械释放100 ms。这里不能等待`u8StartupCompleteFlag`，否则再次启动时可能与机械抱闸形成互锁。目标位置也不能随反馈连续刷新，否则垂直负载移动时无法形成恢复力矩。
- 从松闸位置保持切回主站模式时，只在释放边沿清除位置环速度目标和速度PI旧状态；速度斜坡以当时实际速度为起点无扰接管，避免强制从零速开始造成先制动再猛加速。清理不能每周期执行，否则速度环无法正常积分。
- 锁闸判定使用编码器实时原始速度，不使用停机流程会清零的`i32SpdRpmLpf`；只有实际转速连续50 ms处于±30 rpm才允许落闸。500 ms计时到期不再高速强制锁闸，只保留为等待超时状态（计时值为0且状态仍为`MOTOR_BRAKE_STOPPING`）。
- 电角度校准自动请求松闸，并在抱闸完成50+100 ms松闸时序后才开始累计校准数据。
- 电机存在故障时，管理器强制采用锁闸请求。

抱闸逻辑尚未完成 IAR 编译和实机验证，并有以下限制必须继续处理：

1. 当前已在50 ms阶段建立位置保持，但保持力矩大小、垂直负载下坠量及松闸冲击仍必须通过实机负载测试确认。
2. 没有机械抱闸反馈输入时，只能报告“抱闸输出命令状态”，不能声称机械抱闸已经实际动作。
3. 500 ms后仍未满足低速条件时会继续保持松闸等待，目前没有单独的抱闸超时故障位；可通过`Motor0_eBrakeState==MOTOR_BRAKE_STOPPING`且`Motor0_u16BrakeTimerMs==0`诊断。
4. 需要分别验证正常使能/去使能、CAN运行中锁闸、故障停机、掉电、校准和垂直负载防下坠。

---

## 12. 当前 MOTOR_TYPE=2 控制参数

75 Nm与30 Nm型号使用少量`#if (MOTOR_TYPE)`分支区分额定转矩、采样电阻、功率限制点、软件过流、速度环及CAN电流上限、I²t额定电流、`Iq2Torque_Factor`及CAN MIT转矩/电流范围；其余共用参数保持原变量名。两种型号的堵转参数统一为实际转速低于30 rpm、速度误差至少50 rpm、电流大于4 A并连续保持500 ms。75 Nm双采样电阻为0.001 Ω，30 Nm为0.002 Ω，放大倍数均为20；旧代码错误地让75 Nm沿用0.002 Ω，导致软件电流及由α/β电压电流计算的`MotorPower`约小一半。75 Nm当前功率限制点900 W、功率故障判定点950 W、正常速度环/CAN/启动速度PI电流上限均为40 A、软件峰值过流55 A、软件平均过流45 A、I²t额定 Iq 24.3 A；30 Nm正常、启动速度环及CAN电流上限均为27 A、软件峰值过流30 A、软件平均过流25 A。CAN桥接参数层和统一CST入口均执行限幅，避免绕过。I²t时间常数仍需热试验复核。75 Nm 的 `Iq2Torque_Factor` 已按测功机满载数据 `75 Nm / 24.3 A` 标定为 `3.086`；30 Nm 仍保持 `2.9255`。当前编译选择为75 Nm；75 Nm和30 Nm的位置模式速度Kp当前均为`0.8`。

| 参数 | 当前值 |
|---|---:|
| 速度 Kp / Ki | 0.4 / 0.0002 |
| 启动 Kp / Ki | 0.05 / 0.00005 |
| 位置模式速度 Kp / Ki | 0.8 / 0.0004 |
| 位置 Kp / Ki | 0.4 / 0.001 |
| 速度前馈 | `0.1/256 A/Hz`（Q8量纲修正后保持原有效值） |
| 速度 LPF 比例 | 0.5 |
| LPF 范围 | 15～150 Hz |
| 最大闭环电流 | 27 A（当前30 Nm） |
| 软件最大速度 | 4400 rpm |
| 0x6080 默认 | 3300 rpm |
| VsUseBoost | 1.25（仅 `DQ_VOLTAGE_VECTOR_LIMIT=0` 旧路径使用；新路径按真实 2/π 预算，不用 boost） |
| VdUseRate | 0.50（仅 `DQ_VOLTAGE_VECTOR_LIMIT=0` 旧路径使用；新路径 d 轴不再固定占额） |

参数注释残留多次调试历史，判断当前值必须看赋值表达式；新方案以 `define.h` 的 `DQ_VOLTAGE_VECTOR_LIMIT` 为准。

---

## 13. 已知问题与优先级

### P0：发版阻断

1. 固件 PDO 与 ESI 对齐，复核 SM2/SM3 长度。
2. 清理 IAR `.pbi` 缓存并 Rebuild All。
3. TwinCAT 与 IgH 验证 INIT→PREOP→SAFEOP→OP、掉线重连、PDO、SDO。
4. 为本轮改动更新软件版本，并判断是否提升 Revision。

### P1：运动安全

1. 实现真实 Quick Stop；当前 `CiA402_TransitionAction()` 是桩函数。
2. 建立机械零点和实际 0x607D 行程。
3. 统一 0x6080 对 PV/CSV/CST 的限速语义。
4. 标定并启用电机 NTC。
5. 区分可复位故障与必须下电的硬件故障；当前 Fault Reset 在底层停机完成后统一清`u32ErrorType`。

### P1：PV 波形问题

用户报告：

- 60 V、30 Nm、3000 rpm 电流严重失真。
- 30 Nm、2000 rpm 正弦电流存在低频波浪/锯齿包络。

已确认与 CST 限速无关，PV Vq 门槛已恢复为 75%。复测观察：

代码检查进一步确认了积分饱和链路：旧实现先运行速度 PI 并叠加速度前馈，之后才用 Vq 动态上限钳制 IqRef；PI 的 `OutPre` 不知道执行器已被后级限幅，因此满载持续存在速度误差时会顶在饱和边缘。当前未发版代码已改为：

1. 先合成功率限制、全局电流限制和 Vq 动态正向电流限制。
2. 从最终 Iq 上下限中扣除速度前馈，换算为 PI 自身的 `OutMax/OutMin`。
3. 再调用 `Pid_Inc()`，使其内部钳位能够同步修正 `OutPre`。
4. PI 与前馈相加后只做一次最终安全钳位，反向再生制动上限保持不变。

以上抗饱和路径仅用于非位置模式。PP/CSP 的内层速度环已恢复原有 `Pid_Inc → 速度前馈相加` 顺序，避免改变位置启动及到位动态。

该修改需要重点确认 60 V/30 Nm/3000 rpm 下 `i32_OutPre` 不再长时间贴住旧上限，且 IqRef 不再出现释放积分造成的锯齿。

- 0x2021 Iq Reference
- 0x2025 Speed Loop Output
- 0x2040 Vq Output
- 0x606C Actual Velocity
- `Motor0_stcIdq.i32Q8_Xq`
- `CV0_stcLimit.i32Q8_Vqf / i32Q8_VqMax`
- `Motor0_stcPowerPar.i32PowerLpf`
- `Motor0_stcPowerSpdLimit.i32Q8_SpdPiCurrentMax`

判据：

- IqRef/速度环输出先锯齿：速度环、功率 PI 或 Vq 限幅。
- IqRef 平稳、实际 Iq 失真：电流环、电角度或 2-shunt 采样。
- Vqf/VqMax 在门槛摆动：Vq 限幅极限环。
- 功率限流输出周期变化：400 W 功率 PI 造成包络。

### P2：协议完整性

1. PP Halt bit8、bit9、0x60F2及目标窗口对象的完整标准行为。
2. Halt bit8 和 0x605D。
3. 0x605A～0x605E 真实动作。
4. Homing 0x6098/0x6099/0x609A。
5. 0x6091/0x6092 齿轮比。
6. 错误历史与掉电保存。

---

## 14. 关键代码路径

```text
SSC/Src/
  cia402appl.c        CiA 402 状态机、选项码、应用调度
  cia402appl.h        对象字典、PDO、状态字宏
  union402appl.h      厂商对象
  ecat_def.h          身份和版本

User/s02_app/
  motor_Ecat2Ctrl.c   指令、反馈、故障映射、限位
  motor_SetRunMode.c  PP/PV/CSP/CSV/CST、校准
  motor_ctrl.c        位置/速度/电流控制、Vq 限流
  motor_ctrlInit.c    初始化
  limitation.c        电压/电流矢量限幅
  protect.c           各类保护
  power_speed_limitation.c  功率 PI

User/s03_user/customer_interface.c  当前参数
User/h03_user/hardware_config.h     内部故障位
```

---

## 15. 调试速查

| 变量/对象 | 用途 |
|---|---|
| 0x6040 / 0x6041 | ControlWord / StatusWord |
| 0x603F | CiA 402 Error Code |
| 0x6060 / 0x6061 | 请求模式 / 实际模式 |
| 0x6062 / 0x6064 | 位置需求 / 实际 |
| 0x606C | 实际转速 |
| 0x6071 / 0x6077 | 目标 / 实际转矩 |
| 0x2021 | Iq Reference |
| 0x2025 | Speed Loop Output |
| 0x2040 | Iq Loop Vq Output |
| `Motor0_stcRunPar.u32ErrorType` | 内部故障位 |
| `Motor0_stcIdq.i32Q8_Xq` | 实际 Iq |
| `CV0_stcLimit.i32Q8_Vqf` | Vq 滤波值 |
| `CV0_stcLimit.i32Q8_VqMax` | Vq 上限 |

---

## 16. 发版检查表

1. 确认 MOTOR_TYPE、额定转矩、减速比和电机参数。
2. 删除 IAR `Debug/Obj`、`Debug/Exe`、`Debug/List` 后 Rebuild All。
3. 核对 0x100A、0x1018、ESI RevisionNo 和 SII。
4. 核对 PDO 顺序、位宽、总长度和 SyncManager。
5. 验证 6→7→15、Quick Stop、Fault、Fault Reset、掉线重连。
6. 验证 PP/PV/CSP/CSV/CST 正反方向。
7. 验证 0x607D、0x6080、0x6072、0x6065/0x6066。
8. 验证电压、过流、堵转、缺相、温度、I²t。
9. 验证抱闸和 EEPROM 掉电保持。
10. TwinCAT 与 IgH 各做完整回归。
11. 保存固件、ESI、SII、参数表、测试记录和 Git commit。

---

## 17. 相关文档

| 文件 | 内容 |
|---|---|
| `README.md` | 工程概览 |
| `note.txt` | 历史版本 |
| `厂商自定义对象字典.md` | 厂商对象；需继续与代码同步 |
| `位置环改动说明.md` | 位置环历史设计 |
| `问题分析与解决方案_v2.md` | 历史问题和实施记录 |
| `错误码速查表.xlsx` | 错误码速查；需继续与代码同步 |
| `StatusWord速查表_v7.30C.xlsx` | StatusWord 历史速查 |
| `PDO变量速查.xlsx` | PDO 变量速查；当前布局以源码为准 |
| `RV_CAN电机对接说明.md` | CAN 接口 |

若本文件与旧专项文档冲突，以当前源代码和实机结果为准，并在发版前回写文档。
