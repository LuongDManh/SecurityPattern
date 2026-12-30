#ifndef SCREENLOCKPRESENTER_HPP
#define SCREENLOCKPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class ScreenLockView;

class ScreenLockPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    ScreenLockPresenter(ScreenLockView& v);

    virtual void activate();
    virtual void deactivate();
    virtual ~ScreenLockPresenter() {}

    virtual void onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                             uint8_t holdProgressPct, uint32_t nowMs);
    void submitPattern(const Pattern_t& pattern);

private:
    ScreenLockPresenter();

    ScreenLockView& view;
    bool transitionStarted;
};

#endif // SCREENLOCKPRESENTER_HPP
