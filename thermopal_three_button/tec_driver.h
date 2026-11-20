#ifndef THERMOPAL_TEC_DRIVER_H
#define THERMOPAL_TEC_DRIVER_H

#include "settings.h"
#include "../temperature.h"

enum { TEC_FAULT_VIN = 1u << 0, TEC_FAULT_DIAG = 1u << 1 };

void tec_init(void);
uint16_t tec_read_vin(void);
bool tec_can_reverse(thermal_mode_t mode, temperature_data_t temp, uint32_t now);
bool tec_off_verified(uint16_t vin, uint32_t now);
bool tec_diagnostics_ok(void);
void tec_arm(uint32_t now);
bool tec_ready(void);
uint8_t tec_check_power(uint16_t vin, uint32_t now);
void tec_control(thermal_mode_t mode, bool demand);
uint8_t tec_duty(void);
void tec_stop(uint32_t now);

#endif
