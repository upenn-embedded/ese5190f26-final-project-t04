#include "../buttons.h"
#include "../board.h"
#include "../safety_monitor.h"
#include "../state_machine.h"
#include "../tec_driver.h"
#include "../temp_control.h"

volatile unsigned failed_case;
static unsigned case_number;
static temperature_data_t measured = {
    .plate_centi_c = 3400, .fin_centi_c = 2800, .plate_valid = true, .fin_valid = true
};
static uint32_t simulated_ms;

temperature_data_t temperature_get(void)
{
    return measured;
}

bool temperature_all_valid(void)
{
    return measured.plate_valid && measured.fin_valid;
}

uint32_t timebase_millis(void)
{
    return simulated_ms;
}

void __attribute__((noinline, used)) test_done(void)
{
    for (;;) {
        __asm__ volatile ("nop");
    }
}

static void check(bool passed)
{
    ++case_number;
    if (!passed) {
        failed_case = case_number;
        test_done();
    }
}

static void target_sequence(thermal_mode_t mode, int16_t plate, const uint8_t *degrees, uint8_t size)
{
    settings_t settings = { .mode = mode };
    for (uint8_t i = 0; i < size; ++i) {
        check(settings_next_target(&settings, i == 0 ? plate : 2951));
        check(settings.target_centi == degrees[i] * 100);
    }
}

static void test_settings(void)
{
    const uint8_t heat34[] = {35, 40, 45, 50, 35, 40};
    const uint8_t heat20[] = {20, 25, 30, 35, 40, 45, 50, 20};
    const uint8_t cool34[] = {30, 25, 20, 15, 10, 5, 0, 30};
    const uint8_t cool20[] = {20, 15, 10, 5, 0, 20};
    target_sequence(MODE_HEATING, 3400, heat34, sizeof(heat34));
    target_sequence(MODE_HEATING, 2000, heat20, sizeof(heat20));
    target_sequence(MODE_COOLING, 3400, cool34, sizeof(cool34));
    target_sequence(MODE_COOLING, 2000, cool20, sizeof(cool20));

    settings_t settings = { .mode = MODE_HEATING };
    check(!settings_next_target(&settings, -1) && !settings.target_valid);
    check(!settings_next_target(&settings, 5001) && !settings.target_valid);
    check(settings_next_target(&settings, 2001) && settings.target_centi == 2500);
    settings_toggle_mode(&settings);
    check(!settings.target_valid);
    check(settings_next_target(&settings, 1999) && settings.target_centi == 1500);
}

static void test_debounce(void)
{
    const uint8_t released = _BV(MODE_BUTTON_BIT) | _BV(SET_BUTTON_BIT);
    const uint8_t set_down = _BV(MODE_BUTTON_BIT);
    BUTTON_PIN_REG = released;
    PINC = _BV(START_BUTTON_BIT);
    buttons_init(0);
    BUTTON_PIN_REG = set_down;
    check(buttons_poll(1) == 0);
    BUTTON_PIN_REG = released;
    check(buttons_poll(7) == 0);
    BUTTON_PIN_REG = set_down;
    check(buttons_poll(8) == 0);
    check(buttons_poll(27) == 0);
    check(buttons_poll(28) == BUTTON_SET);
    check(buttons_poll(2027) == 0);
    check(buttons_poll(2028) == BUTTON_SET_LONG);
    check(buttons_poll(4100) == 0);
    BUTTON_PIN_REG = released;
    check(buttons_poll(4101) == 0);
    check(buttons_poll(4121) == 0);
    BUTTON_PIN_REG = set_down;
    check(buttons_poll(4122) == 0);
    check(buttons_poll(4142) == BUTTON_SET);
    BUTTON_PIN_REG = released;
    PINC = 0;
    check(buttons_poll(4143) == 0);
    check(buttons_poll(4163) == BUTTON_START);
    check(buttons_poll(4164) == 0);
    PINC = _BV(START_BUTTON_BIT);
    check(buttons_poll(4165) == 0);
    check(buttons_poll(4185) == 0);
}

static void test_buttons_and_hold(void)
{
    system_t system = {0};
    temp_control_t control = {0};
    check(state_buttons(&system, BUTTON_START, measured) == ACTION_NONE && system.notice == UI_SELECT);
    temperature_data_t invalid = measured;
    invalid.fin_valid = false;
    check(state_buttons(&system, BUTTON_SET, invalid) == ACTION_NONE && !system.settings.target_valid);
    check(state_buttons(&system, BUTTON_SET | BUTTON_START, measured) == ACTION_NONE);
    check(system.settings.target_centi == 3500);
    check(state_buttons(&system, BUTTON_START, measured) == ACTION_START);
    system.state = STATE_RUNNING;
    check(state_buttons(&system, BUTTON_MODE | BUTTON_SET, measured) == ACTION_NONE);
    check(system.settings.mode == MODE_HEATING && system.settings.target_centi == 3500);

    temp_control_update(&control, &system.settings, 3400);
    check(control.demand && !control.at_target);
    temp_control_update(&control, &system.settings, 3500);
    check(!control.demand && control.at_target && system.state == STATE_RUNNING);
    temp_control_update(&control, &system.settings, 3451);
    check(!control.demand);
    temp_control_update(&control, &system.settings, 3450);
    check(control.demand);
    temp_control_update(&control, &system.settings, 3600);
    check(!control.demand && !control.at_target);
    check(state_buttons(&system, BUTTON_START, measured) == ACTION_STOP);

    system.state = STATE_OFF;
    check(state_buttons(&system, BUTTON_START, measured) == ACTION_START);
    (void)state_buttons(&system, BUTTON_MODE, measured);
    check(!system.settings.target_valid && system.settings.mode == MODE_COOLING);
    (void)state_buttons(&system, BUTTON_SET, measured);
    check(system.settings.target_centi == 3000);
    temp_control_update(&control, &system.settings, 3200);
    check(control.demand);
    temp_control_update(&control, &system.settings, 3000);
    check(!control.demand && control.at_target);
    temp_control_update(&control, &system.settings, 3049);
    check(!control.demand);
    temp_control_update(&control, &system.settings, 3050);
    check(control.demand);

    state_enter_fault(&system);
    check(state_buttons(&system, BUTTON_START | BUTTON_SET_LONG, measured) == ACTION_NONE);
    check(state_buttons(&system, BUTTON_SET, measured) == ACTION_NONE);
    check(state_buttons(&system, BUTTON_SET_LONG, measured) == ACTION_RESET);
}

static void test_safety_and_reversal(void)
{
    safety_init();
    check(!safety_monitor_permits(MODE_HEATING));
    safety_monitor_update(true, MODE_HEATING, measured);
    check(safety_monitor_permits(MODE_HEATING));
    const int16_t fin = measured.fin_centi_c;
    measured.fin_centi_c = TEMP_LOW_STOP_CENTI_C;
    safety_monitor_update(true, MODE_HEATING, measured);
    check(safety_monitor_faulted() && (safety_monitor_extra() & FAULT_FIN_COLD));
    check(!safety_monitor_reset(measured));
    measured.fin_centi_c = fin;
    safety_monitor_update(false, MODE_HEATING, measured);
    check(safety_monitor_reset(measured));
    measured.plate_centi_c = TEMP_HIGH_STOP_CENTI_C;
    safety_monitor_update(true, MODE_HEATING, measured);
    check(safety_get_faults() & SAFETY_FAULT_PLATE_HIGH);
    measured.plate_centi_c = 3400;
    safety_monitor_update(false, MODE_HEATING, measured);
    check(safety_monitor_reset(measured));
    simulated_ms += SAFETY_MAX_AGE_MS + 1;
    check(safety_get_faults() & SAFETY_FAULT_TIMEOUT);
    safety_monitor_update(false, MODE_HEATING, measured);
    check(safety_monitor_reset(measured));

    tec_init();
    if (THERMOPAL_POWER_STAGE) {
        check(!tec_can_reverse(MODE_HEATING, measured, 999));
        check(tec_can_reverse(MODE_HEATING, measured, 1000));
        check(tec_off_verified(0, 1000));
        /* Inject sampled input values in the CPU simulator. */
        TEC_DIAG_PIN_REG = _BV(TEC_DIAGA_BIT) | _BV(TEC_DIAGB_BIT);
    } else {
        check(tec_can_reverse(MODE_HEATING, measured, 0));
    }
    tec_arm(1000);
    if (THERMOPAL_POWER_STAGE) {
        check(tec_check_power(605, 1039) == 0 && !tec_ready());
        tec_control(MODE_HEATING, true);
        check(tec_duty() == 0 && !(TCCR1A & _BV(COM1A1)));
        check(tec_check_power(605, 1040) == 0 && tec_ready());
    }
    tec_control(MODE_HEATING, true);
    check(tec_duty() == 1);
    tec_control(MODE_HEATING, false);
    check(tec_duty() == 0 && tec_ready());
    if (THERMOPAL_POWER_STAGE) {
        check(tec_check_power(0, 1050) == TEC_FAULT_VIN);
        TEC_DIAG_PIN_REG = _BV(TEC_DIAGA_BIT);
        check(tec_check_power(605, 1055) == TEC_FAULT_DIAG);
    }
    tec_stop(1100);
    check(tec_can_reverse(MODE_HEATING, measured, 1101));
    check(!tec_can_reverse(MODE_COOLING, measured, 2099));
    check(tec_can_reverse(MODE_COOLING, measured, 2100));
    measured.fin_centi_c = 4001;
    check(!tec_can_reverse(MODE_COOLING, measured, 2100));
    if (THERMOPAL_POWER_STAGE) {
        check(tec_check_power(605, 1150) == TEC_FAULT_VIN);
        check(tec_off_verified(0, 1150));
        tec_arm(1200);
        check(tec_check_power(0, 1299) == 0 && !tec_ready());
        check(tec_check_power(0, 1300) == TEC_FAULT_VIN);
    }
}

int main(void)
{
    test_settings();
    test_debounce();
    test_buttons_and_hold();
    test_safety_and_reversal();
    test_done();
}
