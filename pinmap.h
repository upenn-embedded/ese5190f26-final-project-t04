/* 
 * File:   pinmap.h
 * Author: gaoqi
 *
 * Created on November 18, 2026, 6:17 PM
 */

#ifndef PINMAP_H
#define PINMAP_H

#include <avr/io.h>

/* ADC channels on Port C. */
#define PLATE_NTC_ADC_CH  0u  /* PC0 / ADC0 */
#define FIN_NTC_ADC_CH    1u  /* PC1 / ADC1 */
#define VIN_SW_ADC_CH     2u  /* PC2 / ADC2, switched supply sense */

/* Active-low MODE and SET buttons. */
#define BUTTON_DDR        DDRD
#define BUTTON_PORT       PORTD
#define BUTTON_PIN_REG    PIND
#define MODE_BUTTON_BIT   PORTD2
#define SET_BUTTON_BIT    PORTD3

/* Relay RUN and Timer1 PWM outputs on Port B. */
#define RELAY_RUN_DDR     DDRB
#define RELAY_RUN_PORT    PORTB
#define RELAY_RUN_BIT     PORTB0
#define TEC_PWM_DDR       DDRB
#define TEC_PWM_PORT      PORTB
#define TEC_PWM_BIT       PORTB1  /* PB1 / OC1A */

/* H-bridge direction outputs and diagnostic inputs on Port D. */
#define TEC_DIR_DDR       DDRD
#define TEC_DIR_PORT      PORTD
#define TEC_INA_BIT       PORTD4
#define TEC_INB_BIT       PORTD5
#define TEC_DIAG_DDR      DDRD
#define TEC_DIAG_PIN_REG  PIND
#define TEC_DIAGA_BIT     PORTD6  /* ENA/DIAGA */
#define TEC_DIAGB_BIT     PORTD7  /* ENB/DIAGB */

#endif /* PINMAP_H */
