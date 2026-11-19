#include "timebase.h"

#include <avr/interrupt.h>
#include <avr/io.h>

#define TIMER2_PRESCALER 64UL
#define TICKS_PER_SECOND 1000UL
#define TIMER2_COUNTS_PER_TICK (F_CPU / (TIMER2_PRESCALER * TICKS_PER_SECOND))

#if !defined(F_CPU)
#error "Define F_CPU in the project settings."
#elif F_CPU % (TIMER2_PRESCALER * TICKS_PER_SECOND) != 0 || \
    TIMER2_COUNTS_PER_TICK < 1 || TIMER2_COUNTS_PER_TICK > 256
#error "Timer2 cannot generate an exact 1 ms tick with this F_CPU and prescaler."
#endif

static volatile uint32_t ticks_ms;

ISR(TIMER2_COMPA_vect)
{
    ++ticks_ms;
}

void timebase_init(void)
{
    TCCR2B = 0;
    TCCR2A = _BV(WGM21);  /* CTC mode, with the compare pins disconnected. */
    TCNT2 = 0;
    OCR2A = (uint8_t)(TIMER2_COUNTS_PER_TICK - 1UL);
    ticks_ms = 0;

    TIFR2 = _BV(OCF2A);   /* Clear any pending compare match. */
    TIMSK2 = _BV(OCIE2A);
    TCCR2B = _BV(CS22);   /* Timer2 prescaler of 64. */
}

uint32_t timebase_millis(void)
{
    /* Keep the ISR from changing the 32-bit value during an 8-bit AVR read. */
    const uint8_t saved_sreg = SREG;
    cli();
    const uint32_t now_ms = ticks_ms;
    SREG = saved_sreg;
    return now_ms;
}

