#ifndef SCREENREGISTERDRAWVIEW_HPP
#define SCREENREGISTERDRAWVIEW_HPP

#include <gui_generated/screenregisterdraw_screen/ScreenRegisterDrawViewBase.hpp>
#include <gui/screenregisterdraw_screen/ScreenRegisterDrawPresenter.hpp>
#include <touchgfx/Callback.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

class ScreenRegisterDrawView : public ScreenRegisterDrawViewBase
{
public:
    ScreenRegisterDrawView();
    virtual ~ScreenRegisterDrawView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    virtual void onCancelClicked();

    void routeToState(PatternState_t nextState);
    void syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                       uint8_t holdProgressPct, uint32_t nowMs);

protected:
    void onPatternCompleted(const Pattern_t& pattern);

    touchgfx::Callback<ScreenRegisterDrawView, const Pattern_t&> patternCallback;
    bool              hasSyncedOnce;
    PatternFeedback_t lastFeedback;
    bool              lastCanCancel;
};

#endif // SCREENREGISTERDRAWVIEW_HPP
