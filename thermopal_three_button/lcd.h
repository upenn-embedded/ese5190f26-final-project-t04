#ifndef THERMOPAL_LCD_H
#define THERMOPAL_LCD_H

/* ST7735 TFT presentation layer; it observes but does not change system state. */
/* ST7735 TFT 显示层：只读取系统状态，不修改控制状态。 */

#include "state_machine.h"
#include "touch_reactions.h"

/* Configure SPI/display and draw static labels. / 配置 SPI 与屏幕并绘制固定标签。 */
void lcd_init(void);
/* Queue temperature, state, fault, and mascot content for rendering. */
/* 根据温度、状态和故障更新待绘制文字与吉祥物内容。 */
void lcd_update(const system_t *system, temperature_data_t temp, bool temp_ready,
                bool power_ready, bool power_off_verified, bool at_target,
                touch_pose_t touch_pose, uint8_t faults, uint8_t extra_faults);
/* Draw one changed text chunk or sprite row per call. / 每次调用只绘制一块变化的文字或一行精灵图。 */
void lcd_service(void);

#endif
