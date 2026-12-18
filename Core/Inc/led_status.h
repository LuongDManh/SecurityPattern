#ifndef LED_STATUS_H
#define LED_STATUS_H

#include <stdbool.h>
#include <stdint.h>
#include "pattern_fsm.h"

#ifdef __cplusplus
extern "C" {
#endif

void LedStatus_Update(PatternState_t state, PatternFeedback_t feedback,
                      bool is_holding_btn, uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* LED_STATUS_H */
