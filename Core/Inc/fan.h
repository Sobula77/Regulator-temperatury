/**
 * @file fan.h
 * @brief Sterowanie wentylatorem (logika włączenia/wyłączenia).
 *
 * @details
 * Moduł zawiera prostą logikę sterowania wentylatorem na podstawie setpointu
 * i aktualnej temperatury oraz funkcje ręcznego sterowania.
 *
 * @defgroup FAN Fan
 * @brief Sterowanie wentylatorem.
 * @{
 */

#ifndef FAN_H
#define FAN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Inicjalizacja modułu wentylatora (ustawia stan początkowy).
 */
void Fan_Init(void);

/**
 * @brief Sterowanie automatyczne — wywoływać cyklicznie (np. po nowym pomiarze).
 *
 * @param setpoint    Wartość zadana.
 * @param temperature Aktualna temperatura.
 */
void Fan_Control(float setpoint, float temperature);

/**
 * @brief Ręczne włączenie wentylatora (opcjonalnie).
 */
void Fan_On(void);

/**
 * @brief Ręczne wyłączenie wentylatora (opcjonalnie).
 */
void Fan_Off(void);

#ifdef __cplusplus
}
#endif

#endif /* FAN_H */
/** @} */