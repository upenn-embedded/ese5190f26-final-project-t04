/*
 * ThermoPal - main.c
 * ESE 5190 Final Project
 *
 * MCU: ATmega328PB
 * Clock: 16 MHz
 * Compiler: XC8 v3.10
 *
 * Current stage:
 * - UART debugging
 * - Timer2 1 ms timebase
 * - Dual NTC temperature measurement
 *
 * TEC power control is NOT enabled.
 */


/*
 * ThermoPal - main.c
 * ESE 5190 Final Project
 *
 * MCU: ATmega328PB
 * Clock: 16 MHz
 * Compiler: XC8 v3.10
 *
 * Hardware:
 * PLATE NTC -> PC0 / ADC0
 * FIN NTC   -> PC1 / ADC1
 *
 * Current stage:
 * - Dual NTC measurement
 * - Timer2 timebase
 * - UART temperature monitoring
 *
 * TEC / H-bridge NOT enabled.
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

/* ==========================================
 * Task periods
 * ========================================== */

#define NTC_SAMPLE_MS     5UL
#define TEMP_UPDATE_MS   50UL
#define UART_LOG_MS    1000UL

/* ==========================================
 * Print temperature without float printf
 *
 * Unit: 0.01 C
 * 2536 -> 25.36 C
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
 * UART logging
 * ========================================== */

static void log_temperature(void)
{
    temperature_data_t t = temperature_get();

    printf("TEMP,PLATE=");
    print_temp(t.plate_centi_c, t.plate_valid);

    printf(",FIN=");
    print_temp(t.fin_centi_c, t.fin_valid);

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
 * MAIN
 * ========================================== */

int main(void)
{
    /* Disable interrupts during initialization */
    cli();

    /* UART initialization */
    uart_init();

    /* Timer2: 1 ms timebase */
    timebase_init();

    /* ADC0 / ADC1 temperature sensors */
    temperature_init();

    /* Enable global interrupts */
    sei();

    printf("\r\n");
    printf("========================\r\n");
    printf(" THERMOPAL NTC TEST\r\n");
    printf("========================\r\n");

    printf("SYSTEM READY\r\n");
    printf("MODE: OFF\r\n");
    printf("PLATE: ADC0 / PC0\r\n");
    printf("FIN:   ADC1 / PC1\r\n");
    printf("SAMPLING: 200 Hz\r\n");
    printf("CONTROL: DISABLED\r\n\r\n");

    uint32_t now = timebase_millis();

    uint32_t last_sample = now;
    uint32_t last_update = now;
    uint32_t last_log = now;

    while (1)
    {
        now = timebase_millis();

        /* 1. Sample ADC every 5 ms */
        if ((uint32_t)(now - last_sample)
            >= NTC_SAMPLE_MS)
        {
            last_sample = now;

            temperature_sample_5ms();
        }

        /* 2. Calculate temperature every 50 ms */
        if ((uint32_t)(now - last_update)
            >= TEMP_UPDATE_MS)
        {
            last_update = now;

            temperature_update_50ms();
        }

        /* 3. UART output every 1000 ms */
        if ((uint32_t)(now - last_log)
            >= UART_LOG_MS)
        {
            last_log = now;

            log_temperature();
        }
    }

    return 0;
}


