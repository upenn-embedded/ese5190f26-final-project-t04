/* 
 * File:   app_config.h
 * Author: gaoqi
 *
 * Created on November 18, 2026, 6:37 PM
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Schedule both NTC channels once per sample period. */
#define NTC_SAMPLE_HZ_PER_CHANNEL  200u
#define NTC_SAMPLE_PERIOD_MS      (1000u / NTC_SAMPLE_HZ_PER_CHANNEL)

#define CONTROL_LOOP_HZ           20u
#define CONTROL_PERIOD_MS         (1000u / CONTROL_LOOP_HZ)

#define TEC_PWM_HZ                10000u

/* UART status reporting rate. Serial baud rate is configured in uart.h. */
#define UART_LOG_HZ               1u
#define UART_LOG_PERIOD_MS        (1000u / UART_LOG_HZ)

/* Signed centi-degrees Celsius: 5500 means 55.00 C. */
/* Stop drive if either interface is at/above the high limit or below the low limit. */
#define TEMP_HIGH_STOP_CENTI_C    5500
#define TEMP_LOW_STOP_CENTI_C     1800

/* Keep drive off for at least this long before changing polarity. */
#define TEC_REVERSE_MIN_OFF_MS    1000u
/* Both valid interface readings must be within this inclusive range. */
#define TEC_REVERSE_MIN_CENTI_C   TEMP_LOW_STOP_CENTI_C
#define TEC_REVERSE_MAX_CENTI_C   4000

#endif /* APP_CONFIG_H */

