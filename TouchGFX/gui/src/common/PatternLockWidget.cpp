#include <gui/common/PatternLockWidget.hpp>
#include <touchgfx/Color.hpp>

using namespace touchgfx;

const int16_t PatternLockWidget::DOT_X[9] = {
    55, 120, 185,
    55, 120, 185,
    55, 120, 185
};

const int16_t PatternLockWidget::DOT_Y[9] = {
    30,  30,  30,
    95,  95,  95,
    160, 160, 160
};

PatternLockWidget::PatternLockWidget()
    : inputEnabled(true),
      isDrawing(false),
      pendingRelease(false),
      releaseStartMs(0U),
      lastTickMs(0U),
      patternCallback(0)
{
    setWidth(WIDGET_WIDTH);
    setHeight(WIDGET_HEIGHT);
    setTouchable(true);

    Pattern_Reset(&currentPattern);

    idleRingPainter.setColor(Color::getColorFromRGB(0x33, 0x41, 0x55));
    idleDotPainter.setColor(Color::getColorFromRGB(0x64, 0x74, 0x8B));
    activePainter.setColor(Color::getColorFromRGB(0x38, 0xBD, 0xF8));
    linePainter.setColor(Color::getColorFromRGB(0x38, 0xBD, 0xF8));

    /* Add connecting lines first so dot circles render cleanly on top */
    for (uint8_t i = 0U; i < PATTERN_MAX_LEN - 1U; i++) {
        segLines[i].setPosition(0, 0, WIDGET_WIDTH, WIDGET_HEIGHT);
        segLines[i].setPainter(linePainter);
        segLines[i].setLineWidth(5);
        segLines[i].setLineEndingStyle(Line::ROUND_CAP_ENDING);
        segLines[i].setVisible(false);
        add(segLines[i]);
    }

    rubberLine.setPosition(0, 0, WIDGET_WIDTH, WIDGET_HEIGHT);
    rubberLine.setPainter(linePainter);
    rubberLine.setLineWidth(4);
    rubberLine.setLineEndingStyle(Line::ROUND_CAP_ENDING);
    rubberLine.setVisible(false);
    add(rubberLine);

    for (uint8_t i = 0U; i < PATTERN_MAX_LEN; i++) {
        outerRings[i].setPosition(DOT_X[i] - 22, DOT_Y[i] - 22, 44, 44);
        outerRings[i].setCenter(22, 22);
        outerRings[i].setRadius(18);
        outerRings[i].setLineWidth(3);
        outerRings[i].setArc(0, 360);
        outerRings[i].setPainter(idleRingPainter);
        add(outerRings[i]);

        innerDots[i].setPosition(DOT_X[i] - 8, DOT_Y[i] - 8, 16, 16);
        innerDots[i].setCenter(8, 8);
        innerDots[i].setRadius(6);
        innerDots[i].setLineWidth(0);
        innerDots[i].setArc(0, 360);
        innerDots[i].setPainter(idleDotPainter);
        add(innerDots[i]);
    }
}

void PatternLockWidget::setPatternCallback(GenericCallback<const Pattern_t&>& callback)
{
    patternCallback = &callback;
}

void PatternLockWidget::setInputEnabled(bool enabled)
{
    inputEnabled = enabled;
    if (!enabled) {
        isDrawing = false;
        pendingRelease = false;
        hideRubberLine();
    }
}

void PatternLockWidget::setAccentColor(colortype color)
{
    activePainter.setColor(color);
    linePainter.setColor(color);
    invalidate();
}

void PatternLockWidget::clearPattern()
{
    Pattern_Reset(&currentPattern);
    isDrawing = false;
    pendingRelease = false;
    hideRubberLine();
    refreshVisuals();
}

void PatternLockWidget::tick(uint32_t nowMs)
{
    lastTickMs = nowMs;
    if (pendingRelease && (nowMs - releaseStartMs) >= RELEASE_DEBOUNCE_MS) {
        pendingRelease = false;
        isDrawing = false;
        hideRubberLine();
        if (currentPattern.length > 0U && patternCallback != 0 && patternCallback->isValid()) {
            patternCallback->execute(currentPattern);
        }
    }
}

int8_t PatternLockWidget::hitTest(int16_t x, int16_t y, int16_t radius) const
{
    int32_t r2 = (int32_t)radius * (int32_t)radius;
    for (uint8_t i = 0U; i < PATTERN_MAX_LEN; i++) {
        int32_t dx = (int32_t)x - (int32_t)DOT_X[i];
        int32_t dy = (int32_t)y - (int32_t)DOT_Y[i];
        if ((dx * dx + dy * dy) <= r2) {
            return (int8_t)i;
        }
    }
    return -1;
}

void PatternLockWidget::refreshVisuals()
{
    for (uint8_t i = 0U; i < PATTERN_MAX_LEN; i++) {
        bool selected = Pattern_Contains(&currentPattern, i);
        outerRings[i].setPainter(selected ? activePainter : idleRingPainter);
        innerDots[i].setPainter(selected ? activePainter : idleDotPainter);
    }

    for (uint8_t i = 0U; i < PATTERN_MAX_LEN - 1U; i++) {
        if ((i + 1U) < currentPattern.length) {
            uint8_t a = currentPattern.dots[i];
            uint8_t b = currentPattern.dots[i + 1U];
            segLines[i].setLine(DOT_X[a], DOT_Y[a], DOT_X[b], DOT_Y[b]);
            segLines[i].setVisible(true);
        } else {
            segLines[i].setVisible(false);
        }
    }
    invalidate();
}

void PatternLockWidget::updateRubberLine(int16_t x, int16_t y)
{
    if (currentPattern.length == 0U || currentPattern.length >= PATTERN_MAX_LEN) {
        hideRubberLine();
        return;
    }
    if (x < 0) x = 0;
    if (x >= WIDGET_WIDTH) x = WIDGET_WIDTH - 1;
    if (y < 0) y = 0;
    if (y >= WIDGET_HEIGHT) y = WIDGET_HEIGHT - 1;

    uint8_t lastDot = currentPattern.dots[currentPattern.length - 1U];
    rubberLine.setLine(DOT_X[lastDot], DOT_Y[lastDot], x, y);
    rubberLine.setVisible(true);
    invalidate();
}

void PatternLockWidget::hideRubberLine()
{
    if (rubberLine.isVisible()) {
        rubberLine.setVisible(false);
        invalidate();
    }
}

void PatternLockWidget::handleClickEvent(const ClickEvent& evt)
{
    if (!inputEnabled) {
        return;
    }

    if (evt.getType() == ClickEvent::PRESSED) {
        if (pendingRelease) {
            /* Finger re-touched within 70ms resistive micro-drop window */
            pendingRelease = false;
            int8_t dot = hitTest(evt.getX(), evt.getY(), R_HIT_DRAG);
            if (dot >= 0 && Pattern_AddDot(&currentPattern, (uint8_t)dot)) {
                refreshVisuals();
            }
            updateRubberLine(evt.getX(), evt.getY());
            return;
        }

        Pattern_Reset(&currentPattern);
        int8_t dot = hitTest(evt.getX(), evt.getY(), R_HIT_PRESS);
        if (dot >= 0) {
            isDrawing = true;
            Pattern_AddDot(&currentPattern, (uint8_t)dot);
            refreshVisuals();
            updateRubberLine(evt.getX(), evt.getY());
        } else {
            isDrawing = false;
            refreshVisuals();
        }
    } else if (evt.getType() == ClickEvent::RELEASED) {
        if (isDrawing) {
            pendingRelease = true;
            releaseStartMs = lastTickMs;
        }
    }
}

void PatternLockWidget::handleDragEvent(const DragEvent& evt)
{
    if (!inputEnabled) {
        return;
    }

    int16_t x = evt.getNewX();
    int16_t y = evt.getNewY();

    if (pendingRelease) {
        pendingRelease = false;
    }

    if (!isDrawing) {
        int8_t dot = hitTest(x, y, R_HIT_PRESS);
        if (dot >= 0) {
            Pattern_Reset(&currentPattern);
            isDrawing = true;
            Pattern_AddDot(&currentPattern, (uint8_t)dot);
            refreshVisuals();
            updateRubberLine(x, y);
        }
        return;
    }

    int8_t dot = hitTest(x, y, R_HIT_DRAG);
    if (dot >= 0 && Pattern_AddDot(&currentPattern, (uint8_t)dot)) {
        refreshVisuals();
    }
    updateRubberLine(x, y);
}
