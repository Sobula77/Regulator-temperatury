/**
 * @file pid.h
 * @brief Regulator PID (dyskretny) używany w projekcie.
 *
 * @details
 * Moduł udostępnia prostą implementację PID z ograniczeniami wyjścia oraz
 * warunkowym całkowaniem (całka aktywna tylko gdy |e| < próg).
 *
 * @defgroup PID PID
 * @brief Regulator PID.
 * @{
 */

#ifndef PID_H
#define PID_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Struktura stanu i nastaw regulatora PID.
 */
typedef struct
{
    /* Nastawy */
    float Kp;           /**< Wzmocnienie proporcjonalne [% / °C] */
    float Ki;           /**< Wzmocnienie całkujące [% / (°C*s)] */
    float Kd;           /**< Wzmocnienie różniczkujące [% * s / °C] */
    float Th;           /**< Okres próbkowania [s] */

    /* Ograniczenia wyjścia */
    float out_min;      /**< Minimalne sterowanie (np. 0) */
    float out_max;      /**< Maksymalne sterowanie (np. 100) */

    /* Warunkowe całkowanie */
    float i_enable_err; /**< Próg włączenia całki [°C]; całka działa gdy |e| < próg */

    /* Stany wewnętrzne */
    float e_prev;       /**< Błąd z poprzedniej próbki */
    float e_sum;        /**< Suma błędu (składnik całkujący) */
} PID_t;

/**
 * @brief Inicjalizacja regulatora PID.
 *
 * @param pid          Wskaźnik do struktury PID.
 * @param Kp           Wzmocnienie proporcjonalne.
 * @param Ki           Wzmocnienie całkujące.
 * @param Kd           Wzmocnienie różniczkujące.
 * @param Th           Okres próbkowania [s].
 * @param out_min      Minimalne sterowanie.
 * @param out_max      Maksymalne sterowanie.
 * @param i_enable_err Próg włączenia całki (warunkowe całkowanie).
 */
void PID_Init(PID_t *pid,
              float Kp, float Ki, float Kd, float Th,
              float out_min, float out_max,
              float i_enable_err);

/**
 * @brief Reset stanu regulatora (np. po zmianie trybu pracy).
 *
 * Zeruje stany wewnętrzne regulatora (całkę, poprzedni błąd).
 *
 * @param pid Wskaźnik do struktury PID.
 */
void PID_Reset(PID_t *pid);

/**
 * @brief Aktualizacja regulatora PID (krok obliczeń).
 *
 * @param pid         Wskaźnik do struktury PID.
 * @param setpoint    Wartość zadana.
 * @param measurement Pomiar.
 * @return Sterowanie (ograniczone do przedziału [out_min, out_max]).
 */
float PID_Update(PID_t *pid, float setpoint, float measurement);

#ifdef __cplusplus
}
#endif

#endif /* PID_H */
/** @} */