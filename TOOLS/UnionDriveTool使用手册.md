# UnionDriveTool 使用手册

手册版本：V1
上位机版本：V3.0.4

# 1. 说明

UnionDriveTool 上位机用于方便用户进行伺服参数调节，试运行控制电机功能。
# 2. 软件安装与运行
1. 安装 PCAN 驱动包

PEAK-System_Driver-Setup.zip

2. 双击即可运行程序

UnionDriveTool_vx.x.x.exe

# 3. 设备连接
1. 点击[连接设备]连接USBCAN设备。
2. 点击[扫描设备]发现设备并获取基础信息。
3. 从扫描到设备中进行目标设备地址进行选择。
4. 核对设备信息无误进行下一步。
![alt text](image-1.png)
# 4. 参数管理
1. 进入参数管理界面
2. 读取和写入已选择的参数
3. 单个读写参数
4. 目前只能写入RAM
![alt text](image-2.png)
5. 还右键参数添加到[实时监控界面]
![alt text](image-3.png)
# 5. 实时监控
该界面将按周期轮询已添加的参数
![alt text](image-4.png)

# 6. 试运行
1. 先确保设备控制权属于CAN,可通过参数管理页面进行修改：
![alt text](image-5.png)
2. 按如图步骤进行
![alt text](image-6.png)

# 7. 设备维护
1. 用于内部人员使用，工厂密码：Dexa8888
![alt text](image-7.png)


