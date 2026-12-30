#include "led_status.h"
#include <stddef.h>

#if !defined(HOST_TEST) && !defined(SIMULATOR)
#include "main.h"
#endif

static bool is_error_feedback(PatternFeedback_t fb)
{
    return (fb == PATTERN_FB_ERROR ||
            fb == PATTERN_FB_TOO_SHORT ||
            fb == PATTERN_FB_MISMATCH ||
            fb == PATTERN_FB_SAVE_ERROR);
}

static bool is_within_window(uint32_t now_ms, uint32_t start_ms, uint32_t duration_ms)
{
    uint32_t elapsed = now_ms - start_ms;
    return ((int32_t)elapsed >= 0) && (elapsed < duration_ms);
}

LedStatusOut_t LedStatus_ComputeOutputs(const PatternFSM_t *fsm, bool is_holding_btn, uint32_t now_ms)
{
    LedStatusOut_t out = { false, false, false };
    if (fsm == NULL) {
        return out;
    }

    if (is_holding_btn) {
        out.green_on = ((now_ms / 150U) % 2U) == 0U;
    } else if (fsm->state == PATTERN_STATE_UNLOCKED || fsm->state == PATTERN_STATE_REGISTER_SAVED) {
        out.green_on = true;
    }

    bool error_fb = is_error_feedback(fsm->feedback);
    if (fsm->state == PATTERN_STATE_LOCKOUT) {
        out.red_on = ((now_ms / 250U) % 2U) == 0U;
        out.buzzer_on = is_within_window(now_ms, fsm->state_enter_ms, BUZZER_LOCKOUT_BEEP_MS);
    } else if (error_fb) {
        out.red_on = true;
        out.buzzer_on = fsm->feedback_active &&
                        is_within_window(now_ms, fsm->feedback_enter_ms, BUZZER_ERROR_BEEP_MS);
    }

    return out;
}

void LedStatus_Update(const PatternFSM_t *fsm, bool is_holding_btn, uint32_t now_ms)
{
    LedStatusOut_t out = LedStatus_ComputeOutputs(fsm, is_holding_btn, now_ms);

#if !defined(HOST_TEST) && !defined(SIMULATOR)
    HAL_GPIO_WritePin(LD3_GREEN_GPIO_Port, LD3_GREEN_Pin, out.green_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD4_RED_GPIO_Port, LD4_RED_Pin, out.red_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, out.buzzer_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
#else
    (void)out;
#endif
}
