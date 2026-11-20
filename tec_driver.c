/*
 * tec_driver.c
 * ThermoPal - TEC / H-bridge Driver
 *
 * MCU: ATmega328PB
 * Clock: 16 MHz
 * Compiler: XC8 v3.10
 *
 * H-bridge: Pololu VNH5019
 *
 * PB1 / OC1A -> PWM
 * PD4        -> INA
 * PD5        -> INB
 * PD6        -> ENA/DIAGA
 * PD7        -> ENB/DIAGB
 * PB0        -> Relay RUN
 *
 * BENCH TEST VERSION:
 * Relay RUN remains LOW.
 * Do not connect TEC power during logic testing.
 */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <stdint.h>
#include <stdbool.h>

#include "tec_driver.h"
#include "temperature.h"
#include "timebase.h"
#include "pinmap.h"
#include "app_config.h"

/* ==========================================
 * 1. Hardware configuration
 * ========================================== */

#define TEC_PWM_BIT       PB1
#define TEC_RELAY_BIT     PB0

#define TEC_INA_BIT       PD4
#define TEC_INB_BIT       PD5

#define TEC_DIAGA_BIT     PD6
#define TEC_DIAGB_BIT     PD7

/*
 * Timer1 Fast PWM Mode 14
 *
 * PWM frequency = F_CPU / (TOP + 1)
 *
 * 16 MHz / 1600 = 10 kHz
 * TOP = 1599
 */

#define TEC_PWM_TOP \
    ((F_CPU / TEC_PWM_HZ) - 1UL)

/* ==========================================
 * 2. Internal state
 * ========================================== */

static uint8_t g_duty = 0U;

static safety_mode_t g_active_mode =
    SAFETY_MODE_OFF;

static safety_mode_t g_last_direction =
    SAFETY_MODE_OFF;

static tec_status_t g_status =
    TEC_STATUS_OFF;

static uint32_t g_off_since_ms = 0UL;

static bool g_driver_fault_latched = false;

/* ==========================================
 * 3. Relay control
 *
 * BENCH TEST ONLY.
 * Keep relay command low.
 *
 * Confirm actual relay active polarity
 * before connecting relay hardware.
 * ========================================== */

static void relay_force_off(void)
{
    PORTB &= (uint8_t)~(1U << TEC_RELAY_BIT);
}

/* ==========================================
 * 4. PWM output control
 * ========================================== */

static void pwm_force_zero(void)
{
    /*
     * Disconnect OC1A from Timer1.
     *
     * OCR1A = 0 alone may still produce
     * a narrow pulse in Fast PWM mode.
     */

    PORTB &= (uint8_t)~(1U << TEC_PWM_BIT);

    TCCR1A &= (uint8_t)~(
        (1U << COM1A1) |
        (1U << COM1A0)
    );

    OCR1A = 0U;

    g_duty = 0U;
}

static void pwm_set_duty(uint8_t duty)
{
    /* Limit maximum output */
    if (duty > TEC_MAX_DUTY_PERCENT)
    {
        duty = TEC_MAX_DUTY_PERCENT;
    }

    if (duty == 0U)
    {
        pwm_force_zero();
        return;
    }

    uint32_t counts =
        ((TEC_PWM_TOP + 1UL) * duty) / 100UL;

    OCR1A = (uint16_t)(counts - 1UL);

    /* Non-inverting PWM on OC1A */
    TCCR1A &= (uint8_t)~(1U << COM1A0);
    TCCR1A |= (1U << COM1A1);

    g_duty = duty;
}

/* ==========================================
 * 5. Direction control
 * ========================================== */

static void direction_off(void)
{
    PORTD &= (uint8_t)~(
        (1U << TEC_INA_BIT) |
        (1U << TEC_INB_BIT)
    );
}

static void direction_heat(void)
{
    /*
     * Provisional HEAT polarity:
     * INA = HIGH
     * INB = LOW
     */

    PORTD = (uint8_t)(
        (PORTD & (uint8_t)~(
            (1U << TEC_INA_BIT) |
            (1U << TEC_INB_BIT)
        )) |
        (1U << TEC_INA_BIT)
    );
}

static void direction_cool(void)
{
    /*
     * Provisional COOL polarity:
     * INA = LOW
     * INB = HIGH
     */

    PORTD = (uint8_t)(
        (PORTD & (uint8_t)~(
            (1U << TEC_INA_BIT) |
            (1U << TEC_INB_BIT)
        )) |
        (1U << TEC_INB_BIT)
    );
}

/* ==========================================
 * 6. H-bridge fault detection
 *
 * ENA/DIAGA and ENB/DIAGB:
 * LOW indicates disabled/fault condition.
 * ========================================== */

bool tec_driver_fault(void)
{
    bool fault_a =
        (PIND & (1U << TEC_DIAGA_BIT)) == 0U;

    bool fault_b =
        (PIND & (1U << TEC_DIAGB_BIT)) == 0U;

    return (
        g_driver_fault_latched ||
        fault_a ||
        fault_b
    );
}

/* ==========================================
 * 7. Reversal temperature conditions
 * ========================================== */

static bool reversal_temperature_ok(void)
{
    temperature_data_t t = temperature_get();

    if (!t.plate_valid || !t.fin_valid)
    {
        return false;
    }

    if (t.plate_centi_c < TEC_REVERSE_MIN_CENTI ||
        t.plate_centi_c > TEC_REVERSE_MAX_CENTI)
    {
        return false;
    }

    if (t.fin_centi_c < TEC_REVERSE_MIN_CENTI ||
        t.fin_centi_c > TEC_REVERSE_MAX_CENTI)
    {
        return false;
    }

    return true;
}

/* ==========================================
 * 8. Force output OFF
 * ========================================== */

void tec_force_off(void)
{
    bool was_active =
        (g_active_mode != SAFETY_MODE_OFF);

    /* Stop PWM first */
    pwm_force_zero();

    /* Remove direction command */
    direction_off();

    /* Keep relay OFF */
    relay_force_off();

    /*
     * Record the start of the OFF interval.
     * Do not restart this timer on every call.
     */

    if (was_active)
    {
        g_off_since_ms = timebase_millis();
    }

    g_active_mode = SAFETY_MODE_OFF;
    g_status = TEC_STATUS_OFF;
}

/* ==========================================
 * 9. Driver initialization
 * ========================================== */

void tec_init(void)
{
    /* Prepare LOW output levels */
    PORTB &= (uint8_t)~(
        (1U << TEC_PWM_BIT) |
        (1U << TEC_RELAY_BIT)
    );

    direction_off();

    /* PWM and relay pins as outputs */
    DDRB |=
        (1U << TEC_PWM_BIT) |
        (1U << TEC_RELAY_BIT);

    /* Direction pins as outputs */
    DDRD |=
        (1U << TEC_INA_BIT) |
        (1U << TEC_INB_BIT);

    /* Diagnostic pins as inputs */
    DDRD &= (uint8_t)~(
        (1U << TEC_DIAGA_BIT) |
        (1U << TEC_DIAGB_BIT)
    );

    /* Enable weak pull-ups for bench testing */
    PORTD |=
        (1U << TEC_DIAGA_BIT) |
        (1U << TEC_DIAGB_BIT);

    /* Stop and configure Timer1 */
    TCCR1A = 0U;
    TCCR1B = 0U;

    TCNT1 = 0U;

    ICR1 = (uint16_t)TEC_PWM_TOP;
    OCR1A = 0U;

    /*
     * Fast PWM Mode 14:
     * WGM13:0 = 1110
     *
     * Prescaler = 1
     */

    TCCR1A = (1U << WGM11);

    TCCR1B =
        (1U << WGM13) |
        (1U << WGM12) |
        (1U << CS10);

    g_duty = 0U;
    g_active_mode = SAFETY_MODE_OFF;
    g_last_direction = SAFETY_MODE_OFF;
    g_status = TEC_STATUS_OFF;

    g_off_since_ms = timebase_millis();

    g_driver_fault_latched = false;

    tec_force_off();
}

/* ==========================================
 * 10. Main TEC update
 *
 * Call repeatedly from main.
 * No blocking delay.
 * ========================================== */

void tec_update(
    safety_mode_t mode,
    uint8_t duty_percent)
{
    /* --------------------------------------
     * A. Keep power relay OFF for bench test
     * -------------------------------------- */

    relay_force_off();

    /* --------------------------------------
     * B. Monitor H-bridge diagnostic inputs
     * -------------------------------------- */

    if (tec_driver_fault())
    {
        g_driver_fault_latched = true;

        tec_force_off();

        g_status = TEC_STATUS_DRIVER_FAULT;
        return;
    }

    /* --------------------------------------
     * C. OFF command
     * -------------------------------------- */

    if (mode == SAFETY_MODE_OFF)
    {
        tec_force_off();
        return;
    }

    /* Reject invalid modes */
    if (mode != SAFETY_MODE_HEAT &&
        mode != SAFETY_MODE_COOL)
    {
        tec_force_off();

        g_status = TEC_STATUS_SAFETY_BLOCKED;
        return;
    }

    /* --------------------------------------
     * D. Safety interlock
     * -------------------------------------- */

    if (!safety_can_enable_tec(mode))
    {
        tec_force_off();

        g_status = TEC_STATUS_SAFETY_BLOCKED;
        return;
    }

    /* --------------------------------------
     * E. Zero-duty command
     * -------------------------------------- */

    if (duty_percent == 0U)
    {
        tec_force_off();
        return;
    }

    /* Limit duty cycle */
    if (duty_percent > TEC_MAX_DUTY_PERCENT)
    {
        duty_percent = TEC_MAX_DUTY_PERCENT;
    }

    /* --------------------------------------
     * F. Stop before changing direction
     * -------------------------------------- */

    if (g_active_mode != SAFETY_MODE_OFF &&
        mode != g_active_mode)
    {
        tec_force_off();

        g_status = TEC_STATUS_WAIT_REVERSE;
        return;
    }

    /* --------------------------------------
     * G. Direction reversal protection
     * -------------------------------------- */

    if (g_last_direction != SAFETY_MODE_OFF &&
        mode != g_last_direction)
    {
        uint32_t now = timebase_millis();

        if ((uint32_t)(now - g_off_since_ms)
            < TEC_REVERSE_WAIT_MS)
        {
            g_status = TEC_STATUS_WAIT_REVERSE;
            return;
        }

        if (!reversal_temperature_ok())
        {
            g_status = TEC_STATUS_TEMP_BLOCKED;
            return;
        }
    }

    /* --------------------------------------
     * H. Apply direction
     * -------------------------------------- */

    if (g_active_mode != mode)
    {
        pwm_force_zero();

        if (mode == SAFETY_MODE_HEAT)
        {
            direction_heat();
        }
        else
        {
            direction_cool();
        }
    }

    /* --------------------------------------
     * I. Apply PWM duty
     * -------------------------------------- */

    pwm_set_duty(duty_percent);

    g_active_mode = mode;
    g_last_direction = mode;

    if (mode == SAFETY_MODE_HEAT)
    {
        g_status = TEC_STATUS_HEATING;
    }
    else
    {
        g_status = TEC_STATUS_COOLING;
    }
}

/* ==========================================
 * 11. Public data access
 * ========================================== */

uint8_t tec_get_duty(void)
{
    return g_duty;
}

tec_status_t tec_get_status(void)
{
    return g_status;
}

safety_mode_t tec_get_mode(void)
{
    return g_active_mode;
}

