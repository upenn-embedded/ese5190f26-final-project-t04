
/*
 * safety.c
 * ThermoPal - Safety Protection Module
 * ThermoPal 安全保护模块
 *
 * MCU / 单片机: ATmega328PB
 * Compiler / 编译器: XC8
 *
 * Features / 功能:
 * - Over-temperature protection / 过温保护
 * - Low-temperature protection in COOL mode / 制冷模式低温保护
 * - NTC sensor fault detection / NTC 传感器故障检测
 * - Temperature update timeout detection / 温度更新超时检测
 * - Fault latching / 故障锁存
 * - Manual emergency shutdown request / 手动紧急停机请求
 * - Controlled fault reset / 受控的故障复位
 */

#include <stdint.h>
#include <stdbool.h>

#include "../safety.h"
#include "../temperature.h"
#include "../timebase.h"

/* =========================================
 * 1. Internal state
 *    内部状态
 * ========================================= */

/* Latched fault bits. / 锁存的故障位。 */
static uint8_t g_faults = SAFETY_FAULT_NONE;

/* True after the first safety_update() call. / 首次调用 safety_update() 后为真。 */
static bool g_update_seen = false;

/* Time of the latest safety_update() call. / 最近一次 safety_update() 的时间。 */
static uint32_t g_last_update_ms = 0UL;

/* Mode used by the latest evaluation. / 最近一次评估所用的模式。 */
static safety_mode_t g_last_mode = SAFETY_MODE_OFF;

/* =========================================
 * 2. Internal helpers
 *    内部辅助函数
 * ========================================= */

static bool safety_mode_valid(safety_mode_t mode)
{
    /* Only OFF, HEAT and COOL are defined. / 仅 OFF、HEAT、COOL 为有效模式。 */
    return (
        mode == SAFETY_MODE_OFF ||
        mode == SAFETY_MODE_HEAT ||
        mode == SAFETY_MODE_COOL
    );
}

/*
 * Detect missed temperature updates.
 * 检测温度更新是否中断。
 *
 * This check runs whenever safety functions
 * are called. It cannot replace a hardware
 * watchdog or independent thermal cutoff.
 * 每次调用安全函数时都会执行此检查，
 * 但它不能替代硬件看门狗或独立的温度保险。
 */
static void safety_check_timeout(uint32_t now)
{
    if (!g_update_seen)
    {
        return;
    }

    if ((uint32_t)(now - g_last_update_ms)
        > SAFETY_MAX_AGE_MS)
    {
        g_faults |= SAFETY_FAULT_TIMEOUT;
    }
}

/* =========================================
 * 3. Initialization
 *    初始化
 * ========================================= */

void safety_init(void)
{
    /* Clear all faults and history. / 清除所有故障及历史记录。 */
    g_faults = SAFETY_FAULT_NONE;

    g_update_seen = false;

    g_last_update_ms = 0UL;

    g_last_mode = SAFETY_MODE_OFF;
}

/* =========================================
 * 4. Main safety evaluation
 *    主安全评估
 *
 * Called every 50 ms after temperature
 * calculation.
 * 每 50 ms 在温度计算完成后调用。
 * ========================================= */

void safety_update(safety_mode_t mode)
{
    uint32_t now = timebase_millis();

    temperature_data_t temp = temperature_get();

    /* Detect overdue previous update. / 检查上一次更新是否超时。 */
    safety_check_timeout(now);

    g_last_update_ms = now;
    g_update_seen = true;
    g_last_mode = mode;

    /* -------------------------------------
     * 1. Check operating mode
     *    检查工作模式
     * ------------------------------------- */

    if (!safety_mode_valid(mode))
    {
        g_faults |= SAFETY_FAULT_MODE;
    }

    /* -------------------------------------
     * 2. Check NTC sensor validity
     *    检查 NTC 传感器是否有效
     * ------------------------------------- */

    if (!temp.plate_valid || !temp.fin_valid)
    {
        g_faults |= SAFETY_FAULT_SENSOR;
    }

    /* -------------------------------------
     * 3. PLATE over-temperature
     *    加热板过温
     * ------------------------------------- */

    if (temp.plate_valid)
    {
        if (temp.plate_centi_c >=
            SAFETY_HIGH_LIMIT_CENTI)
        {
            g_faults |= SAFETY_FAULT_PLATE_HIGH;
        }
    }

    /* -------------------------------------
     * 4. FIN over-temperature
     *    散热片过温
     * ------------------------------------- */

    if (temp.fin_valid)
    {
        if (temp.fin_centi_c >=
            SAFETY_HIGH_LIMIT_CENTI)
        {
            g_faults |= SAFETY_FAULT_FIN_HIGH;
        }
    }

    /* -------------------------------------
     * 5. PLATE low temperature
     *    加热板低温
     *
     * Only applies to COOL mode.
     * 仅在制冷模式下检查。
     * ------------------------------------- */

    if (mode == SAFETY_MODE_COOL &&
        temp.plate_valid)
    {
        if (temp.plate_centi_c <=
            SAFETY_LOW_LIMIT_CENTI)
        {
            g_faults |= SAFETY_FAULT_PLATE_LOW;
        }
    }

    /*
     * Fault bits remain latched.
     * The TEC driver must enforce shutdown.
     * 故障位保持锁存，
     * 由 TEC 驱动负责执行停机。
     */
}

/* =========================================
 * 5. Fault status
 *    故障状态
 * ========================================= */

bool safety_is_faulted(void)
{
    /* Refresh the timeout check before reporting. / 返回前先更新超时检查。 */
    safety_check_timeout(timebase_millis());

    return (g_faults != SAFETY_FAULT_NONE);
}

uint8_t safety_get_faults(void)
{
    /* Refresh the timeout check before reporting. / 返回前先更新超时检查。 */
    safety_check_timeout(timebase_millis());

    return g_faults;
}

/* =========================================
 * 6. TEC output permission
 *    TEC 输出许可
 *
 * This function does not drive GPIO pins.
 * 此函数只做判断，不直接驱动 GPIO 引脚。
 * ========================================= */

bool safety_can_enable_tec(safety_mode_t mode)
{
    uint32_t now = timebase_millis();

    safety_check_timeout(now);

    /* Valid control mode required. / 必须是有效的控制模式。 */
    if (!safety_mode_valid(mode))
    {
        return false;
    }

    /* OFF always means no TEC output. / OFF 模式下 TEC 始终不输出。 */
    if (mode == SAFETY_MODE_OFF)
    {
        return false;
    }

    /* At least one safety update required. / 至少需要完成一次安全评估。 */
    if (!g_update_seen)
    {
        return false;
    }

    /* Safety must evaluate the current mode. / 安全评估必须针对当前模式。 */
    if (mode != g_last_mode)
    {
        return false;
    }

    /* No latched faults allowed. / 不允许存在锁存故障。 */
    if (g_faults != SAFETY_FAULT_NONE)
    {
        return false;
    }

    /* Both sensors must be valid. / 两个传感器都必须有效。 */
    if (!temperature_all_valid())
    {
        return false;
    }

    /* Current measurement must be recent. / 当前测量必须是最近的数据。 */
    if ((uint32_t)(now - g_last_update_ms)
        > SAFETY_MAX_AGE_MS)
    {
        return false;
    }

    return true;
}

/* =========================================
 * 7. Emergency stop
 *    紧急停机
 * ========================================= */

void safety_emergency_stop(void)
{
    /* Latch the emergency fault. / 锁存紧急停机故障。 */
    g_faults |= SAFETY_FAULT_EMERGENCY;
}

/* =========================================
 * 8. Manual fault reset
 *    手动故障复位
 *
 * Only permitted in OFF mode.
 * 仅允许在 OFF 模式下复位。
 * ========================================= */

bool safety_try_reset(safety_mode_t mode)
{
    uint32_t now = timebase_millis();

    safety_check_timeout(now);

    /* Reset only in OFF mode. / 仅在 OFF 模式下复位。 */
    if (mode != SAFETY_MODE_OFF ||
        g_last_mode != SAFETY_MODE_OFF)
    {
        return false;
    }

    /* Temperature measurement required. / 需要有温度测量数据。 */
    if (!g_update_seen)
    {
        return false;
    }

    /* The latest measurement must be recent. / 最近一次测量必须足够新。 */
    if ((uint32_t)(now - g_last_update_ms)
        > SAFETY_MAX_AGE_MS)
    {
        return false;
    }

    temperature_data_t temp = temperature_get();

    /* Both sensors must be valid. / 两个传感器都必须有效。 */
    if (!temp.plate_valid || !temp.fin_valid)
    {
        return false;
    }

    /* Over-temperature recovery threshold. / 过温后须降到恢复阈值以下。 */
    if (temp.plate_centi_c >=
        SAFETY_HIGH_RESET_CENTI)
    {
        return false;
    }

    if (temp.fin_centi_c >=
        SAFETY_HIGH_RESET_CENTI)
    {
        return false;
    }

    /*
     * If low-temperature fault was latched,
     * require PLATE to warm above the low reset threshold.
     * 若锁存了低温故障，
     * 加热板须回升到低温复位阈值以上。
     */
    if ((g_faults & SAFETY_FAULT_PLATE_LOW) != 0U)
    {
        if (temp.plate_centi_c <=
            SAFETY_LOW_RESET_CENTI)
        {
            return false;
        }
    }

    /* All reset conditions satisfied. / 所有复位条件均已满足。 */
    g_faults = SAFETY_FAULT_NONE;

    return true;
}

