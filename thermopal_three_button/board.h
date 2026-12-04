#ifndef THERMOPAL_BOARD_H
#define THERMOPAL_BOARD_H

/* Shared pin map and build-time hardware limits. / 共用引脚映射及编译期硬件限制。 */

#include "../app_config.h"
#include "../pinmap.h"

/* Set to 0 if the touch module drives OUT low while touched. */
/* 若触摸模块在被触摸时将 OUT 拉低，请设为 0。 */
#ifndef TOUCH_ACTIVE_HIGH
#define TOUCH_ACTIVE_HIGH 1
#endif
#if TOUCH_ACTIVE_HIGH != 0 && TOUCH_ACTIVE_HIGH != 1
#error "TOUCH_ACTIVE_HIGH must be 0 or 1."
#endif

/* Active pins come from ../pinmap.h. / 实际使用的引脚定义来自 ../pinmap.h。 */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#ifndef THERMOPAL_POWER_STAGE
/* Enable the relay/H-bridge power stage. / 是否启用继电器及 H 桥功率级。 */
#define THERMOPAL_POWER_STAGE 1
#endif

#if THERMOPAL_POWER_STAGE != 0 && THERMOPAL_POWER_STAGE != 1
#error "THERMOPAL_POWER_STAGE must be 0 or 1."
#endif

/* 0: 12 V H-bridge; 1: 3 V bench with TEC on K1. / 0：12 V H 桥；1：TEC 直连 K1 的 3 V 台架。 */
#ifndef THERMOPAL_BENCH_NO_BRIDGE
#define THERMOPAL_BENCH_NO_BRIDGE 0
#endif

#if THERMOPAL_BENCH_NO_BRIDGE != 0 && THERMOPAL_BENCH_NO_BRIDGE != 1
#error "THERMOPAL_BENCH_NO_BRIDGE must be 0 or 1."
#endif
#if THERMOPAL_BENCH_NO_BRIDGE && !THERMOPAL_POWER_STAGE
#error "The no-bridge bench requires relay control."
#endif

/* VIN ADC limits use a 100k/33k divider and nominal 5 V AVCC; verify on hardware. */
/* VIN ADC 阈值基于 100k/33k 分压和标称 5 V AVCC；须在实际硬件上核实。 */
#ifndef VIN_ADC_MIN
#define VIN_ADC_MIN (THERMOPAL_BENCH_NO_BRIDGE ? 200u : 100u)
#endif
#ifndef VIN_ADC_MAX
#define VIN_ADC_MAX (THERMOPAL_BENCH_NO_BRIDGE ? 1000u : 1000u)
#endif
#ifndef VIN_ADC_OFF_MAX
#define VIN_ADC_OFF_MAX (THERMOPAL_BENCH_NO_BRIDGE ? 100u : 50u)
#endif

/* Allow the switched rail to decay after K1 opens before reporting a VIN fault. */
/* K1 断开后留出电源轨放电时间，之后才判定 VIN 故障。 */
#define TEC_VIN_DISCHARGE_TIMEOUT_MS (THERMOPAL_BENCH_NO_BRIDGE ? 300u : 2000u)

#if VIN_ADC_OFF_MAX >= VIN_ADC_MIN || VIN_ADC_MIN > VIN_ADC_MAX || VIN_ADC_MAX > 1023
#error "Invalid VIN_SW thresholds."
#endif

/* Reverse if the dummy-load polarity test shows opposite wiring. / 假负载极性测试若显示接线相反，则反转此值。 */
#ifndef TEC_HEAT_INA_HIGH
#define TEC_HEAT_INA_HIGH 1
#endif

#ifndef TEC_MAX_DUTY_PCT
/* Software cap for TEC PWM duty. / TEC PWM 占空比的软件上限。 */
#define TEC_MAX_DUTY_PCT 80u
#endif
#if TEC_MAX_DUTY_PCT < 1 || TEC_MAX_DUTY_PCT > 80
#error "TEC duty limit must be 1 to 80 percent."
#endif

/* Landscape ST7735 160x128; confirm orientation and offsets on the panel. */
/* 横屏 ST7735 160x128；须在实际屏幕上确认方向和偏移。 */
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
