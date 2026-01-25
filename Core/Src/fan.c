/**
 * @file fan.c
 * @brief Implementacja sterowania wentylatorem z histerezą.
 *
 * @details
 * Wentylator włącza się gdy T > SP + FAN_ON_DELTA, a wyłącza gdy T < SP + FAN_OFF_DELTA.
 * Dzięki temu unikamy "klapania" przekaźnika/wyjścia w pobliżu progu.
 *
 * @ingroup FAN
 */

/*
 * fan.c
 *
 *  Created on: Jan 10, 2026
 *      Author: Kuba
 */


#include "fan.h"
#include "main.h"

// ===== konfiguracja =====
#define FAN_ON_DELTA   0.35f   // włącz wentylator gdy T > SP + 0.35°C
#define FAN_OFF_DELTA  0.10f   // wyłącz gdy T < SP + 0.10°C
#define FAN_Pin GPIO_PIN_5
#define FAN_GPIO_Port GPIOB
// ===== stan wewnętrzny =====
static uint8_t fan_on = 0;

// ===== niskopoziomowe sterowanie =====
static inline void fan_hw_set(uint8_t on)
{

    HAL_GPIO_WritePin(FAN_GPIO_Port, FAN_Pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

// ===== API =====
void Fan_Init(void)
{
    fan_on = 0;
    fan_hw_set(0);
}

void Fan_On(void)
{
    fan_on = 1;
    fan_hw_set(1);
}

void Fan_Off(void)
{
    fan_on = 0;
    fan_hw_set(0);
}

void Fan_Control(float setpoint, float temperature)
{
    if (!fan_on)
    {
        if (temperature > setpoint + FAN_ON_DELTA)
        {
            fan_on = 1;
            fan_hw_set(1);
        }
    }
    else
    {
        if (temperature < setpoint + FAN_OFF_DELTA)
        {
            fan_on = 0;
            fan_hw_set(0);
        }
    }
}
