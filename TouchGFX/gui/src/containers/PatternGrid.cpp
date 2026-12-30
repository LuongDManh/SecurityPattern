#include <gui/containers/PatternGrid.hpp>

using namespace touchgfx;

PatternGrid::PatternGrid()
{
}

void PatternGrid::initialize()
{
    PatternGridBase::initialize();

    patternWidget.setXY(0, 0);
    add(patternWidget);

    /* Keep Designer circles above PatternLockWidget connecting lines */
    Circle* rings[PATTERN_MAX_LEN] = { &ring0, &ring1, &ring2, &ring3, &ring4, &ring5, &ring6, &ring7, &ring8 };
    Circle* dots[PATTERN_MAX_LEN]  = { &dot0, &dot1, &dot2, &dot3, &dot4, &dot5, &dot6, &dot7, &dot8 };
    patternWidget.bindDots(rings, dots);
    for (uint8_t i = 0U; i < PATTERN_MAX_LEN; i++) {
        remove(*rings[i]);
        add(*rings[i]);
        remove(*dots[i]);
        add(*dots[i]);
    }
}

void PatternGrid::setPatternCallback(GenericCallback<const Pattern_t&>& callback)
{
    patternWidget.setPatternCallback(callback);
}

void PatternGrid::setInputEnabled(bool enabled)
{
    patternWidget.setInputEnabled(enabled);
}

void PatternGrid::setAccentColor(colortype color)
{
    patternWidget.setAccentColor(color);
}

void PatternGrid::clearPattern()
{
    patternWidget.clearPattern();
}

void PatternGrid::tick(uint32_t nowMs)
{
    patternWidget.tick(nowMs);
}
