/* 
 * File:   temperature.h
 * Author: gaoqi
 *
 * Created on November 18, 2026, 7:37 PM
 */


#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include <stdint.h>
#include <stdbool.h>

/*
 * ThermoPal Temperature Module
 * MCU: ATmega328PB
 *
 * PLATE NTC: PC0 / ADC0
 * FIN NTC:   PC1 / ADC1
 *
 * Temperature unit: 0.01 deg C
 * Example: 2536 = 25.36 deg C
 */

typedef struct
{
    uint16_t plate_adc;
    uint16_t fin_adc;

    int16_t plate_centi_c;
    int16_t fin_centi_c;

    bool plate_valid;
    bool fin_valid;

} temperature_data_t;

/* Initialize ADC and temperature data */
void temperature_init(void);

/* Read both NTCs - call every 5 ms (200 Hz) */
void temperature_sample_5ms(void);

/* Convert ADC readings into temperature - every 50 ms */
void temperature_update_50ms(void);

/* Retrieve latest temperature measurements */
temperature_data_t temperature_get(void);

/* Return true only if both sensors are valid */
bool temperature_all_valid(void);

#endif


