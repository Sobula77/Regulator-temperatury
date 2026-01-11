/*
 * esp.h
 *
 *  Created on: Jan 11, 2026
 *      Author: Kuba
 */

#ifndef INC_ESP_H_
#define INC_ESP_H_
#pragma once
#include "stm32f7xx_hal.h"
void ESPUART_Init(UART_HandleTypeDef *huart);
void ESPUART_RxCallback(UART_HandleTypeDef *huart);

void ESPUART_SendTemperature(float temp);
void ESPUART_SendSetpoint(float sp);   // stan setpointu na Nucleo (do WWW)


#endif /* INC_ESP_H_ */
