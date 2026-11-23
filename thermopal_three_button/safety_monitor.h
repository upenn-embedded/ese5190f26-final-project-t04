#ifndef THERMOPAL_SAFETY_MONITOR_H
#define THERMOPAL_SAFETY_MONITOR_H

#include "settings.h"
#include "../safety.h"
#include "../temperature.h"

enum {
    FAULT_VIN = 1u << 0,
    FAULT_DIAG = 1u << 1,
    FAULT_PLATE_COLD = 1u << 2,
    FAULT_FIN_COLD = 1u << 3
};

void safety_monitor_update(bool active, thermal_mode_t mode, temperature_data_t temp);
bool safety_monitor_permits(thermal_mode_t mode);
void safety_monitor_latch_power(uint8_t tec_faults);
uint8_t safety_monitor_extra(void);
bool safety_monitor_faulted(void);
bool safety_monitor_can_reset(temperature_data_t temp);
bool safety_monitor_reset(temperature_data_t temp);
void safety_monitor_force_reset(void);

#endif
