#ifndef THERMOPAL_TEC_DRIVER_H
#define THERMOPAL_TEC_DRIVER_H

/* Relay, H-bridge, PWM, VIN, and polarity interlock for the TEC. */
/* TEC 的继电器、H 桥、PWM、VIN 及极性切换联锁。 */

#include "settings.h"
#include "../temperature.h"

/* Fault bits reported by tec_check_power(). / tec_check_power() 报告的故障位。 */
enum { TEC_FAULT_VIN = 1u << 0, TEC_FAULT_DIAG = 1u << 1 };

/* Initialize pins, ADC input, and Timer1 with output disabled. / 初始化引脚、ADC 输入及 Timer1，保持输出关闭。 */
void tec_init(void);
/* Return raw VIN_SW ADC counts. / 返回 VIN_SW 的原始 ADC 计数。 */
uint16_t tec_read_vin(void);
/* Require off-time and valid temperature readings before polarity reversal. / 换向前要求足够断电时间及有效温度读数。 */
bool tec_can_reverse(thermal_mode_t mode, temperature_data_t temp, uint32_t now);
/* Confirm relay release and low VIN when a power stage exists. / 有功率级时确认继电器释放且 VIN 降低。 */
bool tec_off_verified(uint16_t vin, uint32_t now);
/* Read active-low bridge diagnostics, if applicable. / 如适用，读取低电平有效的 H 桥诊断信号。 */
bool tec_diagnostics_ok(void);
/* Energize relay without applying PWM until power checks pass. / 吸合继电器，待电源检查通过后才允许 PWM。 */
void tec_arm(uint32_t now);
bool tec_ready(void);
/* Advance relay state and return voltage/diagnostic faults. / 推进继电器状态并返回电压或诊断故障。 */
uint8_t tec_check_power(uint16_t vin, uint32_t now);
/* Apply mode and ramp duty only while power is ready and demand exists. / 仅在电源就绪且有控制请求时设置模式并渐增占空比。 */
void tec_control(thermal_mode_t mode, bool demand);
uint8_t tec_duty(void);
/* Immediately remove PWM, direction, and relay power. / 立即关闭 PWM、方向输出和继电器电源。 */
void tec_stop(uint32_t now);

#endif
