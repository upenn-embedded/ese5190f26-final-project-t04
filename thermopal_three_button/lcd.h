#ifndef THERMOPAL_LCD_H
#define THERMOPAL_LCD_H

#include "state_machine.h"

void lcd_init(void);
void lcd_update(const system_t *system, temperature_data_t temp, bool temp_ready,
                bool power_ready, bool at_target, uint8_t faults, uint8_t extra_faults);
void lcd_service(void);

#endif
