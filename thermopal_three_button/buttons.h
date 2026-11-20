#ifndef THERMOPAL_BUTTONS_H
#define THERMOPAL_BUTTONS_H

#include <stdint.h>

enum {
    BUTTON_MODE = 1u << 0,
    BUTTON_SET = 1u << 1,
    BUTTON_START = 1u << 2,
    BUTTON_SET_LONG = 1u << 3
};

void buttons_init(uint32_t now);
uint8_t buttons_poll(uint32_t now);

#endif
