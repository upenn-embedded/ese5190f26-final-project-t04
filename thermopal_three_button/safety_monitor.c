#include "safety_monitor.h"
#include "tec_driver.h"

static uint8_t extra_faults;

static safety_mode_t safety_mode(thermal_mode_t mode)
{
    return mode == MODE_HEATING ? SAFETY_MODE_HEAT : SAFETY_MODE_COOL;
}

void safety_monitor_update(bool active, thermal_mode_t mode, temperature_data_t temp)
{
    safety_update(active ? safety_mode(mode) : SAFETY_MODE_OFF);
    if (active && temp.plate_valid && temp.plate_centi_c <= TEMP_LOW_STOP_CENTI_C) {
        extra_faults |= FAULT_PLATE_COLD;
    }
    if (active && temp.fin_valid && temp.fin_centi_c <= TEMP_LOW_STOP_CENTI_C) {
        extra_faults |= FAULT_FIN_COLD;
    }
}

bool safety_monitor_permits(thermal_mode_t mode)
{
    return extra_faults == 0 && safety_can_enable_tec(safety_mode(mode));
}

void safety_monitor_latch_power(uint8_t tec_faults)
{
    if (tec_faults & TEC_FAULT_VIN) {
        extra_faults |= FAULT_VIN;
    }
    if (tec_faults & TEC_FAULT_DIAG) {
        extra_faults |= FAULT_DIAG;
    }
}

uint8_t safety_monitor_extra(void)
{
    return extra_faults;
}

bool safety_monitor_faulted(void)
{
    return extra_faults != 0 || safety_is_faulted();
}

bool safety_monitor_can_reset(temperature_data_t temp)
{
    return temp.plate_valid && temp.fin_valid &&
        temp.plate_centi_c < SAFETY_HIGH_RESET_CENTI &&
        temp.fin_centi_c < SAFETY_HIGH_RESET_CENTI &&
        (!(extra_faults & FAULT_PLATE_COLD) || temp.plate_centi_c > SAFETY_LOW_RESET_CENTI) &&
        (!(extra_faults & FAULT_FIN_COLD) || temp.fin_centi_c > SAFETY_LOW_RESET_CENTI);
}

bool safety_monitor_reset(temperature_data_t temp)
{
    if (!safety_monitor_can_reset(temp) || !safety_try_reset(SAFETY_MODE_OFF)) {
        return false;
    }
    extra_faults = 0;
    return true;
}

void safety_monitor_force_reset(void)
{
    safety_init();
    extra_faults = 0;
}
