#include <gui/screenregistersaved_screen/ScreenRegisterSavedView.hpp>
#include <gui/screenregistersaved_screen/ScreenRegisterSavedPresenter.hpp>

ScreenRegisterSavedPresenter::ScreenRegisterSavedPresenter(ScreenRegisterSavedView& v)
    : view(v),
      transitionStarted(false)
{
}

void ScreenRegisterSavedPresenter::activate()
{
    transitionStarted = false;
    if (model != 0) {
        view.syncFromModel(model->getFsm(), false, 0U, model->getLastNowMs());
    }
}

void ScreenRegisterSavedPresenter::deactivate()
{
}

void ScreenRegisterSavedPresenter::onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                                               uint8_t holdProgressPct, uint32_t nowMs)
{
    if (fsm.state != PATTERN_STATE_REGISTER_SAVED) {
        if (!transitionStarted) {
            transitionStarted = true;
            view.routeToState(fsm.state);
        }
        return;
    }
    view.syncFromModel(fsm, isHoldingBtn, holdProgressPct, nowMs);
}
