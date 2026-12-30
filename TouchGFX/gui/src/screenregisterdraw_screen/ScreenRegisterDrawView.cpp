#include <gui/screenregisterdraw_screen/ScreenRegisterDrawView.hpp>
#include <gui/containers/HoldBar.hpp>

ScreenRegisterDrawView::ScreenRegisterDrawView()
    : patternCallback(this, &ScreenRegisterDrawView::onPatternCompleted),
      hasSyncedOnce(false),
      lastFeedback(PATTERN_FB_NONE),
      lastCanCancel(false)
{
}

void ScreenRegisterDrawView::setupScreen()
{
    ScreenRegisterDrawViewBase::setupScreen();
    cancelBtn.setVisible(false);
    patternGrid.setPatternCallback(patternCallback);
    patternGrid.setInputEnabled(true);
    patternGrid.setAccentColor(PatternUi::amber());
    PatternUi::triggerHeaderFade(titleText, subtitleText);
}

void ScreenRegisterDrawView::tearDownScreen()
{
    ScreenRegisterDrawViewBase::tearDownScreen();
}

void ScreenRegisterDrawView::onCancelClicked()
{
    presenter->cancelRegister();
}

void ScreenRegisterDrawView::onPatternCompleted(const Pattern_t& pattern)
{
    presenter->submitPattern(pattern);
}

void ScreenRegisterDrawView::routeToState(PatternState_t nextState)
{
    if (nextState == PATTERN_STATE_REGISTER_CONFIRM) {
        goConfirm();
    } else if (nextState == PATTERN_STATE_LOCKED) {
        goLock();
    }
}

void ScreenRegisterDrawView::syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                                           uint8_t holdProgressPct, uint32_t nowMs)
{
    patternGrid.tick(nowMs);
    holdBar.updateProgress(isHoldingBtn, holdProgressPct);

    bool canCancel = PatternFSM_CanCancel(&fsm);
    if (hasSyncedOnce && fsm.feedback == lastFeedback && canCancel == lastCanCancel) {
        return;
    }

    bool feedbackCleared = hasSyncedOnce &&
                           (lastFeedback != PATTERN_FB_NONE) &&
                           (fsm.feedback == PATTERN_FB_NONE);
    bool errorEntered = (fsm.feedback != lastFeedback) && PatternUi::isErrorFeedback(fsm.feedback);

    hasSyncedOnce = true;
    lastFeedback = fsm.feedback;
    lastCanCancel = canCancel;

    if (feedbackCleared) {
        patternGrid.clearPattern();
    }
    if (errorEntered) {
        PatternUi::triggerErrorShake(titleText);
    }

    if (fsm.feedback == PATTERN_FB_TOO_SHORT) {
        PatternUi::setHeaderText(titleText, titleTextBuffer, TITLETEXT_SIZE,
                                 subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE,
                                 "REGISTER NEW", "At least 4 dots required",
                                 PatternUi::amber(), PatternUi::red());
        patternGrid.setAccentColor(PatternUi::red());
    } else if (fsm.feedback == PATTERN_FB_MISMATCH) {
        PatternUi::setHeaderText(titleText, titleTextBuffer, TITLETEXT_SIZE,
                                 subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE,
                                 "REGISTER NEW", "Mismatch! Draw again",
                                 PatternUi::amber(), PatternUi::red());
        patternGrid.setAccentColor(PatternUi::red());
    } else if (fsm.feedback == PATTERN_FB_SAVE_ERROR) {
        PatternUi::setHeaderText(titleText, titleTextBuffer, TITLETEXT_SIZE,
                                 subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE,
                                 "REGISTER NEW", "Flash error! Retry",
                                 PatternUi::red(), PatternUi::red());
        patternGrid.setAccentColor(PatternUi::red());
    } else {
        PatternUi::setHeaderText(titleText, titleTextBuffer, TITLETEXT_SIZE,
                                 subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE,
                                 "REGISTER NEW", "Draw new pattern (4-9)",
                                 PatternUi::amber(), PatternUi::muted());
        patternGrid.setAccentColor(PatternUi::amber());
    }

    cancelBtn.setVisible(canCancel);
    cancelBtn.invalidate();
}
