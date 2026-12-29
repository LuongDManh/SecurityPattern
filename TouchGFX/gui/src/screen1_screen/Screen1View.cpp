#include <gui/screen1_screen/Screen1View.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/EasingEquations.hpp>
#include <stdio.h>

using namespace touchgfx;

namespace
{
const colortype COL_CYAN  = Color::getColorFromRGB(0x38, 0xBD, 0xF8);
const colortype COL_GREEN = Color::getColorFromRGB(0x22, 0xC5, 0x5E);
const colortype COL_RED   = Color::getColorFromRGB(0xEF, 0x44, 0x44);
const colortype COL_AMBER = Color::getColorFromRGB(0xF5, 0x9E, 0x0B);
const colortype COL_WHITE = Color::getColorFromRGB(0xF8, 0xFA, 0xFC);
const colortype COL_MUTED = Color::getColorFromRGB(0x94, 0xA3, 0xB8);
}

Screen1View::Screen1View()
    : patternCallback(this, &Screen1View::onPatternCompleted),
      hasSyncedOnce(false),
      lastState(PATTERN_STATE_LOCKED),
      lastFeedback(PATTERN_FB_NONE),
      lastRemainSec(0xFFFFFFFFUL),
      lastWrongAttempts(0xFFU),
      lastCanCancel(false),
      lastHolding(false),
      lastHoldPct(0xFFU)
{
}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();

    /* Initial runtime defaults (Designer keeps controls visible for editing) */
    holdProgress.setVisible(false);
    holdProgress.setValue(0);

    cancelBtn.setBoxWithBorderColors(
        Color::getColorFromRGB(0x1E, 0x29, 0x3B),
        Color::getColorFromRGB(0x33, 0x41, 0x55),
        Color::getColorFromRGB(0x64, 0x74, 0x8B),
        COL_CYAN);
    cancelBtn.setTextPosition(0, 4, 120, 22);
    cancelBtn.setVisible(false);

    patternWidget.setXY(0, 84);
    patternWidget.setPatternCallback(patternCallback);
    add(patternWidget);

    /* Keep Designer circles above PatternLockWidget connecting lines */
    Circle* rings[PATTERN_MAX_LEN] = { &ring0, &ring1, &ring2, &ring3, &ring4, &ring5, &ring6, &ring7, &ring8 };
    Circle* dots[PATTERN_MAX_LEN]  = { &dot0, &dot1, &dot2, &dot3, &dot4, &dot5, &dot6, &dot7, &dot8 };
    patternWidget.bindDots(rings, dots);
    for (uint8_t i = 0U; i < PATTERN_MAX_LEN; i++) {
        remove(*rings[i]);
        add(*rings[i]);
        remove(*dots[i]);
        add(*dots[i]);
    }
}

void Screen1View::tearDownScreen()
{
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::onCancelClicked()
{
    presenter->cancelRegister();
}

void Screen1View::onPatternCompleted(const Pattern_t& pattern)
{
    presenter->submitPattern(pattern);
}

void Screen1View::setTextAscii(Unicode::UnicodeChar* buf, uint16_t bufSize, const char* str)
{
    Unicode::strncpy(buf, str, bufSize - 1U);
    buf[bufSize - 1U] = 0;
}

void Screen1View::onHoldProgressChanged(bool isHoldingBtn, uint8_t holdProgressPct)
{
    if (hasSyncedOnce && isHoldingBtn == lastHolding && holdProgressPct == lastHoldPct) {
        return;
    }
    lastHolding = isHoldingBtn;
    lastHoldPct = holdProgressPct;

    holdProgress.setVisible(isHoldingBtn);
    holdProgress.setValue(isHoldingBtn ? holdProgressPct : 0);
    holdProgress.invalidate();
}

void Screen1View::applyHeader(const char* title, const char* subtitle,
                              colortype titleColor, colortype subColor, colortype dotAccent)
{
    setTextAscii(titleTextBuffer, TITLETEXT_SIZE, title);
    setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, subtitle);
    titleText.setColor(titleColor);
    subtitleText.setColor(subColor);
    patternWidget.setAccentColor(dotAccent);
}

void Screen1View::triggerHeaderFade()
{
    titleText.cancelFadeAnimation();
    subtitleText.cancelFadeAnimation();
    titleText.setAlpha(0);
    subtitleText.setAlpha(0);
    titleText.startFadeAnimation(255, 10, EasingEquations::cubicEaseOut);
    subtitleText.startFadeAnimation(255, 12, EasingEquations::cubicEaseOut);
}

void Screen1View::triggerErrorShake()
{
    titleText.cancelMoveAnimation();
    titleText.setXY(-10, 12);
    titleText.startMoveAnimation(0, 12, 12, EasingEquations::backEaseOut);
}

void Screen1View::onStateEntered(PatternState_t state)
{
    titleText.cancelMoveAnimation();
    titleText.setXY(0, 12);
    if (state == PATTERN_STATE_LOCKED ||
        state == PATTERN_STATE_REGISTER_DRAW ||
        state == PATTERN_STATE_REGISTER_CONFIRM) {
        patternWidget.clearPattern();
    }
    triggerHeaderFade();
}

void Screen1View::onEnterLocked(const PatternFSM_t& fsm)
{
    if (fsm.feedback == PATTERN_FB_TOO_SHORT) {
        applyHeader("TOO SHORT", "Connect at least 4 dots", COL_RED, COL_RED, COL_RED);
    } else if (fsm.feedback == PATTERN_FB_ERROR) {
        char subStr[SUBTITLETEXT_SIZE];
        snprintf(subStr, sizeof(subStr), "Try again (%u/%u)",
                 (unsigned)fsm.wrong_attempts, (unsigned)PATTERN_MAX_WRONG_ATTEMPTS);
        applyHeader("WRONG PATTERN", subStr, COL_RED, COL_RED, COL_RED);
    } else {
        applyHeader("DRAW PATTERN", "Hold USER 3s to register", COL_WHITE, COL_MUTED, COL_CYAN);
    }
}

void Screen1View::onEnterUnlocked(uint32_t remainSec)
{
    char subStr[SUBTITLETEXT_SIZE];
    snprintf(subStr, sizeof(subStr), "Auto lock in %lus...", (unsigned long)remainSec);
    applyHeader("UNLOCKED!", subStr, COL_GREEN, COL_GREEN, COL_GREEN);
}

void Screen1View::onEnterLockout(uint32_t remainSec)
{
    char subStr[SUBTITLETEXT_SIZE];
    snprintf(subStr, sizeof(subStr), "Try again in %lus", (unsigned long)remainSec);
    applyHeader("LOCKED OUT", subStr, COL_RED, COL_RED, COL_RED);
}

void Screen1View::onEnterRegisterDraw(const PatternFSM_t& fsm)
{
    if (fsm.feedback == PATTERN_FB_TOO_SHORT) {
        applyHeader("REGISTER NEW", "At least 4 dots required", COL_AMBER, COL_RED, COL_RED);
    } else if (fsm.feedback == PATTERN_FB_MISMATCH) {
        applyHeader("REGISTER NEW", "Mismatch! Draw again", COL_AMBER, COL_RED, COL_RED);
    } else if (fsm.feedback == PATTERN_FB_SAVE_ERROR) {
        applyHeader("REGISTER NEW", "Flash error! Retry", COL_RED, COL_RED, COL_RED);
    } else {
        applyHeader("REGISTER NEW", "Draw new pattern (4-9)", COL_AMBER, COL_MUTED, COL_AMBER);
    }
}

void Screen1View::onEnterRegisterConfirm(const PatternFSM_t& fsm)
{
    if (fsm.feedback == PATTERN_FB_TOO_SHORT) {
        applyHeader("CONFIRM PATTERN", "At least 4 dots required", COL_AMBER, COL_RED, COL_RED);
    } else {
        applyHeader("CONFIRM PATTERN", "Draw pattern again", COL_AMBER, COL_MUTED, COL_AMBER);
    }
}

void Screen1View::onEnterRegisterSaved()
{
    applyHeader("PATTERN SAVED!", "Locking device...", COL_GREEN, COL_GREEN, COL_GREEN);
}

void Screen1View::updateFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                                  uint8_t holdProgressPct, uint32_t nowMs)
{
    patternWidget.tick(nowMs);
    onHoldProgressChanged(isHoldingBtn, holdProgressPct);

    uint32_t remMs = PatternFSM_GetRemainingMs(&fsm, nowMs);
    uint32_t remSec = (remMs + 999U) / 1000U;
    bool canCancel = PatternFSM_CanCancel(&fsm);

    bool uiDirty = (!hasSyncedOnce) ||
                   (fsm.state != lastState) ||
                   (fsm.feedback != lastFeedback) ||
                   (remSec != lastRemainSec) ||
                   (fsm.wrong_attempts != lastWrongAttempts) ||
                   (canCancel != lastCanCancel);

    if (!uiDirty) {
        return;
    }

    bool stateChanged = (!hasSyncedOnce) || (fsm.state != lastState);
    bool feedbackChangedToError =
        (fsm.feedback != lastFeedback) &&
        (fsm.feedback == PATTERN_FB_ERROR ||
         fsm.feedback == PATTERN_FB_TOO_SHORT ||
         fsm.feedback == PATTERN_FB_MISMATCH ||
         fsm.feedback == PATTERN_FB_SAVE_ERROR);
    bool feedbackCleared =
        hasSyncedOnce && (lastFeedback != PATTERN_FB_NONE) && (fsm.feedback == PATTERN_FB_NONE);

    hasSyncedOnce = true;
    lastState = fsm.state;
    lastFeedback = fsm.feedback;
    lastRemainSec = remSec;
    lastWrongAttempts = fsm.wrong_attempts;
    lastCanCancel = canCancel;

    patternWidget.setInputEnabled(PatternFSM_IsInputEnabled(&fsm));

    if (stateChanged) {
        onStateEntered(fsm.state);
    } else if (feedbackCleared) {
        patternWidget.clearPattern();
    }

    if (feedbackChangedToError) {
        triggerErrorShake();
    }

    switch (fsm.state) {
    case PATTERN_STATE_LOCKED:
        onEnterLocked(fsm);
        break;
    case PATTERN_STATE_UNLOCKED:
        onEnterUnlocked(remSec);
        break;
    case PATTERN_STATE_LOCKOUT:
        onEnterLockout(remSec);
        break;
    case PATTERN_STATE_REGISTER_DRAW:
        onEnterRegisterDraw(fsm);
        break;
    case PATTERN_STATE_REGISTER_CONFIRM:
        onEnterRegisterConfirm(fsm);
        break;
    case PATTERN_STATE_REGISTER_SAVED:
        onEnterRegisterSaved();
        break;
    }

    cancelBtn.setVisible(canCancel);
    titleText.invalidate();
    subtitleText.invalidate();
    cancelBtn.invalidate();
}
