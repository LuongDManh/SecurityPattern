#ifndef SCREENLOCKOUTPRESENTER_HPP
#define SCREENLOCKOUTPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class ScreenLockoutView;

class ScreenLockoutPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    ScreenLockoutPresenter(ScreenLockoutView& v);

    virtual void activate();
    virtual void deactivate();
    virtual ~ScreenLockoutPresenter() {}

    virtual void onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                             uint8_t holdProgressPct, uint32_t nowMs);

private:
    ScreenLockoutPresenter();

    ScreenLockoutView& view;
    bool transitionStarted;
};

#endif // SCREENLOCKOUTPRESENTER_HPP
