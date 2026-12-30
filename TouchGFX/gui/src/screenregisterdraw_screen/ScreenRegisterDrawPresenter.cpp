#include <gui/screenregisterdraw_screen/ScreenRegisterDrawView.hpp>
#include <gui/screenregisterdraw_screen/ScreenRegisterDrawPresenter.hpp>

ScreenRegisterDrawPresenter::ScreenRegisterDrawPresenter(ScreenRegisterDrawView& v)
    : view(v),
      transitionStarted(false)
{
}

void ScreenRegisterDrawPresenter::activate()
{
    transitionStarted = false;
    if (model != 0) {
        view.syncFromModel(model->getFsm(), false, 0U, model->getLastNowMs());
    }
}

void ScreenRegisterDrawPresenter::deactivate()
{
}

void ScreenRegisterDrawPresenter::onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                                              uint8_t holdProgressPct, uint32_t nowMs)
{
    if (fsm.state != PATTERN_STATE_REGISTER_DRAW) {
        if (!transitionStarted) {
            transitionStarted = true;
            view.routeToState(fsm.state);
        }
        return;
    }
    view.syncFromModel(fsm, isHoldingBtn, holdProgressPct, nowMs);
}

void ScreenRegisterDrawPresenter::submitPattern(const Pattern_t& pattern)
{
    if (model != 0) {
        model->submitPattern(pattern);
    }
}

void ScreenRegisterDrawPresenter::cancelRegister()
{
    if (model != 0) {
        model->cancelRegister();
    }
}
