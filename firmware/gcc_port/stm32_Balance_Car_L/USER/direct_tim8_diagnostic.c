#include "AllHeader.h"

#define DIAGNOSTIC_PWM       1400U
#define DIAGNOSTIC_PULSE_MS  1000U
#define MOTOR_PINS           (GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9)

static void Motor_Stop(void)
{
    TIM8->CCR1 = 0;
    TIM8->CCR2 = 0;
    TIM8->CCR3 = 0;
    TIM8->CCR4 = 0;
}

static void Motor_Set_Channel(volatile uint16_t *ccr)
{
    Motor_Stop();
    *ccr = DIAGNOSTIC_PWM;
}

static void Direct_TIM8_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN | RCC_APB2ENR_TIM8EN;

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = MOTOR_PINS;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &gpio);

    RCC->APB2RSTR |= RCC_APB2RSTR_TIM8RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM8RST;

    TIM8->PSC = 0;
    TIM8->ARR = 2879;
    TIM8->CCR1 = 0;
    TIM8->CCR2 = 0;
    TIM8->CCR3 = 0;
    TIM8->CCR4 = 0;
    TIM8->CCMR1 = TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1PE |
                  TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2PE;
    TIM8->CCMR2 = TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3PE |
                  TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4PE;
    TIM8->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E | TIM_CCER_CC4E;
    TIM8->BDTR = TIM_BDTR_MOE;
    TIM8->CR1 = TIM_CR1_ARPE;
    TIM8->EGR = TIM_EGR_UG;
    TIM8->CR1 |= TIM_CR1_CEN;
}

static uint8_t TIM8_Counter_Is_Running(void)
{
    uint16_t before = TIM8->CNT;

    delay_us(10);
    return TIM8->CNT != before;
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

static void Run_Pulse(const char *label, volatile uint16_t *ccr)
{
    OLED_Draw_Line((char *)label, 2, true, true);
    Wait_For_Key_Release();
    Motor_Set_Channel(ccr);
    delay_ms(DIAGNOSTIC_PULSE_MS);
    Motor_Stop();
    delay_ms(300);
}

int main(void)
{
    delay_init();
    Key1_GPIO_Init();
    Direct_TIM8_Init();

    OLED_I2C_Init();
    OLED_Draw_Line("DIRECT TIM8 DIAG", 1, true, true);

    if (!TIM8_Counter_Is_Running())
    {
        Motor_Stop();
        OLED_Draw_Line("ERROR: TIM8 STOP", 2, true, true);
        while (1)
        {
            Motor_Stop();
        }
    }

    Run_Pulse("K1: LEFT FORWARD",  &TIM8->CCR2);
    Run_Pulse("K1: LEFT REVERSE",  &TIM8->CCR1);
    Run_Pulse("K1: RIGHT FORWARD", &TIM8->CCR3);
    Run_Pulse("K1: RIGHT REVERSE", &TIM8->CCR4);

    Motor_Stop();
    OLED_Draw_Line("DIAG COMPLETE", 2, true, true);

    while (1)
    {
        Motor_Stop();
    }
}
