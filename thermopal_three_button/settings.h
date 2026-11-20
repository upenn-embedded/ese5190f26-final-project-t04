#ifndef THERMOPAL_SETTINGS_H
#define THERMOPAL_SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { MODE_HEATING, MODE_COOLING } thermal_mode_t;

typedef struct {
    thermal_mode_t mode;
    bool target_valid;
    int16_t target_centi;
    int16_t first_centi;
} settings_t;

bool settings_plate_in_range(int16_t plate_centi);
void settings_toggle_mode(settings_t *settings);
bool settings_next_target(settings_t *settings, int16_t plate_centi);

#endif
