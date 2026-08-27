# Yahboom 出厂固件基线

本目录保存用户确认能在实车上稳定平衡的 Yahboom 出厂固件及其对应源码，作为后续分析、移植和控制实验的只读基线。

## 基线工程

- MCU：STM32F103RCT6
- 工程：标准外设库 + Keil
- 原始工程目录：`0.Large program/1.standard libraries(keil)/stm32_Balance_Car_L`
- 本仓库快照目录：`stm32_Balance_Car_L/`
- Keil 工程入口：`stm32_Balance_Car_L/USER/stm32_Balance_Car.uvprojx`
- 出厂固件：`stm32_Balance_Car_L/OBJ/stm32_Balance_Car_L.hex`
- 固件 SHA-256：`3f7e3942ed58df3fcb7d2c57e0a5df8be0dd5c72d83a93c1abb8c05d32cd02f1`
- 转换为连续 BIN 后的大小：65,680 字节
- 转换后 BIN 的 SHA-256：`83cea3a3a0bbeb7cae5a7520e9201e613cb568805071ba7e1a61a1196b4186f1`

源压缩包、格式、哈希和控制链路证据见 [`../../docs/factory_firmware_provenance.md`](../../docs/factory_firmware_provenance.md)。

## 快照范围

快照原样保留：

- `APP/`：应用和控制逻辑
- `BSP/`：板级驱动
- `CMSIS/`：启动文件和 CMSIS 支持文件
- `FWLib/`：STM32 标准外设库
- `USER/`：用户代码、Keil 工程文件和调试配置
- `OBJ/stm32_Balance_Car_L.hex`：用户确认的出厂固件
- `keilkilll.bat`：厂商工程附带的清理脚本

为保持仓库精简，没有导入以下生成文件或本机状态：

- `OBJ/` 中除出厂 HEX 以外的 `.o`、`.crf`、`.d`、`.axf`、`.map` 和其他构建产物
- `USER/Listings/`
- `*.uvguix.*`
- `*.uvoptx`

导入时对全部 156 个入选文件进行了逐字节比较，没有发现差异。出厂 HEX 的导入前后 SHA-256 也完全一致。

用于检查固件连续映像大小的命令为：

```sh
arm-none-eabi-objcopy -I ihex -O binary \
  firmware/yahboom_original/stm32_Balance_Car_L/OBJ/stm32_Balance_Car_L.hex \
  /tmp/stm32_Balance_Car_L.bin
wc -c /tmp/stm32_Balance_Car_L.bin
```

本次工作只导入厂商快照，没有修改或重新构建固件。厂商随包构建日志记录的结果为 0 个错误、4 个警告，尺寸为 Code=51,180、RO-data=14,308、RW-data=920、ZI-data=11,720 字节。

## 使用约束

不得直接修改 `stm32_Balance_Car_L/` 中的厂商文件。Linux/GCC 移植必须放在 `firmware/gcc_port/`；需要研究或改动控制行为时，应从此基线复制到相应工作目录，并保留可恢复的经典控制器。
