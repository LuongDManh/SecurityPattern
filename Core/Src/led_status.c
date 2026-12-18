#include "led_status.h"

#if !defined(HOST_TEST) && !defined(SIMULATOR)
#include "main.h"
#endif

void LedStatus_Update(PatternState_t state, PatternFeedback_t feedback,
                      bool is_holding_btn, uint32_t now_ms)
{
    bool green_on = false;
    bool red_on = false;

    if (is_holding_btn) {
        green_on = ((now_ms / 150U) % 2U) == 0U;
    } else if (state == PATTERN_STATE_UNLOCKED || state == PATTERN_STATE_REGISTER_SAVED) {
        green_on = true;
    }

    if (state == PATTERN_STATE_LOCKOUT) {
        red_on = ((now_ms / 250U) % 2U) == 0U;
    } else if (feedback == PATTERN_FB_ERROR ||
               feedback == PATTERN_FB_TOO_SHORT ||
               feedback == PATTERN_FB_MISMATCH ||
               feedback == PATTERN_FB_SAVE_ERROR) {
        red_on = true;
    }

#if !defined(HOST_TEST) && !defined(SIMULATOR)
    HAL_GPIO_WritePin(LD3_GREEN_GPIO_Port, LD3_GREEN_Pin, green_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD4_RED_GPIO_Port, LD4_RED_Pin, red_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
#else
    (void)green_on;
    (void)red_on;
#endif
}
