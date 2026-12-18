#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BUTTON_DEBOUNCE_MS   30U
#define BUTTON_LONG_PRESS_MS 3000U

typedef struct {
    bool     raw_last;
    bool     stable_pressed;
    bool     long_press_fired;
    uint32_t last_change_ms;
    uint32_t press_start_ms;
    uint8_t  progress_pct;
} ButtonHandler_t;

void    ButtonHandler_Init(ButtonHandler_t *btn, uint32_t now_ms);
/* Returns true exactly once (one-shot) when held continuously for >= 3000 ms */
bool    ButtonHandler_Update(ButtonHandler_t *btn, bool is_pressed, uint32_t now_ms);
uint8_t ButtonHandler_GetProgressPct(const ButtonHandler_t *btn);
bool    ButtonHandler_IsHolding(const ButtonHandler_t *btn);

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_HANDLER_H */
