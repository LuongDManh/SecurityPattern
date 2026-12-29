#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>
#include <gui/common/PatternLockWidget.hpp>
#include <touchgfx/Unicode.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

/*
 * Static UI layout, animations (MoveAnimator/FadeAnimator), BoxProgress,
 * FlexButton interaction (onCancelClicked), 12 KB canvas buffer, and the
 * 9 ring/dot Circles live in Screen1ViewBase (TouchGFX Designer).
 * Screen1View handles state-entry events and wires the custom PatternLockWidget.
 */
class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    virtual ~Screen1View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    /* TouchGFX Designer Interaction1 handler for cancelBtn */
    virtual void onCancelClicked();

    void updateFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                         uint8_t holdProgressPct, uint32_t nowMs);

protected:
    void onPatternCompleted(const Pattern_t& pattern);
    void onHoldProgressChanged(bool isHoldingBtn, uint8_t holdProgressPct);
    void onStateEntered(PatternState_t state);
    void onEnterLocked(const PatternFSM_t& fsm);
    void onEnterUnlocked(uint32_t remainSec);
    void onEnterLockout(uint32_t remainSec);
    void onEnterRegisterDraw(const PatternFSM_t& fsm);
    void onEnterRegisterConfirm(const PatternFSM_t& fsm);
    void onEnterRegisterSaved();

    void applyHeader(const char* title, const char* subtitle,
                     touchgfx::colortype titleColor,
                     touchgfx::colortype subColor,
                     touchgfx::colortype dotAccent);
    void triggerHeaderFade();
    void triggerErrorShake();
    void setTextAscii(touchgfx::Unicode::UnicodeChar* buf, uint16_t bufSize, const char* str);

    PatternLockWidget patternWidget;
    touchgfx::Callback<Screen1View, const Pattern_t&> patternCallback;

    bool              hasSyncedOnce;
    PatternState_t    lastState;
    PatternFeedback_t lastFeedback;
    uint32_t          lastRemainSec;
    uint8_t           lastWrongAttempts;
    bool              lastCanCancel;
    bool              lastHolding;
    uint8_t           lastHoldPct;
};

#endif // SCREEN1VIEW_HPP
