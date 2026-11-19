/*
 * ThermoPal Part 1: two-NTC wiring test.
 * Target: ATmega328PB Xplained Mini, default 16 MHz clock, MPLAB X + XC8.
 * USB power only; no TEC, fan, buttons, displays, or 12 V hardware.
 *
 * PLATE NTC: PC0 / ADC0 / J203-1
 * FIN NTC:   PC1 / ADC1 / J203-2
 * UART0 TX:  PD1, connected on-board to mEDBG Virtual COM Port
 */

#define F_CPU 16000000UL

#include <xc.h>
#include <stdint.h>
#include <util/delay.h>

#define UART_BAUD_UBRR 103U   /* 9600 baud at 16 MHz, normal speed */
#define ADC_SAMPLES 16U

static void uart_init(void)
{
    UBRR0H = 0;
    UBRR0L = UART_BAUD_UBRR;
    UCSR0A = 0;
    UCSR0B = (1U << TXEN0);
    UCSR0C = (1U << UCSZ01) | (1U << UCSZ00); /* 8N1 */
}

static void uart_putc(char c)
{
    while ((UCSR0A & (1U << UDRE0)) == 0U) {
    }
    UDR0 = (uint8_t)c;
}

static void uart_puts(const char *s)
{
    while (*s != '\0') {
        uart_putc(*s++);
    }
}

static void uart_u16(uint16_t value)
{
    char digits[5];
    uint8_t count = 0;

    do {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    while (count != 0U) {
        uart_putc(digits[--count]);
    }
}

static void uart_delta(int16_t delta)
{
    if (delta < 0) {
        uart_putc('-');
        delta = (int16_t)-delta;
    } else {
        uart_putc('+');
    }
    uart_u16((uint16_t)delta);
}

static void adc_init(void)
{
    DDRC &= (uint8_t)~((1U << DDC0) | (1U << DDC1));
    PORTC &= (uint8_t)~((1U << PORTC0) | (1U << PORTC1));
    DIDR0 |= (1U << ADC0D) | (1U << ADC1D);

    ADMUX = (1U << REFS0); /* AVCC reference, ADC0 initially */
    ADCSRB = 0;
    ADCSRA = (1U << ADEN) | (1U << ADPS2) |
             (1U << ADPS1) | (1U << ADPS0); /* ADC clock 125 kHz */
}

static uint16_t adc_once(void)
{
    ADCSRA |= (1U << ADSC);
    while ((ADCSRA & (1U << ADSC)) != 0U) {
    }
    return ADC;
}

static uint16_t adc_read_average(uint8_t channel)
{
    uint32_t total = 0;
    uint8_t i;

    ADMUX = (uint8_t)((1U << REFS0) | (channel & 0x0FU));
    _delay_ms(3);
    (void)adc_once(); /* discard first reading after MUX change */

    for (i = 0; i < ADC_SAMPLES; ++i) {
        total += adc_once();
    }
    return (uint16_t)((total + ADC_SAMPLES / 2U) / ADC_SAMPLES);
}

static void print_sensor(const char *label, uint16_t reading,
                         uint16_t baseline)
{
    uart_puts(label);
    uart_putc('=');
    uart_u16(reading);
    uart_puts(" base=");
    uart_u16(baseline);
    uart_puts(" delta=");
    uart_delta((int16_t)reading - (int16_t)baseline);

    if (reading <= 3U) {
        uart_puts(" CHECK_LOW");
    } else if (reading >= 1020U) {
        uart_puts(" CHECK_HIGH");
    }
}

int main(void)
{
    uint16_t base_plate;
    uint16_t base_fin;

    uart_init();
    adc_init();

    uart_puts("\r\n=== PART 1: NTC TEST ===\r\n");
    uart_puts("PLATE=PC0, FIN=PC1; 9600 8N1; DTR on\r\n");
    uart_puts("Keep both sensors untouched for 2 seconds.\r\n");
    _delay_ms(2000);

    base_plate = adc_read_average(0U);
    base_fin = adc_read_average(1U);
    uart_puts("Baseline: PLATE=");
    uart_u16(base_plate);
    uart_puts(" FIN=");
    uart_u16(base_fin);
    uart_puts("\r\n");

    for (;;) {
        uint16_t plate = adc_read_average(0U);
        uint16_t fin = adc_read_average(1U);

        print_sensor("PLATE", plate, base_plate);
        uart_puts(" | ");
        print_sensor("FIN", fin, base_fin);
        uart_puts("\r\n");

        _delay_ms(500);
    }
}
