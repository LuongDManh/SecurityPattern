#include <gui/screenunlocked_screen/ScreenUnlockedView.hpp>
#include <gui/containers/HoldBar.hpp>
#include <touchgfx/EasingEquations.hpp>
#include <stdio.h>

using namespace touchgfx;

ScreenUnlockedView::ScreenUnlockedView()
    : lastRemainSec(0xFFFFFFFFUL)
{
}

void ScreenUnlockedView::setupScreen()
{
    ScreenUnlockedViewBase::setupScreen();
    PatternUi::triggerHeaderFade(titleText, subtitleText);
    statusLabel.setAlpha(0);
    statusLabel.startFadeAnimation(255, 12, EasingEquations::cubicEaseOut);
}

void ScreenUnlockedView::tearDownScreen()
{
    ScreenUnlockedViewBase::tearDownScreen();
}

void ScreenUnlockedView::routeToState(PatternState_t nextState)
{
    if (nextState == PATTERN_STATE_LOCKED) {
        goLock();
    } else if (nextState == PATTERN_STATE_REGISTER_DRAW) {
        goRegisterDraw();
    }
}

void ScreenUnlockedView::syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                                       uint8_t holdProgressPct, uint32_t nowMs)
{
    holdBar.updateProgress(isHoldingBtn, holdProgressPct);

    uint32_t remSec = (PatternFSM_GetRemainingMs(&fsm, nowMs) + 999U) / 1000U;
    if (remSec == lastRemainSec) {
        return;
    }
    lastRemainSec = remSec;

    char subStr[SUBTITLETEXT_SIZE];
    snprintf(subStr, sizeof(subStr), "Auto lock in %lus...", (unsigned long)remSec);
    PatternUi::setSubtitleText(subtitleText, subtitleTextBuffer, SUBTITLETEXT_SIZE, subStr);
}
