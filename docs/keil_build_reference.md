# 原厂 Keil 构建参考

## 目的

本文记录 `firmware/yahboom_original/stm32_Balance_Car_L/` 中原厂工程的可核查构建信息，作为 Linux/GCC 移植的输入和验收基准。原厂目录是未经修改的保留快照；后续移植只在 `firmware/gcc_port/` 中进行。

## 已确认的原始工具链

- 工程：`USER/stm32_Balance_Car.uvprojx`
- 目标：`stm32RCT6_Balance_Car`
- MCU：STM32F103RC（实物为 STM32F103RCT6，256 KiB Flash、48 KiB SRAM）
- IDE：Keil µVision 5.39.0.0
- MDK：MDK-ARM Plus 5.39
- 编译器：Arm Compiler 5.06 update 7 build 960（AC5，`pCCUsed=5060960`）
- 设备包：`Keil.STM32F1xx_DFP.2.4.1`
- 预处理宏：`STM32F10X_HD,USE_STDPERIPH_DRIVER`
- 工程优化等级：`Optim=1`
- 运行库：MicroLib
- 输出名：`stm32_Balance_Car_L`
- HEX 输出：启用

这些信息分别来自 `.uvprojx`、原厂构建日志、链接器命令文件和预编译 AXF 中的编译器标识，不依赖对源码的推测。

## 原厂构建结果

原厂日志记录为 0 个错误、4 个警告：

- `Code=51180`
- `RO-data=14308`
- `RW-data=920`
- `ZI-data=11720`
- AXF 执行区 `ER_IROM1` 大小为 65,488 字节
- RW 装载数据为 192 字节，ZI 为 11,720 字节

四个警告是两个函数的隐式声明，以及两处未使用的 `angle_dot` 变量。它们属于原厂基线，不在本阶段修改。

原厂 HEX 已与通过 STM32 串口 Bootloader 读取的整片 Flash 逐字节比较，两者在补齐到 256 KiB 后完全一致。详细证据见 `docs/factory_firmware_provenance.md`。

## 内存配置注意事项

工程的 MCU 配置声明了正确的 256 KiB Flash（`0x40000`）和 48 KiB SRAM（`0xC000`）。原厂生成的 `.sct` 文件却包含 512 KiB Flash 和 128 KiB SRAM 的上限，这超过 STM32F103RCT6 的实际容量。

GCC 链接脚本必须以实物容量为准：

```text
FLASH: ORIGIN = 0x08000000, LENGTH = 256K
RAM:   ORIGIN = 0x20000000, LENGTH = 48K
```

## 为什么不在 Ubuntu 上重建 AC5

原工程依赖 Windows 版 µVision 和已进入旧版维护状态的专有 AC5 工具链。用户明确不安装 Windows/Keil；引入 Wine 或来源不明的编译器包也不能提高原厂固件真实性，因为现有 AXF、HEX、构建日志以及实机 Flash 已经形成闭环证据。

因此本分支不声称执行了 Keil 重建。它只固化可复核的原始环境和产物数据，随后直接建立 Linux/GCC 构建。Keil 官方资料：

- <https://developer.arm.com/Tools%20and%20Software/Keil%20MDK>
- <https://www.keil.com/support/man/docs/uv4/uv4_commandline.asp>

## GCC 移植的第一阶段验收条件

1. 使用 Linux 上的 `arm-none-eabi-gcc` 从干净目录完成构建。
2. 源文件集合与 Keil 工程一致；原厂快照保持无修改。
3. 使用 Cortex-M3、软浮点、`STM32F10X_HD` 和 `USE_STDPERIPH_DRIVER`。
4. 链接结果不超过 256 KiB Flash 和 48 KiB SRAM。
5. 生成 ELF、HEX、BIN、MAP，并记录精确构建命令和 `size` 结果。
6. 检查向量表、复位入口和关键中断符号。
7. 第一阶段只证明“可构建和静态结构合理”；任何烧录与电机测试均需另行明确授权。

GCC 和 AC5 的代码生成、C 库、启动代码及链接布局不同，因此不把二进制逐字节一致作为验收条件。行为等价将在后续通过静态检查、台架观测和可恢复的硬件测试逐步验证。
