# USB CDC 调试协议 V1

2026-10-21。配套固件：本工程新增 `usb_debug.c` / `usb_debug_protocol.c`；上位机：Dexa Drive Tool V3.1.0。

## 使用

1. 编译并烧录 `Debug/Exe/XMC4800ServoMotor.bin`；连接驱动器 USB 接口。
2. 在上位机连接栏选择 **USB 直连**，刷新并选择驱动器的 COM 端口，也可手工输入。
3. 点击连接，程序先握手确认协议版本；旧字节回显固件会提示握手超时。
4. 点击扫描设备。USB 直连对应一台设备，显示的 SA 是设备现有 CAN 节点地址。
5. 校验参数库一致后，使用原参数页进行单项/批量读写、RAM/EEPROM 写入和监控。

USB 无需 PCAN 适配器或 DLL。源码运行需安装上位机 `requirements.txt`，其中新增 `pyserial>=3.5,<4`。串口以 115200、8N1 打开，无软硬件流控；本固件只检查非零 CDC line coding，115200 不限制 USB 的物理传输速率。[pySerial API](https://pyserial.readthedocs.io/en/latest/pyserial_api.html) 定义了非阻塞接收与发送超时设置。

## 线格式

```text
AA 55 | version:u8 | command:u8 | sequence:u16 | length:u16 | payload:N | crc16:u16
```

所有多字节字段均为小端。version=1，length 仅计算 payload，最大 48 字节，整帧最大 58 字节。CRC16/MODBUS：初值 FFFF，反射多项式 A001，无最终异或，从 version 开始至 payload 结束，CRC 低字节先发。校验向量 `123456789 → 4B37`。应答 command 为请求 command OR 80h，sequence 原样返回。

接收方必须支持分包、连续帧和错误后重新同步。版本/长度/CRC 错误的帧不执行命令，不应答；不完整帧在相邻字节间隔达到 100 ms 后丢弃。合法但不支持的命令或非法载荷返回单字节 `FC_ERR_OPERATION=2`，参数组/序号越界返回 1，非法写类型返回 3。

| 命令 | 请求载荷 | 成功/参数错误应答载荷 |
|---|---|---|
| 01h 获取设备信息 | 空 | status:u8、SA:u8、product:u16、firmware:u32、parameter_version:u32，共12字节 |
| 10h 读参数 | group:u16、grade:u16 | status:u8、group:u16、grade:u16、type:u8、raw:u32、SA:u8，共11字节 |
| 11h 写RAM | group:u16、grade:u16、type:u8、raw:u32 | 同10h |
| 12h 单参数恢复默认 | group:u16、grade:u16 | 同10h |
| 13h 写入并保存本参数 | 同11h | 同10h；复用原单参数保存规则 |
| 20h 读取状态 | 空 | status:u8、原FB_Status的8字节、原FB_Position_Velocity的8字节，共17字节 |

status 沿用 `FC_*` 数值：0成功，1参数不存在，2非法操作，3类型不匹配，4越界，5只读，6状态不允许，7保存失败，9忙，10内部错误。非0表示操作失败，raw不能当作成功结果。读请求允许的 group/grade 均为0..255，使用参数库中的数值组号，不是组名字面文本。

type：1 U16、2 S16、3 U32、4 S32、5 F32、6 U8、7 S8。raw始终占4字节，小类型使用低有效位，有符号数按对应位宽解释，F32使用IEEE754原始位模式。固件/参数库版本编码沿用现有功能码。

## 调度、控制与断线

- 固件每轮主循环最多接收64字节；应答队列8帧，队列满时向USB OUT施加背压，不提前执行未能排入应答的命令。所有应答小于64字节，IN空闲且缓冲为空时才整帧提交，避开底层流式等待。
- 固件缓存最近一条完整请求及其应答。相同sequence、command、payload的连续重复请求仅重发应答，不再次执行写入/保存；这是单个未完成事务的去重机制，不是跨会话或任意历史请求的幂等保证。
- 上位机只保留一个线上未完成事务，核对sequence、command及参数索引；不自动重发写命令。串口发送超时50ms、应答超时500ms，待发队列32项，排队超过500ms则终止连接。
- 状态默认约100ms轮询；实时监控沿用参数轮询，可增大监控间隔降低负载。USB日志中的CAN ID是复用业务层的数据标识，不代表已向CAN总线发送对应帧。原始CAN发送按钮在USB模式禁用。
- USB复用既有CAN调试控制服务，`A2-00=1`表示该服务拥有控制权，USB没有新增控制权枚举。点动、PTP、校准、T0-03写事件心跳、保存和权限检查均沿用既有处理。需要显式选择调试控制权才能试运行；EtherCAT拥有控制权时，既有校准/试运行互锁仍生效。USB与CAN同时操作同一组调试参数会共享状态，不提供双控制者仲裁。
- 上位机检测拔出、读写失败或应答超时后停止会话、清空设备和参数库校验状态，重连需重新扫描校验，不自动恢复运行。设备侧停机由既有试运行心跳超时处理；USB枚举成功不等同于控制心跳。
- 本版实现01/10/11/12/13/20h，不实现30h主动波形订阅。普通参数访问权限不等同于通信控制权，调参仍应遵守既有停机/只读属性。

## 验证

`test_usb_protocol.py` 包含帧解析、CRC、错误恢复、超时、队列、命令映射和序号匹配测试。`host/usb_debug_transport.py` 是与相邻上位机仓库同步的适配层副本，用于本工程回归。

```powershell
py -3 TOOLS/USBProtocol/test_usb_protocol.py
# 可选：编译真实C编解码器，随后进行1000组跨语言一致性验证
clang -shared -IUser User/s03_user/usb_debug_protocol.c -o Debug/usb_protocol.dll '-Wl,/EXPORT:USB_Debug_Feed' '-Wl,/EXPORT:USB_Debug_Encode' '-Wl,/EXPORT:USB_Debug_Crc16' '-Wl,/EXPORT:USB_Debug_ParserReset'
py -3 TOOLS/USBProtocol/test_usb_protocol.py --dll Debug/usb_protocol.dll
# 已安装Qt/pyserial时，验证真实界面与模拟USB设备
py -3 TOOLS/USBProtocol/test_usb_ui.py --host ../../union_drive_tool/union_drive_tool
```

IAR Debug完整编译通过：0错误、29条既有代码警告；新USB模块无编译警告。C/Python编解码一致性、模拟串口及Qt真实I/O线程链路通过；原CAN扫描、参数页、试运行时序、维护、权限回归通过。尚未烧录、未验证真实USB热插拔和电机运行。
