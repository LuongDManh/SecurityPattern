#ifndef SCREENREGISTERCONFIRMVIEW_HPP
#define SCREENREGISTERCONFIRMVIEW_HPP

#include <gui_generated/screenregisterconfirm_screen/ScreenRegisterConfirmViewBase.hpp>
#include <gui/screenregisterconfirm_screen/ScreenRegisterConfirmPresenter.hpp>
#include <touchgfx/Callback.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

class ScreenRegisterConfirmView : public ScreenRegisterConfirmViewBase
{
public:
    ScreenRegisterConfirmView();
    virtual ~ScreenRegisterConfirmView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    virtual void onCancelClicked();

    void routeToState(PatternState_t nextState);
    void syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                       uint8_t holdProgressPct, uint32_t nowMs);

protected:
    void onPatternCompleted(const Pattern_t& pattern);

    touchgfx::Callback<ScreenRegisterConfirmView, const Pattern_t&> patternCallback;
    bool              hasSyncedOnce;
    PatternFeedback_t lastFeedback;
    bool              lastCanCancel;
};

#endif // SCREENREGISTERCONFIRMVIEW_HPP
