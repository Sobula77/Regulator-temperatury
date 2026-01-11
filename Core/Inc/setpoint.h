/*
 * setpoint.h
 *
 *  Created on: Jan 11, 2026
 *      Author: Kuba
 */

#ifndef INC_SETPOINT_H_
#define INC_SETPOINT_H_
#pragma once
#include <stdint.h>
typedef enum {
    SETPOINT_SRC_UART3 = 0,
    SETPOINT_SRC_ESP32 = 1,
    SETPOINT_SRC_OTHER = 2
} setpoint_src_t;

void Setpoint_Init(float initial);
float Setpoint_Get(void);
uint8_t Setpoint_Set(float sp, setpoint_src_t src);   // 1=OK, 0=out of range
const char* Setpoint_SrcName(setpoint_src_t src);

#endif /* INC_SETPOINT_H_ */
