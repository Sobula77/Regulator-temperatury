#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "stm32f7xx_hal.h"
#include <stdio.h>
#include "main.h"
#define LCD_I2C_ADDR (0x27 << 1)

// 0 = wariant A (EN=P2)  |  1 = wariant B (EN=P1)
#define LCD_VARIANT 0

void LCD_Init(I2C_HandleTypeDef *hi2c);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(const char *str);
void LCD_ShowSetpoint(float sp);
void LCD_ShowTemperature(float temp);

#endif
