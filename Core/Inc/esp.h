/**
 * @file esp.h
 * @brief Komunikacja z ESP32 po UART (wysyłanie pomiarów i setpointu, odbiór poleceń).
 *
 * @details
 * Moduł integruje obsługę UART używanego do komunikacji z ESP32. Zwykle:
 * - ESPUART_Init() zapisuje wskaźnik do uchwytu UART i inicjuje odbiór,
 * - ESPUART_RxCallback() jest wywoływany w przerwaniu/po odebraniu danych,
 * - funkcje Send* wysyłają aktualne dane do ESP32 (np. do WWW).
 *
 * @defgroup ESPUART ESP UART
 * @brief Komunikacja UART z ESP32.
 * @{
 */

#ifndef INC_ESP_H_
#define INC_ESP_H_

#include "stm32f7xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Inicjalizacja modułu komunikacji z ESP32.
 * @param huart Uchwyt UART wykorzystywany do komunikacji z ESP32.
 */
void ESPUART_Init(UART_HandleTypeDef *huart);

/**
 * @brief Callback odbioru danych z UART (np. wywoływany z HAL_UART_RxCpltCallback).
 * @param huart Uchwyt UART, z którego przyszły dane.
 */
void ESPUART_RxCallback(UART_HandleTypeDef *huart);

/**
 * @brief Wysyła aktualną temperaturę do ESP32.
 * @param temp Temperatura (jednostki zgodne z resztą aplikacji, zwykle °C).
 */
void ESPUART_SendTemperature(float temp);

/**
 * @brief Wysyła aktualny setpoint do ESP32 (np. do prezentacji na WWW).
 * @param sp Aktualna wartość zadana.
 */
void ESPUART_SendSetpoint(float sp);

#ifdef __cplusplus
}
#endif

#endif /* INC_ESP_H_ */
/** @} */