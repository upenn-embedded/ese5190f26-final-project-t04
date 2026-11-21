#include "buttons.h"
#include "board.h"

#include <stdbool.h>

#define DEBOUNCE_MS 20u
#define SET_HOLD_MS 2000u

typedef struct {
    bool raw;
    bool stable;
    uint32_t changed_ms;
} button_t;

static button_t mode_button, set_button, start_button;
static bool set_hold_pending;
static uint32_t set_pressed_ms;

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
        set_hold_pending = false;
    }
    if (set_hold_pending && set_button.raw && now - set_pressed_ms >= SET_HOLD_MS) {
        events |= BUTTON_SET_LONG;
        set_hold_pending = false;
    }
    return events;
}
