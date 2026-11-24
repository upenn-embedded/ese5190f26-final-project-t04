#include "board.h"
#include "buttons.h"
#include "lcd.h"
#include "safety_monitor.h"
#include "tec_driver.h"
#include "temp_control.h"
#include "../timebase.h"
#include "../uart.h"

#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <stdio.h>

#define DISPLAY_PERIOD_MS 100u
#define RESET_RELEASE_TIMEOUT_MS 200u
#define FAN_COOLDOWN_STOP_CENTI_C 4000

typedef enum { RESET_IDLE, RESET_CHECK_POWER, RESET_CHECK_OFF } reset_phase_t;

static system_t system = { .settings.mode = MODE_HEATING, .state = STATE_OFF };
static temp_control_t control;
static bool temperature_ready;
static uint16_t vin_adc;
static reset_phase_t reset_phase;
static bool fault_acknowledged;
static uint8_t acknowledged_safety_faults;
static uint8_t acknowledged_extra_faults;
static uint32_t reset_off_ms;
static char uart_line[96];
static uint8_t uart_next;

/* Clear a watchdog reset before the C runtime and LCD startup. */
void watchdog_early_init(void) __attribute__((naked, used, section(".init3")));
void watchdog_early_init(void)
{
    MCUSR = 0;
    wdt_disable();
}

static void fan_start(void)
{
    if (THERMOPAL_POWER_STAGE) {
        FAN_PORT |= _BV(FAN_BIT);
    }
}

static void fan_service(temperature_data_t temp, uint32_t now)
{
    /* Keep a running fan on until a valid FIN reading confirms cooldown. */
    if (system.state != STATE_RUNNING && reset_phase == RESET_IDLE &&
        tec_off_verified(vin_adc, now) &&
        temp.fin_valid && temp.fin_centi_c <= FAN_COOLDOWN_STOP_CENTI_C) {
        FAN_PORT &= (uint8_t)~_BV(FAN_BIT);
    }
}

static void enter_fault(uint32_t now)
{
    tec_stop(now);
    control = (temp_control_t){0};
    fault_acknowledged = false;
    state_enter_fault(&system);
}

static bool bench_stop_at_target(uint32_t now)
{
    if (!THERMOPAL_BENCH_NO_BRIDGE || !control.target_reached) {
        return false;
    }
    safety_monitor_latch_power(TEC_FAULT_DIAG);
    enter_fault(now);
    return true;
}

static bool only_acknowledged_faults(void)
{
    return fault_acknowledged && system.state == STATE_OFF &&
        !(safety_get_faults() & (uint8_t)~acknowledged_safety_faults) &&
        !(safety_monitor_extra() & (uint8_t)~acknowledged_extra_faults);
}

static void evaluate_temperature(temperature_data_t temp, uint32_t now)
{
    safety_monitor_update(system.state == STATE_RUNNING, system.settings.mode, temp);
    if (safety_monitor_faulted()) {
        /* An explicitly requested relay-only recovery check is managed below. */
        if (system.state != STATE_FAULT && !only_acknowledged_faults()) {
            enter_fault(now);
        }
    }
}

static void finish_reset(temperature_data_t temp)
{
    system.notice = UI_NONE;
    reset_phase = RESET_IDLE;
    if (safety_monitor_reset(temp)) {
        system.state = STATE_OFF;
    }
}

static void check_power(temperature_data_t temp, uint32_t now)
{
    const uint8_t fault = tec_check_power(vin_adc, now);
    if (fault) {
        safety_monitor_latch_power(fault);
        if (only_acknowledged_faults()) {
            return;
        }
        system.notice = UI_NONE;
        reset_phase = RESET_IDLE;
        enter_fault(now);
        return;
    }
    if (reset_phase == RESET_IDLE) {
        if (system.notice == UI_RELAY_WAIT && tec_off_verified(vin_adc, now)) {
            system.notice = UI_NONE;
        }
        return;
    }
    if (!safety_monitor_can_reset(temp)) {
        tec_stop(now);
        reset_phase = RESET_IDLE;
        system.notice = UI_NONE;
    } else if (reset_phase == RESET_CHECK_POWER && tec_ready()) {
        tec_stop(now);
        reset_off_ms = now;
        reset_phase = RESET_CHECK_OFF;
    } else if (reset_phase == RESET_CHECK_OFF) {
        if (tec_off_verified(vin_adc, now)) {
            if (tec_diagnostics_ok()) {
                finish_reset(temp);
            } else {
                reset_phase = RESET_IDLE;
                system.notice = UI_NONE;
            }
        } else if (now - reset_off_ms >= RESET_RELEASE_TIMEOUT_MS) {
            reset_phase = RESET_IDLE;
            system.notice = UI_NONE;
        }
    }
}

static void handle_buttons(uint8_t events, temperature_data_t temp, uint32_t now)
{
    switch (state_buttons(&system, events, temp)) {
        case ACTION_START:
            if (!tec_can_reverse(system.settings.mode, temp, now)) {
                system.notice = UI_REVERSE;
                break;
            }
            if (!tec_off_verified(vin_adc, now)) {
                /* The relay may still be releasing after a cancel. Retry manually. */
                system.notice = UI_RELAY_WAIT;
                break;
            }
            if (!tec_diagnostics_ok()) {
                safety_monitor_latch_power(TEC_FAULT_DIAG);
                enter_fault(now);
                break;
            }
            if (fault_acknowledged) {
                safety_monitor_force_reset();
                fault_acknowledged = false;
            }
            safety_monitor_update(true, system.settings.mode, temp);
            if (!safety_monitor_permits(system.settings.mode)) {
                enter_fault(now);
                break;
            }
            control = (temp_control_t){0};
            temp_control_update(&control, &system.settings, temp.plate_centi_c);
            if (bench_stop_at_target(now)) {
                break;
            }
            fan_start();
            tec_arm(now);
            system.notice = UI_NONE;
            system.state = STATE_RUNNING;
            break;
        case ACTION_STOP:
            tec_stop(now);
            control = (temp_control_t){0};
            system.notice = UI_NONE;
            system.state = STATE_OFF;
            break;
        case ACTION_RESET: {
            if (reset_phase != RESET_IDLE || !safety_monitor_can_reset(temp) ||
                !tec_off_verified(vin_adc, now)) {
                break;
            }
            const uint8_t faults = safety_monitor_extra();
            if (THERMOPAL_BENCH_NO_BRIDGE && (faults & FAULT_DIAG)) {
                /* K1 powers the TEC directly on this bench. A reset must not pulse it. */
                finish_reset(temp);
            } else if (faults & (FAULT_VIN | FAULT_DIAG)) {
                /* Bench K1 can energize the TEC during the relay test. */
                if (THERMOPAL_BENCH_NO_BRIDGE) {
                    fan_start();
                }
                tec_arm(now);
                reset_phase = RESET_CHECK_POWER;
                system.notice = UI_RESET_WAIT;
            } else if (tec_diagnostics_ok()) {
                finish_reset(temp);
            }
            break;
        }
        case ACTION_RESET_FORCE:
            tec_stop(now);
            control = (temp_control_t){0};
            reset_phase = RESET_IDLE;
            acknowledged_safety_faults = safety_get_faults();
            acknowledged_extra_faults = safety_monitor_extra();
            safety_monitor_force_reset();
            fault_acknowledged = true;
            system.notice = UI_NONE;
            system.state = STATE_OFF;
            break;
        case ACTION_NONE:
            break;
    }
}

static void queue_log(temperature_data_t temp)
{
    /* Temperatures are centi-degrees C; valid bits are PLATE=1 and FIN=2. */
    const unsigned valid = (temp.plate_valid ? 1u : 0u) | (temp.fin_valid ? 2u : 0u);
    snprintf(uart_line, sizeof(uart_line), "T,%d,%d,%u,%u,%u,%d,%u,%u,%u,%u\r\n",
             temp.plate_centi_c, temp.fin_centi_c, valid, (unsigned)system.settings.mode,
             (unsigned)system.state, system.settings.target_valid ? system.settings.target_centi : -1,
             (unsigned)tec_duty(), (unsigned)safety_get_faults(),
             (unsigned)safety_monitor_extra(), vin_adc);
    uart_next = 0;
}

int main(void)
{
    FAN_PORT &= (uint8_t)~_BV(FAN_BIT);
    FAN_DDR |= _BV(FAN_BIT);
    tec_init();
    temperature_init();
    safety_init();
    uart_init();
    lcd_init();
    buttons_init(0);
    timebase_init();
    sei();
    wdt_enable(WDTO_60MS);

    uint32_t last_sample = 0;
    uint32_t last_control = 0;
    uint32_t last_display = 0;
    uint32_t last_log = 0;
    uint32_t last_vin = 0;
    bool display_dirty = true;
    temperature_data_t temp = {0};

    for (;;) {
        const uint32_t now = timebase_millis();
        const system_state_t previous_state = system.state;
        const ui_notice_t previous_notice = system.notice;
        /* Split the ADC work: read VIN one tick after the two NTC channels. */
        if (now - last_sample >= NTC_SAMPLE_PERIOD_MS) {
            last_sample = now;
            temperature_sample_5ms();
            temp = temperature_get();
            if (temperature_ready && (!temp.plate_valid || !temp.fin_valid)) {
                evaluate_temperature(temp, now);
            }
            wdt_reset();
        }
        bool control_due = now - last_control >= CONTROL_PERIOD_MS;
        if (control_due) {
            last_control = now;
            temperature_update_50ms();
            temperature_ready = true;
            temp = temperature_get();
            evaluate_temperature(temp, now);
        }
        if (last_vin != last_sample && now != last_sample) {
            last_vin = last_sample;
            vin_adc = tec_read_vin();
            check_power(temp, now);
        }

        const uint8_t events = buttons_poll(now);
        if (events) {
            handle_buttons(events, temp, now);
            display_dirty = true;
        }

        if (system.state == STATE_RUNNING && control_due) {
            if (!safety_monitor_permits(system.settings.mode)) {
                enter_fault(now);
            } else {
                temp_control_update(&control, &system.settings, temp.plate_centi_c);
                if (!bench_stop_at_target(now)) {
                    const bool direction_ok = tec_can_reverse(system.settings.mode, temp, now);
                    system.notice = direction_ok ? UI_NONE : UI_REVERSE;
                    tec_control(system.settings.mode, control.demand && direction_ok);
                }
            }
        }

        if (control_due) {
            fan_service(temp, now);
        }

        display_dirty |= previous_state != system.state || previous_notice != system.notice;
        if (display_dirty || now - last_display >= DISPLAY_PERIOD_MS) {
            last_display = now;
            display_dirty = false;
            lcd_update(&system, temp, temperature_ready, tec_ready(), control.at_target,
                       safety_get_faults(), safety_monitor_extra());
        }
        lcd_service();
        if (now - last_log >= UART_LOG_PERIOD_MS && uart_line[uart_next] == '\0') {
            last_log = now;
            queue_log(temp);
        }
        if (uart_line[uart_next] != '\0' && (UCSR0A & _BV(UDRE0))) {
            UDR0 = uart_line[uart_next++];
        }
    }
}
