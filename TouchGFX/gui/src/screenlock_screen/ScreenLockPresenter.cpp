#include <gui/screenlock_screen/ScreenLockView.hpp>
#include <gui/screenlock_screen/ScreenLockPresenter.hpp>

ScreenLockPresenter::ScreenLockPresenter(ScreenLockView& v)
    : view(v),
      transitionStarted(false)
{
}

void ScreenLockPresenter::activate()
{
    transitionStarted = false;
    if (model != 0 && model->getFsm().state == PATTERN_STATE_LOCKED) {
        view.syncFromModel(model->getFsm(), false, 0U, model->getLastNowMs());
    }
}

void ScreenLockPresenter::deactivate()
{
}

void ScreenLockPresenter::onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                                      uint8_t holdProgressPct, uint32_t nowMs)
{
    if (fsm.state != PATTERN_STATE_LOCKED) {
        if (!transitionStarted) {
            transitionStarted = true;
            view.routeToState(fsm.state, !fsm.has_stored_pattern);
        }
        return;
    }
    view.syncFromModel(fsm, isHoldingBtn, holdProgressPct, nowMs);
}

void ScreenLockPresenter::submitPattern(const Pattern_t& pattern)
{
    if (model != 0) {
        model->submitPattern(pattern);
    }
}
