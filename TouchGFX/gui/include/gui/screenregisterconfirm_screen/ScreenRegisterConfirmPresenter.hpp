#ifndef SCREENREGISTERCONFIRMPRESENTER_HPP
#define SCREENREGISTERCONFIRMPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class ScreenRegisterConfirmView;

class ScreenRegisterConfirmPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    ScreenRegisterConfirmPresenter(ScreenRegisterConfirmView& v);

    virtual void activate();
    virtual void deactivate();
    virtual ~ScreenRegisterConfirmPresenter() {}

    virtual void onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                             uint8_t holdProgressPct, uint32_t nowMs);
    void submitPattern(const Pattern_t& pattern);
    void cancelRegister();

private:
    ScreenRegisterConfirmPresenter();

    ScreenRegisterConfirmView& view;
    bool transitionStarted;
};

#endif // SCREENREGISTERCONFIRMPRESENTER_HPP
