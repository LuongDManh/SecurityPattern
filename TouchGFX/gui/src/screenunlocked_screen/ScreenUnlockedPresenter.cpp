#include <gui/screenunlocked_screen/ScreenUnlockedView.hpp>
#include <gui/screenunlocked_screen/ScreenUnlockedPresenter.hpp>

ScreenUnlockedPresenter::ScreenUnlockedPresenter(ScreenUnlockedView& v)
    : view(v),
      transitionStarted(false)
{
}

void ScreenUnlockedPresenter::activate()
{
    transitionStarted = false;
    if (model != 0) {
        view.syncFromModel(model->getFsm(), false, 0U, model->getLastNowMs());
    }
}

void ScreenUnlockedPresenter::deactivate()
{
}

void ScreenUnlockedPresenter::onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                                          uint8_t holdProgressPct, uint32_t nowMs)
{
    if (fsm.state != PATTERN_STATE_UNLOCKED) {
        if (!transitionStarted) {
            transitionStarted = true;
            view.routeToState(fsm.state);
        }
        return;
    }
    view.syncFromModel(fsm, isHoldingBtn, holdProgressPct, nowMs);
}
