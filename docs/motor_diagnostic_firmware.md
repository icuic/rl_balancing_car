# TIM8 电机通道诊断固件

## 目的

该固件用于定位首次 GCC 台架测试中“右轮转动、左轮静止”的通道不对称问题。它不运行 MPU6050、编码器、PID、控制中断或模式服务，只验证 TIM8 四个 PWM 输出与左右电机方向。

## 安全设计

- 上电后四个 PWM 通道立即归零；
- 每一步必须人工短按并松开 K1 才会输出；
- 每次只驱动一个车轮的一个方向；
- PWM 为 `1400 / 2880`，约 48.6% 占空比；该值略高于原厂 1300 计数的电机死区补偿；
- 脉冲持续 100 ms，随后四通道强制归零；
- 四步完成后进入永久停止循环；
- 诊断映像不包含强定义的 `EXTI15_10_IRQHandler`，不会进入 200 Hz 姿态控制环。

测试期间两轮必须悬空，手和线缆远离车轮，主电源开关必须可以立即切断。

## 构建

```bash
make -C firmware/gcc_port/stm32_Balance_Car_L clean
make -C firmware/gcc_port/stm32_Balance_Car_L motor-diagnostic -j4
```

验证结果：

```text
text=6880 data=20 bss=2092
diagnostic vector, entry point, and control-loop isolation: OK
0 warnings
```

产物：

```text
firmware/gcc_port/stm32_Balance_Car_L/build/motor_diagnostic/motor_diagnostic.hex
```

- HEX SHA-256：`c34ad4d2d2e3f8605c0ad1e2a517c4088f39139dd831f376d9a02a4fccbbc6e1`
- BIN SHA-256：`4c9deb5175267519e260834371d205be9ca27a723f844390a14fcfbc35a48984`

生成物被 Git 忽略；烧录前必须重新构建并核对哈希。

## OLED 和按键顺序

上电后 OLED 第一行显示 `MOTOR DIAGNOSTIC`。第二行依次提示：

1. `K1: LEFT FORWARD`
2. `K1: LEFT REVERSE`
3. `K1: RIGHT FORWARD`
4. `K1: RIGHT REVERSE`
5. `DIAG COMPLETE`

每次看到提示后，只短按并松开 K1 一次。对应车轮应仅短促转动约 100 ms，另一个车轮必须保持静止。

第一版诊断使用 `600 / 2880`、200 ms，四个方向均无可见动作，确认该占空比不足以克服驱动死区。第二版提高到略高于原厂死区补偿的 1400，同时把脉冲缩短为 100 ms。

## 立即停止条件

- 未按 K1 就有车轮动作；
- 一次按键后持续转动超过约 100 ms；
- 提示左轮时右轮动作，或反之；
- 两个车轮同时动作；
- 板卡复位、异常发热或出现焦味。

发生任一情况时立即切断主电源，并恢复原厂 HEX。

## 授权状态

诊断固件已经构建和静态检查，但尚未烧录。写入前仍需用户对这一次诊断固件烧录明确授权。
