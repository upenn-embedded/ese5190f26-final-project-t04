#include "pinmap.h"
#include "uart.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdbool.h>
#include <stdint.h>

#define DEBOUNCE_MS 20UL

static volatile uint32_t ticks_ms;
static volatile uint8_t test_mode;

ISR(TIMER1_COMPA_vect)
{
    ++ticks_ms;
}

static void timer1_init(void)
{
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;

    // Timer1 compare match every 1 ms, with a prescaler of 64.
    OCR1A = (uint16_t)(F_CPU / 64UL / 1000UL - 1UL);
    TIFR1 = _BV(OCF1A);
    TIMSK1 = _BV(OCIE1A);
    TCCR1B = _BV(WGM12) | _BV(CS11) | _BV(CS10);
}

static uint32_t millis(void)
{
    const uint8_t saved_sreg = SREG;
    cli();
    const uint32_t now = ticks_ms;
    SREG = saved_sreg;
    return now;
}

static bool button_is_pressed(void)
{
    return (BUTTON_PIN_REG & _BV(MODE_BUTTON_BIT)) == 0;
}

int main(void)
{
    // Enable the internal pull-up on the MODE input.
    BUTTON_DDR &= (uint8_t)~_BV(MODE_BUTTON_BIT);
    BUTTON_PORT |= _BV(MODE_BUTTON_BIT);

    uart_init();
    timer1_init();
    sei();

    bool raw_pressed = button_is_pressed();
    bool stable_pressed = false;
    bool release_started = false;
    uint32_t raw_changed_ms = millis();
    uint32_t first_release_ms = 0;

    printf("READY\r\n");

    while (1) {
        const bool pressed = button_is_pressed();
        const uint32_t now_ms = millis();

        if (pressed != raw_pressed) {
            raw_pressed = pressed;
            raw_changed_ms = now_ms;

            if (stable_pressed && !pressed && !release_started) {
                first_release_ms = now_ms;
                release_started = true;
            }
        }

        if (raw_pressed == stable_pressed ||
            now_ms - raw_changed_ms < DEBOUNCE_MS) {
            continue;
        }

        stable_pressed = raw_pressed;
        if (stable_pressed) {
            release_started = false;
            continue;
        }

        // Change the test state before sending anything over UART.
        test_mode ^= 1u;
        const uint32_t latency_ms = millis() - first_release_ms;
        release_started = false;

        printf("MODE,%lu\r\n", (unsigned long)latency_ms);
    }
}
