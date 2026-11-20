/*
/*
 * ThermoPal - main_tec_test.c
 * ESE 5190 Final Project
 *
 * MCU: ATmega328PB
 * Clock: 16 MHz
 * Compiler: XC8 v3.10
 *
 * Features:
 * - Dual NTC measurement
 * - Safety monitoring
 * - Timer1 PWM testing
 * - HEAT / COOL direction testing
 * - Duty cycle limiting
 * - Direction reversal protection
 * - Emergency stop testing
 * - Non-blocking UART logging
 *
 * BENCH TEST ONLY
 * TEC and 12V power must remain disconnected.
 */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "app_config.h"
#include "pinmap.h"
#include "ntc_calibration.h"

#include "uart.h"
#include "timebase.h"
#include "temperature.h"
#include "safety.h"
#include "tec_driver.h"

/* ==========================================
 * 1. Task periods
 * ========================================== */

#define NTC_SAMPLE_MS       5UL
#define TEMP_UPDATE_MS     50UL
#define UART_LOG_MS       500UL

/* ==========================================
 * 2. Test command
 * ========================================== */

static safety_mode_t current_mode =
    SAFETY_MODE_OFF;

static uint8_t requested_duty = 0U;

static bool emergency_sent = false;

/* ==========================================
 * 3. Non-blocking UART buffer
 * ========================================== */

#define TX_BUFFER_SIZE 192U

static char tx_buffer[TX_BUFFER_SIZE];

static uint8_t tx_length = 0U;
static uint8_t tx_position = 0U;

static void uart_service(void)
{
    if (tx_position >= tx_length)
    {
        return;
    }

    if ((UCSR0A & (1U << UDRE0)) != 0U)
    {
        UDR0 = (uint8_t)tx_buffer[tx_position];
        tx_position++;
    }
}

static void uart_commit(int n)
{
    if (n > 0 && n < (int)sizeof(tx_buffer))
    {
        tx_position = 0U;
        tx_length = (uint8_t)n;
    }
}

/* ==========================================
 * 4. Temperature formatting
 * ========================================== */

static void format_temp(
    char *buffer,
    uint8_t size,
    int16_t centi,
    bool valid)
{
    if (!valid)
    {
        snprintf(buffer, size, "INVALID");
        return;
    }

    int32_t value = (int32_t)centi;
    bool negative = (value < 0);

    if (negative)
    {
        value = -value;
    }

    snprintf(
        buffer,
        size,
        "%s%lu.%02u",
        negative ? "-" : "",
        (unsigned long)(value / 100L),
        (unsigned int)(value % 100L)
    );
}

/* ==========================================
 * 5. Mode and driver status names
 * ========================================== */

static const char *mode_name(safety_mode_t mode)
{
    switch (mode)
    {
        case SAFETY_MODE_OFF:
            return "OFF";

        case SAFETY_MODE_HEAT:
            return "HEAT";

        case SAFETY_MODE_COOL:
            return "COOL";

        default:
            return "UNKNOWN";
    }
}

static const char *driver_status_name(
    tec_status_t status)
{
    switch (status)
    {
        case TEC_STATUS_OFF:
            return "OFF";

        case TEC_STATUS_HEATING:
            return "HEATING";

        case TEC_STATUS_COOLING:
            return "COOLING";

        case TEC_STATUS_WAIT_REVERSE:
            return "WAIT_REVERSE";

        case TEC_STATUS_TEMP_BLOCKED:
            return "TEMP_BLOCKED";

        case TEC_STATUS_SAFETY_BLOCKED:
            return "SAFETY_BLOCKED";

        case TEC_STATUS_DRIVER_FAULT:
            return "DRIVER_FAULT";

        default:
            return "UNKNOWN";
    }
}

/* ==========================================
 * 6. Automatic driver test sequence
 *
 * No blocking delays.
 * ========================================== */

static void test_sequence(uint32_t elapsed)
{
    /* Test 1: Startup OFF */
    if (elapsed < 3000UL)
    {
        current_mode = SAFETY_MODE_OFF;
        requested_duty = 0U;
    }

    /* Test 2: HEAT at 25% */
    else if (elapsed < 8000UL)
    {
        current_mode = SAFETY_MODE_HEAT;
        requested_duty = 25U;
    }

    /* Test 3: Duty limiting */
    else if (elapsed < 13000UL)
    {
        current_mode = SAFETY_MODE_HEAT;
        requested_duty = 80U;
    }

    /* Test 4: Reverse from HEAT to COOL */
    else if (elapsed < 19000UL)
    {
        current_mode = SAFETY_MODE_COOL;
        requested_duty = 25U;
    }

    /* Test 5: Return to OFF */
    else if (elapsed < 22000UL)
    {
        current_mode = SAFETY_MODE_OFF;
        requested_duty = 0U;
    }

    /* Test 6: Restart HEAT */
    else if (elapsed < 27000UL)
    {
        current_mode = SAFETY_MODE_HEAT;
        requested_duty = 25U;
    }

    /* Test 7: Emergency stop */
    else if (elapsed < 30000UL)
    {
        current_mode = SAFETY_MODE_HEAT;
        requested_duty = 25U;
    }

    /* Test complete: Remain OFF */
    else
    {
        current_mode = SAFETY_MODE_OFF;
        requested_duty = 0U;
    }

    /* Trigger and latch emergency fault */
    if (elapsed >= 27000UL && !emergency_sent)
    {
        safety_emergency_stop();
        emergency_sent = true;
    }
}

/* ==========================================
 * 7. Startup information
 * ========================================== */

static void queue_startup(void)
{
    int n = snprintf(
        tx_buffer,
        sizeof(tx_buffer),

        "\r\nTHERMOPAL TEC DRIVER TEST\r\n"
        "PWM=10kHz, LIMIT=50%%\r\n"
        "AUTO TEST=30s\r\n"
        "LOGIC TEST ONLY\r\n"
        "12V POWER DISCONNECTED\r\n\r\n"
    );

    uart_commit(n);
}

/* ==========================================
 * 8. UART status logging
 *
 * T      = elapsed time in ms
 * P      = PLATE temperature
 * F      = FIN temperature
 * A0/A1  = raw ADC readings
 * CMD    = requested mode
 * REQ    = requested duty
 * PWM    = applied duty
 * DIR    = applied direction
 * M      = fault mask
 * L      = fault latch
 * E      = safety permission
 * STATUS = sensor status
 * STATE  = system state
 * DRV    = driver status
 * ========================================== */

static void queue_log(uint32_t elapsed)
{
    /* Do not overwrite unfinished UART data */
    if (tx_position < tx_length)
    {
        return;
    }

    temperature_data_t t = temperature_get();

    bool allowed =
        safety_can_enable_tec(current_mode);

    uint8_t faults = safety_get_faults();

    bool latched =
        (faults != SAFETY_FAULT_NONE);

    bool driver_fault = tec_driver_fault();

    if (latched)
    {
        allowed = false;
    }

    char plate_string[12];
    char fin_string[12];

    format_temp(
        plate_string,
        sizeof(plate_string),
        t.plate_centi_c,
        t.plate_valid
    );

    format_temp(
        fin_string,
        sizeof(fin_string),
        t.fin_centi_c,
        t.fin_valid
    );

    const char *sensor_status =
        (t.plate_valid && t.fin_valid) ?
        "OK" : "SENSOR_FAULT";

    const char *system_state =
        (latched || driver_fault) ?
        "FAULT" : mode_name(current_mode);

    int n = snprintf(
        tx_buffer,
        sizeof(tx_buffer),

        "T=%lums,P=%s,F=%s,"
        "A0=%u,A1=%u,"
        "CMD=%s,REQ=%u%%,PWM=%u%%,DIR=%s,"
        "M=%u,L=%u,E=%u,"
        "STATUS=%s,STATE=%s,DRV=%s\r\n",

        (unsigned long)elapsed,

        plate_string,
        fin_string,

        (unsigned int)t.plate_adc,
        (unsigned int)t.fin_adc,

        mode_name(current_mode),

        (unsigned int)requested_duty,
        (unsigned int)tec_get_duty(),

        mode_name(tec_get_mode()),

        (unsigned int)faults,
        (unsigned int)latched,
        (unsigned int)allowed,

        sensor_status,
        system_state,

        driver_status_name(tec_get_status())
    );

    uart_commit(n);
}

/* ==========================================
 * 9. MAIN
 * ========================================== */

int main(void)
{
    cli();

    /* Initialize existing modules */
    uart_init();

    timebase_init();

    temperature_init();

    safety_init();

    /* Initialize Timer1 and H-bridge GPIO */
    tec_init();

    /* Ensure initial PWM is zero */
    tec_force_off();

    sei();

    queue_startup();

    /* Initialize task timers */
    uint32_t now = timebase_millis();

    uint32_t start_ms = now;

    uint32_t last_sample = now;
    uint32_t last_update = now;
    uint32_t last_log = now;

    /* ======================================
     * Main superloop
     * ====================================== */

    while (1)
    {
        now = timebase_millis();

        /* ----------------------------------
         * Task 1: NTC sampling
         * 200 Hz
         * ---------------------------------- */

        if ((uint32_t)(now - last_sample)
            >= NTC_SAMPLE_MS)
        {
            last_sample = now;

            temperature_sample_5ms();
        }

        now = timebase_millis();

        /* ----------------------------------
         * Task 2: Temperature and Safety
         * 20 Hz
         * ---------------------------------- */

        if ((uint32_t)(now - last_update)
            >= TEMP_UPDATE_MS)
        {
            last_update = now;

            temperature_update_50ms();

            uint32_t elapsed =
                timebase_millis() - start_ms;

            /* Generate test mode and duty */
            test_sequence(elapsed);

            /* Evaluate safety for this mode */
            safety_update(current_mode);
        }

        /* ----------------------------------
         * Task 3: Update TEC driver
         *
         * Runs every loop for quick shutdown
         * and non-blocking direction reversal.
         * ---------------------------------- */

        tec_update(
            current_mode,
            requested_duty
        );

        now = timebase_millis();

        /* ----------------------------------
         * Task 4: UART logging
         * 2 Hz
         * ---------------------------------- */

        if ((uint32_t)(now - last_log)
            >= UART_LOG_MS)
        {
            last_log = now;

            queue_log(now - start_ms);
        }

        /* ----------------------------------
         * Task 5: Non-blocking UART
         * ---------------------------------- */

        uart_service();
    }

    return 0;
}
