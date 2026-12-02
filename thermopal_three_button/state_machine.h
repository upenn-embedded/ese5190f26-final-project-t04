#ifndef THERMOPAL_STATE_MACHINE_H
#define THERMOPAL_STATE_MACHINE_H

/* Button-driven UI state and actions; hardware work is done by main.c. */
/* 按键驱动的界面状态与动作；硬件操作由 main.c 执行。 */

#include "settings.h"
#include "../temperature.h"

typedef enum { STATE_OFF, STATE_RUNNING, STATE_FAULT } system_state_t;
/* Short user notices shown on the TFT. / TFT 上显示的简短用户提示。 */
typedef enum {
    UI_NONE, UI_SENSOR, UI_SELECT, UI_RANGE, UI_REVERSE, UI_RELAY_WAIT, UI_RESET_WAIT,
    UI_CANCEL
} ui_notice_t;
typedef enum { ACTION_NONE, ACTION_START, ACTION_STOP, ACTION_CANCEL_FAULT,
               ACTION_RESET, ACTION_RESET_FORCE } button_action_t;

typedef struct {
    settings_t settings;
    system_state_t state;
    ui_notice_t notice;
    /* SET press must precede its long-press reset event. / 长按 SET 复位前必须先检测到 SET 按下。 */
    bool reset_armed;
} system_t;

/* Translate button events to an action and update UI state. / 将按键事件转为动作并更新界面状态。 */
button_action_t state_buttons(system_t *system, uint8_t events, temperature_data_t temp);
/* Enter a fault once and clear transient UI state. / 首次进入故障状态时清除临时界面状态。 */
void state_enter_fault(system_t *system);

#endif
