#ifndef THERMOPAL_BOARD_H
#define THERMOPAL_BOARD_H

#include "../pinmap.h"
#include "../app_config.h"

/* Three active-low buttons: PD2, PD3 and PC4. */
#define START_BUTTON_BIT PC4

#define TFT_DC_BIT PC3
#define TFT1_CS_BIT PB2
#define TFT2_CS_BIT PC5
#define TFT_MOSI_BIT PB3
#define TFT_SCK_BIT PB5

#ifndef THERMOPAL_POWER_STAGE
#define THERMOPAL_POWER_STAGE 0
#endif

#if THERMOPAL_POWER_STAGE != 0 && THERMOPAL_POWER_STAGE != 1
#error "THERMOPAL_POWER_STAGE must be 0 or 1."
#endif

/* 12 V across a 100k/33k divider, AVCC = 5.00 V. Tune from board readings. */
#ifndef VIN_ADC_MIN
#define VIN_ADC_MIN 579u
#endif
#ifndef VIN_ADC_MAX
#define VIN_ADC_MAX 640u
#endif
#ifndef VIN_ADC_OFF_MAX
#define VIN_ADC_OFF_MAX 100u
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
