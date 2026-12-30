#include "pattern_fsm.h"
#include <stddef.h>

static void set_state(PatternFSM_t *fsm, PatternState_t next, uint32_t now_ms)
{
    fsm->state = next;
    fsm->state_enter_ms = now_ms;
}

static void set_feedback(PatternFSM_t *fsm, PatternFeedback_t fb, uint32_t duration_ms, uint32_t now_ms)
{
    fsm->feedback = fb;
    fsm->feedback_enter_ms = now_ms;
    if (duration_ms > 0U) {
        fsm->feedback_until_ms = now_ms + duration_ms;
        fsm->feedback_active = true;
    } else {
        fsm->feedback_active = false;
    }
}

void PatternFSM_Init(PatternFSM_t *fsm, PatternLoadFn_t load_fn, PatternSaveFn_t save_fn, uint32_t now_ms)
{
    if (fsm == NULL) {
        return;
    }
    Pattern_Reset(&fsm->stored_pattern);
    Pattern_Reset(&fsm->draft_pattern);
    fsm->load_fn = load_fn;
    fsm->save_fn = save_fn;
    fsm->wrong_attempts = 0U;
    fsm->feedback = PATTERN_FB_NONE;
    fsm->feedback_active = false;
    fsm->feedback_enter_ms = now_ms;
    fsm->feedback_until_ms = now_ms;

    Pattern_t loaded;
    Pattern_Reset(&loaded);
    if (load_fn != NULL && load_fn(&loaded) && Pattern_IsValid(&loaded)) {
        fsm->stored_pattern = loaded;
        fsm->has_stored_pattern = true;
        set_state(fsm, PATTERN_STATE_LOCKED, now_ms);
    } else {
        fsm->has_stored_pattern = false;
        set_state(fsm, PATTERN_STATE_REGISTER_DRAW, now_ms);
    }
}

void PatternFSM_Tick(PatternFSM_t *fsm, uint32_t now_ms)
{
    if (fsm == NULL) {
        return;
    }

    if (fsm->feedback_active && (int32_t)(now_ms - fsm->feedback_until_ms) >= 0) {
        fsm->feedback_active = false;
        fsm->feedback = PATTERN_FB_NONE;
    }

    uint32_t elapsed = now_ms - fsm->state_enter_ms;
    switch (fsm->state) {
    case PATTERN_STATE_UNLOCKED:
        if (elapsed >= PATTERN_UNLOCK_AUTO_LOCK_MS) {
            fsm->feedback = PATTERN_FB_NONE;
            fsm->feedback_active = false;
            set_state(fsm, PATTERN_STATE_LOCKED, now_ms);
        }
        break;
    case PATTERN_STATE_LOCKOUT:
        if (elapsed >= PATTERN_LOCKOUT_DURATION_MS) {
            fsm->wrong_attempts = 0U;
            fsm->feedback = PATTERN_FB_NONE;
            fsm->feedback_active = false;
            set_state(fsm, PATTERN_STATE_LOCKED, now_ms);
        }
        break;
    case PATTERN_STATE_REGISTER_SAVED:
        if (elapsed >= PATTERN_FEEDBACK_SAVED_MS) {
            fsm->feedback = PATTERN_FB_NONE;
            fsm->feedback_active = false;
            set_state(fsm, PATTERN_STATE_LOCKED, now_ms);
        }
        break;
    default:
        break;
    }
}

void PatternFSM_OnPatternSubmitted(PatternFSM_t *fsm, const Pattern_t *input, uint32_t now_ms)
{
    if (fsm == NULL || input == NULL || !PatternFSM_IsInputEnabled(fsm)) {
        return;
    }

    if (!Pattern_IsValid(input)) {
        set_feedback(fsm, PATTERN_FB_TOO_SHORT, PATTERN_FEEDBACK_ERROR_MS, now_ms);
        return;
    }

    switch (fsm->state) {
    case PATTERN_STATE_LOCKED:
        if (fsm->has_stored_pattern && Pattern_Equals(input, &fsm->stored_pattern)) {
            fsm->wrong_attempts = 0U;
            set_feedback(fsm, PATTERN_FB_SUCCESS, PATTERN_UNLOCK_AUTO_LOCK_MS, now_ms);
            set_state(fsm, PATTERN_STATE_UNLOCKED, now_ms);
        } else {
            fsm->wrong_attempts++;
            if (fsm->wrong_attempts >= PATTERN_MAX_WRONG_ATTEMPTS) {
                set_feedback(fsm, PATTERN_FB_ERROR, PATTERN_LOCKOUT_DURATION_MS, now_ms);
                set_state(fsm, PATTERN_STATE_LOCKOUT, now_ms);
            } else {
                set_feedback(fsm, PATTERN_FB_ERROR, PATTERN_FEEDBACK_ERROR_MS, now_ms);
            }
        }
        break;

    case PATTERN_STATE_REGISTER_DRAW:
        fsm->draft_pattern = *input;
        fsm->feedback = PATTERN_FB_NONE;
        fsm->feedback_active = false;
        set_state(fsm, PATTERN_STATE_REGISTER_CONFIRM, now_ms);
        break;

    case PATTERN_STATE_REGISTER_CONFIRM:
        if (Pattern_Equals(input, &fsm->draft_pattern)) {
            bool saved = (fsm->save_fn != NULL) ? fsm->save_fn(&fsm->draft_pattern) : true;
            if (saved) {
                fsm->stored_pattern = fsm->draft_pattern;
                fsm->has_stored_pattern = true;
                fsm->wrong_attempts = 0U;
                set_feedback(fsm, PATTERN_FB_SUCCESS, PATTERN_FEEDBACK_SAVED_MS, now_ms);
                set_state(fsm, PATTERN_STATE_REGISTER_SAVED, now_ms);
            } else {
                set_feedback(fsm, PATTERN_FB_SAVE_ERROR, PATTERN_FEEDBACK_MISMATCH_MS, now_ms);
                set_state(fsm, PATTERN_STATE_REGISTER_DRAW, now_ms);
            }
        } else {
            Pattern_Reset(&fsm->draft_pattern);
            set_feedback(fsm, PATTERN_FB_MISMATCH, PATTERN_FEEDBACK_MISMATCH_MS, now_ms);
            set_state(fsm, PATTERN_STATE_REGISTER_DRAW, now_ms);
        }
        break;

    default:
        break;
    }
}

void PatternFSM_OnLongPress3s(PatternFSM_t *fsm, uint32_t now_ms)
{
    if (fsm == NULL || fsm->state == PATTERN_STATE_REGISTER_DRAW) {
        return;
    }
    Pattern_Reset(&fsm->draft_pattern);
    fsm->wrong_attempts = 0U;
    fsm->feedback = PATTERN_FB_NONE;
    fsm->feedback_active = false;
    set_state(fsm, PATTERN_STATE_REGISTER_DRAW, now_ms);
}

void PatternFSM_OnCancel(PatternFSM_t *fsm, uint32_t now_ms)
{
    if (fsm == NULL || !PatternFSM_CanCancel(fsm)) {
        return;
    }
    Pattern_Reset(&fsm->draft_pattern);
    fsm->feedback = PATTERN_FB_NONE;
    fsm->feedback_active = false;
    set_state(fsm, PATTERN_STATE_LOCKED, now_ms);
}

bool PatternFSM_CanCancel(const PatternFSM_t *fsm)
{
    if (fsm == NULL || !fsm->has_stored_pattern) {
        return false;
    }
    return (fsm->state == PATTERN_STATE_REGISTER_DRAW ||
            fsm->state == PATTERN_STATE_REGISTER_CONFIRM);
}

bool PatternFSM_IsInputEnabled(const PatternFSM_t *fsm)
{
    if (fsm == NULL) {
        return false;
    }
    return (fsm->state == PATTERN_STATE_LOCKED ||
            fsm->state == PATTERN_STATE_REGISTER_DRAW ||
            fsm->state == PATTERN_STATE_REGISTER_CONFIRM);
}

uint32_t PatternFSM_GetRemainingMs(const PatternFSM_t *fsm, uint32_t now_ms)
{
    if (fsm == NULL) {
        return 0U;
    }
    uint32_t duration = 0U;
    if (fsm->state == PATTERN_STATE_UNLOCKED) {
        duration = PATTERN_UNLOCK_AUTO_LOCK_MS;
    } else if (fsm->state == PATTERN_STATE_LOCKOUT) {
        duration = PATTERN_LOCKOUT_DURATION_MS;
    } else if (fsm->state == PATTERN_STATE_REGISTER_SAVED) {
        duration = PATTERN_FEEDBACK_SAVED_MS;
    } else {
        return 0U;
    }
    uint32_t elapsed = now_ms - fsm->state_enter_ms;
    return (elapsed >= duration) ? 0U : (duration - elapsed);
}
