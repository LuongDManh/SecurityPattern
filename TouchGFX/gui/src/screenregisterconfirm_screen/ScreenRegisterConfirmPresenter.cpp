#include <gui/screenregisterconfirm_screen/ScreenRegisterConfirmView.hpp>
#include <gui/screenregisterconfirm_screen/ScreenRegisterConfirmPresenter.hpp>

ScreenRegisterConfirmPresenter::ScreenRegisterConfirmPresenter(ScreenRegisterConfirmView& v)
    : view(v),
      transitionStarted(false)
{
}

void ScreenRegisterConfirmPresenter::activate()
{
    transitionStarted = false;
    if (model != 0) {
        view.syncFromModel(model->getFsm(), false, 0U, model->getLastNowMs());
    }
}

void ScreenRegisterConfirmPresenter::deactivate()
{
}

void ScreenRegisterConfirmPresenter::onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                                                 uint8_t holdProgressPct, uint32_t nowMs)
{
    if (fsm.state != PATTERN_STATE_REGISTER_CONFIRM) {
        if (!transitionStarted) {
            transitionStarted = true;
            view.routeToState(fsm.state);
        }
        return;
    }
    view.syncFromModel(fsm, isHoldingBtn, holdProgressPct, nowMs);
}

void ScreenRegisterConfirmPresenter::submitPattern(const Pattern_t& pattern)
{
    if (model != 0) {
        model->submitPattern(pattern);
    }
}

void ScreenRegisterConfirmPresenter::cancelRegister()
{
    if (model != 0) {
        model->cancelRegister();
    }
}
