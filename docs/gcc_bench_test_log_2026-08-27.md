# GCC 固件首次悬空测试记录（2026-08-27）

## 测试对象

- 分支：`codex/firmware-gcc-build`
- 首次测试 GCC HEX SHA-256：`85e9bd81ddebc72ed1e89a93222b13a33c70319af171b8eae3d78923d75eb182`
- 写入工具：`stm32flash 0.5`
- 接口：板载 CH341，经 STM32 ROM 串口 Bootloader
- MCU 识别：Bootloader `0x22`，Device ID `0x0414`
- 物理条件：两轮悬空，控制板稳定供电

## 烧录结果

GCC HEX 写入、回读校验和从 `0x08000000` 启动均成功。写入结束地址为 `0x08010BC8`。

## 分级观察

### C1：待机启动——通过

- OLED 显示 `1.Standard Mode`；
- LED 和蜂鸣器无异常；
- 两个车轮完全静止；
- 没有周期性复位或屏幕闪烁。

### C2：模式确认——通过

第一次短按并松开 K1 后，OLED 显示 `put down key start!`，车轮仍保持静止，其他外设无异常。

### C3：启动控制——结果无效，但发现通道不对称

第二次短按 K1 启动控制后：

- 后倾时只有右轮持续向后转，左轮静止；
- 调整为前倾后，仍然只有右轮持续向后转，左轮静止。

测试立即停止，主电源被切断，没有进行落地测试。

随后使用原厂固件重复测试，发现原厂固件在车轮悬空并启动控制后，两个车轮也会不停向前转；只有车轮接触地面、机械系统闭合后，小车才动态调整并保持平衡。因此，“悬空时车轮应随手动前后倾改变方向”这一原验收假设不成立，不能据此判断 GCC 姿态环符号错误。

仍然有效的异常是通道不对称：相同悬空条件下，原厂固件驱动两个车轮，而首次 GCC 固件只驱动右轮、左轮静止。这将诊断范围收窄到 PWM 通道初始化、输出寄存器或左轮通道，而不是先调整 PID。

## 原厂恢复

随后写回已验证的原厂 HEX：

```text
SHA-256: 3f7e3942ed58df3fcb7d2c57e0a5df8be0dd5c72d83a93c1abb8c05d32cd02f1
```

原厂 HEX 写入、回读校验和启动均成功。重新接通主电源后，OLED 显示 `1.Standard Mode`，两个车轮保持静止。实车当前处于原厂固件待机状态。

## 初步诊断

以下是尚待验证的假设，不是已证实根因：

`BalanceCar_PWM_Init()` 在原厂源码中声明了 `TIM_TimeBaseInitTypeDef` 和 `TIM_OCInitTypeDef` 局部变量，但没有先调用标准库的结构初始化函数。其中：

- `TIM_TimeBaseInitTypeDef.TIM_RepetitionCounter` 未赋值，而该字段对高级定时器 TIM8 有效；
- `TIM_OCInitTypeDef` 的互补输出状态、互补极性和主/互补空闲状态字段均未赋值；
- `TIM_OC1Init` 至 `TIM_OC4Init` 在 TIM8 路径会读取这些字段并写入 `CCER` 和 `CR2`。

未初始化的栈内容依赖编译器和运行时布局，可以解释 AC5 原厂映像正常、GCC 映像左右 PWM 通道不一致的现象，但还需要更保守的硬件测试确认。

## 候选修正

GCC 副本已在赋具体参数前增加：

```c
TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
TIM_OCStructInit(&TIM_OCInitStructure);
```

修正后的候选映像：

- GCC HEX SHA-256：`ff3020b497a6554baa759a7280947a72cb3df6b1c36e5a98fbc3b47051d32c30`
- GCC BIN SHA-256：`13356977105f8595bdff1bc76b63e03ebdd7bfb1df9305d508f1c0bfeecc2446`
- `text=67804`、`data=776`、`bss=12648`
- 构建结果：0 个错误、0 个警告；向量和关键中断符号检查通过

该候选映像尚未烧录。

## 下一次硬件测试策略

不直接重复完整平衡控制测试。应先增加一个受限的电机诊断模式，让四个 TIM8 通道按低占空比、短脉冲、逐通道输出，并在每一步要求人工确认左右轮和方向。诊断固件不得进入姿态闭环，且任一步异常都立即恢复原厂固件。
