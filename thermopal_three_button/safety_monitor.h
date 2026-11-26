#ifndef THERMOPAL_SAFETY_MONITOR_H
#define THERMOPAL_SAFETY_MONITOR_H

/* Combines shared thermal safety with ThermoPal power and low-temperature faults. */
/* 将通用温度安全检查与 ThermoPal 电源及低温故障合并。 */

#include "settings.h"
#include "../safety.h"
#include "../temperature.h"

/* Latched faults local to this application. / 本应用中保持锁定的故障位。 */
enum {
    FAULT_VIN = 1u << 0,
    FAULT_DIAG = 1u << 1,
    FAULT_PLATE_COLD = 1u << 2,
    FAULT_FIN_COLD = 1u << 3
};

/* Update thermal checks and latch low-temperature stops. / 更新温度检查并锁定低温停机故障。 */
void safety_monitor_update(bool active, thermal_mode_t mode, temperature_data_t temp);
/* Whether both safety layers allow TEC operation. / 两层安全检查是否均允许 TEC 工作。 */
bool safety_monitor_permits(thermal_mode_t mode);
/* Latch TEC voltage and diagnostic faults. / 锁定 TEC 电压和诊断故障。 */
void safety_monitor_latch_power(uint8_t tec_faults);
/* Read local fault bits or combined fault state. / 读取本地故障位或综合故障状态。 */
uint8_t safety_monitor_extra(void);
bool safety_monitor_faulted(void);
/* Reset needs valid readings and safe recovery temperatures. / 复位要求读数有效且温度回到安全范围。 */
bool safety_monitor_can_reset(temperature_data_t temp);
/* Attempt a normal reset, or clear latches after explicit acknowledgement. */
/* 尝试正常复位，或在明确确认故障后清除锁存状态。 */
bool safety_monitor_reset(temperature_data_t temp);
void safety_monitor_force_reset(void);

#endif
