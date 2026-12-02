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

/* Periodic UI refresh, reset timeout, and safe fan stop temperature. */
/* 界面刷新周期、复位超时及风扇安全停转温度。 */
#define DISPLAY_PERIOD_MS 100u
#if THERMOPAL_BENCH_NO_BRIDGE
#define RESET_RELEASE_TIMEOUT_MS 200u
#else
#define RESET_RELEASE_TIMEOUT_MS (TEC_VIN_DISCHARGE_TIMEOUT_MS + NTC_SAMPLE_PERIOD_MS)
#endif
#define FAN_COOLDOWN_STOP_CENTI_C 4000

typedef enum { RESET_IDLE, RESET_CHECK_POWER, RESET_CHECK_OFF } reset_phase_t;

/* Shared runtime state and fault acknowledgement snapshots. / 共用运行状态及故障确认时的位图快照。 */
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

/* Clear watchdog reset before C runtime and LCD startup. / 在 C 运行时及 LCD 启动前清除看门狗复位。 */
void watchdog_early_init(void) __attribute__((naked, used, section(".init3")));
void watchdog_early_init(void)
{
    MCUSR = 0;
    wdt_disable();
}

static void fan_start(void)
{
    /* Fan power is present only on power-stage builds. / 仅功率级版本控制风扇电源。 */
    if (THERMOPAL_POWER_STAGE) {
        FAN_PORT |= _BV(FAN_BIT);
    }
}

static void fan_service(temperature_data_t temp, uint32_t now)
{
    /* Keep the fan on until TEC power is verified off and FIN has cooled. */
    /* 先确认 TEC 供电已关闭且散热片降温，才停止风扇。 */
    if (system.state != STATE_RUNNING && reset_phase == RESET_IDLE &&
        tec_off_verified(vin_adc, now) &&
        temp.fin_valid && temp.fin_centi_c <= FAN_COOLDOWN_STOP_CENTI_C) {
        FAN_PORT &= (uint8_t)~_BV(FAN_BIT);
    }
}

static void enter_fault(uint32_t now)
{
    /* Remove TEC power before publishing the fault state. / 发布故障状态前先切断 TEC 电源。 */
    tec_stop(now);
    control = (temp_control_t){0};
    fault_acknowledged = false;
    state_enter_fault(&system);
}

static bool bench_stop_at_target(uint32_t now)
{
    /* Direct-relay bench cannot modulate TEC at target, so latch a stop. */
    /* 直连继电器台架无法在目标温度调制 TEC，因此锁定停机。 */
    if (!THERMOPAL_BENCH_NO_BRIDGE || !control.target_reached) {
        return false;
    }
    safety_monitor_latch_power(TEC_FAULT_DIAG);
    enter_fault(now);
    return true;
}

static bool only_acknowledged_faults(void)
{
    /* Ignore only faults explicitly acknowledged before relay recovery. */
    /* 继电器恢复检查期间仅忽略此前明确确认过的故障。 */
    return fault_acknowledged && system.state == STATE_OFF &&
        !(safety_get_faults() & (uint8_t)~acknowledged_safety_faults) &&
        !(safety_monitor_extra() & (uint8_t)~acknowledged_extra_faults);
}

static void evaluate_temperature(temperature_data_t temp, uint32_t now)
{
    /* New or unacknowledged safety faults immediately stop a run. */
    /* 新故障或未经确认的安全故障会立即停止运行。 */
    safety_monitor_update(system.state == STATE_RUNNING, system.settings.mode, temp);
    if (safety_monitor_faulted()) {
        /* Relay-only recovery is handled in check_power(). / 仅继电器恢复流程由 check_power() 处理。 */
        if (system.state != STATE_FAULT && !only_acknowledged_faults()) {
            enter_fault(now);
        }
    }
}

static void finish_reset(temperature_data_t temp)
{
    /* Leave FAULT only when all safety reset conditions pass. / 全部安全复位条件通过后才退出故障状态。 */
    system.notice = UI_NONE;
    reset_phase = RESET_IDLE;
    if (safety_monitor_reset(temp)) {
        system.state = STATE_OFF;
    }
}

static void check_power(temperature_data_t temp, uint32_t now)
{
    /* Validate VIN and relay diagnostics, including a requested recovery cycle. */
    /* 检查 VIN 和继电器诊断，也处理用户请求的恢复测试周期。 */
    const uint8_t fault = tec_check_power(vin_adc, now);
    if (fault) {
        safety_monitor_latch_power(fault);
        if (only_acknowledged_faults()) {
            return;
        }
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
        /* Abort recovery if temperatures become unsafe. / 温度不再安全时中止恢复流程。 */
        tec_stop(now);
        reset_phase = RESET_IDLE;
        system.notice = UI_NONE;
    } else if (reset_phase == RESET_CHECK_POWER && tec_ready()) {
        /* Once power rises, release relay and verify the supply falls. */
        /* 电源升起后释放继电器，再确认供电下降。 */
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
    /* UI actions are gated by hardware and safety checks here. / 界面动作在此通过硬件与安全条件检查。 */
    switch (state_buttons(&system, events, temp)) {
        case ACTION_START:
            if (!tec_can_reverse(system.settings.mode, temp, now)) {
                system.notice = UI_REVERSE;
                break;
            }
            if (!tec_off_verified(vin_adc, now)) {
                /* Relay may still be releasing; retry manually. / 继电器可能仍在释放，须手动重试。 */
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
            system.notice = UI_CANCEL;
            system.state = STATE_OFF;
            break;
        case ACTION_CANCEL_FAULT:
            tec_stop(now);
            control = (temp_control_t){0};
            reset_phase = RESET_IDLE;
            system.notice = UI_CANCEL;
            break;
        case ACTION_RESET: {
            /* A checked reset may test relay power only after off-state verification. */
            /* 经过检查的复位仅在确认断电后才可测试继电器供电。 */
            if (reset_phase != RESET_IDLE || !safety_monitor_can_reset(temp) ||
                !tec_off_verified(vin_adc, now)) {
                break;
            }
            const uint8_t faults = safety_monitor_extra();
            if (THERMOPAL_BENCH_NO_BRIDGE && (faults & FAULT_DIAG)) {
                /* Bench K1 directly powers TEC; reset must not pulse it. */
                /* 台架 K1 直接给 TEC 供电，复位时不能产生供电脉冲。 */
                finish_reset(temp);
            } else if (faults & (FAULT_VIN | FAULT_DIAG)) {
                /* Bench K1 can energize TEC during relay test. / 台架继电器测试可能给 TEC 通电。 */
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
            /* Acknowledge current faults while retaining them for later comparison. */
            /* 确认当前故障，同时保存故障位供后续比较。 */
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
    /* CSV temperatures are 0.01 C; valid bits are PLATE=1 and FIN=2. */
    /* CSV 温度单位为 0.01 摄氏度；有效位为 PLATE=1、FIN=2。 */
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
    /* Initialize outputs safely before enabling interrupts and watchdog. */
    /* 启用中断与看门狗前，先以安全状态初始化输出。 */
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
        /* Cooperative loop: each task runs briefly and returns. / 协作式主循环：每项任务短时间运行后返回。 */
        const uint32_t now = timebase_millis();
        const system_state_t previous_state = system.state;
        const ui_notice_t previous_notice = system.notice;
        /* Split ADC work: read VIN one tick after the two NTC channels. */
        /* 分散 ADC 工作：读取两个 NTC 通道后，下一时刻再读取 VIN。 */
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
            /* Filter temperatures and evaluate safety every control period. */
            /* 每个控制周期滤波温度并评估安全状态。 */
            last_control = now;
            temperature_update_50ms();
            temperature_ready = true;
            temp = temperature_get();
            evaluate_temperature(temp, now);
        }
        if (last_vin != last_sample && now != last_sample) {
            /* Avoid changing ADC mux in the same tick as NTC sampling. */
            /* 避免在 NTC 采样的同一时刻切换 ADC 通道。 */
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
            /* Safety gates demand before the TEC output is updated. */
            /* 更新 TEC 输出之前先以安全状态限制控制请求。 */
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
        /* Refresh on changes or periodically; draw work is spread by lcd_service(). */
        /* 状态变化或周期到达时刷新；lcd_service() 分批执行绘制。 */
        if (display_dirty || now - last_display >= DISPLAY_PERIOD_MS) {
            last_display = now;
            display_dirty = false;
            lcd_update(&system, temp, temperature_ready, tec_ready(),
                       tec_off_verified(vin_adc, now), control.at_target,
                       safety_get_faults(), safety_monitor_extra());
        }
        lcd_service();
        if (now - last_log >= UART_LOG_PERIOD_MS && uart_line[uart_next] == '\0') {
            last_log = now;
            queue_log(temp);
        }
        if (uart_line[uart_next] != '\0' && (UCSR0A & _BV(UDRE0))) {
            /* Send at most one byte per loop to avoid blocking control. */
            /* 每轮最多发送一个字节，避免阻塞控制逻辑。 */
            UDR0 = uart_line[uart_next++];
        }
    }
}
