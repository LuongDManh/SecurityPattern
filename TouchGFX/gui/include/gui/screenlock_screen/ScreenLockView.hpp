#ifndef SCREENLOCKVIEW_HPP
#define SCREENLOCKVIEW_HPP

#include <gui_generated/screenlock_screen/ScreenLockViewBase.hpp>
#include <gui/screenlock_screen/ScreenLockPresenter.hpp>
#include <touchgfx/Callback.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

class ScreenLockView : public ScreenLockViewBase
{
public:
    ScreenLockView();
    virtual ~ScreenLockView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void routeToState(PatternState_t nextState, bool isFirstBoot);
    void syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                       uint8_t holdProgressPct, uint32_t nowMs);

protected:
    void onPatternCompleted(const Pattern_t& pattern);

    touchgfx::Callback<ScreenLockView, const Pattern_t&> patternCallback;
    bool              hasSyncedOnce;
    PatternFeedback_t lastFeedback;
    uint8_t           lastWrongAttempts;
};

#endif // SCREENLOCKVIEW_HPP
