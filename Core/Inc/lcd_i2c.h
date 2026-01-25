/**
 * @file lcd_i2c.h
 * @brief Obsługa wyświetlacza LCD (HD44780) przez ekspander I2C.
 *
 * @details
 * Moduł udostępnia funkcje inicjalizacji i wypisywania tekstu na LCD oraz kilka
 * helperów do prezentacji wartości (setpoint, temperatura, wypełnienie PWM).
 *
 * @note
 * - LCD_I2C_ADDR jest podany w formie przesuniętej (7-bit << 1) pod HAL.
 * - LCD_VARIANT wybiera mapowanie pinu EN w zależności od wersji płytki/ekspandera.
 *
 * @defgroup LCD LCD I2C
 * @brief Wyświetlacz LCD po I2C.
 * @{
 */

#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "stm32f7xx_hal.h"
#include <stdio.h>
#include "main.h"

/** @brief Adres ekspandera I2C (format pod HAL: 7-bit << 1). */
#define LCD_I2C_ADDR (0x27 << 1)

/** @brief Wybór wariantu mapowania EN: 0 = wariant A (EN=P2), 1 = wariant B (EN=P1). */
#define LCD_VARIANT 0

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Inicjalizacja LCD.
 * @param hi2c Uchwyt I2C używany do komunikacji z ekspanderem.
 */
void LCD_Init(I2C_HandleTypeDef *hi2c);

/** @brief Czyści ekran LCD. */
void LCD_Clear(void);

/**
 * @brief Ustawia kursor.
 * @param row Wiersz (zwykle 0..1 lub 0..3 zależnie od LCD).
 * @param col Kolumna (0..15 dla LCD 16x2).
 */
void LCD_SetCursor(uint8_t row, uint8_t col);

/**
 * @brief Wypisuje napis od bieżącej pozycji kursora.
 * @param str Napis zakończony '\0'.
 */
void LCD_Print(const char *str);

/** @brief Wyświetla setpoint w ustalonym formacie. */
void LCD_ShowSetpoint(float sp);

/** @brief Wyświetla temperaturę w ustalonym formacie. */
void LCD_ShowTemperature(float temp);

/** @brief Wyświetla wypełnienie PWM (duty) w ustalonym formacie. */
void LCD_ShowDuty(int duty);

#ifdef __cplusplus
}
#endif

#endif /* LCD_I2C_H */
/** @} */