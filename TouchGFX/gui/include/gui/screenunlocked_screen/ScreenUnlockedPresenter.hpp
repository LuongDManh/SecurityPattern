#ifndef SCREENUNLOCKEDPRESENTER_HPP
#define SCREENUNLOCKEDPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class ScreenUnlockedView;

class ScreenUnlockedPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    ScreenUnlockedPresenter(ScreenUnlockedView& v);

    virtual void activate();
    virtual void deactivate();
    virtual ~ScreenUnlockedPresenter() {}

    virtual void onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                             uint8_t holdProgressPct, uint32_t nowMs);

private:
    ScreenUnlockedPresenter();

    ScreenUnlockedView& view;
    bool transitionStarted;
};

#endif // SCREENUNLOCKEDPRESENTER_HPP
