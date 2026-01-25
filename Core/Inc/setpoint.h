/**
 * @file setpoint.h
 * @brief Obsługa wartości zadanej (setpoint) z rozróżnieniem źródła.
 *
 * @details
 * Moduł utrzymuje aktualny setpoint i udostępnia funkcje do jego odczytu/zapisu.
 * Przy zapisie można podać źródło (UART, ESP32, inne) w celu diagnostyki/logów.
 *
 * @defgroup SETPOINT Setpoint
 * @brief Zarządzanie wartością zadaną.
 * @{
 */

#ifndef INC_SETPOINT_H_
#define INC_SETPOINT_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Źródło pochodzenia wartości zadanej.
 */
typedef enum {
    SETPOINT_SRC_UART3 = 0, /**< Setpoint ustawiony przez UART3 */
    SETPOINT_SRC_ESP32 = 1, /**< Setpoint ustawiony przez ESP32 */
    SETPOINT_SRC_OTHER = 2  /**< Inne źródło (np. lokalne) */
} setpoint_src_t;

/**
 * @brief Inicjalizacja setpointu.
 * @param initial Wartość początkowa setpointu.
 */
void Setpoint_Init(float initial);

/**
 * @brief Pobranie aktualnego setpointu.
 * @return Aktualna wartość zadana.
 */
float Setpoint_Get(void);

/**
 * @brief Ustawienie nowej wartości zadanej.
 *
 * Funkcja może weryfikować zakres (np. minimalna/maksymalna temperatura).
 * Zakres warto dokumentować w implementacji (.c) lub poprzez stałe konfiguracyjne.
 *
 * @param sp  Nowa wartość zadana.
 * @param src Źródło setpointu (do logów/diagnostyki).
 * @return 1 jeśli ustawiono poprawnie, 0 jeśli odrzucono (np. poza zakresem).
 */
uint8_t Setpoint_Set(float sp, setpoint_src_t src);

/**
 * @brief Zwraca nazwę źródła setpointu jako tekst.
 * @param src Źródło setpointu.
 * @return Wskaźnik do stałego napisu (np. "UART3", "ESP32", ...).
 */
const char* Setpoint_SrcName(setpoint_src_t src);

#ifdef __cplusplus
}
#endif

#endif /* INC_SETPOINT_H_ */
/** @} */