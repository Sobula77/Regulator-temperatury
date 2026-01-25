/**
 * @file lcd_i2c.c
 * @brief Implementacja obsługi LCD HD44780 przez ekspander PCF8574 (I2C).
 *
 * @ingroup LCD
 */

#include "lcd_i2c.h"

static I2C_HandleTypeDef *lcd_i2c;

#define BIT(x) (1U << (x))

// --- wybór mapy pinów PCF8574 -> LCD ---
#if (LCD_VARIANT == 0)
// Wariant A (najczęstszy)
#define PIN_RS  0
#define PIN_RW  1
#define PIN_EN  2
#define PIN_BL  3
#define PIN_D4  4
#define PIN_D5  5
#define PIN_D6  6
#define PIN_D7  7
#else
// Wariant B (często spotykany): EN na P1
#define PIN_RS  0
#define PIN_EN  1
#define PIN_RW  2
#define PIN_BL  3
#define PIN_D4  4
#define PIN_D5  5
#define PIN_D6  6
#define PIN_D7  7
#endif
// --------------------------------------

static uint8_t backlight = 1;

static void lcd_write(uint8_t data)
{
    HAL_I2C_Master_Transmit(lcd_i2c, LCD_I2C_ADDR, &data, 1, 100);
}

static void lcd_pulse(uint8_t data)
{
    lcd_write(data | BIT(PIN_EN));
    HAL_Delay(1);
    lcd_write(data & ~BIT(PIN_EN));
    HAL_Delay(1);
}

static void lcd_send_nibble(uint8_t nibble, uint8_t rs)
{
    uint8_t data = 0;

    if (rs) data |= BIT(PIN_RS);
    if (backlight) data |= BIT(PIN_BL);

    if (nibble & 0x01) data |= BIT(PIN_D4);
    if (nibble & 0x02) data |= BIT(PIN_D5);
    if (nibble & 0x04) data |= BIT(PIN_D6);
    if (nibble & 0x08) data |= BIT(PIN_D7);

    lcd_pulse(data);
}

static void lcd_send(uint8_t val, uint8_t rs)
{
    lcd_send_nibble((val >> 4) & 0x0F, rs);
    lcd_send_nibble(val & 0x0F, rs);
}

static void lcd_cmd(uint8_t cmd)  { lcd_send(cmd, 0); }
static void lcd_data(uint8_t dat) { lcd_send(dat, 1); }

void LCD_Clear(void)
{
    lcd_cmd(0x01);
    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t addr = (row == 0) ? 0x00 : 0x40;
    lcd_cmd(0x80 | (addr + col));
}

void LCD_Print(const char *str)
{
    while (*str) lcd_data((uint8_t)*str++);
}

void LCD_Init(I2C_HandleTypeDef *hi2c)
{
    lcd_i2c = hi2c;

    HAL_Delay(50);

    // reset + wejście w 4-bit (klasyczna sekwencja)
    lcd_send_nibble(0x03, 0); HAL_Delay(5);
    lcd_send_nibble(0x03, 0); HAL_Delay(1);
    lcd_send_nibble(0x03, 0); HAL_Delay(10);
    lcd_send_nibble(0x02, 0); HAL_Delay(1);

    lcd_cmd(0x28); // 4-bit, 2 linie, 5x8
    lcd_cmd(0x0C); // display ON, cursor OFF
    lcd_cmd(0x06); // auto-increment
    LCD_Clear();
}
#include <stdio.h>

void LCD_ShowSetpoint(float sp)
{
    char line[9]; // 16 znaków + '\0'

    // "SP: 30.00"
    snprintf(line, sizeof(line), "SP:%.1f", (double)sp);

    LCD_SetCursor(0, 0);   // pierwsza linia
    LCD_Print(line);
}
void LCD_ShowTemperature(float temp)
{
    char line[17];

    // np. "TEMP: 23.4C    "
    snprintf(line, sizeof(line), "TEMP: %4.2f C    ", (double)temp);

    LCD_SetCursor(1, 0);   // <<< DRUGA LINIA
    LCD_Print(line);
}
void LCD_ShowDuty(int duty)
{
	char line[17];
	snprintf(line, sizeof(line), "PWM:%3d   ", (int)duty);
	LCD_SetCursor(0, 8);
	LCD_Print(line);
}
