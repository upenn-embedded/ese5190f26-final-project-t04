#include "board.h"
#include "touch.h"

/* The level must stay unchanged this long to count as a new state. */
/* 电平需保持不变达到此时长，才视为新的状态。 */
#define TOUCH_DEBOUNCE_MS 20u

/* Last sampled level, last accepted level, and when the sample changed. */
/* 最近一次采样电平、已确认的稳定电平，以及采样电平变化的时间。 */
static bool raw_touch;
static bool stable_touch;
static uint32_t changed_ms;

static bool touch_level(void)
{
    /* Convert the pin level to "touched" using the configured polarity. */
    /* 按配置的极性将引脚电平转换为“是否被触摸”。 */
    const bool high = (TOUCH_PIN_REG & _BV(TOUCH_BIT)) != 0;
    return TOUCH_ACTIVE_HIGH ? high : !high;
}

void touch_init(uint32_t now)
{
    /* A driven module output needs neither an MCU output nor its pull-up. */
    /* 模块输出为推挽驱动，单片机引脚设为输入且不开上拉。 */
    TOUCH_DDR &= (uint8_t)~_BV(TOUCH_BIT);
    TOUCH_PORT &= (uint8_t)~_BV(TOUCH_BIT);
    raw_touch = stable_touch = touch_level();
    changed_ms = now;
}

touch_event_t touch_poll(uint32_t now)
{
    /* Restart the debounce timer whenever the sampled level changes. */
    /* 采样电平一旦变化，就重新开始消抖计时。 */
    const bool touched = touch_level();
    if (touched != raw_touch) {
        raw_touch = touched;
        changed_ms = now;
    }
    /* Accept the new level after it has been steady for the debounce time. */
    /* 新电平稳定保持消抖时长后才被接受，并报告对应边沿。 */
    if (stable_touch != raw_touch && now - changed_ms >= TOUCH_DEBOUNCE_MS) {
        stable_touch = raw_touch;
        return stable_touch ? TOUCH_PRESSED : TOUCH_RELEASED;
    }
    return TOUCH_NONE;
}
