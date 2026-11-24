#include "temp_control.h"

#define HYSTERESIS_CENTI 50

void temp_control_update(temp_control_t *control, const settings_t *settings, int16_t plate_centi)
{
    const int16_t error = settings->mode == MODE_HEATING ?
        settings->target_centi - plate_centi : plate_centi - settings->target_centi;
    control->target_reached = error <= 0;
    if (control->target_reached) {
        control->demand = false;
    } else if (error >= HYSTERESIS_CENTI) {
        control->demand = true;
    }
    control->at_target = error >= -HYSTERESIS_CENTI && error <= HYSTERESIS_CENTI;
}
