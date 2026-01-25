/**
 * @file setpoint.c
 * @brief Implementacja obsługi wartości zadanej (setpoint).
 *
 * @details
 * Moduł utrzymuje globalny setpoint i loguje zmiany przez printf.
 * Zakres dopuszczalny: SETPOINT_MIN_C..SETPOINT_MAX_C.
 *
 * @ingroup SETPOINT
 */

/*
 * setpoint.c
 *
 *  Created on: Jan 11, 2026
 *      Author: Kuba
 */


#include "setpoint.h"
#include <stdio.h>


static volatile float g_setpoint = 30.0f;

void Setpoint_Init(float initial)
{
    g_setpoint = initial;
}

float Setpoint_Get(void)
{
    return g_setpoint;
}

const char* Setpoint_SrcName(setpoint_src_t src)
{
    switch (src) {
        case SETPOINT_SRC_UART3: return "UART3";
        case SETPOINT_SRC_ESP32: return "ESP32";
        default: return "OTHER";
    }
}

uint8_t Setpoint_Set(float sp, setpoint_src_t src)
{
    if (sp < 25.0f || sp > 50.0f) {
        printf("ERR [%s] zakres 25..50 (podano %.2f)\r\n", Setpoint_SrcName(src), sp);
        return 0;
    }

    g_setpoint = sp;
    printf("OK [%s] setpoint = %.2f\r\n", Setpoint_SrcName(src), g_setpoint);

    return 1;
}
