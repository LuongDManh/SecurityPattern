#ifndef SCREEN1PRESENTER_HPP
#define SCREEN1PRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class Screen1View;

class Screen1Presenter : public touchgfx::Presenter, public ModelListener
{
public:
    Screen1Presenter(Screen1View& v);

    virtual void activate();
    virtual void deactivate();
    virtual ~Screen1Presenter() {}

    virtual void onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                             uint8_t holdProgressPct, uint32_t nowMs);

    void submitPattern(const Pattern_t& pattern);
    void cancelRegister();

private:
    Screen1Presenter();

    Screen1View& view;
};

#endif // SCREEN1PRESENTER_HPP
