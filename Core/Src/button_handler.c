#include "button_handler.h"
#include <stddef.h>

void ButtonHandler_Init(ButtonHandler_t *btn, uint32_t now_ms)
{
    if (btn == NULL) {
        return;
    }
    btn->raw_last = false;
    btn->stable_pressed = false;
    btn->long_press_fired = false;
    btn->last_change_ms = now_ms;
    btn->press_start_ms = now_ms;
    btn->progress_pct = 0U;
}

bool ButtonHandler_Update(ButtonHandler_t *btn, bool is_pressed, uint32_t now_ms)
{
    if (btn == NULL) {
        return false;
    }

    if (is_pressed != btn->raw_last) {
        btn->raw_last = is_pressed;
        btn->last_change_ms = now_ms;
    }

    if ((now_ms - btn->last_change_ms) >= BUTTON_DEBOUNCE_MS) {
        if (btn->stable_pressed != btn->raw_last) {
            btn->stable_pressed = btn->raw_last;
            if (btn->stable_pressed) {
                btn->press_start_ms = now_ms;
                btn->long_press_fired = false;
                btn->progress_pct = 0U;
            } else {
                btn->long_press_fired = false;
                btn->progress_pct = 0U;
            }
        }
    }

    if (btn->stable_pressed) {
        uint32_t held_ms = now_ms - btn->press_start_ms;
        if (held_ms >= BUTTON_LONG_PRESS_MS) {
            btn->progress_pct = 100U;
            if (!btn->long_press_fired) {
                btn->long_press_fired = true;
                return true;
            }
        } else {
            btn->progress_pct = (uint8_t)((held_ms * 100U) / BUTTON_LONG_PRESS_MS);
        }
    }

    return false;
}

uint8_t ButtonHandler_GetProgressPct(const ButtonHandler_t *btn)
{
    return (btn != NULL) ? btn->progress_pct : 0U;
}

bool ButtonHandler_IsHolding(const ButtonHandler_t *btn)
{
    return (btn != NULL) && btn->stable_pressed && !btn->long_press_fired;
}
