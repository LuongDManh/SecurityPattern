#ifndef HOLDBAR_HPP
#define HOLDBAR_HPP

#include <gui_generated/containers/HoldBarBase.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/EasingEquations.hpp>
#include <touchgfx/Unicode.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

namespace PatternUi
{
inline touchgfx::colortype cyan()  { return touchgfx::Color::getColorFromRGB(0x38, 0xBD, 0xF8); }
inline touchgfx::colortype green() { return touchgfx::Color::getColorFromRGB(0x22, 0xC5, 0x5E); }
inline touchgfx::colortype red()   { return touchgfx::Color::getColorFromRGB(0xEF, 0x44, 0x44); }
inline touchgfx::colortype amber() { return touchgfx::Color::getColorFromRGB(0xF5, 0x9E, 0x0B); }
inline touchgfx::colortype white() { return touchgfx::Color::getColorFromRGB(0xF8, 0xFA, 0xFC); }
inline touchgfx::colortype muted() { return touchgfx::Color::getColorFromRGB(0x94, 0xA3, 0xB8); }

inline bool isErrorFeedback(PatternFeedback_t fb)
{
    return (fb == PATTERN_FB_ERROR ||
            fb == PATTERN_FB_TOO_SHORT ||
            fb == PATTERN_FB_MISMATCH ||
            fb == PATTERN_FB_SAVE_ERROR);
}

inline void setTextAscii(touchgfx::Unicode::UnicodeChar* buf, uint16_t bufSize, const char* str)
{
    touchgfx::Unicode::strncpy(buf, str, bufSize - 1U);
    buf[bufSize - 1U] = 0;
}

template <class SubWidget>
inline void setSubtitleText(SubWidget& subWidget, touchgfx::Unicode::UnicodeChar* subBuf, uint16_t subSize,
                            const char* subStr)
{
    setTextAscii(subBuf, subSize, subStr);
    subWidget.invalidate();
}

template <class TitleWidget, class SubWidget>
inline void setHeaderText(TitleWidget& titleWidget, touchgfx::Unicode::UnicodeChar* titleBuf, uint16_t titleSize,
                          SubWidget& subWidget, touchgfx::Unicode::UnicodeChar* subBuf, uint16_t subSize,
                          const char* titleStr, const char* subStr,
                          touchgfx::colortype titleCol, touchgfx::colortype subCol)
{
    setTextAscii(titleBuf, titleSize, titleStr);
    setTextAscii(subBuf, subSize, subStr);
    titleWidget.setColor(titleCol);
    subWidget.setColor(subCol);
    titleWidget.invalidate();
    subWidget.invalidate();
}

template <class TitleWidget, class SubWidget>
inline void triggerHeaderFade(TitleWidget& titleWidget, SubWidget& subWidget)
{
    titleWidget.cancelFadeAnimation();
    subWidget.cancelFadeAnimation();
    titleWidget.setAlpha(0);
    subWidget.setAlpha(0);
    titleWidget.startFadeAnimation(255, 10, touchgfx::EasingEquations::cubicEaseOut);
    subWidget.startFadeAnimation(255, 12, touchgfx::EasingEquations::cubicEaseOut);
}

template <class TitleWidget>
inline void triggerErrorShake(TitleWidget& titleWidget)
{
    titleWidget.cancelMoveAnimation();
    titleWidget.setXY(-10, 12);
    titleWidget.startMoveAnimation(0, 12, 12, touchgfx::EasingEquations::backEaseOut);
}
}

class HoldBar : public HoldBarBase
{
public:
    HoldBar();
    virtual ~HoldBar() {}

    virtual void initialize();
    void updateProgress(bool isHoldingBtn, uint8_t holdProgressPct);

protected:
    bool    hasProgressSynced;
    bool    lastHolding;
    uint8_t lastHoldPct;
};

#endif // HOLDBAR_HPP
