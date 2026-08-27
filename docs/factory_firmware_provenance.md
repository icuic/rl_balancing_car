# Factory Firmware Provenance

## Status

The vendor archive containing the factory large-program firmware family has
been located and inspected. The user identified the `stm32_Balance_Car_L.hex`
image (the `_L`/Large image) as the factory firmware used on the known-good
physical car. It belongs to the Standard Peripheral Library Keil project. This
identification has not yet been independently verified by a chip readback.

This document records measured facts separately from remaining hypotheses. No
firmware has been flashed and no motor test has been performed during this
investigation.

## Source archive

- Vendor package path (kept outside Git):
  `STM32平衡车_V2/10.附件/源码汇总/0.Large program.zip`
- File size: 94,217,233 bytes
- SHA-256:
  `ade2de5ad03ae8e3492f40e113eca624ffdb565e20bb2b741f485be024c84cee`
- Actual format: RAR 5, despite the `.zip` filename suffix
- Archive properties: one volume, not encrypted, 1,555 files and 514 folders
- Integrity result: `Everything is Ok` with p7zip 16.02
- Expanded size: approximately 309 MiB

The archive was expanded for investigation under `raw/vendor_extract/`, which
is ignored by Git. The original archive was not modified.

Exact extraction command:

```sh
7z x -y -oraw/vendor_extract \
  'STM32平衡车_V2/10.附件/源码汇总/0.Large program.zip'
```

The warning that the file cannot be opened as ZIP is expected: 7-Zip first
tries the misleading suffix and then correctly opens the archive as RAR 5.

## Target hardware

The target MCU is **STM32F103RCT6**. Evidence includes:

- HAL CubeMX configuration: `Mcu.CPN=STM32F103RCT6`
- HAL projects: target `STM32F103RCTx`, define `STM32F103xE`
- Standard Peripheral Library Keil project: device `STM32F103RC`
- Standard project target name: `stm32RCT6_Balance_Car`
- Startup files correspond to the high-density STM32F103 target
- System clock is configured for 72 MHz in the HAL `.ioc` files

## Projects and prebuilt images

The archive contains three implementations of the same large-program product
family:

1. Standard Peripheral Library with Keil (**user-confirmed factory baseline**)
   - Project: `1.standard libraries(keil)/stm32_Balance_Car_L/USER/stm32_Balance_Car.uvprojx`
   - Image: `1.standard libraries(keil)/stm32_Balance_Car_L/OBJ/stm32_Balance_Car_L.hex`
   - Image SHA-256: `3f7e3942ed58df3fcb7d2c57e0a5df8be0dd5c72d83a93c1abb8c05d32cd02f1`
   - Recorded Keil result: 0 errors, 4 warnings
   - Recorded size: Code=51,180; RO-data=14,308; RW-data=920; ZI-data=11,720 bytes

2. STM32 HAL with Keil
   - Project: `2.HAL(keil)/Balance_Car_KEil_HAL/MDK-ARM/Balance_Car_KEil_HAL.uvprojx`
   - Image: `2.HAL(keil)/Balance_Car_KEil_HAL/MDK-ARM/Balance_Car_KEil_HAL/Balance_Car_KEil_HAL.hex`
   - Image SHA-256: `fa0faf8d0e0688f243c36a0c85e82748e7ed75e6a28e581c59ad2cdb7c86452e`

3. STM32 HAL with STM32CubeIDE/GCC
   - Project: `3.HAL(stm32ide)/stm32_Balance_Car_HAL`
   - Linker script: `STM32F103RCTX_FLASH.ld`
   - Image: `3.HAL(stm32ide)/stm32_Balance_Car_HAL/Debug/stm32_Balance_Car_HAL.hex`
   - Image SHA-256: `bd4525b34d0a2bcfb3717327e8e86fe247e19ff364ab8cb339ed8641081a546e`

The three image hashes differ. The user confirmed that the first image,
`stm32_Balance_Car_L.hex`, is the factory image used on the car. Therefore the
corresponding Standard Peripheral Library Keil tree is the source candidate to
preserve as the untouched baseline. A non-destructive flash readback (if
readout protection permits) can later provide independent binary verification,
but it is not required before preserving the vendor snapshot.

## Factory control path (standard-library variant)

The Standard Peripheral Library variant provides the following complete
control path:

```text
MPU6050 PA12 data-ready falling edge
  -> EXTI15_10_IRQHandler
  -> Get_Angle(GET_Angle_Way)
  -> Read_Encoder(left/right)
  -> Get_Velocity_Form_Encoder
  -> Balance_PD
  -> Velocity_PI
  -> steering PD selected by operating mode
  -> left/right additive PWM composition
  -> PWM_Ignore (dead-zone compensation)
  -> PWM_Limit
  -> pickup/put-down and fall/battery/stop checks
  -> Set_Pwm
```

This is additive controller composition at the output:

```text
left  = balance + velocity + turn
right = balance + velocity - turn
```

It should not yet be described as a strict nested cascade without further
analysis.

## Control period

The control interrupt is driven by the MPU6050 data-ready signal, not TIM6.
The code sets both the MPU sample rate and DMP FIFO rate to
`DEFAULT_MPU_HZ = 200`. Therefore the configured control rate is 200 Hz and
the configured period is **5 ms**.

This is a source-derived configured value, not yet a physical measurement.
Later hardware validation should measure PA12 or toggle a spare diagnostic GPIO
at control entry while the wheels are raised or the car is mechanically
restrained.

TIM6 is separately configured for 10 ms and services delay accounting, LED,
battery, ultrasonic, and other mode tasks. It is not the main balance-loop
timer.

## Initial control and safety facts

- Default angle estimator selection is Kalman (`GET_Angle_Way = 2`).
- Angle convention: forward tilt positive, backward tilt negative.
- Left encoder is read directly; right encoder is negated so forward motion is
  positive for both wheels.
- Positive final PWM commands forward motion.
- Balance, velocity, and turn outputs are composed additively.
- Motor dead-zone compensation is 1,300 PWM counts.
- Final command limiting is -2,600 to +2,600 counts.
- PWM is configured for approximately 25 kHz with period 2,880.
- Speed feedback is low-pass filtered with coefficients 0.84 and 0.16.
- Speed integral is limited to -8,000 to +8,000.
- Speed integral is cleared when the motor shutdown condition is active.
- Normal-mode fall thresholds are below -40 degrees or above +40 degrees.
- Some tracking modes reduce the positive fall threshold to +16 degrees; the
  negative check remains -40 degrees in the inspected implementation.
- Motor output is disabled below 9.6 V or when `Stop_Flag` is set.
- Normal mode includes pickup and put-down detection that changes `Stop_Flag`.

These constants must be preserved and understood before changing gains or
controller behavior.

## Remaining provenance work

1. Preserve the Standard Peripheral Library Keil tree corresponding to
   `stm32_Balance_Car_L.hex` under `firmware/yahboom_original/`.
2. Import that tree untouched on a separate vendor-import branch and commit.
3. If separately authorized, perform a non-destructive flash readback before
   any future flashing and compare it with the baseline HEX image.
4. Reproduce the original build before beginning the Linux/GCC port.
