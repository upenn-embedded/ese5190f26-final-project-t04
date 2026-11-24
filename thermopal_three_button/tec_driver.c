#include "tec_driver.h"
#include "board.h"

#define RELAY_SETTLE_MS 40u
#define RELAY_START_TIMEOUT_MS 100u
#define RELAY_RELEASE_MS 50u
#define PWM_COUNTS (F_CPU / TEC_PWM_HZ)
#define DIRECTION_MASK (_BV(TEC_INA_BIT) | _BV(TEC_INB_BIT))
#define DIAG_MASK (_BV(TEC_DIAGA_BIT) | _BV(TEC_DIAGB_BIT))

#if F_CPU % TEC_PWM_HZ != 0 || PWM_COUNTS > 65535 || PWM_COUNTS < 100
#error "Timer1 cannot generate the required PWM at this F_CPU."
#endif

typedef enum { POWER_OFF, POWER_SETTLING, POWER_READY } power_t;
static power_t power;
static uint32_t power_changed_ms;
static uint32_t last_off_ms;
static uint8_t duty_pct;
static bool direction_seen;
static thermal_mode_t last_direction;

static void pwm_off(void)
{
    TEC_PWM_PORT &= (uint8_t)~_BV(TEC_PWM_BIT);
    TCCR1A &= (uint8_t)~_BV(COM1A1);
    OCR1A = 0;
    duty_pct = 0;
}

void tec_init(void)
{
    /* Clear the port latches before setting the pins to outputs. */
    RELAY_RUN_PORT &= (uint8_t)~_BV(RELAY_RUN_BIT);
    TEC_PWM_PORT &= (uint8_t)~_BV(TEC_PWM_BIT);
    TEC_DIR_PORT &= (uint8_t)~DIRECTION_MASK;
    RELAY_RUN_DDR |= _BV(RELAY_RUN_BIT);
    TEC_PWM_DDR |= _BV(TEC_PWM_BIT);
    TEC_DIR_DDR |= DIRECTION_MASK;
    TEC_DIAG_DDR &= (uint8_t)~DIAG_MASK;
    TEC_DIR_PORT &= (uint8_t)~DIAG_MASK; /* Carrier supplies the diagnostic pull-ups. */
    DDRC &= (uint8_t)~_BV(DDC2);
    PORTC &= (uint8_t)~_BV(PC2);
    DIDR0 |= _BV(ADC2D);

    TCCR1B = 0;
    TCCR1A = _BV(WGM11);
    TCNT1 = 0;
    ICR1 = PWM_COUNTS - 1u;
    pwm_off();
    /* Fast PWM, TOP = ICR1, OC1A disconnected until positive duty. */
    TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS10);
}

static uint16_t read_adc(void)
{
    ADCSRA |= _BV(ADSC);
    while (ADCSRA & _BV(ADSC)) {
    }
    return ADC;
}

uint16_t tec_read_vin(void)
{
    /* Called after both NTC conversions; the next NTC read sets its own mux. */
    ADMUX = _BV(REFS0) | VIN_SW_ADC_CH;
    (void)read_adc();
    return read_adc();
}

bool tec_can_reverse(thermal_mode_t mode, temperature_data_t temp, uint32_t now)
{
    if (direction_seen ? mode == last_direction : !THERMOPAL_POWER_STAGE) {
        return true;
    }
    /* After a power cycle or watchdog reset, the previous polarity is unknown. */
    return now - last_off_ms >= TEC_REVERSE_MIN_OFF_MS &&
        temp.plate_valid && temp.fin_valid &&
        temp.plate_centi_c >= TEC_REVERSE_MIN_CENTI_C &&
        temp.plate_centi_c <= TEC_REVERSE_MAX_CENTI_C &&
        temp.fin_centi_c >= TEC_REVERSE_MIN_CENTI_C &&
        temp.fin_centi_c <= TEC_REVERSE_MAX_CENTI_C;
}

bool tec_off_verified(uint16_t vin, uint32_t now)
{
    return power == POWER_OFF &&
        (!THERMOPAL_POWER_STAGE ||
         (now - power_changed_ms >= RELAY_RELEASE_MS && vin <= VIN_ADC_OFF_MAX));
}

bool tec_diagnostics_ok(void)
{
    return !THERMOPAL_POWER_STAGE || THERMOPAL_BENCH_NO_BRIDGE ||
        (TEC_DIAG_PIN_REG & DIAG_MASK) == DIAG_MASK;
}

void tec_arm(uint32_t now)
{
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
    return power == POWER_READY;
}

uint8_t tec_check_power(uint16_t vin, uint32_t now)
{
    if (!THERMOPAL_POWER_STAGE) {
        return 0;
    }
    const uint32_t elapsed = now - power_changed_ms;
    const bool vin_ok = vin >= VIN_ADC_MIN && vin <= VIN_ADC_MAX;
    if (power == POWER_OFF) {
        return elapsed >= RELAY_RELEASE_MS && vin > VIN_ADC_OFF_MAX ? TEC_FAULT_VIN : 0;
    }
    if (power == POWER_SETTLING) {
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
        /* K1 supplies the bench TEC in the direction set by its wiring. */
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
        direction_seen = true;
        last_direction = mode;
        if (THERMOPAL_POWER_STAGE) {
            const bool ina_high = (mode == MODE_HEATING) == (TEC_HEAT_INA_HIGH != 0);
            TEC_DIR_PORT = (TEC_DIR_PORT & (uint8_t)~DIRECTION_MASK) |
                (ina_high ? _BV(TEC_INA_BIT) : _BV(TEC_INB_BIT));
        }
    }
    if (duty_pct < TEC_MAX_DUTY_PCT) {
        ++duty_pct;
    }
    if (THERMOPAL_POWER_STAGE) {
        OCR1A = (uint32_t)PWM_COUNTS * duty_pct / 100u - 1u;
        TCCR1A |= _BV(COM1A1);
    }
}

uint8_t tec_duty(void)
{
    return duty_pct;
}

void tec_stop(uint32_t now)
{
    pwm_off();
    TEC_DIR_PORT &= (uint8_t)~DIRECTION_MASK;
    RELAY_RUN_PORT &= (uint8_t)~_BV(RELAY_RUN_BIT);
    if (power != POWER_OFF) {
        power_changed_ms = now;
        last_off_ms = now;
        power = POWER_OFF;
    }
}
