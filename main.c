/*
 * File:   main.c
 * Author: gaoqi
 *
 * Created on November 18, 2026, 6:45 PM
 */

/*
 * ThermoPal - main.c
 * ESE 5190 Final Project
 *
 * MCU: ATmega328PB
 * Clock: 16 MHz
 * Compiler: XC8 v3.10
 *
 * Current stage:
 * - Dual NTC temperature measurement
 * - Timer2 1 ms timebase
 * - Safety monitoring and fault latch
 * - UART debugging
 *
 * TEC / H-bridge control NOT enabled.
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

#define NTC_SAMPLE_MS     5UL
#define TEMP_UPDATE_MS   50UL
#define UART_LOG_MS    1000UL

/* ==========================================
 * 2. Current operating mode
 *
 * Keep OFF during hardware testing.
 * ========================================== */

static safety_mode_t current_mode = SAFETY_MODE_OFF;

/* ==========================================
 * 3. Print temperature
 *
 * Temperature unit: 0.01 deg C
 * Example: 2536 -> 25.36 C
 * ========================================== */

static void print_temp(int16_t centi, bool valid)
{
    if (!valid)
    {
        printf("INVALID");
        return;
    }

    int32_t value = (int32_t)centi;

    if (value < 0)
    {
        printf("-");
        value = -value;
    }

    printf("%lu.%02u",
           (unsigned long)(value / 100L),
           (unsigned int)(value % 100L));
}

/* ==========================================
 * 4. UART temperature logging
 * ========================================== */

static void log_temperature(void)
{
    temperature_data_t t = temperature_get();

    printf("TEMP,PLATE=");

    print_temp(
        t.plate_centi_c,
        t.plate_valid
    );

    printf(",FIN=");

    print_temp(
        t.fin_centi_c,
        t.fin_valid
    );

    printf(",ADC0=%u",
           (unsigned int)t.plate_adc);

    printf(",ADC1=%u",
           (unsigned int)t.fin_adc);

    if (temperature_all_valid())
    {
        printf(",STATUS=OK\r\n");
    }
    else
    {
        printf(",STATUS=SENSOR_FAULT\r\n");
    }
}

/* ==========================================
 * 5. UART safety logging
 * ========================================== */

static void log_safety(void)
{
    uint8_t faults = safety_get_faults();

    bool tec_allowed =
        safety_can_enable_tec(current_mode);

    printf("SAFETY,FAULT_MASK=%u",
           (unsigned int)faults);

    printf(",FAULT_LATCHED=%u",
           (unsigned int)safety_is_faulted());

    printf(",TEC_ALLOWED=%u\r\n",
           (unsigned int)tec_allowed);

    /* Print fault details */
    if (faults != SAFETY_FAULT_NONE)
    {
        printf("FAULT_DETAIL:");

        if (faults & SAFETY_FAULT_SENSOR)
        {
            printf(" SENSOR");
        }

        if (faults & SAFETY_FAULT_PLATE_HIGH)
        {
            printf(" PLATE_HIGH");
        }

        if (faults & SAFETY_FAULT_FIN_HIGH)
        {
            printf(" FIN_HIGH");
        }

        if (faults & SAFETY_FAULT_PLATE_LOW)
        {
            printf(" PLATE_LOW");
        }

        if (faults & SAFETY_FAULT_EMERGENCY)
        {
            printf(" EMERGENCY");
        }

        if (faults & SAFETY_FAULT_MODE)
        {
            printf(" MODE");
        }

        if (faults & SAFETY_FAULT_TIMEOUT)
        {
            printf(" TIMEOUT");
        }

        printf("\r\n");
    }
}

/* ==========================================
 * 6. MAIN
 * ========================================== */

int main(void)
{
    /* Disable global interrupts */
    cli();

    /* UART initialization */
    uart_init();

    /* Timer2: 1 ms system timebase */
    timebase_init();

    /* ADC0 / ADC1 temperature sensors */
    temperature_init();

    /* Initialize Safety Module */
    safety_init();

    /* Enable global interrupts */
    sei();

    /* Startup messages */
    printf("\r\n");
    printf("========================\r\n");
    printf(" THERMOPAL SAFETY TEST\r\n");
    printf("========================\r\n");

    printf("SYSTEM READY\r\n");
    printf("MODE: OFF\r\n");

    printf("PLATE: ADC0 / PC0\r\n");
    printf("FIN:   ADC1 / PC1\r\n");

    printf("NTC SAMPLING: 200 Hz\r\n");
    printf("TEMP UPDATE: 20 Hz\r\n");
    printf("SAFETY UPDATE: 20 Hz\r\n");

    printf("HIGH LIMIT: 55 C\r\n");
    printf("LOW LIMIT: 18 C (COOL)\r\n");

    printf("TEC CONTROL: DISABLED\r\n\r\n");

    /* Initialize task timers */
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
         * Task 1: ADC sampling - 200 Hz
         * ---------------------------------- */

        if ((uint32_t)(now - last_sample)
            >= NTC_SAMPLE_MS)
        {
            last_sample = now;

            temperature_sample_5ms();
        }

        /* ----------------------------------
         * Task 2: Temperature + Safety
         *
         * 20 Hz / every 50 ms
         * ---------------------------------- */

        if ((uint32_t)(now - last_update)
            >= TEMP_UPDATE_MS)
        {
            last_update = now;

            /* Update temperature measurements */
            temperature_update_50ms();

            /* Evaluate safety conditions */
            safety_update(current_mode);
        }

        /* ----------------------------------
         * Task 3: UART logging - 1 Hz
         * ---------------------------------- */

        if ((uint32_t)(now - last_log)
            >= UART_LOG_MS)
        {
            last_log = now;

            log_temperature();

            log_safety();

            printf("\r\n");
        }

        /*
         * Future modules:
         *
         * buttons_update();
         * state_machine_update();
         * controller_update();
         * tec_driver_update();
         *
         * TEC hardware output remains disabled.
         */
    }

    return 0;
}


