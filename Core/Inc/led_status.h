#ifndef LED_STATUS_H
#define LED_STATUS_H

#include <stdbool.h>
#include <stdint.h>
#include "pattern_fsm.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BUZZER_ERROR_BEEP_MS   200U
#define BUZZER_LOCKOUT_BEEP_MS 1000U

typedef struct {
    bool green_on;
    bool red_on;
    bool buzzer_on;
} LedStatusOut_t;

LedStatusOut_t LedStatus_ComputeOutputs(const PatternFSM_t *fsm, bool is_holding_btn, uint32_t now_ms);
void LedStatus_Update(const PatternFSM_t *fsm, bool is_holding_btn, uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* LED_STATUS_H */
