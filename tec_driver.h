/* 
 * File:   tec_driver.h
 * Author: gaoqi
 *
 * Created on November 20, 2026, 3:40 PM
 */


#ifndef TEC_DRIVER_H
#define TEC_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

#include "safety.h"

/* ==========================================
 * TEC Driver Configuration
 * ========================================== */

#ifndef TEC_PWM_HZ
#define TEC_PWM_HZ           10000UL
#endif

#ifndef TEC_MAX_DUTY_PERCENT
#define TEC_MAX_DUTY_PERCENT    50U
#endif

#ifndef TEC_REVERSE_WAIT_MS
#define TEC_REVERSE_WAIT_MS   1000UL
#endif

#define TEC_REVERSE_MIN_CENTI  1800
#define TEC_REVERSE_MAX_CENTI  4000

/* ==========================================
 * Driver status
 * ========================================== */

typedef enum
{
    TEC_STATUS_OFF = 0,
    TEC_STATUS_HEATING,
    TEC_STATUS_COOLING,
    TEC_STATUS_WAIT_REVERSE,
    TEC_STATUS_TEMP_BLOCKED,
    TEC_STATUS_SAFETY_BLOCKED,
    TEC_STATUS_DRIVER_FAULT

} tec_status_t;

/* ==========================================
 * Public functions
 * ========================================== */

/* Initialize Timer1 and H-bridge GPIO */
void tec_init(void);

/*
 * Update TEC output.
 *
 * mode: OFF, HEAT or COOL
 * duty_percent: 0-100
 *
 * Actual duty is limited to TEC_MAX_DUTY_PERCENT.
 *
 * Call repeatedly from main superloop.
 */
void tec_update(
    safety_mode_t mode,
    uint8_t duty_percent
);

/* Immediately force PWM and direction outputs OFF */
void tec_force_off(void);

/* Returns currently applied PWM percentage */
uint8_t tec_get_duty(void);

/* Returns current driver status */
tec_status_t tec_get_status(void);

/* Returns currently applied direction */
safety_mode_t tec_get_mode(void);

/* Check H-bridge diagnostic inputs */
bool tec_driver_fault(void);

#endif /* TEC_DRIVER_H */
