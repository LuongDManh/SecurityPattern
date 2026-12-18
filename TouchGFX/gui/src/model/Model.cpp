#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>

#ifndef SIMULATOR
#include "main.h"
#include "pattern_storage.h"
#include "led_status.h"
#else
static bool      simHasPattern = false;
static Pattern_t simPattern;
static uint32_t  simTickMs = 0U;

static bool simLoadPattern(Pattern_t* out)
{
    if (!simHasPattern) {
        return false;
    }
    *out = simPattern;
    return true;
}

static bool simSavePattern(const Pattern_t* in)
{
    simPattern = *in;
    simHasPattern = true;
    return true;
}
#endif

Model::Model()
    : modelListener(0),
      lastNowMs(0U)
{
#ifndef SIMULATOR
    lastNowMs = HAL_GetTick();
    PatternFSM_Init(&fsm, PatternStorage_Load, PatternStorage_Save, lastNowMs);
    ButtonHandler_Init(&btn, lastNowMs);
#else
    lastNowMs = 0U;
    PatternFSM_Init(&fsm, simLoadPattern, simSavePattern, lastNowMs);
    ButtonHandler_Init(&btn, lastNowMs);
#endif
}

void Model::tick()
{
#ifndef SIMULATOR
    lastNowMs = HAL_GetTick();
    bool btnPressed = (HAL_GPIO_ReadPin(USER_BTN_GPIO_Port, USER_BTN_Pin) == GPIO_PIN_SET);
#else
    simTickMs += 16U;
    lastNowMs = simTickMs;
    bool btnPressed = false;
#endif

    if (ButtonHandler_Update(&btn, btnPressed, lastNowMs)) {
        PatternFSM_OnLongPress3s(&fsm, lastNowMs);
    }

    PatternFSM_Tick(&fsm, lastNowMs);

#ifndef SIMULATOR
    LedStatus_Update(fsm.state, fsm.feedback, ButtonHandler_IsHolding(&btn), lastNowMs);
#endif

    if (modelListener != 0) {
        modelListener->onModelTick(fsm,
                                   ButtonHandler_IsHolding(&btn),
                                   ButtonHandler_GetProgressPct(&btn),
                                   lastNowMs);
    }
}

void Model::submitPattern(const Pattern_t& pattern)
{
    PatternFSM_OnPatternSubmitted(&fsm, &pattern, lastNowMs);
}

void Model::cancelRegister()
{
    PatternFSM_OnCancel(&fsm, lastNowMs);
}
