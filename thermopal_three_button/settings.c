#include "settings.h"

/* Target steps are 5 C; stored temperatures use 0.01 C units. / 目标每档 5 摄氏度；内部温度单位为 0.01 摄氏度。 */
#define TARGET_STEP 500
#define TARGET_MIN 0
#define TARGET_MAX 5000

bool settings_plate_in_range(int16_t plate_centi)
{
    /* Setting or starting requires the plate within 0-50 C. / 设定或启动要求加热板温度在 0-50 摄氏度内。 */
    return plate_centi >= TARGET_MIN && plate_centi <= TARGET_MAX;
}

void settings_toggle_mode(settings_t *settings)
{
    /* Switching mode clears the target, which must be chosen again. */
    /* 切换模式会清除目标温度，需要重新选择。 */
    settings->mode = settings->mode == MODE_HEATING ? MODE_COOLING : MODE_HEATING;
    settings->target_valid = false;
}

bool settings_next_target(settings_t *settings, int16_t plate_centi)
{
    /* Advance to the next 5 C target; refuse when the plate is out of range. */
    /* 前进到下一个 5 摄氏度目标；加热板温度超出范围时拒绝。 */
    if (!settings_plate_in_range(plate_centi)) {
        return false;
    }
    if (!settings->target_valid) {
        /* Heating rounds upward; cooling rounds downward. / 加热向上取整，制冷向下取整。 */
        const int16_t rounding = settings->mode == MODE_HEATING ? TARGET_STEP - 1 : 0;
        settings->first_centi = (plate_centi + rounding) / TARGET_STEP * TARGET_STEP;
        settings->target_centi = settings->first_centi;
        settings->target_valid = true;
    } else if (settings->mode == MODE_HEATING) {
        /* Wrap to the first target after the upper limit. / 到达上限后回到首次选定的目标。 */
        settings->target_centi = settings->target_centi == TARGET_MAX ?
            settings->first_centi : settings->target_centi + TARGET_STEP;
    } else {
        /* Cooling steps down and wraps at the lower limit. / 制冷逐档降低，到下限后回绕。 */
        settings->target_centi = settings->target_centi == TARGET_MIN ?
            settings->first_centi : settings->target_centi - TARGET_STEP;
    }
    return true;
}
