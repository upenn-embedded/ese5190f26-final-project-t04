#ifndef THERMOPAL_TEMP_CONTROL_H
#define THERMOPAL_TEMP_CONTROL_H

/* Thermostat demand and target indicators. / 恒温控制请求与目标状态标志。 */

#include "settings.h"

typedef struct {
    /* Demand retains its value inside the hysteresis band. / 在滞回区间内保持原有输出请求。 */
    bool demand;
    bool at_target;
    bool target_reached;
} temp_control_t;

/* Compare plate temperature against the selected target. / 将冷板温度与选定目标比较。 */
void temp_control_update(temp_control_t *control, const settings_t *settings, int16_t plate_centi);

#endif
