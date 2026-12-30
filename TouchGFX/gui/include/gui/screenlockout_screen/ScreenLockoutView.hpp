#ifndef SCREENLOCKOUTVIEW_HPP
#define SCREENLOCKOUTVIEW_HPP

#include <gui_generated/screenlockout_screen/ScreenLockoutViewBase.hpp>
#include <gui/screenlockout_screen/ScreenLockoutPresenter.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

class ScreenLockoutView : public ScreenLockoutViewBase
{
public:
    ScreenLockoutView();
    virtual ~ScreenLockoutView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void routeToState(PatternState_t nextState);
    void syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                       uint8_t holdProgressPct, uint32_t nowMs);

protected:
    uint32_t lastRemainSec;
};

#endif // SCREENLOCKOUTVIEW_HPP
