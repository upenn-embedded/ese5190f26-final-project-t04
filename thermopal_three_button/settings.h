#ifndef THERMOPAL_SETTINGS_H
#define THERMOPAL_SETTINGS_H

/* User-selected thermal mode and target in centi-degrees Celsius. / 用户选择的冷热模式与目标温度，单位为摄氏度的百分之一。 */

#include <stdbool.h>
#include <stdint.h>

typedef enum { MODE_HEATING, MODE_COOLING } thermal_mode_t;

typedef struct {
    thermal_mode_t mode;
    bool target_valid;
    int16_t target_centi;
    /* First rounded target is the wrap-around point. / 首次取整的目标值也是循环回绕点。 */
    int16_t first_centi;
} settings_t;

/* Accept only a plate reading within the selectable range. / 仅接受处于可选范围的冷板温度。 */
bool settings_plate_in_range(int16_t plate_centi);
/* Change mode and require a new target selection. / 切换模式并要求重新选择目标。 */
void settings_toggle_mode(settings_t *settings);
/* Advance or initialize the target; false means plate is out of range. / 前进或初始化目标；返回 false 表示冷板超出范围。 */
bool settings_next_target(settings_t *settings, int16_t plate_centi);

#endif
