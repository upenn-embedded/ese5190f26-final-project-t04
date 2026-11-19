
/*
 * temperature.c
 * ThermoPal - Dual NTC Temperature Measurement
 *
 * MCU: ATmega328PB
 * Compiler: MPLAB XC8 AVR
 *
 * ADC0 (PC0): PLATE NTC
 * ADC1 (PC1): FIN NTC
 *
 * Divider:
 * 5V -- Pull-up resistor -- ADC node -- NTC -- GND
 */

#include <avr/io.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include "temperature.h"
#include "pinmap.h"
#include "app_config.h"
#include "ntc_calibration.h"

/* =====================================================
 * 1. Calibration adapter
 *
 * Defaults match the initial ThermoPal configuration.
 * If ntc_calibration.h uses different macro names,
 * map the existing calibration values to TEMP_* here.
 * ===================================================== */

#ifndef TEMP_PLATE_R25_OHM
#define TEMP_PLATE_R25_OHM          10000.0f
#endif

#ifndef TEMP_FIN_R25_OHM
#define TEMP_FIN_R25_OHM            10000.0f
#endif

#ifndef TEMP_PLATE_BETA_K
#define TEMP_PLATE_BETA_K           3950.0f
#endif

#ifndef TEMP_FIN_BETA_K
#define TEMP_FIN_BETA_K             3950.0f
#endif

/* Measured pull-up resistance; 0 means use 10k nominal */
#ifndef TEMP_PLATE_PULLUP_MEASURED_OHM
#define TEMP_PLATE_PULLUP_MEASURED_OHM  0.0f
#endif

#ifndef TEMP_FIN_PULLUP_MEASURED_OHM
#define TEMP_FIN_PULLUP_MEASURED_OHM    0.0f
#endif

#ifndef TEMP_PLATE_OFFSET_C
#define TEMP_PLATE_OFFSET_C         0.0f
#endif

#ifndef TEMP_FIN_OFFSET_C
#define TEMP_FIN_OFFSET_C           0.0f
#endif

#define NTC_NOMINAL_PULLUP_OHM      10000.0f
#define NTC_T25_K                   298.15f

/* ADC readings near either rail indicate possible fault */
#define TEMP_ADC_MIN_VALID          5U
#define TEMP_ADC_MAX_VALID          1018U

/* Broad physical plausibility range, not safety limits */
#define TEMP_MIN_PLAUSIBLE_C        (-40.0f)
#define TEMP_MAX_PLAUSIBLE_C        (125.0f)

/* =====================================================
 * 2. Internal state
 * ===================================================== */

static temperature_data_t g_temp;

static uint16_t g_plate_filtered_adc = 0;
static uint16_t g_fin_filtered_adc = 0;

static bool g_plate_filter_ready = false;
static bool g_fin_filter_ready = false;

static bool g_plate_raw_ok = false;
static bool g_fin_raw_ok = false;

/* =====================================================
 * 3. ADC driver
 * ===================================================== */

static uint16_t adc_read_channel(uint8_t channel)
{
    /* AVCC reference, right-adjusted 10-bit ADC */
    ADMUX = (uint8_t)((1U << REFS0) | (channel & 0x0FU));

    /* Discard first conversion after changing channel */
    ADCSRA |= (1U << ADSC);

    while (ADCSRA & (1U << ADSC))
    {
    }

    (void)ADC;

    /* Take the actual measurement */
    ADCSRA |= (1U << ADSC);

    while (ADCSRA & (1U << ADSC))
    {
    }

    return ADC;
}

/* =====================================================
 * 4. ADC filtering
 *
 * Exponential moving average:
 * filtered = (7 * previous + new) / 8
 * ===================================================== */

static void filter_adc(
    uint16_t raw,
    uint16_t *filtered,
    bool *ready,
    bool *raw_ok,
    bool *value_valid)
{
    if (raw < TEMP_ADC_MIN_VALID ||
        raw > TEMP_ADC_MAX_VALID)
    {
        *raw_ok = false;
        *value_valid = false;
        *ready = false;
        return;
    }

    *raw_ok = true;

    if (!(*ready))
    {
        *filtered = raw;
        *ready = true;
    }
    else
    {
        *filtered = (uint16_t)(
            (7UL * (*filtered) + raw + 4UL) / 8UL
        );
    }
}

/* =====================================================
 * 5. NTC resistance -> temperature
 *
 * R_NTC = R_PULLUP * ADC / (1023 - ADC)
 *
 * 1/T = 1/T25 + ln(R_NTC/R25)/Beta
 *
 * T_C = T_K - 273.15
 * ===================================================== */

static bool ntc_convert(
    uint16_t adc_value,
    float r25,
    float beta,
    float pullup,
    float offset_c,
    int16_t *result_centi_c)
{
    if (adc_value < TEMP_ADC_MIN_VALID ||
        adc_value > TEMP_ADC_MAX_VALID ||
        r25 <= 0.0f ||
        beta <= 0.0f ||
        pullup <= 0.0f)
    {
        return false;
    }

    float r_ntc =
        pullup * (float)adc_value /
        (1023.0f - (float)adc_value);

    float inverse_t =
        (1.0f / NTC_T25_K) +
        (logf(r_ntc / r25) / beta);

    if (!(inverse_t > 0.0f))
    {
        return false;
    }

    float temp_c =
        (1.0f / inverse_t) - 273.15f + offset_c;

    /* Reject implausible readings */
    if (!(temp_c >= TEMP_MIN_PLAUSIBLE_C &&
          temp_c <= TEMP_MAX_PLAUSIBLE_C))
    {
        return false;
    }

    /* Convert degrees C into centi-degrees C */
    float scaled = temp_c * 100.0f;

    if (scaled >= 0.0f)
    {
        scaled += 0.5f;
    }
    else
    {
        scaled -= 0.5f;
    }

    *result_centi_c = (int16_t)scaled;

    return true;
}

/* =====================================================
 * 6. Initialization
 * ===================================================== */

void temperature_init(void)
{
    /* PC0 and PC1 as analog inputs */
    DDRC &= (uint8_t)~(
        (1U << DDC0) |
        (1U << DDC1)
    );

    /* Disable internal pull-ups */
    PORTC &= (uint8_t)~(
        (1U << PORTC0) |
        (1U << PORTC1)
    );

    /* Disable digital input buffers */
    DIDR0 |= (1U << ADC0D) | (1U << ADC1D);

    /* AVCC voltage reference */
    ADMUX = (1U << REFS0);

    /*
     * Enable ADC.
     * Prescaler = 128
     * 16 MHz / 128 = 125 kHz ADC clock
     */
    ADCSRA =
        (1U << ADEN) |
        (1U << ADPS2) |
        (1U << ADPS1) |
        (1U << ADPS0);

    /* Reset readings */
    g_temp.plate_adc = 0;
    g_temp.fin_adc = 0;

    g_temp.plate_centi_c = 0;
    g_temp.fin_centi_c = 0;

    g_temp.plate_valid = false;
    g_temp.fin_valid = false;

    g_plate_filter_ready = false;
    g_fin_filter_ready = false;

    g_plate_raw_ok = false;
    g_fin_raw_ok = false;
}

/* =====================================================
 * 7. Sample both NTCs at 200 Hz
 * ===================================================== */

void temperature_sample_5ms(void)
{
    uint16_t plate_raw =
        adc_read_channel(PLATE_NTC_ADC_CH);

    uint16_t fin_raw =
        adc_read_channel(FIN_NTC_ADC_CH);

    g_temp.plate_adc = plate_raw;
    g_temp.fin_adc = fin_raw;

    filter_adc(
        plate_raw,
        &g_plate_filtered_adc,
        &g_plate_filter_ready,
        &g_plate_raw_ok,
        &g_temp.plate_valid
    );

    filter_adc(
        fin_raw,
        &g_fin_filtered_adc,
        &g_fin_filter_ready,
        &g_fin_raw_ok,
        &g_temp.fin_valid
    );
}

/* =====================================================
 * 8. Update temperatures at 20 Hz
 * ===================================================== */

void temperature_update_50ms(void)
{
    float plate_pullup =
        TEMP_PLATE_PULLUP_MEASURED_OHM;

    float fin_pullup =
        TEMP_FIN_PULLUP_MEASURED_OHM;

    if (plate_pullup <= 0.0f)
    {
        plate_pullup = NTC_NOMINAL_PULLUP_OHM;
    }

    if (fin_pullup <= 0.0f)
    {
        fin_pullup = NTC_NOMINAL_PULLUP_OHM;
    }

    /* PLATE temperature */
    if (g_plate_raw_ok && g_plate_filter_ready)
    {
        g_temp.plate_valid = ntc_convert(
            g_plate_filtered_adc,
            TEMP_PLATE_R25_OHM,
            TEMP_PLATE_BETA_K,
            plate_pullup,
            TEMP_PLATE_OFFSET_C,
            &g_temp.plate_centi_c
        );
    }
    else
    {
        g_temp.plate_valid = false;
    }

    /* FIN temperature */
    if (g_fin_raw_ok && g_fin_filter_ready)
    {
        g_temp.fin_valid = ntc_convert(
            g_fin_filtered_adc,
            TEMP_FIN_R25_OHM,
            TEMP_FIN_BETA_K,
            fin_pullup,
            TEMP_FIN_OFFSET_C,
            &g_temp.fin_centi_c
        );
    }
    else
    {
        g_temp.fin_valid = false;
    }
}

/* =====================================================
 * 9. Public data access
 * ===================================================== */

temperature_data_t temperature_get(void)
{
    return g_temp;
}

bool temperature_all_valid(void)
{
    return (
        g_temp.plate_valid &&
        g_temp.fin_valid
    );
}

