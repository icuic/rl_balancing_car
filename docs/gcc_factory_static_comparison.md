# GCC 移植与原厂固件静态对照

## 范围和结论

本次对照使用原厂 AC5 AXF 与 Ubuntu/GCC 生成的 ELF，检查启动、内存、控制中断和定时服务路径。结论是：GCC 映像的静态结构与原厂控制流程一致，尚未发现阻止进入台架烧录验证的结构性差异。

这不是硬件行为等价证明。编译器、C 库、代码布局和浮点辅助函数不同，最终仍需在车轮悬空且可恢复原厂固件的条件下验证。

## 对照输入

- 原厂 AXF：本地原始供应商解包目录中的 `stm32_Balance_Car_L.axf`
- 原厂 HEX SHA-256：`3f7e3942ed58df3fcb7d2c57e0a5df8be0dd5c72d83a93c1abb8c05d32cd02f1`
- GCC ELF：`firmware/gcc_port/stm32_Balance_Car_L/build/stm32_Balance_Car_L.elf`
- GCC HEX SHA-256：`85e9bd81ddebc72ed1e89a93222b13a33c70319af171b8eae3d78923d75eb182`
- GCC BIN SHA-256：`6c11ade2d8416b19d5608d426f520116b557bee097b83cec6eee40f1a0fa5ff5`

构建产物位于 Git 忽略的 `build/`；哈希用于标识本次审查对象，不将生成物提交进仓库。

## 启动和内存

| 项目 | 原厂 AC5 | GCC | 结论 |
|---|---:|---:|---|
| 向量表地址 | `0x08000000` | `0x08000000` | 一致 |
| 初始栈指针 | `0x20003160` | `0x2000C000` | 均在有效 SRAM；GCC 使用 SRAM 顶端 |
| Reset 向量 | `0x08000149` | `0x0800AC59` | 均为 Thumb 入口 |
| Flash 装载量 | 65,680 B | 68,548 B | 均远小于 256 KiB |
| 静态 RAM | 12,640 B | 13,424 B | 均远小于 48 KiB |

两份复位代码都先调用 `SystemInit`，再进入各自 C 运行库初始化和 `main`。GCC 启动文件显式复制 `.data`、清零 `.bss` 并调用 `__libc_init_array`。

两份映像都使用原工程的 `system_stm32f10x.c`，目标为外部高速时钟经 PLL 得到 72 MHz，APB1 为二分频。GCC 将 AC5 中单独的 `SetSysClock` 调用内联进了 `SystemInit`，属于代码生成差异。

## 200 Hz 控制中断

原厂与 GCC 的 `EXTI15_10_IRQHandler` 反汇编调用集合完全一致，共 29 个被调用函数。核心链路均包含：

```text
Get_Angle
  -> Read_Encoder（左右轮）
  -> Get_Velocity_Form_Encoder
  -> Balance_PD
  -> Velocity_PI
  -> 按模式选择转向 PD
  -> PWM_Ignore
  -> PWM_Limit
  -> Pick_Up / Put_Down
  -> Turn_Off
  -> Set_Pwm
```

模式相关的 PS2、红外、CCD、电磁、K210 和激光雷达调用也全部存在。反汇编中的基本块排列顺序不同，这是优化器布局差异；C 源控制流未改变。

MPU6050 的 PA12 数据就绪信号触发该中断，源码和 `dt=0.005` 均对应 5 ms，即 200 Hz 控制周期。

## TIM6 服务中断

两份 `TIM6_IRQHandler` 的业务调用集合一致：

- 清除 TIM6 更新中断；
- 超声测距服务；
- 超声跟随服务；
- 电池采样和低压处理；
- LED/蜂鸣器服务。

唯一的调用名差异是 AC5 的 `__aeabi_fadd` 与 GCC 的 `__addsf3`，两者都是编译器运行库的单精度浮点加法实现。除中断处理函数自身外，两边调用集合均为 9 项。

TIM6 配置为 72 MHz / 7200 / 100 = 100 Hz，即 10 ms；它不是姿态控制周期来源。

## `main` 和运行库差异

`main` 的业务调用集合一致。格式化输出在 AC5 中链接为 `__0sprintf`，在 nano-newlib 中链接为 `siprintf`，属于 C 库实现差异。

GCC 构建现为 0 个警告。清理内容包括：

- 补齐原厂缺失的电机初始化函数声明；
- 仅对 AC5 启用 Keil 专用的 no-semihosting pragma；
- 修正格式字符串类型；
- 将 OLED 显示缓冲区从 20 字节增至 24 字节，覆盖编译器证明的最坏输出长度；
- 删除最终值从未被读取、且本来就被优化掉的 Kalman 局部静态变量；
- 标注原厂明确依赖的 switch fall-through；
- 修正无符号比较类型和一个会续接下一行的注释末尾反斜杠。

修复前后 `size` 结果完全相同：`text=67772`、`data=776`、`bss=12648`。

## 尚未验证

- GCC 映像尚未烧录。
- 尚未测量 GPIO、PWM、编码器和串口的实机表现。
- 尚未用逻辑分析仪或示波器验证 5 ms 中断抖动。
- 尚未确认 nano-newlib 格式化输出与原厂串口协议的所有边界值完全一致。

因此下一步应是制定并审查可恢复的悬空台架测试步骤；真正执行擦除或写入仍需用户明确授权。
