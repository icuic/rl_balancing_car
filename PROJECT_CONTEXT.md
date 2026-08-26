# RL Balancing Car — Project Context

## Goal

Use the purchased Yahboom STM32 Self-Balancing Car V2.0 as a known-good physical platform, understand its factory controller, build a reproducible Linux development workflow, and eventually deploy a reinforcement-learning balance controller to the real car.

The project is not a custom mechanical build. Do not redesign the chassis, replace the motors, or switch to ESP32 unless a later experiment explicitly requires it.

## Current hardware and baseline

- Platform: Yahboom STM32 Self-Balancing Car V2.0 kit.
- Main controller: the STM32 board supplied with the kit; exact MCU part number must be confirmed from the schematic/project.
- IMU: MPU6050.
- Actuation: two supplied 520 encoder motors and the supplied motor driver.
- Power: supplied 12.6 V battery pack and charger.
- Optional accessories: OLED, Bluetooth 5.0, ultrasonic module. These are not required for the first balance-control phase.
- Factory firmware has been powered on and the car can balance successfully.

The factory firmware is the reference baseline:

> Same physical car + Yahboom factory firmware = stable balancing.

Preserve a byte-for-byte restorable copy of the factory project/firmware before changing control code.

## User background

- Many years of STM32 and embedded-development experience.
- New to PID at the start of this project.
- Prefers learning one focused section at a time, with concepts connected to the real source code.
- Already understands the required PID/IMU foundations listed below.

## Concepts already covered

- Closed-loop feedback, target, measurement, error, and control output.
- P, PI, and PD behavior; steady-state error and integral action.
- Derivative action as damping and the effect of excessive derivative gain.
- Why gyro angular velocity can directly supply the balance-loop derivative term when the target angle is constant.
- Positional and incremental PID.
- Sampling-period dependence when `dt` is absorbed into discrete `Ki`/`Kd` parameters.
- Cascade-control intuition: fast inner attitude loop and slower outer motion loop.
- Upright PD, speed PI, steering PD, and left/right PWM composition.
- Accelerometer versus gyroscope.
- DMP and quaternion roles at a conceptual level.
- Kalman filtering at the prediction/correction concept level.
- Complementary filtering: gyro for short-term dynamics, accelerometer for long-term correction.

## Current phase

Do not tune PID and do not begin RL yet. First understand and reproduce the factory control path.

The immediate work is:

1. Locate the factory project that produced the known-good balancing firmware.
2. Preserve an untouched baseline copy.
3. Identify the MCU, build system, startup files, linker configuration, compiler flags, and programmed target.
4. Find the control timer/interrupt and determine the actual control period.
5. Trace one complete control cycle:

   ```text
   timer/control entry
       -> MPU6050 acquisition
       -> angle and angular-rate estimation
       -> encoder acquisition
       -> upright PD
       -> speed PI
       -> steering control
       -> left/right PWM composition and limiting
       -> motor output
   ```

6. Identify the actual variables for angle, angular rate, wheel speed, controller terms, and final motor outputs.
7. Identify fall-angle protection, motor disable behavior, saturation, filtering, and integral limiting.
8. Reproduce the factory build on Ubuntu with an ARM GCC based toolchain before modifying controller behavior.

## Long-term roadmap

1. Factory firmware backup and control-flow analysis.
2. Reproducible Linux build, flash, debug, and serial-log workflow.
3. Instrument and record IMU, encoders, controller components, PWM, battery, and timing.
4. Reimplement/validate the classical controller while retaining recovery to the baseline.
5. Model the plant and create a Gymnasium + MuJoCo or PyBullet environment.
6. Establish PID/LQR evaluation metrics.
7. Train an RL policy, starting with a conservative replacement boundary.
8. Add simulation randomization and validate Sim2Real behavior.
9. Export and deploy a small policy on the STM32 if resources permit; otherwise evaluate a later controller upgrade explicitly.

## Machines and source of truth

- Primary development host: home Ubuntu desktop.
- Primary project path: `/home/ubuntu/data/projects/rl_balancing_car`.
- Raw Yahboom package: keep locally and outside normal Git tracking.
- Source-control remote: GitHub.
- Windows laptop: Codex desktop client only; it should access the Ubuntu project through a configured remote host.
- GPU detected on Ubuntu: NVIDIA GeForce GTX 1050 Ti, 4 GB.

## Safety constraints

- Keep wheels off the ground or mechanically restrain the car during first tests of changed motor code.
- Do not flash unreviewed motor-control changes while the car is standing freely.
- Preserve the original firmware/project before conversions.
- Never commit passwords, private SSH keys, GitHub tokens, Wi-Fi credentials, or device secrets.
- Treat battery charging, motor stall, reversed feedback signs, and uncontrolled full-scale PWM as physical hazards.

