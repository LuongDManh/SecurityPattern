#ifndef SCREENREGISTERDRAWPRESENTER_HPP
#define SCREENREGISTERDRAWPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class ScreenRegisterDrawView;

class ScreenRegisterDrawPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    ScreenRegisterDrawPresenter(ScreenRegisterDrawView& v);

    virtual void activate();
    virtual void deactivate();
    virtual ~ScreenRegisterDrawPresenter() {}

    virtual void onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                             uint8_t holdProgressPct, uint32_t nowMs);
    void submitPattern(const Pattern_t& pattern);
    void cancelRegister();

private:
    ScreenRegisterDrawPresenter();

    ScreenRegisterDrawView& view;
    bool transitionStarted;
};

#endif // SCREENREGISTERDRAWPRESENTER_HPP
