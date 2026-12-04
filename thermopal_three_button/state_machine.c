#include "state_machine.h"
#include "buttons.h"

button_action_t state_buttons(system_t *system, uint8_t events, temperature_data_t temp)
{
    /* In fault state, START/CANCEL confirms stop; MODE acknowledges; holding SET requests reset. */
    /* 故障状态下 START/CANCEL 确认停止，MODE 确认故障，长按 SET 请求复位。 */
    if (system->state == STATE_FAULT) {
        if (events & BUTTON_START) {
            system->reset_armed = false;
            return ACTION_CANCEL_FAULT;
        }
        if (events & BUTTON_MODE) {
            system->reset_armed = false;
            return ACTION_RESET_FORCE;
        }
        if (events & BUTTON_SET) {
            system->reset_armed = true;
        }
        if ((events & BUTTON_SET_LONG) && system->reset_armed) {
            system->reset_armed = false;
            return ACTION_RESET;
        }
        return ACTION_NONE;
    }
    if (system->state == STATE_RUNNING) {
        /* Only START can stop an active run. / 运行期间只有 START 可停止。 */
        return (events & BUTTON_START) ? ACTION_STOP : ACTION_NONE;
    }
    /* Accept one simultaneous event: MODE, then SET, then START. */
    /* 多键同时稳定时只处理一个事件，优先级为 MODE、SET、START。 */
    if (events & BUTTON_MODE) {
        settings_toggle_mode(&system->settings);
        system->notice = UI_NONE;
    } else if (events & BUTTON_SET) {
        if (!temp.plate_valid || !temp.fin_valid) {
            system->notice = UI_SENSOR;
        } else {
            system->notice = settings_next_target(&system->settings, temp.plate_centi_c) ?
                UI_NONE : UI_RANGE;
        }
    } else if (events & BUTTON_START) {
        /* Starting requires healthy sensors, valid range, and a selected target. */
        /* 启动要求传感器正常、温度在范围内且目标已选定。 */
        if (!temp.plate_valid || !temp.fin_valid) {
            system->notice = UI_SENSOR;
        } else if (!settings_plate_in_range(temp.plate_centi_c)) {
            system->notice = UI_RANGE;
        } else if (!system->settings.target_valid) {
            system->notice = UI_SELECT;
        } else {
            return ACTION_START;
        }
    }
    return ACTION_NONE;
}

void state_enter_fault(system_t *system)
{
    /* Enter FAULT once; keep a CANCEL notice so the stop stays visible. */
    /* 只进入一次 FAULT；保留 CANCEL 提示，让停止信息继续显示。 */
    if (system->state != STATE_FAULT) {
        system->reset_armed = false;
        if (system->notice != UI_CANCEL) {
            system->notice = UI_NONE;
        }
        system->state = STATE_FAULT;
    }
}
