#include "AllHeader.h"

#define MOTOR_PINS          (GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9)
#define SOFTWARE_PWM_CYCLES 1000
#define SOFTWARE_PWM_US     500

static void Motor_Stop(void)
{
    GPIO_ResetBits(GPIOC, MOTOR_PINS);
}

static void Motor_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = MOTOR_PINS;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &gpio);
    Motor_Stop();
}

static void Wait_For_Key_Release(void)
{
    while (!Key1_State(1))
    {
        Motor_Stop();
    }

    while (Key1_State(0))
    {
        Motor_Stop();
    }

    delay_ms(50);
}

static void Run_Software_PWM(const char *label, uint16_t active_pin)
{
    uint16_t cycle;

    OLED_Draw_Line((char *)label, 2, true, true);
    Wait_For_Key_Release();

    for (cycle = 0; cycle < SOFTWARE_PWM_CYCLES; cycle++)
    {
        GPIO_SetBits(GPIOC, active_pin);
        delay_us(SOFTWARE_PWM_US);
        GPIO_ResetBits(GPIOC, active_pin);
        delay_us(SOFTWARE_PWM_US);
    }

    Motor_Stop();
    delay_ms(300);
}

int main(void)
{
    delay_init();
    Key1_GPIO_Init();
    Motor_GPIO_Init();

    OLED_I2C_Init();
    OLED_Draw_Line("GPIO PWM DIAG", 1, true, true);

    Run_Software_PWM("K1: LEFT FORWARD", GPIO_Pin_7);
    Run_Software_PWM("K1: LEFT REVERSE", GPIO_Pin_6);
    Run_Software_PWM("K1: RIGHT FORWARD", GPIO_Pin_8);
    Run_Software_PWM("K1: RIGHT REVERSE", GPIO_Pin_9);

    Motor_Stop();
    OLED_Draw_Line("DIAG COMPLETE", 2, true, true);

    while (1)
    {
        Motor_Stop();
    }
}
