FIRMWARE_MODE ?= normal
TELEMETRY_TRANSPORT ?= usart1

ifeq ($(FIRMWARE_MODE),motor-diagnostic)
PROJECT := motor_diagnostic
BUILD_DIR ?= build/motor_diagnostic
else ifeq ($(FIRMWARE_MODE),software-pwm-diagnostic)
PROJECT := software_pwm_diagnostic
BUILD_DIR ?= build/software_pwm_diagnostic
else ifeq ($(FIRMWARE_MODE),direct-tim8-diagnostic)
PROJECT := direct_tim8_diagnostic
BUILD_DIR ?= build/direct_tim8_diagnostic
else
PROJECT := stm32_Balance_Car_L
ifeq ($(TELEMETRY_TRANSPORT),uart5)
BUILD_DIR ?= build/telemetry_uart5
else ifeq ($(TELEMETRY_TRANSPORT),usart1)
BUILD_DIR ?= build
else
$(error unsupported TELEMETRY_TRANSPORT '$(TELEMETRY_TRANSPORT)')
endif
endif

TOOLCHAIN ?= /opt/gcc-arm-none-eabi-9-2020-q2-update/bin/arm-none-eabi-

CC      := $(TOOLCHAIN)gcc
OBJCOPY := $(TOOLCHAIN)objcopy
SIZE    := $(TOOLCHAIN)size
NM      := $(TOOLCHAIN)nm

CPUFLAGS := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
DEFINES  := -DSTM32F10X_HD -DUSE_STDPERIPH_DRIVER
ifeq ($(TELEMETRY_TRANSPORT),uart5)
DEFINES += -DTELEMETRY_USE_UART5
endif
INCLUDES := $(addprefix -I,$(sort $(dir $(shell find APP BSP CMSIS FWLib USER -name '*.h'))))

C_SOURCES := \
  USER/main.c USER/stm32f10x_it.c USER/telemetry.c \
  CMSIS/system_stm32f10x.c CMSIS/core_cm3.c \
  FWLib/src/misc.c FWLib/src/stm32f10x_adc.c FWLib/src/stm32f10x_crc.c \
  FWLib/src/stm32f10x_dac.c FWLib/src/stm32f10x_dma.c FWLib/src/stm32f10x_exti.c \
  FWLib/src/stm32f10x_flash.c FWLib/src/stm32f10x_gpio.c FWLib/src/stm32f10x_i2c.c \
  FWLib/src/stm32f10x_pwr.c FWLib/src/stm32f10x_rcc.c FWLib/src/stm32f10x_sdio.c \
  FWLib/src/stm32f10x_spi.c FWLib/src/stm32f10x_tim.c FWLib/src/stm32f10x_usart.c \
  BSP/bsp.c BSP/Delay/delay.c BSP/Enconder/encoder.c BSP/IIC_Software/IOI2C.c \
  BSP/Motor/motor.c BSP/MPU6050/mpu6050.c BSP/Usart1/usart.c \
  BSP/INT_Sever/intsever.c BSP/Battery/bsp_battery.c BSP/OLED/bsp_oled_i2c.c \
  BSP/OLED/bsp_oled.c BSP/OLED/oled_fonts.c BSP/Beep/bsp_beep.c BSP/LED/bsp_LED.c \
  BSP/Timer/bsp_timer.c BSP/Key/bsp_key.c BSP/Ultrasonic/bsp_ultrasonic.c \
  BSP/IRtracking/bsp_irtracking.c BSP/ElE_Track/bsp_ele_track.c BSP/CCD/bsp_ccd.c \
  BSP/Bluetooth/bsp_bluetooth.c BSP/Usart1/bsp_usart2.c BSP/Lidar/bsp_lidar.c \
  BSP/PS2/bsp_ps2.c APP/app_control.c APP/app_motor.c APP/PID/pid_control.c \
  BSP/Bluetooth/app_bluetooth.c BSP/PS2/app_ps2.c APP/mode/app_mode.c \
  APP/OLED_Show/oled_show.c APP/app_tracking.c APP/app_ccd_tracking.c \
  APP/app_ele_tracking.c BSP/MPU6050/DMP/inv_mpu.c \
  BSP/MPU6050/DMP/inv_mpu_dmp_motion_driver.c APP/filter/filter.c APP/KF/KF.c \
  APP/K210/app_k210.c APP/K210/app_k210_ai.c APP/K210/app_line.c APP/K210/app_follow.c \
  APP/Lidar/app_lidar.c APP/Lidar/app_lidar_car.c

ifeq ($(FIRMWARE_MODE),motor-diagnostic)
C_SOURCES := \
  USER/motor_diagnostic.c CMSIS/system_stm32f10x.c CMSIS/core_cm3.c \
  FWLib/src/misc.c FWLib/src/stm32f10x_gpio.c FWLib/src/stm32f10x_rcc.c \
  FWLib/src/stm32f10x_tim.c BSP/Delay/delay.c BSP/Motor/motor.c \
  BSP/Key/bsp_key.c BSP/OLED/bsp_oled_i2c.c BSP/OLED/bsp_oled.c \
  BSP/OLED/oled_fonts.c
else ifeq ($(FIRMWARE_MODE),software-pwm-diagnostic)
C_SOURCES := \
  USER/software_pwm_diagnostic.c CMSIS/system_stm32f10x.c CMSIS/core_cm3.c \
  FWLib/src/misc.c FWLib/src/stm32f10x_gpio.c FWLib/src/stm32f10x_rcc.c \
  BSP/Delay/delay.c BSP/Key/bsp_key.c BSP/OLED/bsp_oled_i2c.c \
  BSP/OLED/bsp_oled.c BSP/OLED/oled_fonts.c
else ifeq ($(FIRMWARE_MODE),direct-tim8-diagnostic)
C_SOURCES := \
  USER/direct_tim8_diagnostic.c CMSIS/system_stm32f10x.c CMSIS/core_cm3.c \
  FWLib/src/misc.c FWLib/src/stm32f10x_gpio.c FWLib/src/stm32f10x_rcc.c \
  BSP/Delay/delay.c BSP/Key/bsp_key.c BSP/OLED/bsp_oled_i2c.c \
  BSP/OLED/bsp_oled.c BSP/OLED/oled_fonts.c
endif

ASM_SOURCES := startup/startup_stm32f103rctx.s
OBJECTS := $(addprefix $(BUILD_DIR)/,$(C_SOURCES:.c=.o) $(ASM_SOURCES:.s=.o))
DEPS := $(OBJECTS:.o=.d)

CFLAGS := $(CPUFLAGS) $(DEFINES) $(INCLUDES) -std=gnu11 -O1 -g3 \
  -ffunction-sections -fdata-sections -fno-common -Wall -Wextra \
  -Wno-unused-parameter -MMD -MP
ASFLAGS := $(CPUFLAGS) -x assembler-with-cpp -MMD -MP
LDFLAGS := $(CPUFLAGS) -Tlinker/STM32F103RCTX_FLASH.ld \
  -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map,--cref,--gc-sections \
  --specs=nano.specs --specs=nosys.specs -Wl,--start-group -lc -lm -Wl,--end-group

.PHONY: all clean bluetooth-telemetry motor-diagnostic software-pwm-diagnostic direct-tim8-diagnostic size verify

all: $(BUILD_DIR)/$(PROJECT).elf $(BUILD_DIR)/$(PROJECT).hex $(BUILD_DIR)/$(PROJECT).bin size verify

bluetooth-telemetry:
	$(MAKE) TELEMETRY_TRANSPORT=uart5 all

motor-diagnostic:
	$(MAKE) FIRMWARE_MODE=motor-diagnostic all

software-pwm-diagnostic:
	$(MAKE) FIRMWARE_MODE=software-pwm-diagnostic all

direct-tim8-diagnostic:
	$(MAKE) FIRMWARE_MODE=direct-tim8-diagnostic all

$(BUILD_DIR)/$(PROJECT).elf: $(OBJECTS) linker/STM32F103RCTX_FLASH.ld
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

ifeq ($(FIRMWARE_MODE),normal)
$(BUILD_DIR)/APP/app_control.o: APP/app_control.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DEXTI15_10_IRQHandler=Telemetry_Original_EXTI15_10_IRQHandler -c $< -o $@

ifeq ($(TELEMETRY_TRANSPORT),uart5)
$(BUILD_DIR)/BSP/Bluetooth/bsp_bluetooth.o: BSP/Bluetooth/bsp_bluetooth.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DUART5_IRQHandler=Telemetry_Original_UART5_IRQHandler -c $< -o $@
else
$(BUILD_DIR)/BSP/Usart1/usart.o: BSP/Usart1/usart.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DUSART1_IRQHandler=Telemetry_Original_USART1_IRQHandler -c $< -o $@
endif
endif

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O binary $< $@

size: $(BUILD_DIR)/$(PROJECT).elf
	$(SIZE) $<

verify: $(BUILD_DIR)/$(PROJECT).elf
	@$(NM) $< | grep -Eq '^08000000[[:space:]].*[[:space:]]g_pfnVectors$$'
	@$(NM) $< | grep -Eq '[[:space:]][TWtw][[:space:]]Reset_Handler$$'
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]main$$'
ifeq ($(FIRMWARE_MODE),motor-diagnostic)
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]BalanceCar_PWM_Init$$'
	@! $(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]EXTI15_10_IRQHandler$$'
	@echo 'diagnostic vector, entry point, and control-loop isolation: OK'
else ifeq ($(FIRMWARE_MODE),software-pwm-diagnostic)
	@! $(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]BalanceCar_PWM_Init$$'
	@! $(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]EXTI15_10_IRQHandler$$'
	@echo 'software PWM diagnostic vector, entry point, and TIM8/control-loop isolation: OK'
else ifeq ($(FIRMWARE_MODE),direct-tim8-diagnostic)
	@! $(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]BalanceCar_PWM_Init$$'
	@! $(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]EXTI15_10_IRQHandler$$'
	@echo 'direct TIM8 diagnostic vector, entry point, and library/control-loop isolation: OK'
else
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]EXTI15_10_IRQHandler$$'
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]TIM6_IRQHandler$$'
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]Telemetry_Original_EXTI15_10_IRQHandler$$'
ifeq ($(TELEMETRY_TRANSPORT),uart5)
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]UART5_IRQHandler$$'
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]Telemetry_Original_UART5_IRQHandler$$'
else
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]USART1_IRQHandler$$'
	@$(NM) $< | grep -Eq '[[:space:]][Tt][[:space:]]Telemetry_Original_USART1_IRQHandler$$'
endif
	@echo 'vector and required interrupt symbols: OK'
endif

clean:
	$(RM) -r $(BUILD_DIR)

-include $(DEPS)
