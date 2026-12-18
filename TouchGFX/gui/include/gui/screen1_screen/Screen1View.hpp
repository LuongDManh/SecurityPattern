#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>
#include <gui/common/PatternLockWidget.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/BoxWithBorder.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <touchgfx/mixins/ClickListener.hpp>
#include <touchgfx/Unicode.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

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
    static const uint16_t TITLE_BUF_SIZE    = 32U;
    static const uint16_t SUBTITLE_BUF_SIZE = 48U;

    void onPatternCompleted(const Pattern_t& pattern);
    void onCancelClicked(const touchgfx::BoxWithBorder& box, const touchgfx::ClickEvent& evt);
    void setTextAscii(touchgfx::Unicode::UnicodeChar* buf, uint16_t bufSize, const char* str);

    touchgfx::Box                             bgBox;
    touchgfx::TextAreaWithOneWildcard         titleText;
    touchgfx::TextAreaWithOneWildcard         subtitleText;
    touchgfx::Unicode::UnicodeChar            titleBuf[TITLE_BUF_SIZE];
    touchgfx::Unicode::UnicodeChar            subtitleBuf[SUBTITLE_BUF_SIZE];
    touchgfx::Box                             holdBarBg;
    touchgfx::Box                             holdBarFill;
    PatternLockWidget                         patternWidget;
    touchgfx::ClickListener<touchgfx::BoxWithBorder> cancelBtnBox;
    touchgfx::TextArea                        cancelBtnText;

    touchgfx::Callback<Screen1View, const Pattern_t&> patternCallback;
    touchgfx::Callback<Screen1View, const touchgfx::BoxWithBorder&, const touchgfx::ClickEvent&> cancelCallback;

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
