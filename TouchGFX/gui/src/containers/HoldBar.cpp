#include <gui/containers/HoldBar.hpp>

HoldBar::HoldBar()
    : hasProgressSynced(false),
      lastHolding(false),
      lastHoldPct(0xFFU)
{
}

void HoldBar::initialize()
{
    HoldBarBase::initialize();
    holdProgress.setVisible(false);
    holdProgress.setValue(0);
}

void HoldBar::updateProgress(bool isHoldingBtn, uint8_t holdProgressPct)
{
    if (hasProgressSynced && isHoldingBtn == lastHolding && holdProgressPct == lastHoldPct) {
        return;
    }
    hasProgressSynced = true;
    lastHolding = isHoldingBtn;
    lastHoldPct = holdProgressPct;

    holdProgress.setVisible(isHoldingBtn);
    holdProgress.setValue(isHoldingBtn ? holdProgressPct : 0);
    holdProgress.invalidate();
}
