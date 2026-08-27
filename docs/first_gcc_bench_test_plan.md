# 首次 GCC 固件悬空台架测试方案

## 目的和授权边界

目标是在不让小车接触地面的条件下，首次验证 GCC 固件能否正确启动、读取传感器、执行保护逻辑并产生方向合理的电机响应，同时保证能立即恢复已验证的原厂固件。

本文中的识别、构建和哈希检查是只读操作。包含 `-w` 的命令会擦写 MCU Flash，当前没有执行；执行前必须再次获得用户对该次烧录的明确授权。

## 已知恢复基线

- 原厂 HEX：`firmware/yahboom_original/stm32_Balance_Car_L/OBJ/stm32_Balance_Car_L.hex`
- 原厂 HEX SHA-256：`3f7e3942ed58df3fcb7d2c57e0a5df8be0dd5c72d83a93c1abb8c05d32cd02f1`
- 已验证完整 Flash 备份：`raw/device_readback/stm32f103rct6_factory_readback_2026-08-27.bin`
- 完整备份 SHA-256：`295292d479a7acb6b5a38cb03f8458dc98ba91d615bb751b04f346ab6c3e517a`
- 串口设备：`/dev/serial/by-id/usb-1a86_USB_Serial-if00-port0`
- Bootloader 控制序列：`rts,-dtr,dtr:-rts,-dtr,dtr`

## 物理准备

1. 两个车轮完全悬空，确保任何方向的满速转动都碰不到桌面、线缆和人体。
2. 控制板稳定供电；USB 串口线连接可靠。
3. 手边保留可立即断开的主电源开关。出现持续满速、异常发热、焦味或反复复位时，先断主电源。
4. 首次启动时不要让小车自由站立，不要把手靠近轮胎。
5. 记录原厂模式选择和启动按键的正常表现，避免把等待按键误判为启动失败。

## 阶段 A：烧录前只读检查

在仓库根目录执行：

```bash
sha256sum firmware/yahboom_original/stm32_Balance_Car_L/OBJ/stm32_Balance_Car_L.hex

make -C firmware/gcc_port/stm32_Balance_Car_L clean
make -C firmware/gcc_port/stm32_Balance_Car_L -j4

sha256sum \
  firmware/gcc_port/stm32_Balance_Car_L/build/stm32_Balance_Car_L.hex \
  firmware/gcc_port/stm32_Balance_Car_L/build/stm32_Balance_Car_L.bin
```

预期 GCC 构建为 0 个错误、0 个警告，`make` 最后输出：

```text
text=67772 data=776 bss=12648
vector and required interrupt symbols: OK
```

然后仅识别芯片，不带任何写入或擦除选项：

```bash
stm32flash -b 115200 \
  -i 'rts,-dtr,dtr:-rts,-dtr,dtr' \
  /dev/serial/by-id/usb-1a86_USB_Serial-if00-port0
```

预期 Device ID 为 `0x0414`，Bootloader 版本为 `0x22`。如果设备路径不存在、识别不稳定或芯片 ID 不符，停止，不进入写入阶段。

## 阶段 B：首次写入 GCC 固件

以下命令仅在用户明确授权该次烧录后执行：

```bash
stm32flash -b 115200 \
  -i 'rts,-dtr,dtr:-rts,-dtr,dtr' \
  -w firmware/gcc_port/stm32_Balance_Car_L/build/stm32_Balance_Car_L.hex \
  -v -g 0x0 \
  /dev/serial/by-id/usb-1a86_USB_Serial-if00-port0
```

`-w` 写入固件，`-v` 回读校验，`-g 0x0` 让 ROM Bootloader 从 Flash 启动。任何写入或校验错误都应停止，不按启动键，并直接进入恢复流程。

## 阶段 C：分级观察

### C1：只观察启动，不启动电机

上电后先不按启动键，观察 10 秒：

- OLED 是否显示与原厂相同或等价的模式选择/等待启动信息；
- LED、蜂鸣器是否没有异常持续报警；
- MCU 是否没有周期性复位或界面闪烁；
- 两个电机是否保持停止。

任一电机在未按启动键时转动，立即断主电源并恢复原厂固件。

### C2：传感器和模式初始化

保持车轮悬空，按照原厂操作完成模式选择，但仍不要把车放到地面。确认 OLED、按键和可见传感器数据显示正常。

如果角度、距离或模式显示明显卡死，停止测试并恢复原厂固件。

### C3：不要用悬空闭环判断控制方向

2026-08-27 的原厂对照证明：完整控制器在车轮悬空时也会让两个车轮持续向前转。速度 PI 和编码器反馈依赖轮胎—地面—车体形成的机械闭环，因此悬空状态不能用于判断前后倾控制方向，也不能作为平衡行为等价测试。

在再次运行完整 GCC 闭环之前，应先刷入独立诊断固件，以低占空比短脉冲逐一验证 TIM8 CH1–CH4。完整 GCC 固件的第二次启动测试暂缓。

只有四通道诊断通过后，才制定带机械约束的地面平衡测试；仍不调整 PID。

## 立即停止条件

- 未按启动键电机就动作；
- 左右轮反馈方向不一致；
- 倾倒保护不生效；
- 电机持续打满、板卡/驱动异常发热、出现焦味；
- OLED/LED 显示 MCU 周期性复位；
- 串口烧录或校验报告错误。

停止时先断主电源，再处理 USB 和恢复操作。

## 恢复原厂固件

以下同样是写入命令，只在需要恢复且用户授权后执行：

```bash
sha256sum firmware/yahboom_original/stm32_Balance_Car_L/OBJ/stm32_Balance_Car_L.hex

stm32flash -b 115200 \
  -i 'rts,-dtr,dtr:-rts,-dtr,dtr' \
  -w firmware/yahboom_original/stm32_Balance_Car_L/OBJ/stm32_Balance_Car_L.hex \
  -v -g 0x0 \
  /dev/serial/by-id/usb-1a86_USB_Serial-if00-port0
```

恢复后仍保持车轮悬空，先确认原厂 OLED/按键/保护行为，再决定是否进行正常落地测试。

如果 HEX 写入失败，可改用已经验证的完整 256 KiB BIN 备份；使用完整 BIN 前必须再次核对其 SHA-256，并明确指定 `0x08000000` 写入地址。不要在未核对路径和哈希时尝试该备用方案。

## 本轮需要保存的记录

- 烧录前 GCC HEX/BIN 哈希；
- `stm32flash` 完整写入和校验输出；
- C1、C2、C3 每阶段的实际观察；
- 是否触发任一停止条件；
- 若恢复，记录原厂 HEX 校验和恢复后的观察。

只有 C1–C3 均通过后，才讨论受约束的地面平衡测试。
