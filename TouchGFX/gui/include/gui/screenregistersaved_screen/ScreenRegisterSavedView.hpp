#ifndef SCREENREGISTERSAVEDVIEW_HPP
#define SCREENREGISTERSAVEDVIEW_HPP

#include <gui_generated/screenregistersaved_screen/ScreenRegisterSavedViewBase.hpp>
#include <gui/screenregistersaved_screen/ScreenRegisterSavedPresenter.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

class ScreenRegisterSavedView : public ScreenRegisterSavedViewBase
{
public:
    ScreenRegisterSavedView();
    virtual ~ScreenRegisterSavedView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void routeToState(PatternState_t nextState);
    void syncFromModel(const PatternFSM_t& fsm, bool isHoldingBtn,
                       uint8_t holdProgressPct, uint32_t nowMs);
};

#endif // SCREENREGISTERSAVEDVIEW_HPP
