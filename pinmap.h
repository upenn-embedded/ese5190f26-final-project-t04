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

/* Active-low buttons: MODE and SET on Port D, START/CANCEL on Port C. */
#define BUTTON_DDR        DDRD
#define BUTTON_PORT       PORTD
#define BUTTON_PIN_REG    PIND
#define MODE_BUTTON_BIT   PORTD2
#define SET_BUTTON_BIT    PORTD3
#define START_CANCEL_BUTTON_DDR      DDRC
#define START_CANCEL_BUTTON_PORT     PORTC
#define START_CANCEL_BUTTON_PIN_REG  PINC
#define START_CANCEL_BUTTON_BIT      PORTC4

/* One active ST7735 display on SPI0. */
#define TFT_SPI_DDR       DDRB
#define TFT_MOSI_BIT      PORTB3
#define TFT_SCK_BIT       PORTB5
#define TFT_DC_DDR        DDRC
#define TFT_DC_PORT       PORTC
#define TFT_DC_BIT        PORTC3
#define TFT1_CS_DDR       DDRB
#define TFT1_CS_PORT      PORTB
#define TFT1_CS_BIT       PORTB2

/* Touch module digital OUT on PB4 / J200-5. Keep OUT disconnected while using ISP. */
#define TOUCH_DDR         DDRB
#define TOUCH_PORT        PORTB
#define TOUCH_PIN_REG     PINB
#define TOUCH_BIT         PORTB4

/* Active-high signal to the fan MOSFET, PC5 on J200-10. */
#define FAN_DDR           DDRC
#define FAN_PORT          PORTC
#define FAN_BIT           PORTC5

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
