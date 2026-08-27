# Yahboom 固件 Linux/GCC 移植

## 当前状态

`stm32_Balance_Car_L/` 是原厂标准外设库工程的第一阶段 GCC 移植。它已经能在 Ubuntu 上从干净构建目录生成 ELF、HEX、BIN 和 MAP，但尚未烧录或进行硬件行为验证。

保留基线 `firmware/yahboom_original/stm32_Balance_Car_L/` 没有被修改。

## 构建

当前验证工具链：

```text
GNU Arm Embedded Toolchain 9-2020-q2-update
arm-none-eabi-gcc 9.3.1
```

精确验证命令：

```bash
cd firmware/gcc_port/stm32_Balance_Car_L
make clean
make -j4
```

若工具链不在默认位置，可覆盖前缀：

```bash
make TOOLCHAIN=/path/to/bin/arm-none-eabi-
```

独立的电机通道诊断映像使用：

```bash
make motor-diagnostic -j4
```

它不包含姿态控制环，具体安全约束和按键顺序见 `docs/motor_diagnostic_firmware.md`。

生成物位于被 Git 忽略的 `build/`。`make` 还会检查向量表起始地址、复位入口、MPU6050 数据就绪中断和 TIM6 中断符号。

## 已验证结果

2026-08-27 从干净目录构建成功：

```text
   text    data     bss     dec     hex
  67804     776   12648   81228   13d4c
```

- Flash 装载量：68,580 字节（`text + data`），占 256 KiB 的约 26.2%。
- 静态 RAM：13,424 字节（`data + bss`），占 48 KiB 的约 27.3%。
- `.isr_vector` 位于 `0x08000000`。
- `Reset_Handler`、`EXTI15_10_IRQHandler`、`TIM6_IRQHandler` 均存在。
- 构建为 0 个警告。原先 15 个警告已在独立兼容修正提交中处理，修复前后映像尺寸不变。

这些数字不能直接与 AC5 的分项数字等同，因为两个工具链的运行库、优化器和节布局不同。

## 第一阶段的最小兼容改动

相对于复制进来的原厂源码，仅作了构建所需的兼容处理：

1. 增加 Makefile、GNU 启动文件和 STM32F103RCTx 链接脚本。
2. 链接内存严格使用 256 KiB Flash、48 KiB SRAM。
3. 增加 `ALLHeader.h`、`MPU6050.h` 和 `ioi2c.h` 大小写别名，兼容原工程依赖的 Windows 不区分文件名大小写行为。
4. 给旧 CMSIS 的 GCC `strex` 内联汇编输出约束增加 early-clobber，避免新版 GNU 汇编器把输出与输入分配到同一寄存器。
5. 显式初始化 TIM8 的时基和输出比较结构，避免高级定时器字段取未初始化的栈值。

没有修改 PID 参数、控制周期、符号约定、电机方向、限幅、保护逻辑或外设初始化行为。

## 下一步边界

本提交只建立“可重复编译”的基线。烧录前仍需：

1. 阅读 `docs/gcc_factory_static_comparison.md` 中的静态对照结果。
2. 阅读 `docs/gcc_bench_test_log_2026-08-27.md` 中的首次失败结果和原厂恢复记录。
3. 建立不进入姿态闭环的低占空比逐通道电机诊断固件。
4. 获得用户对下一次“烧录”这一具体步骤的明确授权；测试必须保持车轮悬空。
