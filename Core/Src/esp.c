/**
 * @file esp.c
 * @brief Implementacja komunikacji z ESP32 po UART.
 *
 * @details
 * Prosty parser linii zakończonych '\n'. Oczekiwany format polecenia setpointu:
 *   SP:xx.xx
 * Dane wysyłane do ESP32:
 *   T:xx.xx\n
 *   SP:xx.xx\n
 *
 * @ingroup ESPUART
 */

/*
 * esp.c
 *
 *  Created on: Jan 11, 2026
 *      Author: Kuba
 */


#include "esp.h"
#include "setpoint.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static UART_HandleTypeDef *g_huart = NULL;

static uint8_t rx_ch;
static char linebuf[64];
static uint16_t line_len = 0;

void ESPUART_Init(UART_HandleTypeDef *huart)
{
    g_huart = huart;
    line_len = 0;
    HAL_UART_Receive_IT(g_huart, &rx_ch, 1);
}

static void processLine(char *line)
{
    // Oczekujemy: SP:xx.xx
    if (strncmp(line, "SP:", 3) == 0)
    {
        float sp = (float)strtof(&line[3], NULL);
        if (Setpoint_Set(sp, SETPOINT_SRC_ESP32))
        {
            // wyślij stan setpointu do ESP32 (żeby WWW pokazało aktualny)
            ESPUART_SendSetpoint(Setpoint_Get());

            // opcjonalnie: ACK
            char ack[32];
            int n = snprintf(ack, sizeof(ack), "ACK:SP:%.2f\n", (double)Setpoint_Get());
            HAL_UART_Transmit(g_huart, (uint8_t*)ack, (uint16_t)n, 50);
        }
    }
}

void ESPUART_RxCallback(UART_HandleTypeDef *huart)
{
    if (g_huart == NULL) return;
    if (huart->Instance != g_huart->Instance) return;

    char c = (char)rx_ch;

    if (c == '\n')
    {
        linebuf[line_len] = '\0';
        if (line_len > 0) processLine(linebuf);
        line_len = 0;
    }
    else if (c != '\r')
    {
        if (line_len < sizeof(linebuf) - 1) linebuf[line_len++] = c;
        else line_len = 0; // overflow -> reset
    }

    HAL_UART_Receive_IT(g_huart, &rx_ch, 1);
}

void ESPUART_SendTemperature(float temp)
{
    if (!g_huart) return;

    char msg[32];
    int n = snprintf(msg, sizeof(msg), "T:%.2f\n", (double)temp);
    HAL_UART_Transmit(g_huart, (uint8_t*)msg, (uint16_t)n, 50);
}

void ESPUART_SendSetpoint(float sp)
{
    if (!g_huart) return;

    char msg[32];
    int n = snprintf(msg, sizeof(msg), "SP:%.2f\n", (double)sp);
    HAL_UART_Transmit(g_huart, (uint8_t*)msg, (uint16_t)n, 50);
}
