#include "../timebase.h"

#include <avr/interrupt.h>
#include <avr/io.h>

/* Millisecond system clock from Timer2 in CTC mode. */
/* 由 Timer2 的 CTC 模式产生的毫秒系统时钟。 */
#define TIMER2_PRESCALER 64UL
#define TICKS_PER_SECOND 1000UL
#define TIMER2_COUNTS_PER_TICK (F_CPU / (TIMER2_PRESCALER * TICKS_PER_SECOND))

/* Reject clock settings that cannot give an exact 1 ms tick. */
/* 拒绝无法产生精确 1 ms 节拍的时钟设置。 */
#if !defined(F_CPU)
#error "Define F_CPU in the project settings."
#elif F_CPU % (TIMER2_PRESCALER * TICKS_PER_SECOND) != 0 || \
    TIMER2_COUNTS_PER_TICK < 1 || TIMER2_COUNTS_PER_TICK > 256
#error "Timer2 cannot generate an exact 1 ms tick with this F_CPU and prescaler."
#endif

/* Milliseconds since timebase_init(); wraps after about 49 days. */
/* 自 timebase_init() 起的毫秒数；约 49 天后回绕。 */
static volatile uint32_t ticks_ms;

ISR(TIMER2_COMPA_vect)
{
    /* One compare match per millisecond. / 每毫秒触发一次比较匹配。 */
    ++ticks_ms;
}

void timebase_init(void)
{
    /* Stop the timer while it is configured. / 配置期间先停止定时器。 */
    TCCR2B = 0;
    TCCR2A = _BV(WGM21);  /* CTC mode, compare pins disconnected. / CTC 模式，比较输出引脚断开。 */
    TCNT2 = 0;
    OCR2A = (uint8_t)(TIMER2_COUNTS_PER_TICK - 1UL);
    ticks_ms = 0;

    TIFR2 = _BV(OCF2A);   /* Clear any pending compare match. / 清除挂起的比较匹配标志。 */
    TIMSK2 = _BV(OCIE2A);
    TCCR2B = _BV(CS22);   /* Timer2 prescaler of 64. / Timer2 预分频 64。 */
}

uint32_t timebase_millis(void)
{
    /* Keep the ISR from changing the 32-bit value during an 8-bit AVR read. */
    /* 8 位 AVR 分多次读取 32 位值，读取期间禁止中断修改它。 */
    const uint8_t saved_sreg = SREG;
    cli();
    const uint32_t now_ms = ticks_ms;
    SREG = saved_sreg;
    return now_ms;
}
