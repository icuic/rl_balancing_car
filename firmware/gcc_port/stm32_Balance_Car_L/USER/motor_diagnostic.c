#include "AllHeader.h"

#define DIAGNOSTIC_PWM       2000
#define DIAGNOSTIC_PULSE_MS  1000

static void Motor_Stop(void)
{
    L_PWMA = 0;
    L_PWMB = 0;
    R_PWMA = 0;
    R_PWMB = 0;
}

static void Motor_Set(int left_pwm, int right_pwm)
{
    Motor_Stop();

    if (left_pwm > 0)
    {
        L_PWMB = (uint16_t)left_pwm;
    }
    else if (left_pwm < 0)
    {
        L_PWMA = (uint16_t)(-left_pwm);
    }

    if (right_pwm > 0)
    {
        R_PWMA = (uint16_t)right_pwm;
    }
    else if (right_pwm < 0)
    {
        R_PWMB = (uint16_t)(-right_pwm);
    }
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

static void Run_Pulse(const char *label, int left_pwm, int right_pwm)
{
    OLED_Draw_Line((char *)label, 2, true, true);
    Wait_For_Key_Release();

    Motor_Set(left_pwm, right_pwm);
    delay_ms(DIAGNOSTIC_PULSE_MS);
    Motor_Stop();

    delay_ms(300);
}

int main(void)
{
    delay_init();
    Key1_GPIO_Init();
    BalanceCar_Motor_Init();
    BalanceCar_PWM_Init(2880, 0);
    Motor_Stop();

    OLED_I2C_Init();
    OLED_Draw_Line("MOTOR DIAGNOSTIC", 1, true, true);

    Run_Pulse("K1: LEFT FORWARD",  DIAGNOSTIC_PWM, 0);
    Run_Pulse("K1: LEFT REVERSE", -DIAGNOSTIC_PWM, 0);
    Run_Pulse("K1: RIGHT FORWARD", 0, DIAGNOSTIC_PWM);
    Run_Pulse("K1: RIGHT REVERSE", 0, -DIAGNOSTIC_PWM);

    Motor_Stop();
    OLED_Draw_Line("DIAG COMPLETE", 2, true, true);

    while (1)
    {
        Motor_Stop();
    }
}
