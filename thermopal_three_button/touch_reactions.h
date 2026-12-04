#ifndef THERMOPAL_TOUCH_REACTIONS_H
#define THERMOPAL_TOUCH_REACTIONS_H

/* Turn touch gestures into temporary Naiwa expressions. */
/* 将触摸手势转换为 Naiwa 的临时表情。 */

#include "touch.h"

/* Nonzero values follow the order of the generated touch sprites. */
/* 非零值的顺序与生成的触摸精灵图顺序一致。 */
typedef enum {
    TOUCH_POSE_NONE,
    TOUCH_POSE_SURPRISE,
    TOUCH_POSE_ANGRY,
    TOUCH_POSE_STROKE
} touch_pose_t;

/* Button feedback uses the original storyboard and cancels older touch gestures. */
/* 按键反馈使用原故事板，并取消尚未结束的触摸手势。 */
void touch_reactions_cancel(void);
/* Feed one touch event and return the expression to show now. */
/* 输入一个触摸事件，返回当前应显示的表情。 */
touch_pose_t touch_reactions_update(uint32_t now, touch_event_t event);

#endif
