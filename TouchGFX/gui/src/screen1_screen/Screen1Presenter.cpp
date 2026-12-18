#include <gui/screen1_screen/Screen1View.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>

Screen1Presenter::Screen1Presenter(Screen1View& v)
    : view(v)
{
}

void Screen1Presenter::activate()
{
    if (model != 0) {
        view.updateFromModel(model->getFsm(), false, 0U, 0U);
    }
}

void Screen1Presenter::deactivate()
{
}

void Screen1Presenter::onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                                   uint8_t holdProgressPct, uint32_t nowMs)
{
    view.updateFromModel(fsm, isHoldingBtn, holdProgressPct, nowMs);
}

void Screen1Presenter::submitPattern(const Pattern_t& pattern)
{
    if (model != 0) {
        model->submitPattern(pattern);
    }
}

void Screen1Presenter::cancelRegister()
{
    if (model != 0) {
        model->cancelRegister();
    }
}
