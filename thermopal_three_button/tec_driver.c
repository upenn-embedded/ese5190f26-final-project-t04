#include "tec_driver.h"
#include "board.h"

/* Relay timing is measured from the last power-state transition. / 继电器定时从上次电源状态转换开始计算。 */
#define RELAY_SETTLE_MS 40u
#define RELAY_START_TIMEOUT_MS 100u
#define RELAY_RELEASE_MS 50u
/* Timer1 counts per PWM period, and the direction and DIAG pin masks. */
/* Timer1 每个 PWM 周期的计数值，以及方向和 DIAG 引脚掩码。 */
#define PWM_COUNTS (F_CPU / TEC_PWM_HZ)
#define DIRECTION_MASK (_BV(TEC_INA_BIT) | _BV(TEC_INB_BIT))
#define DIAG_MASK (_BV(TEC_DIAGA_BIT) | _BV(TEC_DIAGB_BIT))

#if F_CPU % TEC_PWM_HZ != 0 || PWM_COUNTS > 65535 || PWM_COUNTS < 100
#error "Timer1 cannot generate the required PWM at this F_CPU."
#endif

/* Relay power: off, waiting for VIN after closing, or verified ready. */
/* 继电器供电状态：关闭、吸合后等待 VIN、已确认就绪。 */
typedef enum { POWER_OFF, POWER_SETTLING, POWER_READY } power_t;
/* Track power transitions and the last commanded polarity. / 记录电源状态转换及上次输出极性。 */
static power_t power;
static uint32_t power_changed_ms;
static uint32_t last_off_ms;
static bool waiting_for_vin_decay;
static uint8_t duty_pct;
static bool direction_seen;
static thermal_mode_t last_direction;

static void pwm_off(void)
{
    /* Disconnect OC1A before zeroing duty to prevent a stray pulse. / 先断开 OC1A，再清零占空比，避免意外脉冲。 */
    TEC_PWM_PORT &= (uint8_t)~_BV(TEC_PWM_BIT);
    TCCR1A &= (uint8_t)~_BV(COM1A1);
    OCR1A = 0;
    duty_pct = 0;
}

void tec_init(void)
{
    /* Clear output latches before enabling output drivers. / 启用输出驱动前先清除端口锁存值。 */
    RELAY_RUN_PORT &= (uint8_t)~_BV(RELAY_RUN_BIT);
    TEC_PWM_PORT &= (uint8_t)~_BV(TEC_PWM_BIT);
    TEC_DIR_PORT &= (uint8_t)~DIRECTION_MASK;
    RELAY_RUN_DDR |= _BV(RELAY_RUN_BIT);
    TEC_PWM_DDR |= _BV(TEC_PWM_BIT);
    TEC_DIR_DDR |= DIRECTION_MASK;
    TEC_DIAG_DDR &= (uint8_t)~DIAG_MASK;
    TEC_DIR_PORT &= (uint8_t)~DIAG_MASK; /* Carrier supplies pull-ups. / 上拉电阻由载板提供。 */
    DDRC &= (uint8_t)~_BV(DDC2);
    PORTC &= (uint8_t)~_BV(PC2);
    DIDR0 |= _BV(ADC2D);

    TCCR1B = 0;
    TCCR1A = _BV(WGM11);
    TCNT1 = 0;
    ICR1 = PWM_COUNTS - 1u;
    pwm_off();
    /* Fast PWM, TOP = ICR1; connect OC1A only at positive duty. / 快速 PWM，TOP 为 ICR1；正占空比时才连接 OC1A。 */
    TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS10);
}

static uint16_t read_adc(void)
{
    /* Wait for one blocking ADC conversion. / 等待一次阻塞式 ADC 转换完成。 */
    ADCSRA |= _BV(ADSC);
    while (ADCSRA & _BV(ADSC)) {
    }
    return ADC;
}

uint16_t tec_read_vin(void)
{
    /* Discard the first conversion after switching from NTC channels. */
    /* 从 NTC 通道切换后丢弃首次转换结果。 */
    ADMUX = _BV(REFS0) | VIN_SW_ADC_CH;
    (void)read_adc();
    return read_adc();
}

bool tec_can_reverse(thermal_mode_t mode, temperature_data_t temp, uint32_t now)
{
    /* Reusing the known direction needs no reversal delay. / 沿用已知方向时无需等待换向间隔。 */
    if (direction_seen ? mode == last_direction : !THERMOPAL_POWER_STAGE) {
        return true;
    }
    /* After power-up/watchdog reset, prior polarity is unknown. / 上电或看门狗复位后，先前极性未知。 */
    return now - last_off_ms >= TEC_REVERSE_MIN_OFF_MS &&
        temp.plate_valid && temp.fin_valid;
}

bool tec_off_verified(uint16_t vin, uint32_t now)
{
    /* A command to turn off is insufficient until relay release and VIN decay. */
    /* 仅发出关闭命令还不够，还须等待继电器释放和 VIN 下降。 */
    return power == POWER_OFF &&
        (!THERMOPAL_POWER_STAGE ||
         (now - power_changed_ms >= RELAY_RELEASE_MS && vin <= VIN_ADC_OFF_MAX));
}

bool tec_diagnostics_ok(void)
{
    /* Both bridge DIAG lines must read high; builds without a bridge always pass. */
    /* H 桥两路 DIAG 都须为高电平；没有 H 桥的版本始终通过。 */
    return !THERMOPAL_POWER_STAGE || THERMOPAL_BENCH_NO_BRIDGE ||
        (TEC_DIAG_PIN_REG & DIAG_MASK) == DIAG_MASK;
}

void tec_arm(uint32_t now)
{
    /* Keep PWM off while the relay settles. / 继电器稳定期间保持 PWM 关闭。 */
    pwm_off();
    if (THERMOPAL_POWER_STAGE) {
        RELAY_RUN_PORT |= _BV(RELAY_RUN_BIT);
        power = POWER_SETTLING;
    } else {
        power = POWER_READY;
    }
    power_changed_ms = now;
}

bool tec_ready(void)
{
    /* True once VIN and DIAG have been verified after arming. / 吸合后 VIN 与 DIAG 均已确认时为真。 */
    return power == POWER_READY;
}

uint8_t tec_check_power(uint16_t vin, uint32_t now)
{
    /* OFF detects a stuck supply; SETTLING waits for VIN; READY checks continuously. */
    /* OFF 检查电源未断开；SETTLING 等待 VIN；READY 持续监测。 */
    if (!THERMOPAL_POWER_STAGE) {
        return 0;
    }
    const uint32_t elapsed = now - power_changed_ms;
    const bool vin_ok = vin >= VIN_ADC_MIN && vin <= VIN_ADC_MAX;
    if (power == POWER_OFF) {
        if (waiting_for_vin_decay) {
            if (tec_off_verified(vin, now) || elapsed >= TEC_VIN_DISCHARGE_TIMEOUT_MS) {
                waiting_for_vin_decay = false;
            } else {
                return 0;
            }
        }
        return elapsed >= RELAY_RELEASE_MS && vin > VIN_ADC_OFF_MAX ? TEC_FAULT_VIN : 0;
    }
    if (power == POWER_SETTLING) {
        /* Do not fault during the expected relay rise time. / 在继电器预期上升时间内不判故障。 */
        if (elapsed < RELAY_SETTLE_MS) {
            return 0;
        }
        if (!vin_ok) {
            return elapsed >= RELAY_START_TIMEOUT_MS ? TEC_FAULT_VIN : 0;
        }
        if (!tec_diagnostics_ok()) {
            return TEC_FAULT_DIAG;
        }
        power = POWER_READY;
        return 0;
    }
    uint8_t faults = vin_ok ? 0 : TEC_FAULT_VIN;
    if (!tec_diagnostics_ok()) {
        faults |= TEC_FAULT_DIAG;
    }
    return faults;
}

void tec_control(thermal_mode_t mode, bool demand)
{
    if (THERMOPAL_BENCH_NO_BRIDGE) {
        /* K1 powers the bench TEC; wiring fixes polarity. / K1 为台架 TEC 供电；极性由接线决定。 */
        if (tec_ready()) {
            direction_seen = true;
            last_direction = mode;
        }
        return;
    }
    if (!tec_ready() || !demand) {
        pwm_off();
        return;
    }
    if (duty_pct == 0) {
        /* Change bridge direction only before PWM starts. / 仅在 PWM 启动前改变 H 桥方向。 */
        direction_seen = true;
        last_direction = mode;
        if (THERMOPAL_POWER_STAGE) {
            const bool ina_high = (mode == MODE_HEATING) == (TEC_HEAT_INA_HIGH != 0);
            TEC_DIR_PORT = (TEC_DIR_PORT & (uint8_t)~DIRECTION_MASK) |
                (ina_high ? _BV(TEC_INA_BIT) : _BV(TEC_INB_BIT));
        }
    }
    if (duty_pct < TEC_MAX_DUTY_PCT) {
        /* Increase duty by one percentage point per control tick. / 每个控制周期增加一个百分点。 */
        ++duty_pct;
    }
    if (THERMOPAL_POWER_STAGE) {
        OCR1A = (uint32_t)PWM_COUNTS * duty_pct / 100u - 1u;
        TCCR1A |= _BV(COM1A1);
    }
}

uint8_t tec_duty(void)
{
    /* Current PWM duty in percent. / 当前 PWM 占空比（百分比）。 */
    return duty_pct;
}

void tec_stop(uint32_t now)
{
    /* Record off-time for the next reversal interlock. / 记录断电时间，供下次换向联锁使用。 */
    pwm_off();
    TEC_DIR_PORT &= (uint8_t)~DIRECTION_MASK;
    RELAY_RUN_PORT &= (uint8_t)~_BV(RELAY_RUN_BIT);
    if (power != POWER_OFF) {
        /* Start the discharge window only once per powered-to-off transition. */
        /* 每次从通电转为断电时，只启动一次放电等待窗口。 */
        waiting_for_vin_decay = THERMOPAL_POWER_STAGE;
        power_changed_ms = now;
        last_off_ms = now;
        power = POWER_OFF;
    }
}
