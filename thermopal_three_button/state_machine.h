#ifndef THERMOPAL_STATE_MACHINE_H
#define THERMOPAL_STATE_MACHINE_H

#include "settings.h"
#include "../temperature.h"

typedef enum { STATE_OFF, STATE_RUNNING, STATE_FAULT } system_state_t;
typedef enum {
    UI_NONE, UI_SENSOR, UI_SELECT, UI_RANGE, UI_REVERSE, UI_RELAY_WAIT, UI_RESET_WAIT
} ui_notice_t;
typedef enum { ACTION_NONE, ACTION_START, ACTION_STOP, ACTION_RESET, ACTION_RESET_FORCE } button_action_t;

typedef struct {
    settings_t settings;
    system_state_t state;
    ui_notice_t notice;
    bool reset_armed;
} system_t;

button_action_t state_buttons(system_t *system, uint8_t events, temperature_data_t temp);
void state_enter_fault(system_t *system);

#endif
