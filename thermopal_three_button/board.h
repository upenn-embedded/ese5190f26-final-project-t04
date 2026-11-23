#ifndef THERMOPAL_BOARD_H
#define THERMOPAL_BOARD_H

#include "../pinmap.h"
#include "../app_config.h"

/* Active pins come from ../pinmap.h; PC5 is not configured. */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#ifndef THERMOPAL_POWER_STAGE
#define THERMOPAL_POWER_STAGE 1
#endif

#if THERMOPAL_POWER_STAGE != 0 && THERMOPAL_POWER_STAGE != 1
#error "THERMOPAL_POWER_STAGE must be 0 or 1."
#endif

/* Switched 3 V across a 100k/33k divider, AVCC = 5.00 V.
 * PC2 is about 0.74 V (ADC 152) at 3.00 V; allow 2.7-3.3 V. */
#ifndef VIN_ADC_MIN
#define VIN_ADC_MIN 137u
#endif
#ifndef VIN_ADC_MAX
#define VIN_ADC_MAX 168u
#endif
#ifndef VIN_ADC_OFF_MAX
#define VIN_ADC_OFF_MAX 25u
#endif

#if VIN_ADC_OFF_MAX >= VIN_ADC_MIN || VIN_ADC_MIN > VIN_ADC_MAX || VIN_ADC_MAX > 1023
#error "Invalid VIN_SW thresholds."
#endif

/* Reverse this value if the dummy-load polarity test shows reversed wiring. */
#ifndef TEC_HEAT_INA_HIGH
#define TEC_HEAT_INA_HIGH 1
#endif

#ifndef TEC_MAX_DUTY_PCT
#define TEC_MAX_DUTY_PCT 20u
#endif
#if TEC_MAX_DUTY_PCT < 1 || TEC_MAX_DUTY_PCT > 50
#error "TEC duty limit must be 1 to 50 percent."
#endif

/* Landscape ST7735 160x128. Check the tab/offsets on the actual panel. */
#ifndef TFT_MADCTL
#define TFT_MADCTL 0xA0u
#endif
#ifndef TFT_X_OFFSET
#define TFT_X_OFFSET 0u
#endif
#ifndef TFT_Y_OFFSET
#define TFT_Y_OFFSET 0u
#endif

#endif
