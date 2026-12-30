#include <gui/screenregisterconfirm_screen/ScreenRegisterConfirmView.hpp>
#include <gui/containers/HoldBar.hpp>

ScreenRegisterConfirmView::ScreenRegisterConfirmView()
    : patternCallback(this, &ScreenRegisterConfirmView::onPatternCompleted),
      hasSyncedOnce(false),
      lastFeedback(PATTERN_FB_NONE),
      lastCanCancel(false)
{
}

void ScreenRegisterConfirmView::setupScreen()
{
    ScreenRegisterConfirmViewBase::setupScreen();
    cancelBtn.setVisible(false);
    patternGrid.setPatternCallback(patternCallback);
    patternGrid.setInputEnabled(true);
    patternGrid.setAccentColor(PatternUi::amber());
    PatternUi::triggerHeaderFade(titleText, subtitleText);
}

void ScreenRegisterConfirmView::tearDownScreen()
{
    ScreenRegisterConfirmViewBase::tearDownScreen();
}

void ScreenRegisterConfirmView::onCancelClicked()
{
    presenter->cancelRegister();
}

void ScreenRegisterConfirmView::onPatternCompleted(const Pattern_t& pattern)
{
    presenter->submitPattern(pattern);
}

void ScreenRegisterConfirmView::routeToState(PatternState_t nextState)
{
    switch (nextState) {
    case PATTERN_STATE_REGISTER_SAVED:
        goSaved();
        break;
    case PATTERN_STATE_REGISTER_DRAW:
        goRegisterDraw();
        break;
    case PATTERN_STATE_LOCKED:
        goLock();
        break;
    default:
        break;
    }
}

void ScreenRegisterConfirmView::syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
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
                                 "CONFIRM PATTERN", "At least 4 dots required",
                                 PatternUi::amber(), PatternUi::red());
        patternGrid.setAccentColor(PatternUi::red());
    } else {
        PatternUi::setHeaderText(titleText, titleTextBuffer, TITLETEXT_SIZE,
                                 subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE,
                                 "CONFIRM PATTERN", "Draw pattern again",
                                 PatternUi::amber(), PatternUi::muted());
        patternGrid.setAccentColor(PatternUi::amber());
    }

    cancelBtn.setVisible(canCancel);
    cancelBtn.invalidate();
}
