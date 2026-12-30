#include <gui/screenlockout_screen/ScreenLockoutView.hpp>
#include <gui/containers/HoldBar.hpp>
#include <touchgfx/EasingEquations.hpp>
#include <stdio.h>

using namespace touchgfx;

ScreenLockoutView::ScreenLockoutView()
    : lastRemainSec(0xFFFFFFFFUL)
{
}

void ScreenLockoutView::setupScreen()
{
    ScreenLockoutViewBase::setupScreen();
    PatternUi::triggerHeaderFade(titleText, subtitleText);
    PatternUi::triggerErrorShake(titleText);
    statusLabel.setAlpha(0);
    statusLabel.startFadeAnimation(255, 12, EasingEquations::cubicEaseOut);
}

void ScreenLockoutView::tearDownScreen()
{
    ScreenLockoutViewBase::tearDownScreen();
}

void ScreenLockoutView::routeToState(PatternState_t nextState)
{
    if (nextState == PATTERN_STATE_LOCKED) {
        goLock();
    } else if (nextState == PATTERN_STATE_REGISTER_DRAW) {
        goRegisterDraw();
    }
}

void ScreenLockoutView::syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                                      uint8_t holdProgressPct, uint32_t nowMs)
{
    holdBar.updateProgress(isHoldingBtn, holdProgressPct);

    uint32_t remSec = (PatternFSM_GetRemainingMs(&fsm, nowMs) + 999U) / 1000U;
    if (remSec == lastRemainSec) {
        return;
    }
    lastRemainSec = remSec;

    char subStr[SUBTITLETEXT_SIZE];
    snprintf(subStr, sizeof(subStr), "Try again in %lus", (unsigned long)remSec);
    PatternUi::setSubtitleText(subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE, subStr);
}
