#ifndef PID_H
#define PID_H

typedef struct
{
    // nastawy
    float Kp;          // [% / °C]
    float Ki;          // [% / (°C*s)]
    float Kd;          // [% * s / °C]
    float Th;          // [s] okres próbkowania

    // ograniczenia wyjścia
    float out_min;     // np. 0
    float out_max;     // np. 100

    // warunkowe całkowanie
    float i_enable_err; // [°C] próg włączenia całki

    // stany
    float e_prev;
    float e_sum;
} PID_t;

// inicjalizacja
void PID_Init(PID_t *pid,
              float Kp, float Ki, float Kd, float Th,
              float out_min, float out_max,
              float i_enable_err);

// reset (np. po zmianie trybu)
void PID_Reset(PID_t *pid);

// aktualizacja regulatora
float PID_Update(PID_t *pid, float setpoint, float measurement);

#endif
