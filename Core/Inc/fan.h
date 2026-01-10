#ifndef FAN_H
#define FAN_H

#include <stdint.h>

// inicjalizacja (ustawia stan początkowy)
void Fan_Init(void);

// wywoływać cyklicznie z main (np. przy nowym pomiarze temperatury)
void Fan_Control(float setpoint, float temperature);

// ręczne sterowanie (opcjonalnie)
void Fan_On(void);
void Fan_Off(void);

#endif
