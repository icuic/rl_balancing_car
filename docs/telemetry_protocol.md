# GCC 固件遥测协议

## 目的与约束

首版遥测用于确认真实控制周期和中断执行时间，并记录不改变控制行为即可读取的关键状态。PID 参数、控制公式、PWM 频率和保护逻辑均不修改。

厂商控制代码和 USART1 驱动使用 GBK/混合编码。为避免整文件转码造成大面积无关差异，构建系统在编译时重命名原 `EXTI15_10_IRQHandler` 和 `USART1_IRQHandler`，再由 UTF-8 编码的 `USER/telemetry.c` 提供包装入口。包装入口调用原处理函数，不复制或改写其控制逻辑。

## 实时性设计

- DWT `CYCCNT` 以 72 MHz 记录相邻控制中断入口间隔和原控制中断执行时间。
- USART1 版每 10 个控制周期生成一帧，约为 20 Hz。
- UART5 蓝牙版每 20 个控制周期生成一帧，约为 10 Hz，以适应蓝牙模块固定的 9600 baud。
- 控制中断只生成固定长度帧并发布完整缓冲槽，不等待串口。
- USART1 TXE 中断逐字节发送，优先级低于 MPU6050 控制中断。
- 环形缓冲区含 4 个槽；来不及发送时丢弃新帧并累计 `dropped_frames`，不阻塞控制。

## 二进制帧

所有多字节字段均为小端。每帧固定 50 字节：

| 偏移 | 类型 | 字段 |
|---:|---|---|
| 0 | `uint8[2]` | 同步字节 `A5 5A` |
| 2 | `uint8` | 协议版本，当前为 1 |
| 3 | `uint8` | 帧长度，固定为 50 |
| 4 | `uint32` | 成功入队帧序号 |
| 8 | `uint32` | 控制周期，单位为 CPU 周期 |
| 12 | `uint32` | 原控制中断执行时间，单位为 CPU 周期 |
| 16 | `float32` | 平衡角 `Angle_Balance` |
| 20 | `float32` | 平衡角速度 `Gyro_Balance` |
| 24 | `float32` | 转向角速度 `Gyro_Turn` |
| 28 | `float32` | 电池电压 `battery` |
| 32 | `float32` | 左轮速度 `Velocity_Left` |
| 36 | `float32` | 右轮速度 `Velocity_Right` |
| 40 | `int16` | 最终左轮 PWM `Motor_Left` |
| 42 | `int16` | 最终右轮 PWM `Motor_Right` |
| 44 | `uint16` | 因缓冲区满而丢弃的帧数 |
| 46 | `uint8` | `Stop_Flag` |
| 47 | `uint8` | 当前模式 `mode` |
| 48 | `uint16` | 对偏移 2--47 计算的 CRC-16/CCITT-FALSE |

72 MHz 下的换算：

```text
period_us = period_cycles / 72
execution_us = execution_cycles / 72
frequency_hz = 72,000,000 / period_cycles
```

DWT 在首次控制中断入口启用，首帧则在该传输的首个抽样点（USART1 为第 10 次、UART5 为第 20 次中断）后发出，因此帧内已是有效的相邻中断周期。启用 DWT 的第 1 次中断本身不会上报。

## 主机解析

解析器只依赖 Python 标准库来读取捕获文件或标准输入；直接打开串口时额外需要 `pyserial`：

```sh
python3 tools/decode_telemetry.py capture.bin > capture.csv
python3 tools/decode_telemetry.py /dev/ttyUSB0 > capture.csv
```

默认构建仍使用已验证的 USART1/CH341 路径。蓝牙 UART5 版使用独立构建目录，不覆盖默认产物：

```sh
make bluetooth-telemetry
```

产物位于 `build/telemetry_uart5/`。两种传输共用相同的 50 字节帧和 CRC；蓝牙版只改变发送外设与抽样率，不改变 200 Hz 控制周期。采集遥测时不应同时使用原厂蓝牙命令或自动上报，否则文本响应可能插入二进制帧。

Yahboom 蓝牙模块广播名为 `YahBoom_BL`，使用 FFE0 服务和 FFE1 通知特征。BLE 默认会把每帧分成 20、20、10 字节的三条通知；主机工具会按同步字和 CRC 自动重组：

```sh
python3 tools/capture_ble_telemetry.py 4B:B4:1C:05:20:FB > capture.csv
```

该工具使用 Ubuntu/BlueZ 的 D-Bus 接口，需要 `dbus-python` 和 PyGObject。设备地址是当前实车上的蓝牙模块地址。

板载 CH341 的 DTR/RTS 同时控制 STM32 Bootloader 进入/退出时序。首次实机采集必须在车轮悬空、主电源关闭时进行，并确认打开串口不会把 MCU 留在复位或 Bootloader 状态，然后才进行电机测试。

## 首版限制

平衡、速度和转向三个控制分量目前是原控制中断的局部变量。首版为保持遗留源码字节编码不变，没有导出这三个字段；待周期和传输链路验证后，再通过小范围接口重构加入，不能通过重复调用控制函数来推算。
