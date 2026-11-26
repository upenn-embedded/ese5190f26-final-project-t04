#include "temp_control.h"

/* 0.5 C hysteresis around the target. / 目标附近采用 0.5 摄氏度滞回。 */
#define HYSTERESIS_CENTI 50

void temp_control_update(temp_control_t *control, const settings_t *settings, int16_t plate_centi)
{
    /* Positive error means more heating or cooling is needed. / 正误差表示仍需继续加热或制冷。 */
    const int16_t error = settings->mode == MODE_HEATING ?
        settings->target_centi - plate_centi : plate_centi - settings->target_centi;
    control->target_reached = error <= 0;
    /* Stop at the target; restart only beyond the hysteresis threshold. */
    /* 达到目标即停止；只有误差超过滞回阈值才重新启动。 */
    if (control->target_reached) {
        control->demand = false;
    } else if (error >= HYSTERESIS_CENTI) {
        control->demand = true;
    }
    control->at_target = error >= -HYSTERESIS_CENTI && error <= HYSTERESIS_CENTI;
}
