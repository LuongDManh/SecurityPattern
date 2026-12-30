#ifndef SCREENREGISTERSAVEDPRESENTER_HPP
#define SCREENREGISTERSAVEDPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class ScreenRegisterSavedView;

class ScreenRegisterSavedPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    ScreenRegisterSavedPresenter(ScreenRegisterSavedView& v);

    virtual void activate();
    virtual void deactivate();
    virtual ~ScreenRegisterSavedPresenter() {}

    virtual void onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                             uint8_t holdProgressPct, uint32_t nowMs);

private:
    ScreenRegisterSavedPresenter();

    ScreenRegisterSavedView& view;
    bool transitionStarted;
};

#endif // SCREENREGISTERSAVEDPRESENTER_HPP
