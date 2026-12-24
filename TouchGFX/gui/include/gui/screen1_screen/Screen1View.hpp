#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>
#include <gui/common/PatternLockWidget.hpp>
#include <touchgfx/mixins/ClickListener.hpp>
#include <touchgfx/Unicode.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

/*
 * Static widgets (bgBox, titleText, subtitleText, holdBarBg, holdBarFill,
 * cancelBtnBox, cancelBtnText) are designed in TouchGFX Designer and live in
 * Screen1ViewBase. Only the custom PatternLockWidget and the CANCEL touch
 * overlay are created in code.
 */
class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    virtual ~Screen1View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void updateFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                         uint8_t holdProgressPct, uint32_t nowMs);

protected:
    void onPatternCompleted(const Pattern_t& pattern);
    void onCancelClicked(const touchgfx::Box& box, const touchgfx::ClickEvent& evt);
    void setTextAscii(touchgfx::Unicode::UnicodeChar* buf, uint16_t bufSize, const char* str);

    PatternLockWidget                        patternWidget;
    /* Fully transparent overlay on cancelBtnBox: BoxWithBorder in Designer has no Touchable option */
    touchgfx::ClickListener<touchgfx::Box>   cancelTouchArea;

    touchgfx::Callback<Screen1View, const Pattern_t&> patternCallback;
    touchgfx::Callback<Screen1View, const touchgfx::Box&, const touchgfx::ClickEvent&> cancelCallback;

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
