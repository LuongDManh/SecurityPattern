#ifndef MODEL_HPP
#define MODEL_HPP

#include <stdint.h>
#include "pattern_fsm.h"
#include "button_handler.h"

class ModelListener;

class Model
{
public:
    Model();

    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }

    void tick();
    void submitPattern(const Pattern_t& pattern);
    void cancelRegister();
    const PatternFSM_t& getFsm() const { return fsm; }
    uint32_t getLastNowMs() const { return lastNowMs; }

protected:
    ModelListener*  modelListener;
    PatternFSM_t    fsm;
    ButtonHandler_t btn;
    uint32_t        lastNowMs;
};

#endif // MODEL_HPP
