# 出厂固件溯源记录

## 当前状态

已经找到并检查包含出厂 Large Program 固件系列的厂商压缩包。用户确认，已知能在实车上稳定平衡的出厂固件是 `stm32_Balance_Car_L.hex`（`_L` 表示 Large 版本）。该固件属于标准外设库 Keil 工程。2026-08-27 通过板载 CH341 和 STM32 ROM 串口 Bootloader 完成实机 Flash 回读，完整 256 KiB 回读内容与该 HEX 填充后的映像逐字节完全一致。

本文将已测事实与尚待验证的判断分开记录。调查期间没有烧录或擦除固件，也没有运行电机。

## 源压缩包

- 厂商资料路径（不纳入 Git）：`STM32平衡车_V2/10.附件/源码汇总/0.Large program.zip`
- 文件大小：94,217,233 字节
- SHA-256：`ade2de5ad03ae8e3492f40e113eca624ffdb565e20bb2b741f485be024c84cee`
- 实际格式：RAR 5，尽管文件扩展名是 `.zip`
- 压缩包属性：单卷、未加密，包含 1,555 个文件和 514 个目录
- 完整性检查：使用 p7zip 16.02 检查，结果为 `Everything is Ok`
- 解压后大小：约 309 MiB

调查副本解压在已被 Git 忽略的 `raw/vendor_extract/` 中，原始压缩包没有被修改。

实际使用的解压命令：

```sh
7z x -y -oraw/vendor_extract \
  'STM32平衡车_V2/10.附件/源码汇总/0.Large program.zip'
```

7-Zip 提示无法按 ZIP 打开属于预期警告：它先根据错误的扩展名尝试 ZIP 格式，随后会正确识别并按 RAR 5 格式打开。

## 目标硬件

目标 MCU 为 **STM32F103RCT6**，证据包括：

- HAL CubeMX 配置包含 `Mcu.CPN=STM32F103RCT6`
- HAL 工程目标为 `STM32F103RCTx`，预处理宏为 `STM32F103xE`
- 标准外设库 Keil 工程器件为 `STM32F103RC`
- 标准库工程目标名称为 `stm32RCT6_Balance_Car`
- 启动文件对应 STM32F103 高密度产品
- HAL 工程的 `.ioc` 文件将系统时钟配置为 72 MHz

## 实机 Flash 回读验证

2026-08-27 使用板载 CH341 USB 串口和 `stm32flash 0.5` 进行了只读验证。车轮保持悬空，控制板稳定供电。进入和退出 Bootloader 由板载 DTR/RTS 电路自动控制；没有使用任何写入、擦除、启用或解除保护的选项。

识别结果：

- STM32 ROM Bootloader 版本：`0x22`
- Device ID：`0x0414`（STM32F10xxx High-density）
- Flash-size 寄存器 `0x1FFFF7E0`：`0x0100`，即 256 KiB
- RAM：64 KiB

完整 Flash 回读范围为 `0x08000000` 起的 262,144 字节，备份保存在 Git 忽略目录：

```text
raw/device_readback/stm32f103rct6_factory_readback_2026-08-27.bin
```

回读文件 SHA-256：

```text
295292d479a7acb6b5a38cb03f8458dc98ba91d615bb751b04f346ab6c3e517a
```

只读回读命令：

```sh
stm32flash -b 115200 \
  -i 'rts,-dtr,dtr:-rts,-dtr,dtr' \
  -r raw/device_readback/stm32f103rct6_factory_readback_2026-08-27.bin \
  -S 0x08000000:262144 \
  /dev/serial/by-id/usb-1a86_USB_Serial-if00-port0
```

使用 `arm-none-eabi-objcopy` 将厂商 HEX 的空白区域以 `0xFF` 填充至完整 256 KiB 后，所得映像的 SHA-256 同样为 `295292d479a7acb6b5a38cb03f8458dc98ba91d615bb751b04f346ab6c3e517a`。`cmp` 逐字节比较结果为 `IDENTICAL`。由此确认，仓库中保存的 `stm32_Balance_Car_L.hex` 就是实车当前运行的已知良好出厂固件。

## 工程和预编译固件

压缩包包含同一个 Large Program 产品系列的三种工程实现：

1. 标准外设库 + Keil（**用户确认的出厂基线**）
   - 工程：`1.standard libraries(keil)/stm32_Balance_Car_L/USER/stm32_Balance_Car.uvprojx`
   - 固件：`1.standard libraries(keil)/stm32_Balance_Car_L/OBJ/stm32_Balance_Car_L.hex`
   - 固件 SHA-256：`3f7e3942ed58df3fcb7d2c57e0a5df8be0dd5c72d83a93c1abb8c05d32cd02f1`
   - 厂商 Keil 构建记录：0 个错误，4 个警告
   - 厂商构建尺寸记录：Code=51,180；RO-data=14,308；RW-data=920；ZI-data=11,720 字节

2. STM32 HAL + Keil
   - 工程：`2.HAL(keil)/Balance_Car_KEil_HAL/MDK-ARM/Balance_Car_KEil_HAL.uvprojx`
   - 固件：`2.HAL(keil)/Balance_Car_KEil_HAL/MDK-ARM/Balance_Car_KEil_HAL/Balance_Car_KEil_HAL.hex`
   - 固件 SHA-256：`fa0faf8d0e0688f243c36a0c85e82748e7ed75e6a28e581c59ad2cdb7c86452e`

3. STM32 HAL + STM32CubeIDE/GCC
   - 工程：`3.HAL(stm32ide)/stm32_Balance_Car_HAL`
   - 链接脚本：`STM32F103RCTX_FLASH.ld`
   - 固件：`3.HAL(stm32ide)/stm32_Balance_Car_HAL/Debug/stm32_Balance_Car_HAL.hex`
   - 固件 SHA-256：`bd4525b34d0a2bcfb3717327e8e86fe247e19ff364ab8cb339ed8641081a546e`

三个固件的哈希不同。用户确认第一项 `stm32_Balance_Car_L.hex` 是实车使用的出厂固件，实机完整 Flash 回读也已独立验证二进制完全一致。因此，与它对应的标准外设库 Keil 工程就是应当原样保存的源码基线。

## 出厂控制链路（标准外设库版本）

标准外设库版本中的完整控制路径为：

```text
MPU6050 PA12 数据就绪信号下降沿
  -> EXTI15_10_IRQHandler
  -> Get_Angle(GET_Angle_Way)
  -> Read_Encoder（左右编码器）
  -> Get_Velocity_Form_Encoder
  -> Balance_PD
  -> Velocity_PI
  -> 根据工作模式选择转向 PD
  -> 左右轮 PWM 加法组合
  -> PWM_Ignore（死区补偿）
  -> PWM_Limit
  -> 拿起/放下检测及倾倒、电压、停止状态检查
  -> Set_Pwm
```

控制器输出采用加法组合：

```text
左轮 = 平衡输出 + 速度输出 + 转向输出
右轮 = 平衡输出 + 速度输出 - 转向输出
```

在完成进一步分析之前，不应将其描述为严格的嵌套串级控制。

## 控制周期

控制中断由 MPU6050 的数据就绪信号驱动，而不是 TIM6。代码将 MPU6050 采样率和 DMP FIFO 输出率都设置为 `DEFAULT_MPU_HZ = 200`，因此配置的控制频率为 200 Hz，配置周期为 **5 ms**。

该结论来自源码配置，尚未经过实机测量。后续验证时，可以测量 PA12，或者在控制入口翻转一个未使用的诊断 GPIO；测试时必须将车轮悬空或对小车进行机械约束。

TIM6 单独配置为 10 ms，用于延时计数、LED、电池检测、超声波和其他模式服务，不是平衡闭环的主定时器。

## 初步确认的控制与安全事实

- 默认角度估计算法为卡尔曼滤波（`GET_Angle_Way = 2`）。
- 角度符号：向前倾为正，向后倾为负。
- 左编码器直接读取；右编码器读数取反，因此两个车轮向前运动时均为正。
- 最终 PWM 为正时，电机驱动小车向前运动。
- 平衡、速度和转向控制输出采用加法组合。
- 电机死区补偿为 1,300 个 PWM 计数。
- 最终控制命令限制在 -2,600 至 +2,600。
- PWM 配置约为 25 kHz，计数周期为 2,880。
- 速度反馈使用系数为 0.84 和 0.16 的一阶低通滤波。
- 速度积分限制在 -8,000 至 +8,000。
- 电机关闭条件生效时，速度积分会被清零。
- 普通模式的倾倒阈值为小于 -40° 或大于 +40°。
- 部分巡线模式会将正方向倾倒阈值降至 +16°；在已检查的实现中，负方向阈值仍为 -40°。
- 电池电压低于 9.6 V 或 `Stop_Flag` 置位时关闭电机输出。
- 普通模式包含拿起和放下检测，并通过检测结果改变 `Stop_Flag`。

修改控制器增益或行为之前，必须理解并保留这些常量和保护逻辑。

## 当前进度与后续工作

- 已完成：将与 `stm32_Balance_Car_L.hex` 对应的标准外设库 Keil 工程原样保存到 `firmware/yahboom_original/`。
- 已完成：在独立的厂商基线导入分支中提交最小源码快照。
- 已完成：回读实车完整 Flash，并确认与仓库基线固件逐字节一致。
- 下一步：在开始 Linux/GCC 移植之前，先复现原始 Keil 工程的构建结果。
