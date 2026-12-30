#ifndef PATTERNGRID_HPP
#define PATTERNGRID_HPP

#include <gui_generated/containers/PatternGridBase.hpp>
#include <gui/common/PatternLockWidget.hpp>
#include <touchgfx/Callback.hpp>
#include <touchgfx/Color.hpp>
#include <stdint.h>

class PatternGrid : public PatternGridBase
{
public:
    PatternGrid();
    virtual ~PatternGrid() {}

    virtual void initialize();

    void setPatternCallback(touchgfx::GenericCallback<const Pattern_t&>& callback);
    void setInputEnabled(bool enabled);
    void setAccentColor(touchgfx::colortype color);
    void clearPattern();
    void tick(uint32_t nowMs);

protected:
    PatternLockWidget patternWidget;
};

#endif // PATTERNGRID_HPP
