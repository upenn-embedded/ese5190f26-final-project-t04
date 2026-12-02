/* 
 * File:   safety.h
 * Author: gaoqi
 *
 * Created on November 18, 2026, 9:30 PM
 */


#ifndef SAFETY_H
#define SAFETY_H

#include <stdint.h>
#include <stdbool.h>

#include "app_config.h"

/*
 * ThermoPal Safety Module
 * MCU: ATmega328PB
 *
 * Temperature unit: 0.01 deg C
 *
 * This module provides software safety decisions.
 * H-bridge output shutdown must be implemented
 * in the TEC driver.
 */

/* =========================================
 * 1. Temperature protection thresholds
 * ========================================= */

#ifndef SAFETY_HIGH_LIMIT_CENTI
#define SAFETY_HIGH_LIMIT_CENTI    5500
#endif

#ifndef SAFETY_LOW_LIMIT_CENTI
#define SAFETY_LOW_LIMIT_CENTI     TEMP_LOW_STOP_CENTI_C
#endif

/* Reset hysteresis */
#ifndef SAFETY_HIGH_RESET_CENTI
#define SAFETY_HIGH_RESET_CENTI    5000
#endif

#ifndef SAFETY_LOW_RESET_CENTI
#define SAFETY_LOW_RESET_CENTI     (SAFETY_LOW_LIMIT_CENTI + 200)
#endif

/* Maximum permitted age of temperature update */
#ifndef SAFETY_MAX_AGE_MS
#define SAFETY_MAX_AGE_MS          150UL
#endif

/* =========================================
 * 2. Operating modes
 * ========================================= */

typedef enum
{
    SAFETY_MODE_OFF = 0,
    SAFETY_MODE_HEAT,
    SAFETY_MODE_COOL

} safety_mode_t;

/* =========================================
 * 3. Fault flags
 * ========================================= */

#define SAFETY_FAULT_NONE         0x00U
#define SAFETY_FAULT_SENSOR       (1U << 0)
#define SAFETY_FAULT_PLATE_HIGH   (1U << 1)
#define SAFETY_FAULT_FIN_HIGH     (1U << 2)
#define SAFETY_FAULT_PLATE_LOW    (1U << 3)
#define SAFETY_FAULT_EMERGENCY    (1U << 4)
#define SAFETY_FAULT_MODE         (1U << 5)
#define SAFETY_FAULT_TIMEOUT      (1U << 6)

/* =========================================
 * 4. Public functions
 * ========================================= */

/* Initialize safety logic */
void safety_init(void);

/*
 * Evaluate safety conditions.
 * Call immediately after temperature_update_50ms().
 */
void safety_update(safety_mode_t mode);

/* Returns true if any fault is latched */
bool safety_is_faulted(void);

/* Returns the current latched fault bitmask */
uint8_t safety_get_faults(void);

/*
 * Enable permission for TEC output.
 * True means software conditions permit output.
 * The driver must enforce this permission.
 */
bool safety_can_enable_tec(safety_mode_t mode);

/* Manually trigger emergency fault */
void safety_emergency_stop(void);

/*
 * Clear faults only when:
 * - Mode is OFF
 * - Both sensors are valid
 * - Temperatures meet reset requirements
 * - Recent temperature data is available
 */
bool safety_try_reset(safety_mode_t mode);

#endif

