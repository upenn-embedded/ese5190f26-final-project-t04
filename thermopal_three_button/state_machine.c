#include "state_machine.h"
#include "buttons.h"

button_action_t state_buttons(system_t *system, uint8_t events, temperature_data_t temp)
{
    if (system->state == STATE_FAULT) {
        if (events & BUTTON_MODE) {
            system->reset_armed = false;
            return ACTION_RESET_FORCE;
        }
        if (events & BUTTON_SET) {
            system->reset_armed = true;
        }
        if ((events & BUTTON_SET_LONG) && system->reset_armed) {
            system->reset_armed = false;
            return ACTION_RESET;
        }
        return ACTION_NONE;
    }
    if (system->state == STATE_RUNNING) {
        return (events & BUTTON_START) ? ACTION_STOP : ACTION_NONE;
    }
    /* Accept one event when buttons settle together: MODE, then SET, then START. */
    if (events & BUTTON_MODE) {
        settings_toggle_mode(&system->settings);
        system->notice = UI_NONE;
    } else if (events & BUTTON_SET) {
        if (!temp.plate_valid || !temp.fin_valid) {
            system->notice = UI_SENSOR;
        } else {
            system->notice = settings_next_target(&system->settings, temp.plate_centi_c) ?
                UI_NONE : UI_RANGE;
        }
    } else if (events & BUTTON_START) {
        if (!temp.plate_valid || !temp.fin_valid) {
            system->notice = UI_SENSOR;
        } else if (!settings_plate_in_range(temp.plate_centi_c)) {
            system->notice = UI_RANGE;
        } else if (!system->settings.target_valid) {
            system->notice = UI_SELECT;
        } else {
            return ACTION_START;
        }
    }
    return ACTION_NONE;
}

void state_enter_fault(system_t *system)
{
    if (system->state != STATE_FAULT) {
        system->reset_armed = false;
        system->notice = UI_NONE;
        system->state = STATE_FAULT;
    }
}
