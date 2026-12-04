#include "touch_reactions.h"

/* Gesture timing in milliseconds. / 手势判定时间（毫秒）。 */
#define SINGLE_TAP_WAIT_MS 500u  /* Wait this long for a follow-up tap. / 等待后续点击的时长。 */
#define FOUR_TAPS_MS 2000u       /* Window for four taps. / 连点四下的时间窗口。 */
#define STROKE_MS 1000u          /* Hold this long to count as a stroke. / 按住超过此时长视为抚摸。 */
#define SURPRISE_MS 850u         /* Surprise display time. / 惊讶表情显示时长。 */
#define ANGRY_MS 1000u           /* Angry display time. / 生气表情显示时长。 */

/* The last three completed short taps determine whether a fourth fits the window. */
/* 记录最近三次完成的短按，用来判断第四次是否落在时间窗口内。 */
static uint32_t recent_taps[3];
static uint8_t recent_count;
/* Current press, tap-sequence and pending single-tap state. */
/* 当前按下状态、连点状态及待确认的单击状态。 */
static bool down;
static bool continued_tapping;
static bool single_pending;
static uint32_t pressed_at;
/* Expression being shown and when it started. / 正在显示的表情及其开始时间。 */
static uint32_t reaction_since;
static touch_pose_t reaction;

void touch_reactions_cancel(void)
{
    /* Forget all gesture history and clear the shown expression. */
    /* 清除全部手势记录，并取消当前表情。 */
    recent_count = 0;
    down = false;
    continued_tapping = false;
    single_pending = false;
    reaction = TOUCH_POSE_NONE;
}

touch_pose_t touch_reactions_update(uint32_t now, touch_event_t event)
{
    if (event == TOUCH_PRESSED) {
        /* A press soon after the last tap continues a tap sequence. */
        /* 距上次点击很近的按下视为连点的延续。 */
        down = true;
        pressed_at = now;
        continued_tapping = recent_count != 0u &&
            now - recent_taps[0] <= SINGLE_TAP_WAIT_MS;
        if (continued_tapping) single_pending = false;
    } else if (event == TOUCH_RELEASED && down) {
        down = false;
        if (now - pressed_at >= STROKE_MS) {
            /* Releasing a stroke ends it without starting a tap sequence. */
            /* 松开抚摸即结束，不计入连点。 */
            recent_count = 0;
            single_pending = false;
            reaction = TOUCH_POSE_NONE;
        } else {
            /* Record a short tap and check for four taps within the window. */
            /* 记录一次短按，并检查时间窗口内是否连点四下。 */
            const bool fourth_tap = recent_count == 3u &&
                now - recent_taps[2] <= FOUR_TAPS_MS;
            recent_taps[2] = recent_taps[1];
            recent_taps[1] = recent_taps[0];
            recent_taps[0] = now;
            if (recent_count < 3u) ++recent_count;

            if (fourth_tap) {
                single_pending = false;
                reaction = TOUCH_POSE_ANGRY;
                reaction_since = now;
            } else {
                /* A lone tap waits to see whether more taps follow. */
                /* 单独一次点击先等待，看是否还有后续点击。 */
                single_pending = !continued_tapping;
            }
        }
    }

    /* Holding past the stroke time shows the stroke pose until release. */
    /* 按住超过抚摸时长后显示抚摸表情，直到松开。 */
    if (down && now - pressed_at >= STROKE_MS) return TOUCH_POSE_STROKE;

    /* No follow-up tap arrived in time, so the single tap shows surprise. */
    /* 等待期内没有后续点击，单击显示惊讶表情。 */
    if (single_pending && now - recent_taps[0] >= SINGLE_TAP_WAIT_MS) {
        single_pending = false;
        reaction = TOUCH_POSE_SURPRISE;
        reaction_since = now;
    }
    /* Each expression ends after its own display time. / 每种表情在各自的显示时长后结束。 */
    const uint16_t duration = reaction == TOUCH_POSE_ANGRY ? ANGRY_MS : SURPRISE_MS;
    if (now - reaction_since >= duration) reaction = TOUCH_POSE_NONE;
    return reaction;
}
