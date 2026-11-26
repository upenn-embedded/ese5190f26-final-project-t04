#include "buttons.h"
#include "board.h"

#include <stdbool.h>

/* Debounce interval and SET long-press threshold, in ms. / 消抖时间和 SET 长按阈值，单位毫秒。 */
#define DEBOUNCE_MS 20u
#define SET_HOLD_MS 2000u

/* Raw and stable levels are tracked separately. / 分别记录原始电平和消抖后的稳定电平。 */
typedef struct {
    bool raw;
    bool stable;
    uint32_t changed_ms;
} button_t;

static button_t mode_button, set_button, start_button;
static bool set_hold_pending;
static uint32_t set_pressed_ms;

/* Emit an event only when a pressed level has stayed stable long enough. */
/* 仅当按下电平持续达到消抖时间时产生事件。 */
static bool pressed_event(button_t *button, bool pressed, uint32_t now)
{
    if (pressed != button->raw) {
        button->raw = pressed;
        button->changed_ms = now;
    }
    if (button->stable != button->raw && now - button->changed_ms >= DEBOUNCE_MS) {
        button->stable = button->raw;
        return button->stable;
    }
    return false;
}

void buttons_init(uint32_t now)
{
    /* Inputs use pull-ups, so a low pin reads as pressed. / 输入启用上拉，因此低电平表示按下。 */
    const uint8_t port_d_mask = _BV(MODE_BUTTON_BIT) | _BV(SET_BUTTON_BIT);
    BUTTON_DDR &= (uint8_t)~port_d_mask;
    BUTTON_PORT |= port_d_mask;
    START_CANCEL_BUTTON_DDR &= (uint8_t)~_BV(START_CANCEL_BUTTON_BIT);
    START_CANCEL_BUTTON_PORT |= _BV(START_CANCEL_BUTTON_BIT);

    mode_button.raw = mode_button.stable = !(BUTTON_PIN_REG & _BV(MODE_BUTTON_BIT));
    set_button.raw = set_button.stable = !(BUTTON_PIN_REG & _BV(SET_BUTTON_BIT));
    start_button.raw = start_button.stable = !(START_CANCEL_BUTTON_PIN_REG & _BV(START_CANCEL_BUTTON_BIT));
    mode_button.changed_ms = set_button.changed_ms = start_button.changed_ms = now;
    set_hold_pending = false;
}

uint8_t buttons_poll(uint32_t now)
{
    /* MODE/SET share one port; START is read from its own port. / MODE/SET 共用端口；START 来自另一端口。 */
    uint8_t events = 0;
    const uint8_t pin_d = BUTTON_PIN_REG;
    if (pressed_event(&mode_button, !(pin_d & _BV(MODE_BUTTON_BIT)), now)) {
        events |= BUTTON_MODE;
    }
    if (pressed_event(&set_button, !(pin_d & _BV(SET_BUTTON_BIT)), now)) {
        events |= BUTTON_SET;
        set_hold_pending = true;
        set_pressed_ms = now;
    }
    if (pressed_event(&start_button, !(START_CANCEL_BUTTON_PIN_REG & _BV(START_CANCEL_BUTTON_BIT)), now)) {
        events |= BUTTON_START;
    }
    if (!set_button.stable) {
        /* Release cancels a pending hold. / 松开按键会取消待触发的长按。 */
        set_hold_pending = false;
    }
    if (set_hold_pending && set_button.raw && now - set_pressed_ms >= SET_HOLD_MS) {
        /* Report each long press once. / 每次长按只上报一次。 */
        events |= BUTTON_SET_LONG;
        set_hold_pending = false;
    }
    return events;
}
