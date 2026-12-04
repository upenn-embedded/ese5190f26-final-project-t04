
/*
 * temperature.c
 * ThermoPal - Dual NTC Temperature Measurement
 * ThermoPal 双路 NTC 温度测量
 *
 * MCU / 单片机: ATmega328PB
 * Compiler / 编译器: MPLAB XC8 AVR
 *
 * ADC0 (PC0): PLATE NTC / 加热板 NTC
 * ADC1 (PC1): FIN NTC / 散热片 NTC
 *
 * Divider / 分压电路:
 * 5V -- Pull-up resistor -- ADC node -- NTC -- GND
 * 5V -- 上拉电阻 -- ADC 节点 -- NTC -- GND
 */

#include <avr/io.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include "../temperature.h"
#include "../pinmap.h"
#include "../app_config.h"
#include "../ntc_calibration.h"

/* =====================================================
 * 1. Calibration adapter
 *    校准参数适配
 *
 * Defaults match the initial ThermoPal configuration.
 * If ntc_calibration.h uses different macro names,
 * map the existing calibration values to TEMP_* here.
 * 默认值对应 ThermoPal 的初始配置。
 * 若 ntc_calibration.h 使用不同的宏名，
 * 请在此处将其校准值映射到 TEMP_* 宏。
 * ===================================================== */

/* NTC resistance at 25 C. / NTC 在 25 摄氏度时的阻值。 */
#ifndef TEMP_PLATE_R25_OHM
#define TEMP_PLATE_R25_OHM          10000.0f
#endif

#ifndef TEMP_FIN_R25_OHM
#define TEMP_FIN_R25_OHM            10000.0f
#endif

/* NTC Beta constant. / NTC 的 Beta 常数。 */
#ifndef TEMP_PLATE_BETA_K
#define TEMP_PLATE_BETA_K           3950.0f
#endif

#ifndef TEMP_FIN_BETA_K
#define TEMP_FIN_BETA_K             3950.0f
#endif

/* Measured pull-up resistance; 0 means use 10k nominal. / 实测上拉电阻；0 表示使用标称 10k。 */
#ifndef TEMP_PLATE_PULLUP_MEASURED_OHM
#define TEMP_PLATE_PULLUP_MEASURED_OHM  0.0f
#endif

#ifndef TEMP_FIN_PULLUP_MEASURED_OHM
#define TEMP_FIN_PULLUP_MEASURED_OHM    0.0f
#endif

/* Offset added after conversion. / 换算后叠加的温度偏移。 */
#ifndef TEMP_PLATE_OFFSET_C
#define TEMP_PLATE_OFFSET_C         0.0f
#endif

#ifndef TEMP_FIN_OFFSET_C
#define TEMP_FIN_OFFSET_C           0.0f
#endif

/* Nominal pull-up and 25 C in kelvin. / 标称上拉电阻及 25 摄氏度对应的开尔文温度。 */
#define NTC_NOMINAL_PULLUP_OHM      10000.0f
#define NTC_T25_K                   298.15f

/* ADC readings near either rail indicate possible fault. / ADC 读数接近两端电源轨时可能为故障。 */
#define TEMP_ADC_MIN_VALID          5U
#define TEMP_ADC_MAX_VALID          1018U

/* Broad physical plausibility range, not safety limits. / 宽泛的物理合理范围，并非安全限值。 */
#define TEMP_MIN_PLAUSIBLE_C        (-40.0f)
#define TEMP_MAX_PLAUSIBLE_C        (125.0f)

/* =====================================================
 * 2. Internal state
 *    内部状态
 * ===================================================== */

/* Latest published readings. / 最新对外发布的读数。 */
static temperature_data_t g_temp;

/* Filtered ADC values. / 滤波后的 ADC 值。 */
static uint16_t g_plate_filtered_adc = 0;
static uint16_t g_fin_filtered_adc = 0;

/* True once a filter has its first sample. / 滤波器取得首个样本后为真。 */
static bool g_plate_filter_ready = false;
static bool g_fin_filter_ready = false;

/* True while the latest raw sample is in range. / 最近一次原始采样在有效范围内时为真。 */
static bool g_plate_raw_ok = false;
static bool g_fin_raw_ok = false;

/* =====================================================
 * 3. ADC driver
 *    ADC 驱动
 * ===================================================== */

static uint16_t adc_read_channel(uint8_t channel)
{
    /* AVCC reference, right-adjusted 10-bit ADC. / AVCC 参考电压，10 位右对齐。 */
    ADMUX = (uint8_t)((1U << REFS0) | (channel & 0x0FU));

    /* Discard first conversion after changing channel. / 切换通道后丢弃第一次转换结果。 */
    ADCSRA |= (1U << ADSC);

    while (ADCSRA & (1U << ADSC))
    {
    }

    (void)ADC;

    /* Take the actual measurement. / 进行实际测量。 */
    ADCSRA |= (1U << ADSC);

    while (ADCSRA & (1U << ADSC))
    {
    }

    return ADC;
}

/* =====================================================
 * 4. ADC filtering
 *    ADC 滤波
 *
 * Exponential moving average:
 * 指数移动平均：
 * filtered = (7 * previous + new) / 8
 * ===================================================== */

static void filter_adc(
    uint16_t raw,
    uint16_t *filtered,
    bool *ready,
    bool *raw_ok,
    bool *value_valid)
{
    /* An out-of-range sample invalidates the reading and restarts the filter. */
    /* 超出范围的采样会使读数无效，并让滤波器重新开始。 */
    if (raw < TEMP_ADC_MIN_VALID ||
        raw > TEMP_ADC_MAX_VALID)
    {
        *raw_ok = false;
        *value_valid = false;
        *ready = false;
        return;
    }

    *raw_ok = true;

    /* Seed with the first sample, then average with rounding. */
    /* 首个样本直接作为初值，之后按四舍五入做平均。 */
    if (!(*ready))
    {
        *filtered = raw;
        *ready = true;
    }
    else
    {
        *filtered = (uint16_t)(
            (7UL * (*filtered) + raw + 4UL) / 8UL
        );
    }
}

/* =====================================================
 * 5. NTC resistance -> temperature
 *    NTC 阻值换算为温度
 *
 * R_NTC = R_PULLUP * ADC / (1023 - ADC)
 *
 * 1/T = 1/T25 + ln(R_NTC/R25)/Beta
 *
 * T_C = T_K - 273.15
 * ===================================================== */

static bool ntc_convert(
    uint16_t adc_value,
    float r25,
    float beta,
    float pullup,
    float offset_c,
    int16_t *result_centi_c)
{
    /* Reject rail readings and invalid parameters. / 拒绝接近电源轨的读数及无效参数。 */
    if (adc_value < TEMP_ADC_MIN_VALID ||
        adc_value > TEMP_ADC_MAX_VALID ||
        r25 <= 0.0f ||
        beta <= 0.0f ||
        pullup <= 0.0f)
    {
        return false;
    }

    /* Divider equation gives the NTC resistance. / 由分压公式求出 NTC 阻值。 */
    float r_ntc =
        pullup * (float)adc_value /
        (1023.0f - (float)adc_value);

    /* Beta equation gives 1/T in kelvin. / 由 Beta 公式求出开尔文温度的倒数。 */
    float inverse_t =
        (1.0f / NTC_T25_K) +
        (logf(r_ntc / r25) / beta);

    if (!(inverse_t > 0.0f))
    {
        return false;
    }

    float temp_c =
        (1.0f / inverse_t) - 273.15f + offset_c;

    /* Reject implausible readings. / 拒绝不合理的读数。 */
    if (!(temp_c >= TEMP_MIN_PLAUSIBLE_C &&
          temp_c <= TEMP_MAX_PLAUSIBLE_C))
    {
        return false;
    }

    /* Convert degrees C into centi-degrees C, rounding to nearest. */
    /* 将摄氏度转换为 0.01 摄氏度单位，并四舍五入。 */
    float scaled = temp_c * 100.0f;

    if (scaled >= 0.0f)
    {
        scaled += 0.5f;
    }
    else
    {
        scaled -= 0.5f;
    }

    *result_centi_c = (int16_t)scaled;

    return true;
}

/* =====================================================
 * 6. Initialization
 *    初始化
 * ===================================================== */

void temperature_init(void)
{
    /* PC0 and PC1 as analog inputs. / PC0 和 PC1 设为模拟输入。 */
    DDRC &= (uint8_t)~(
        (1U << DDC0) |
        (1U << DDC1)
    );

    /* Disable internal pull-ups. / 关闭内部上拉电阻。 */
    PORTC &= (uint8_t)~(
        (1U << PORTC0) |
        (1U << PORTC1)
    );

    /* Disable digital input buffers. / 关闭数字输入缓冲器。 */
    DIDR0 |= (1U << ADC0D) | (1U << ADC1D);

    /* AVCC voltage reference. / 使用 AVCC 作为参考电压。 */
    ADMUX = (1U << REFS0);

    /*
     * Enable ADC.
     * Prescaler = 128
     * 16 MHz / 128 = 125 kHz ADC clock
     * 启用 ADC，预分频 128，
     * 16 MHz / 128 = 125 kHz ADC 时钟。
     */
    ADCSRA =
        (1U << ADEN) |
        (1U << ADPS2) |
        (1U << ADPS1) |
        (1U << ADPS0);

    /* Reset readings. / 清空读数。 */
    g_temp.plate_adc = 0;
    g_temp.fin_adc = 0;

    g_temp.plate_centi_c = 0;
    g_temp.fin_centi_c = 0;

    g_temp.plate_valid = false;
    g_temp.fin_valid = false;

    g_plate_filter_ready = false;
    g_fin_filter_ready = false;

    g_plate_raw_ok = false;
    g_fin_raw_ok = false;
}

/* =====================================================
 * 7. Sample both NTCs at 200 Hz
 *    以 200 Hz 采样两路 NTC
 * ===================================================== */

void temperature_sample_5ms(void)
{
    /* Read both channels, then update each filter. / 读取两个通道，再分别更新滤波器。 */
    uint16_t plate_raw =
        adc_read_channel(PLATE_NTC_ADC_CH);

    uint16_t fin_raw =
        adc_read_channel(FIN_NTC_ADC_CH);

    g_temp.plate_adc = plate_raw;
    g_temp.fin_adc = fin_raw;

    filter_adc(
        plate_raw,
        &g_plate_filtered_adc,
        &g_plate_filter_ready,
        &g_plate_raw_ok,
        &g_temp.plate_valid
    );

    filter_adc(
        fin_raw,
        &g_fin_filtered_adc,
        &g_fin_filter_ready,
        &g_fin_raw_ok,
        &g_temp.fin_valid
    );
}

/* =====================================================
 * 8. Update temperatures at 20 Hz
 *    以 20 Hz 更新温度
 * ===================================================== */

void temperature_update_50ms(void)
{
    /* Use the measured pull-up when given, otherwise the nominal value. */
    /* 若提供了实测上拉电阻则使用实测值，否则使用标称值。 */
    float plate_pullup =
        TEMP_PLATE_PULLUP_MEASURED_OHM;

    float fin_pullup =
        TEMP_FIN_PULLUP_MEASURED_OHM;

    if (plate_pullup <= 0.0f)
    {
        plate_pullup = NTC_NOMINAL_PULLUP_OHM;
    }

    if (fin_pullup <= 0.0f)
    {
        fin_pullup = NTC_NOMINAL_PULLUP_OHM;
    }

    /* PLATE temperature. / 加热板温度。 */
    if (g_plate_raw_ok && g_plate_filter_ready)
    {
        g_temp.plate_valid = ntc_convert(
            g_plate_filtered_adc,
            TEMP_PLATE_R25_OHM,
            TEMP_PLATE_BETA_K,
            plate_pullup,
            TEMP_PLATE_OFFSET_C,
            &g_temp.plate_centi_c
        );
    }
    else
    {
        g_temp.plate_valid = false;
    }

    /* FIN temperature. / 散热片温度。 */
    if (g_fin_raw_ok && g_fin_filter_ready)
    {
        g_temp.fin_valid = ntc_convert(
            g_fin_filtered_adc,
            TEMP_FIN_R25_OHM,
            TEMP_FIN_BETA_K,
            fin_pullup,
            TEMP_FIN_OFFSET_C,
            &g_temp.fin_centi_c
        );
    }
    else
    {
        g_temp.fin_valid = false;
    }
}

/* =====================================================
 * 9. Public data access
 *    对外数据接口
 * ===================================================== */

temperature_data_t temperature_get(void)
{
    /* Return a copy of the latest readings. / 返回最新读数的副本。 */
    return g_temp;
}

bool temperature_all_valid(void)
{
    /* True only when both sensors are valid. / 两个传感器都有效时才为真。 */
    return (
        g_temp.plate_valid &&
        g_temp.fin_valid
    );
}

