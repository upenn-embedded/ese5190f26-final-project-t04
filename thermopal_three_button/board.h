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

/* 0: 12 V H-bridge hardware. 1: 3 V bench with TEC directly on K1. */
#ifndef THERMOPAL_BENCH_NO_BRIDGE
#define THERMOPAL_BENCH_NO_BRIDGE 0
#endif

#if THERMOPAL_BENCH_NO_BRIDGE != 0 && THERMOPAL_BENCH_NO_BRIDGE != 1
#error "THERMOPAL_BENCH_NO_BRIDGE must be 0 or 1."
#endif
#if THERMOPAL_BENCH_NO_BRIDGE && !THERMOPAL_POWER_STAGE
#error "The no-bridge bench requires relay control."
#endif

/* 100k/33k divider, AVCC nominally 5 V. Verify on the selected hardware. */
#ifndef VIN_ADC_MIN
#define VIN_ADC_MIN (THERMOPAL_BENCH_NO_BRIDGE ? 95u : 579u)
#endif
#ifndef VIN_ADC_MAX
#define VIN_ADC_MAX (THERMOPAL_BENCH_NO_BRIDGE ? 168u : 640u)
#endif
#ifndef VIN_ADC_OFF_MAX
#define VIN_ADC_OFF_MAX (THERMOPAL_BENCH_NO_BRIDGE ? 25u : 100u)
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
