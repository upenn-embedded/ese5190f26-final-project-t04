
/*
 * safety.c
 * ThermoPal - Safety Protection Module
 *
 * MCU: ATmega328PB
 * Compiler: XC8
 *
 * Features:
 * - Over-temperature protection
 * - Low-temperature protection in COOL mode
 * - NTC sensor fault detection
 * - Temperature update timeout detection
 * - Fault latching
 * - Manual emergency shutdown request
 * - Controlled fault reset
 */

#include <stdint.h>
#include <stdbool.h>

#include "safety.h"
#include "temperature.h"
#include "timebase.h"

/* =========================================
 * 1. Internal state
 * ========================================= */

static uint8_t g_faults = SAFETY_FAULT_NONE;

static bool g_update_seen = false;

static uint32_t g_last_update_ms = 0UL;

static safety_mode_t g_last_mode = SAFETY_MODE_OFF;

/* =========================================
 * 2. Internal helpers
 * ========================================= */

static bool safety_mode_valid(safety_mode_t mode)
{
    return (
        mode == SAFETY_MODE_OFF ||
        mode == SAFETY_MODE_HEAT ||
        mode == SAFETY_MODE_COOL
    );
}

/*
 * Detect missed temperature updates.
 *
 * This check runs whenever safety functions
 * are called. It cannot replace a hardware
 * watchdog or independent thermal cutoff.
 */
static void safety_check_timeout(uint32_t now)
{
    if (!g_update_seen)
    {
        return;
    }

    if ((uint32_t)(now - g_last_update_ms)
        > SAFETY_MAX_AGE_MS)
    {
        g_faults |= SAFETY_FAULT_TIMEOUT;
    }
}

/* =========================================
 * 3. Initialization
 * ========================================= */

void safety_init(void)
{
    g_faults = SAFETY_FAULT_NONE;

    g_update_seen = false;

    g_last_update_ms = 0UL;

    g_last_mode = SAFETY_MODE_OFF;
}

/* =========================================
 * 4. Main safety evaluation
 *
 * Called every 50 ms after temperature
 * calculation.
 * ========================================= */

void safety_update(safety_mode_t mode)
{
    uint32_t now = timebase_millis();

    temperature_data_t temp = temperature_get();

    /* Detect overdue previous update */
    safety_check_timeout(now);

    g_last_update_ms = now;
    g_update_seen = true;
    g_last_mode = mode;

    /* -------------------------------------
     * 1. Check operating mode
     * ------------------------------------- */

    if (!safety_mode_valid(mode))
    {
        g_faults |= SAFETY_FAULT_MODE;
    }

    /* -------------------------------------
     * 2. Check NTC sensor validity
     * ------------------------------------- */

    if (!temp.plate_valid || !temp.fin_valid)
    {
        g_faults |= SAFETY_FAULT_SENSOR;
    }

    /* -------------------------------------
     * 3. PLATE over-temperature
     * ------------------------------------- */

    if (temp.plate_valid)
    {
        if (temp.plate_centi_c >=
            SAFETY_HIGH_LIMIT_CENTI)
        {
            g_faults |= SAFETY_FAULT_PLATE_HIGH;
        }
    }

    /* -------------------------------------
     * 4. FIN over-temperature
     * ------------------------------------- */

    if (temp.fin_valid)
    {
        if (temp.fin_centi_c >=
            SAFETY_HIGH_LIMIT_CENTI)
        {
            g_faults |= SAFETY_FAULT_FIN_HIGH;
        }
    }

    /* -------------------------------------
     * 5. PLATE low temperature
     *
     * Only applies to COOL mode.
     * ------------------------------------- */

    if (mode == SAFETY_MODE_COOL &&
        temp.plate_valid)
    {
        if (temp.plate_centi_c <=
            SAFETY_LOW_LIMIT_CENTI)
        {
            g_faults |= SAFETY_FAULT_PLATE_LOW;
        }
    }

    /*
     * Fault bits remain latched.
     * The TEC driver must enforce shutdown.
     */
}

/* =========================================
 * 5. Fault status
 * ========================================= */

bool safety_is_faulted(void)
{
    safety_check_timeout(timebase_millis());

    return (g_faults != SAFETY_FAULT_NONE);
}

uint8_t safety_get_faults(void)
{
    safety_check_timeout(timebase_millis());

    return g_faults;
}

/* =========================================
 * 6. TEC output permission
 *
 * This function does not drive GPIO pins.
 * ========================================= */

bool safety_can_enable_tec(safety_mode_t mode)
{
    uint32_t now = timebase_millis();

    safety_check_timeout(now);

    /* Valid control mode required */
    if (!safety_mode_valid(mode))
    {
        return false;
    }

    /* OFF always means no TEC output */
    if (mode == SAFETY_MODE_OFF)
    {
        return false;
    }

    /* At least one safety update required */
    if (!g_update_seen)
    {
        return false;
    }

    /* Safety must evaluate the current mode */
    if (mode != g_last_mode)
    {
        return false;
    }

    /* No latched faults allowed */
    if (g_faults != SAFETY_FAULT_NONE)
    {
        return false;
    }

    /* Both sensors must be valid */
    if (!temperature_all_valid())
    {
        return false;
    }

    /* Current measurement must be recent */
    if ((uint32_t)(now - g_last_update_ms)
        > SAFETY_MAX_AGE_MS)
    {
        return false;
    }

    return true;
}

/* =========================================
 * 7. Emergency stop
 * ========================================= */

void safety_emergency_stop(void)
{
    g_faults |= SAFETY_FAULT_EMERGENCY;
}

/* =========================================
 * 8. Manual fault reset
 *
 * Only permitted in OFF mode.
 * ========================================= */

bool safety_try_reset(safety_mode_t mode)
{
    uint32_t now = timebase_millis();

    safety_check_timeout(now);

    /* Reset only in OFF mode */
    if (mode != SAFETY_MODE_OFF ||
        g_last_mode != SAFETY_MODE_OFF)
    {
        return false;
    }

    /* Temperature measurement required */
    if (!g_update_seen)
    {
        return false;
    }

    if ((uint32_t)(now - g_last_update_ms)
        > SAFETY_MAX_AGE_MS)
    {
        return false;
    }

    temperature_data_t temp = temperature_get();

    /* Both sensors must be valid */
    if (!temp.plate_valid || !temp.fin_valid)
    {
        return false;
    }

    /* Over-temperature recovery threshold */
    if (temp.plate_centi_c >=
        SAFETY_HIGH_RESET_CENTI)
    {
        return false;
    }

    if (temp.fin_centi_c >=
        SAFETY_HIGH_RESET_CENTI)
    {
        return false;
    }

    /*
     * If low-temperature fault was latched,
     * require PLATE to warm above the low reset threshold.
     */
    if ((g_faults & SAFETY_FAULT_PLATE_LOW) != 0U)
    {
        if (temp.plate_centi_c <=
            SAFETY_LOW_RESET_CENTI)
        {
            return false;
        }
    }

    /* All reset conditions satisfied */
    g_faults = SAFETY_FAULT_NONE;

    return true;
}

