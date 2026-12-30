#include <gui/screenlock_screen/ScreenLockView.hpp>
#include <gui/containers/HoldBar.hpp>
#include <stdio.h>

ScreenLockView::ScreenLockView()
    : patternCallback(this, &ScreenLockView::onPatternCompleted),
      hasSyncedOnce(false),
      lastFeedback(PATTERN_FB_NONE),
      lastWrongAttempts(0xFFU)
{
}

void ScreenLockView::setupScreen()
{
    ScreenLockViewBase::setupScreen();
    patternGrid.setPatternCallback(patternCallback);
    patternGrid.setInputEnabled(true);
    patternGrid.setAccentColor(PatternUi::cyan());
    PatternUi::triggerHeaderFade(titleText, subtitleText);
}

void ScreenLockView::tearDownScreen()
{
    ScreenLockViewBase::tearDownScreen();
}

void ScreenLockView::onPatternCompleted(const Pattern_t& pattern)
{
    presenter->submitPattern(pattern);
}

void ScreenLockView::routeToState(PatternState_t nextState, bool isFirstBoot)
{
    switch (nextState) {
    case PATTERN_STATE_UNLOCKED:
        goUnlocked();
        break;
    case PATTERN_STATE_LOCKOUT:
        goLockout();
        break;
    case PATTERN_STATE_REGISTER_DRAW:
        if (isFirstBoot) {
            goFirstBoot();
        } else {
            goRegisterDraw();
        }
        break;
    default:
        break;
    }
}

void ScreenLockView::syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                                   uint8_t holdProgressPct, uint32_t nowMs)
{
    patternGrid.tick(nowMs);
    holdBar.updateProgress(isHoldingBtn, holdProgressPct);

    if (hasSyncedOnce && fsm.feedback == lastFeedback && fsm.wrong_attempts == lastWrongAttempts) {
        return;
    }

    bool feedbackCleared = hasSyncedOnce &&
                           (lastFeedback != PATTERN_FB_NONE) &&
                           (fsm.feedback == PATTERN_FB_NONE);
    bool errorEntered = (fsm.feedback != lastFeedback) && PatternUi::isErrorFeedback(fsm.feedback);

    hasSyncedOnce = true;
    lastFeedback = fsm.feedback;
    lastWrongAttempts = fsm.wrong_attempts;

    if (feedbackCleared) {
        patternGrid.clearPattern();
    }
    if (errorEntered) {
        PatternUi::triggerErrorShake(titleText);
    }

    if (fsm.feedback == PATTERN_FB_TOO_SHORT) {
        PatternUi::setHeaderText(titleText, titleTextBuffer, TITLETEXT_SIZE,
                                 subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE,
                                 "TOO SHORT", "Connect at least 4 dots",
                                 PatternUi::red(), PatternUi::red());
        patternGrid.setAccentColor(PatternUi::red());
    } else if (fsm.feedback == PATTERN_FB_ERROR) {
        char subStr[SUBTITLETEXT_SIZE];
        snprintf(subStr, sizeof(subStr), "Try again (%u/%u)",
                 (unsigned)fsm.wrong_attempts, (unsigned)PATTERN_MAX_WRONG_ATTEMPTS);
        PatternUi::setHeaderText(titleText, titleTextBuffer, TITLETEXT_SIZE,
                                 subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE,
                                 "WRONG PATTERN", subStr,
                                 PatternUi::red(), PatternUi::red());
        patternGrid.setAccentColor(PatternUi::red());
    } else {
        PatternUi::setHeaderText(titleText, titleTextBuffer, TITLETEXT_SIZE,
                                 subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE,
                                 "DRAW PATTERN", "Hold USER 3s to register",
                                 PatternUi::white(), PatternUi::muted());
        patternGrid.setAccentColor(PatternUi::cyan());
    }
}
