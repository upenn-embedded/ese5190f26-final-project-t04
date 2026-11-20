
/*
 * ThermoPal - main_safety.c
 * ESE 5190 Final Project
 *
 * MCU: ATmega328PB
 * Clock: 16 MHz
 * Compiler: XC8 v3.10
 *
 * Version 3:
 * - Dual NTC measurement
 * - Safety monitoring
 * - Fault latching
 * - Non-blocking UART logging
 * - Sensor status and system state
 *
 * TEC power control remains disabled.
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

/* ==========================================
 * 1. Task periods
 * ========================================== */

#define NTC_SAMPLE_MS       5UL
#define TEMP_UPDATE_MS     50UL
#define UART_LOG_MS      1000UL

/* ==========================================
 * 2. Operating mode
 * ========================================== */

static safety_mode_t current_mode = SAFETY_MODE_OFF;

/* ==========================================
 * 3. UART transmit buffer
 * ========================================== */

#define TX_BUFFER_SIZE 112U

static char tx_buffer[TX_BUFFER_SIZE];

static uint8_t tx_length = 0U;
static uint8_t tx_position = 0U;

/* ==========================================
 * 4. Non-blocking UART service
 *
 * Send one character only when USART0
 * is ready. Never wait for transmission.
 * ========================================== */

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

/* ==========================================
 * 5. Format temperature
 *
 * Unit: 0.01 deg C
 * Example: 2536 -> "25.36"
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
 * 6. Determine sensor status
 * ========================================== */

static const char *get_sensor_status(
    temperature_data_t t)
{
    if (t.plate_valid && t.fin_valid)
    {
        return "OK";
    }

    return "SENSOR_FAULT";
}

/* ==========================================
 * 7. Determine system state
 * ========================================== */

static const char *get_system_state(
    uint8_t faults)
{
    if (faults != SAFETY_FAULT_NONE)
    {
        return "FAULT";
    }

    switch (current_mode)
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

/* ==========================================
 * 8. Startup message
 * ========================================== */

static void queue_startup_message(void)
{
    int n = snprintf(
        tx_buffer,
        sizeof(tx_buffer),
        "\r\nTHERMOPAL SAFETY TEST V3\r\n"
        "MODE=OFF\r\n"
        "TEC=DISABLED\r\n\r\n"
    );

    if (n > 0 && n < (int)sizeof(tx_buffer))
    {
        tx_position = 0U;
        tx_length = (uint8_t)n;
    }
}

/* ==========================================
 * 9. Build compact UART log
 *
 * P = PLATE temperature
 * F = FIN temperature
 * A0 = ADC0
 * A1 = ADC1
 * M = Fault mask
 * L = Fault latch
 * E = TEC enable permission
 * ========================================== */

static void queue_log(void)
{
    /* Do not overwrite an unfinished message */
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

    const char *status =
        get_sensor_status(t);

    const char *state =
        get_system_state(faults);

    int n = snprintf(
        tx_buffer,
        sizeof(tx_buffer),

        "P=%s,F=%s,A0=%u,A1=%u,"
        "M=%u,L=%u,E=%u,"
        "STATUS=%s,STATE=%s\r\n",

        plate_string,
        fin_string,

        (unsigned int)t.plate_adc,
        (unsigned int)t.fin_adc,

        (unsigned int)faults,
        (unsigned int)latched,
        (unsigned int)allowed,

        status,
        state
    );

    /* Start transmission only if formatting
       completed without truncation. */

    if (n > 0 && n < (int)sizeof(tx_buffer))
    {
        tx_position = 0U;
        tx_length = (uint8_t)n;
    }
}

/* ==========================================
 * 10. MAIN
 * ========================================== */

int main(void)
{
    cli();

    /* Initialize existing UART driver */
    uart_init();

    /* Initialize Timer2 timebase */
    timebase_init();

    /* Initialize both NTC sensors */
    temperature_init();

    /* Initialize safety module */
    safety_init();

    sei();

    /* Queue startup information */
    queue_startup_message();

    uint32_t now = timebase_millis();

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
         * Task 1: ADC sampling
         * 200 Hz / 5 ms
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
         * 20 Hz / 50 ms
         * ---------------------------------- */

        if ((uint32_t)(now - last_update)
            >= TEMP_UPDATE_MS)
        {
            last_update = now;

            temperature_update_50ms();

            safety_update(current_mode);
        }

        now = timebase_millis();

        /* ----------------------------------
         * Task 3: Generate UART log
         * 1 Hz
         * ---------------------------------- */

        if ((uint32_t)(now - last_log)
            >= UART_LOG_MS)
        {
            last_log = now;

            queue_log();
        }

        /* ----------------------------------
         * Task 4: Non-blocking UART output
         * Runs every loop
         * ---------------------------------- */

        uart_service();

        /*
         * Future modules:
         *
         * buttons_update();
         * state_machine_update();
         * controller_update();
         * tec_driver_update();
         *
         * TEC remains disconnected.
         */
    }

    return 0;
}
