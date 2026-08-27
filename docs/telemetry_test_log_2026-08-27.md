# GCC 固件遥测首次实机测试记录（2026-08-27）

## 测试对象

- 分支：`codex/firmware-telemetry`
- 提交：`febc6bf feat(firmware): add low-impact UART telemetry`
- HEX SHA-256：`220930f058a6a4545f89a9b6346a69e2ed9f04b38c266e1435559c71095526ae`
- 写入接口：板载 CH341 和 STM32 ROM 串口 Bootloader
- 遥测接口：USART1，115200 baud

## 写入与安全条件

车轮悬空、主电源关闭时写入遥测固件。`stm32flash -v` 写入和回读校验成功，随后从 `0x08000000` 启动。

控制板上电并完成一次 K1 模式确认后，在 `Stop_Flag=1` 的待启动状态下进行串口采集，没有启动电机控制。测试后用户确认 OLED、蜂鸣器和两个车轮均正常，并关闭主电源。

## 实测结果

- 连续帧 CRC 校验通过，帧序号连续。
- 相邻控制中断周期约为 `5.00 ms`，即约 `200 Hz`。
- 原控制 ISR 执行时间约为 `3.49 ms`，约占 5 ms 周期的 70%。
- `dropped_frames` 持续为 0。
- `Stop_Flag=1`，`mode=0`（Normal）。
- 左右编码器速度均为 0。
- 电池电压约为 `12.36 V`。
- 待启动时控制器仍计算出左右电机控制量，但停止保护没有将它们施加到电机，两轮保持静止。

## 结论与下一步

首版 DWT 测时、固定长度帧、CRC、USART1 异步发送和主机解码链路已经实机验证。控制周期确认为 200 Hz，后续解释或移植 PID 参数时应继续以 5 ms 为基准。

蓝牙模块使用独立的 UART5。在车辆落地动态采集前，宜先增加可选的 UART5 遥测输出，避免 USB 线缆对平衡运动造成机械干扰。

## UART5/BLE 补充验证

- 蓝牙遥测提交：`bf9bb32 feat(firmware): add Bluetooth telemetry transport`
- HEX SHA-256：`6bc0ca3527c6b296b2bf860fdb8027654dcc4d3af6f88c168f199a110aaa7184`
- BLE 设备：`YahBoom_BL`，地址 `4B:B4:1C:05:20:FB`
- GATT：FFE0 服务、FFE1 通知特征
- UART5 为原厂固定的 9600 baud；遥测抽样率降为 10 Hz。
- 50 字节帧由 BLE 分成 20、20、10 字节通知，重组后 CRC 通过。
- 首帧序号为 0，周期为 359,935 cycles（约 4.9991 ms / 200.04 Hz），原控制 ISR 为 252,569 cycles（约 3.508 ms）。
- 帧序号连续增长到 300 以上，`dropped_frames` 保持为 0。
- 用户确认 OLED、蜂鸣器和两轮正常，测试后已关闭主电源。
