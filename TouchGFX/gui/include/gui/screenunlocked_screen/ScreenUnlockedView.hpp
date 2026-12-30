#ifndef SCREENUNLOCKEDVIEW_HPP
#define SCREENUNLOCKEDVIEW_HPP

#include <gui_generated/screenunlocked_screen/ScreenUnlockedViewBase.hpp>
#include <gui/screenunlocked_screen/ScreenUnlockedPresenter.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

class ScreenUnlockedView : public ScreenUnlockedViewBase
{
public:
    ScreenUnlockedView();
    virtual ~ScreenUnlockedView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void routeToState(PatternState_t nextState);
    void syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                       uint8_t holdProgressPct, uint32_t nowMs);

protected:
    uint32_t lastRemainSec;
};

#endif // SCREENUNLOCKEDVIEW_HPP
