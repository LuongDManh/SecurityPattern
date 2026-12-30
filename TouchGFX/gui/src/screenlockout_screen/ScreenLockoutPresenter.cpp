#include <gui/screenlockout_screen/ScreenLockoutView.hpp>
#include <gui/screenlockout_screen/ScreenLockoutPresenter.hpp>

ScreenLockoutPresenter::ScreenLockoutPresenter(ScreenLockoutView& v)
    : view(v),
      transitionStarted(false)
{
}

void ScreenLockoutPresenter::activate()
{
    transitionStarted = false;
    if (model != 0) {
        view.syncFromModel(model->getFsm(), false, 0U, model->getLastNowMs());
    }
}

void ScreenLockoutPresenter::deactivate()
{
}

void ScreenLockoutPresenter::onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                                         uint8_t holdProgressPct, uint32_t nowMs)
{
    if (fsm.state != PATTERN_STATE_LOCKOUT) {
        if (!transitionStarted) {
            transitionStarted = true;
            view.routeToState(fsm.state);
        }
        return;
    }
    view.syncFromModel(fsm, isHoldingBtn, holdProgressPct, nowMs);
}
