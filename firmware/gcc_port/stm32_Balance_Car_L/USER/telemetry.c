#include <string.h>

#include "AllHeader.h"

#define DEMCR_REGISTER             (*(volatile uint32_t *)0xE000EDFCUL)
#define DWT_CONTROL_REGISTER       (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCLE_COUNT_REGISTER   (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR_TRACE_ENABLE         (1UL << 24)
#define DWT_CYCLE_COUNT_ENABLE     (1UL << 0)

#define TELEMETRY_FRAME_SIZE       50U
#define TELEMETRY_FRAME_COUNT      4U

#ifdef TELEMETRY_USE_UART5
#define TELEMETRY_USART            UART5
#define TELEMETRY_IRQn             UART5_IRQn
#define TELEMETRY_IRQHandler       UART5_IRQHandler
#define TELEMETRY_Original_IRQHandler Telemetry_Original_UART5_IRQHandler
#define TELEMETRY_DECIMATION       20U
#else
#define TELEMETRY_USART            USART1
#define TELEMETRY_IRQn             USART1_IRQn
#define TELEMETRY_IRQHandler       USART1_IRQHandler
#define TELEMETRY_Original_IRQHandler Telemetry_Original_USART1_IRQHandler
#define TELEMETRY_DECIMATION       10U
#endif

extern void Telemetry_Original_EXTI15_10_IRQHandler(void);
extern void TELEMETRY_Original_IRQHandler(void);

static uint8_t frames[TELEMETRY_FRAME_COUNT][TELEMETRY_FRAME_SIZE];
static volatile uint8_t write_index;
static volatile uint8_t read_index;
static volatile uint16_t dropped_frames;
static uint8_t transmit_offset;
static uint32_t sequence;
static uint32_t previous_control_start;
static uint8_t decimation_count;
static uint8_t initialized;

static void Put_U16(uint8_t *destination, uint16_t value)
{
    destination[0] = (uint8_t)value;
    destination[1] = (uint8_t)(value >> 8);
}

static void Put_U32(uint8_t *destination, uint32_t value)
{
    destination[0] = (uint8_t)value;
    destination[1] = (uint8_t)(value >> 8);
    destination[2] = (uint8_t)(value >> 16);
    destination[3] = (uint8_t)(value >> 24);
}

static void Put_F32(uint8_t *destination, float value)
{
    uint32_t bits;

    memcpy(&bits, &value, sizeof(bits));
    Put_U32(destination, bits);
}

static uint16_t CRC16_CCITT(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFFU;
    uint8_t bit;

    while (length--)
    {
        crc ^= (uint16_t)(*data++) << 8;
        for (bit = 0; bit < 8U; bit++)
        {
            crc = (crc & 0x8000U) ? (uint16_t)((crc << 1) ^ 0x1021U)
                                  : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static void Telemetry_Init(void)
{
    NVIC_InitTypeDef nvic;

    DEMCR_REGISTER |= DEMCR_TRACE_ENABLE;
    DWT_CYCLE_COUNT_REGISTER = 0;
    DWT_CONTROL_REGISTER |= DWT_CYCLE_COUNT_ENABLE;

    nvic.NVIC_IRQChannel = TELEMETRY_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 3;
    nvic.NVIC_IRQChannelSubPriority = 1;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);
    initialized = 1U;
}

static void Queue_Frame(uint32_t period_cycles, uint32_t execution_cycles)
{
    uint8_t next_index = (uint8_t)((write_index + 1U) % TELEMETRY_FRAME_COUNT);
    uint8_t *frame;
    uint16_t crc;

    if (next_index == read_index)
    {
        dropped_frames++;
        return;
    }

    frame = frames[write_index];
    frame[0] = 0xA5U;
    frame[1] = 0x5AU;
    frame[2] = 1U;
    frame[3] = TELEMETRY_FRAME_SIZE;
    Put_U32(&frame[4], sequence++);
    Put_U32(&frame[8], period_cycles);
    Put_U32(&frame[12], execution_cycles);
    Put_F32(&frame[16], Angle_Balance);
    Put_F32(&frame[20], Gyro_Balance);
    Put_F32(&frame[24], Gyro_Turn);
    Put_F32(&frame[28], battery);
    Put_F32(&frame[32], Velocity_Left);
    Put_F32(&frame[36], Velocity_Right);
    Put_U16(&frame[40], (uint16_t)Motor_Left);
    Put_U16(&frame[42], (uint16_t)Motor_Right);
    Put_U16(&frame[44], dropped_frames);
    frame[46] = Stop_Flag;
    frame[47] = (uint8_t)mode;
    crc = CRC16_CCITT(&frame[2], 46U);
    Put_U16(&frame[48], crc);

    write_index = next_index;
    USART_ITConfig(TELEMETRY_USART, USART_IT_TXE, ENABLE);
}

void EXTI15_10_IRQHandler(void)
{
    uint32_t control_start;
    uint32_t period_cycles;
    uint32_t execution_cycles;

    if (!initialized)
    {
        Telemetry_Init();
    }

    control_start = DWT_CYCLE_COUNT_REGISTER;
    period_cycles = control_start - previous_control_start;
    previous_control_start = control_start;

    Telemetry_Original_EXTI15_10_IRQHandler();
    execution_cycles = DWT_CYCLE_COUNT_REGISTER - control_start;

    if (++decimation_count >= TELEMETRY_DECIMATION)
    {
        decimation_count = 0;
        Queue_Frame(period_cycles, execution_cycles);
    }
}

void TELEMETRY_IRQHandler(void)
{
    if (USART_GetITStatus(TELEMETRY_USART, USART_IT_TXE) != RESET)
    {
        if (read_index == write_index)
        {
            USART_ITConfig(TELEMETRY_USART, USART_IT_TXE, DISABLE);
        }
        else
        {
            USART_SendData(TELEMETRY_USART, frames[read_index][transmit_offset++]);
            if (transmit_offset == TELEMETRY_FRAME_SIZE)
            {
                transmit_offset = 0;
                read_index = (uint8_t)((read_index + 1U) % TELEMETRY_FRAME_COUNT);
            }
        }
    }

    if (USART_GetITStatus(TELEMETRY_USART, USART_IT_RXNE) != RESET)
    {
        TELEMETRY_Original_IRQHandler();
    }
}
