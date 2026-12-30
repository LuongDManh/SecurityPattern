#include <gui/screenregistersaved_screen/ScreenRegisterSavedView.hpp>
#include <gui/containers/HoldBar.hpp>
#include <touchgfx/EasingEquations.hpp>

using namespace touchgfx;

ScreenRegisterSavedView::ScreenRegisterSavedView()
{
}

void ScreenRegisterSavedView::setupScreen()
{
    ScreenRegisterSavedViewBase::setupScreen();
    PatternUi::triggerHeaderFade(titleText, subtitleText);
    statusLabel.setAlpha(0);
    statusLabel.startFadeAnimation(255, 12, EasingEquations::cubicEaseOut);
}

void ScreenRegisterSavedView::tearDownScreen()
{
    ScreenRegisterSavedViewBase::tearDownScreen();
}

void ScreenRegisterSavedView::routeToState(PatternState_t nextState)
{
    if (nextState == PATTERN_STATE_LOCKED) {
        goLock();
    } else if (nextState == PATTERN_STATE_REGISTER_DRAW) {
        goRegisterDraw();
    }
}

void ScreenRegisterSavedView::syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                                            uint8_t holdProgressPct, uint32_t nowMs)
{
    (void)fsm;
    (void)nowMs;
    holdBar.updateProgress(isHoldingBtn, holdProgressPct);
}
