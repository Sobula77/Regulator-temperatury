/**
 * @file pid.c
 * @brief Implementacja regulatora PID.
 *
 * @ingroup PID
 */

#include "pid.h"

// pomocnicze
static inline float clampf(float x, float lo, float hi)
{
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static inline float absf(float x)
{
    return (x < 0.0f) ? -x : x;
}

void PID_Init(PID_t *pid,
              float Kp, float Ki, float Kd, float Th,
              float out_min, float out_max,
              float i_enable_err)
{
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
    pid->Th = Th;

    pid->out_min = out_min;
    pid->out_max = out_max;

    pid->i_enable_err = i_enable_err;

    pid->e_prev = 0.0f;
    pid->e_sum  = 0.0f;
}

void PID_Reset(PID_t *pid)
{
    pid->e_prev = 0.0f;
    pid->e_sum  = 0.0f;
}

float PID_Update(PID_t *pid, float setpoint, float measurement)
{
    // uchyb
    float e = setpoint - measurement;

    // P
    float P = pid->Kp * e;

    // D (z uchybu – zgodnie z Twoim wzorem)
    float D = pid->Kd * (e - pid->e_prev) / pid->Th;

    // I – tylko gdy uchyb jest wystarczająco mały
    if (absf(e) <= pid->i_enable_err)
    {
        pid->e_sum += e;
    }

    float I = pid->Ki * pid->Th * pid->e_sum;

    // suma
    float u = P + I + D;

    // saturacja
    u = clampf(u, pid->out_min, pid->out_max);

    // zapamiętaj uchyb
    pid->e_prev = e;

    return u;
}
