#ifndef PATTERN_LOCK_WIDGET_HPP
#define PATTERN_LOCK_WIDGET_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/canvas/Circle.hpp>
#include <touchgfx/widgets/canvas/Line.hpp>
#include <touchgfx/widgets/canvas/PainterRGB565.hpp>
#include <touchgfx/Callback.hpp>
#include <stdint.h>
#include "pattern_logic.h"

class PatternLockWidget : public touchgfx::Container
{
public:
    static const int16_t WIDGET_WIDTH  = 240;
    static const int16_t WIDGET_HEIGHT = 190;

    PatternLockWidget();
    virtual ~PatternLockWidget() {}

    /* Dots are drawn by Circle widgets designed in TouchGFX Designer (owned by the view) */
    void bindDots(touchgfx::Circle* rings[PATTERN_MAX_LEN], touchgfx::Circle* dots[PATTERN_MAX_LEN]);
    void setPatternCallback(touchgfx::GenericCallback<const Pattern_t&>& callback);
    void setInputEnabled(bool enabled);
    void setAccentColor(touchgfx::colortype color);
    void clearPattern();
    void tick(uint32_t nowMs);

    virtual void handleClickEvent(const touchgfx::ClickEvent& evt);
    virtual void handleDragEvent(const touchgfx::DragEvent& evt);

private:
    static const int16_t DOT_X[9];
    static const int16_t DOT_Y[9];
    static const int16_t R_HIT_PRESS = 24;
    static const int16_t R_HIT_DRAG  = 18;
    static const uint32_t RELEASE_DEBOUNCE_MS = 70U;

    int8_t hitTest(int16_t x, int16_t y, int16_t radius) const;
    void   refreshVisuals();
    void   updateRubberLine(int16_t x, int16_t y);
    void   hideRubberLine();

    touchgfx::Line   segLines[PATTERN_MAX_LEN - 1];
    touchgfx::Line   rubberLine;
    touchgfx::Circle* outerRings[PATTERN_MAX_LEN];
    touchgfx::Circle* innerDots[PATTERN_MAX_LEN];

    touchgfx::PainterRGB565 idleRingPainter;
    touchgfx::PainterRGB565 idleDotPainter;
    touchgfx::PainterRGB565 activePainter;
    touchgfx::PainterRGB565 linePainter;

    Pattern_t currentPattern;
    bool      inputEnabled;
    bool      isDrawing;
    bool      pendingRelease;
    uint32_t  releaseStartMs;
    uint32_t  lastTickMs;

    touchgfx::GenericCallback<const Pattern_t&>* patternCallback;
};

#endif /* PATTERN_LOCK_WIDGET_HPP */
