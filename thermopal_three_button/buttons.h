#ifndef THERMOPAL_BUTTONS_H
#define THERMOPAL_BUTTONS_H

/* Debounced button events, including a one-shot SET hold. / 消抖后的按键事件，包括单次 SET 长按事件。 */

#include <stdint.h>

/* Bit flags returned by buttons_poll(). / buttons_poll() 返回的事件位标志。 */
enum {
    BUTTON_MODE = 1u << 0,
    BUTTON_SET = 1u << 1,
    BUTTON_START = 1u << 2,
    BUTTON_SET_LONG = 1u << 3
};

/* Configure active-low inputs and seed debounce state. / 配置低电平有效输入并初始化消抖状态。 */
void buttons_init(uint32_t now);
/* Poll with millisecond time; return newly detected presses. / 用毫秒时间轮询并返回新检测到的按下事件。 */
uint8_t buttons_poll(uint32_t now);

#endif
