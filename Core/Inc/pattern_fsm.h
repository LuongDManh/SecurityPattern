#ifndef PATTERN_FSM_H
#define PATTERN_FSM_H

#include <stdbool.h>
#include <stdint.h>
#include "pattern_logic.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PATTERN_UNLOCK_AUTO_LOCK_MS 5000U
#define PATTERN_LOCKOUT_DURATION_MS 15000U
#define PATTERN_MAX_WRONG_ATTEMPTS  5U
#define PATTERN_FEEDBACK_ERROR_MS   1000U
#define PATTERN_FEEDBACK_MISMATCH_MS 1500U
#define PATTERN_FEEDBACK_SAVED_MS   2000U

typedef enum {
    PATTERN_STATE_LOCKED = 0,
    PATTERN_STATE_UNLOCKED,
    PATTERN_STATE_LOCKOUT,
    PATTERN_STATE_REGISTER_DRAW,
    PATTERN_STATE_REGISTER_CONFIRM,
    PATTERN_STATE_REGISTER_SAVED
} PatternState_t;

typedef enum {
    PATTERN_FB_NONE = 0,
    PATTERN_FB_SUCCESS,
    PATTERN_FB_ERROR,
    PATTERN_FB_TOO_SHORT,
    PATTERN_FB_MISMATCH,
    PATTERN_FB_SAVE_ERROR
} PatternFeedback_t;

typedef bool (*PatternLoadFn_t)(Pattern_t *out);
typedef bool (*PatternSaveFn_t)(const Pattern_t *in);

typedef struct {
    PatternState_t    state;
    PatternFeedback_t feedback;
    Pattern_t         stored_pattern;
    Pattern_t         draft_pattern;
    bool              has_stored_pattern;
    uint8_t           wrong_attempts;
    uint32_t          state_enter_ms;
    uint32_t          feedback_enter_ms;
    uint32_t          feedback_until_ms;
    bool              feedback_active;
    PatternLoadFn_t   load_fn;
    PatternSaveFn_t   save_fn;
} PatternFSM_t;

void PatternFSM_Init(PatternFSM_t *fsm, PatternLoadFn_t load_fn, PatternSaveFn_t save_fn, uint32_t now_ms);
void PatternFSM_Tick(PatternFSM_t *fsm, uint32_t now_ms);
void PatternFSM_OnPatternSubmitted(PatternFSM_t *fsm, const Pattern_t *input, uint32_t now_ms);
void PatternFSM_OnLongPress3s(PatternFSM_t *fsm, uint32_t now_ms);
void PatternFSM_OnCancel(PatternFSM_t *fsm, uint32_t now_ms);

bool     PatternFSM_CanCancel(const PatternFSM_t *fsm);
bool     PatternFSM_IsInputEnabled(const PatternFSM_t *fsm);
uint32_t PatternFSM_GetRemainingMs(const PatternFSM_t *fsm, uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* PATTERN_FSM_H */
