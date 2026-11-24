#ifndef THERMOPAL_TEMP_CONTROL_H
#define THERMOPAL_TEMP_CONTROL_H

#include "settings.h"

typedef struct {
    bool demand;
    bool at_target;
    bool target_reached;
} temp_control_t;

void temp_control_update(temp_control_t *control, const settings_t *settings, int16_t plate_centi);

#endif
