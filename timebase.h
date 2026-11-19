#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdint.h>

/* Start Timer2 from zero. Call once during startup, before sei(). */
void timebase_init(void);

/* Return elapsed milliseconds. Use unsigned subtraction to measure intervals. */
uint32_t timebase_millis(void);

#endif /* TIMEBASE_H */
