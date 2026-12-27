#include <gui/screen1_screen/Screen1View.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/canvas_widget_renderer/CanvasWidgetRenderer.hpp>
#include <stdio.h>

using namespace touchgfx;

/* Placed in .bss (never on GUI_Task stack) for anti-aliased CanvasWidget rendering */
static uint8_t s_canvasBuffer[12 * 1024];

Screen1View::Screen1View()
    : patternCallback(this, &Screen1View::onPatternCompleted),
      cancelCallback(this, &Screen1View::onCancelClicked),
      hasSyncedOnce(false),
      lastState(PATTERN_STATE_LOCKED),
      lastFeedback(PATTERN_FB_NONE),
      lastRemainSec(0xFFFFFFFFUL),
      lastWrongAttempts(0xFFU),
      lastCanCancel(false),
      lastHolding(false),
      lastHoldPct(0xFFU)
{
}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();

    CanvasWidgetRenderer::setupBuffer(s_canvasBuffer, sizeof(s_canvasBuffer));

    /* Enforce the Dark Mode palette and initial hidden state (Designer keeps widgets visible for preview) */
    bgBox.setColor(Color::getColorFromRGB(0x0F, 0x17, 0x2A));
    holdBarBg.setVisible(false);
    holdBarFill.setVisible(false);
    holdBarFill.setWidth(0);
    cancelBtnBox.setColor(Color::getColorFromRGB(0x1E, 0x29, 0x3B));
    cancelBtnText.setColor(Color::getColorFromRGB(0xE2, 0xE8, 0xF0));
    cancelBtnBox.setVisible(false);
    cancelBtnText.setVisible(false);

    patternWidget.setXY(0, 84);
    patternWidget.setPatternCallback(patternCallback);
    add(patternWidget);

    /* Use the 9 dots designed in TouchGFX Designer; re-add them above the widget's
     * connecting lines so the lines pass underneath the dots. */
    Circle* rings[PATTERN_MAX_LEN] = { &ring0, &ring1, &ring2, &ring3, &ring4, &ring5, &ring6, &ring7, &ring8 };
    Circle* dots[PATTERN_MAX_LEN]  = { &dot0, &dot1, &dot2, &dot3, &dot4, &dot5, &dot6, &dot7, &dot8 };
    patternWidget.bindDots(rings, dots);
    for (uint8_t i = 0U; i < PATTERN_MAX_LEN; i++) {
        remove(*rings[i]);
        add(*rings[i]);
        remove(*dots[i]);
        add(*dots[i]);
    }

    cancelTouchArea.setPosition(cancelBtnBox.getX(), cancelBtnBox.getY(),
                                cancelBtnBox.getWidth(), cancelBtnBox.getHeight());
    cancelTouchArea.setColor(Color::getColorFromRGB(0, 0, 0));
    cancelTouchArea.setAlpha(0);
    cancelTouchArea.setTouchable(true);
    cancelTouchArea.setClickAction(cancelCallback);
    cancelTouchArea.setVisible(false);
    add(cancelTouchArea);
}

void Screen1View::tearDownScreen()
{
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::onPatternCompleted(const Pattern_t& pattern)
{
    presenter->submitPattern(pattern);
}

void Screen1View::onCancelClicked(const Box& box, const ClickEvent& evt)
{
    (void)box;
    if (evt.getType() == ClickEvent::RELEASED) {
        presenter->cancelRegister();
    }
}

void Screen1View::setTextAscii(Unicode::UnicodeChar* buf, uint16_t bufSize, const char* str)
{
    Unicode::strncpy(buf, str, bufSize - 1U);
    buf[bufSize - 1U] = 0;
}

void Screen1View::updateFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                                  uint8_t holdProgressPct, uint32_t nowMs)
{
    patternWidget.tick(nowMs);

    /* Update 3s USER button hold progress bar */
    if (!hasSyncedOnce || isHoldingBtn != lastHolding || holdProgressPct != lastHoldPct) {
        lastHolding = isHoldingBtn;
        lastHoldPct = holdProgressPct;
        holdBarBg.setVisible(isHoldingBtn);
        holdBarFill.setVisible(isHoldingBtn);
        if (isHoldingBtn) {
            int16_t w = (int16_t)((200U * (uint32_t)holdProgressPct) / 100U);
            holdBarFill.setWidth(w);
        }
        holdBarBg.invalidate();
        holdBarFill.invalidate();
    }

    uint32_t remMs = PatternFSM_GetRemainingMs(&fsm, nowMs);
    uint32_t remSec = (remMs + 999U) / 1000U;
    bool canCancel = PatternFSM_CanCancel(&fsm);

    bool uiDirty = (!hasSyncedOnce) ||
                   (fsm.state != lastState) ||
                   (fsm.feedback != lastFeedback) ||
                   (remSec != lastRemainSec) ||
                   (fsm.wrong_attempts != lastWrongAttempts) ||
                   (canCancel != lastCanCancel);

    if (!uiDirty) {
        return;
    }

    bool stateChanged = (!hasSyncedOnce) || (fsm.state != lastState);
    bool feedbackCleared = hasSyncedOnce && (lastFeedback != PATTERN_FB_NONE) && (fsm.feedback == PATTERN_FB_NONE);

    hasSyncedOnce = true;
    lastState = fsm.state;
    lastFeedback = fsm.feedback;
    lastRemainSec = remSec;
    lastWrongAttempts = fsm.wrong_attempts;
    lastCanCancel = canCancel;

    patternWidget.setInputEnabled(PatternFSM_IsInputEnabled(&fsm));

    /* Clear drawn pattern on transitions back to input states or after error timeout */
    if (feedbackCleared ||
        (stateChanged && (fsm.state == PATTERN_STATE_LOCKED ||
                          fsm.state == PATTERN_STATE_REGISTER_DRAW ||
                          fsm.state == PATTERN_STATE_REGISTER_CONFIRM))) {
        patternWidget.clearPattern();
    }

    const colortype colCyan  = Color::getColorFromRGB(0x38, 0xBD, 0xF8);
    const colortype colGreen = Color::getColorFromRGB(0x22, 0xC5, 0x5E);
    const colortype colRed   = Color::getColorFromRGB(0xEF, 0x44, 0x44);
    const colortype colAmber = Color::getColorFromRGB(0xF5, 0x9E, 0x0B);
    const colortype colWhite = Color::getColorFromRGB(0xF8, 0xFA, 0xFC);
    const colortype colMuted = Color::getColorFromRGB(0x94, 0xA3, 0xB8);

    char subStr[SUBTITLETEXT_SIZE];
    subStr[0] = '\0';

    switch (fsm.state) {
    case PATTERN_STATE_LOCKED:
        if (fsm.feedback == PATTERN_FB_TOO_SHORT) {
            setTextAscii(titleTextBuffer, TITLETEXT_SIZE, "TOO SHORT");
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "Connect at least 4 dots");
            titleText.setColor(colRed);
            subtitleText.setColor(colRed);
            patternWidget.setAccentColor(colRed);
        } else if (fsm.feedback == PATTERN_FB_ERROR) {
            setTextAscii(titleTextBuffer, TITLETEXT_SIZE, "WRONG PATTERN");
            snprintf(subStr, sizeof(subStr), "Try again (%u/%u)",
                     (unsigned)fsm.wrong_attempts, (unsigned)PATTERN_MAX_WRONG_ATTEMPTS);
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, subStr);
            titleText.setColor(colRed);
            subtitleText.setColor(colRed);
            patternWidget.setAccentColor(colRed);
        } else {
            setTextAscii(titleTextBuffer, TITLETEXT_SIZE, "DRAW PATTERN");
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "Hold USER 3s to register");
            titleText.setColor(colWhite);
            subtitleText.setColor(colMuted);
            patternWidget.setAccentColor(colCyan);
        }
        break;

    case PATTERN_STATE_UNLOCKED:
        setTextAscii(titleTextBuffer, TITLETEXT_SIZE, "UNLOCKED!");
        snprintf(subStr, sizeof(subStr), "Auto lock in %lus...", (unsigned long)remSec);
        setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, subStr);
        titleText.setColor(colGreen);
        subtitleText.setColor(colGreen);
        patternWidget.setAccentColor(colGreen);
        break;

    case PATTERN_STATE_LOCKOUT:
        setTextAscii(titleTextBuffer, TITLETEXT_SIZE, "LOCKED OUT");
        snprintf(subStr, sizeof(subStr), "Try again in %lus", (unsigned long)remSec);
        setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, subStr);
        titleText.setColor(colRed);
        subtitleText.setColor(colRed);
        patternWidget.setAccentColor(colRed);
        break;

    case PATTERN_STATE_REGISTER_DRAW:
        setTextAscii(titleTextBuffer, TITLETEXT_SIZE, "REGISTER NEW");
        if (fsm.feedback == PATTERN_FB_TOO_SHORT) {
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "At least 4 dots required");
            titleText.setColor(colAmber);
            subtitleText.setColor(colRed);
            patternWidget.setAccentColor(colRed);
        } else if (fsm.feedback == PATTERN_FB_MISMATCH) {
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "Mismatch! Draw again");
            titleText.setColor(colAmber);
            subtitleText.setColor(colRed);
            patternWidget.setAccentColor(colRed);
        } else if (fsm.feedback == PATTERN_FB_SAVE_ERROR) {
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "Flash error! Retry");
            titleText.setColor(colRed);
            subtitleText.setColor(colRed);
            patternWidget.setAccentColor(colRed);
        } else {
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "Draw new pattern (4-9)");
            titleText.setColor(colAmber);
            subtitleText.setColor(colMuted);
            patternWidget.setAccentColor(colAmber);
        }
        break;

    case PATTERN_STATE_REGISTER_CONFIRM:
        setTextAscii(titleTextBuffer, TITLETEXT_SIZE, "CONFIRM PATTERN");
        if (fsm.feedback == PATTERN_FB_TOO_SHORT) {
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "At least 4 dots required");
            titleText.setColor(colAmber);
            subtitleText.setColor(colRed);
            patternWidget.setAccentColor(colRed);
        } else {
            setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "Draw pattern again");
            titleText.setColor(colAmber);
            subtitleText.setColor(colMuted);
            patternWidget.setAccentColor(colAmber);
        }
        break;

    case PATTERN_STATE_REGISTER_SAVED:
        setTextAscii(titleTextBuffer, TITLETEXT_SIZE, "PATTERN SAVED!");
        setTextAscii(subtitleTextBuffer, SUBTITLETEXT_SIZE, "Locking device...");
        titleText.setColor(colGreen);
        subtitleText.setColor(colGreen);
        patternWidget.setAccentColor(colGreen);
        break;
    }

    cancelBtnBox.setVisible(canCancel);
    cancelBtnText.setVisible(canCancel);
    cancelTouchArea.setVisible(canCancel);

    titleText.invalidate();
    subtitleText.invalidate();
    cancelBtnBox.invalidate();
    cancelBtnText.invalidate();
}
