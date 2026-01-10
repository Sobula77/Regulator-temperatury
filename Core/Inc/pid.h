#ifndef PID_H
#define PID_H

#pragma once
#include <stdint.h>



typedef struct
{
    // nastawy
    float Kp;     // [%/°C]
    float Ki;     // [%/(°C*s)]
    float Kd;     // [%*s/°C]
    float Th;     // [s] okres próbkowania

    // saturacja wyjścia
    float out_min; // np. 0
    float out_max; // np. 100

    // warunkowe calkowanie
    float i_enable_err;

    // stany
    float e_prev;  // e(i-1)
    float e_sum;   // suma e(k)
} PID_t;

// Inicjalizacja
void  PID_Init(PID_t *pid,
               float Kp, float Ki, float Kd, float Th,
               float out_min, float out_max,float i_enable_err);

// Reset stanów (np. po zmianie trybu, setpointa, itp.)
void  PID_Reset(PID_t *pid);

// Aktualizacja PID: zwraca u(i) po saturacji
float PID_Update(PID_t *pid, float setpoint, float measurement);



#endif

