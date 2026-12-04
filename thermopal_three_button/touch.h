#ifndef THERMOPAL_TOUCH_H
#define THERMOPAL_TOUCH_H

/* Touch module input on PB4 with debounced press and release events. */
/* PB4 上的触摸模块输入，输出消抖后的按下与松开事件。 */

#include <stdbool.h>
#include <stdint.h>

/* One stable edge per call at most. / 每次调用最多报告一个稳定边沿。 */
typedef enum { TOUCH_NONE, TOUCH_PRESSED, TOUCH_RELEASED } touch_event_t;

/* Configure PB4 as an input and seed the debounce state. */
/* 将 PB4 配置为输入并初始化消抖状态。 */
void touch_init(uint32_t now);
/* Debounce the module output and report a stable edge, if any. */
/* 对模块输出消抖，若有稳定边沿则返回该事件。 */
touch_event_t touch_poll(uint32_t now);

#endif
