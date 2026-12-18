#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>
#include <stdint.h>
#include "pattern_fsm.h"

class ModelListener
{
public:
    ModelListener() : model(0) {}

    virtual ~ModelListener() {}

    void bind(Model* m)
    {
        model = m;
    }

    virtual void onModelTick(const PatternFSM_t& fsm, bool isHoldingBtn,
                             uint8_t holdProgressPct, uint32_t nowMs)
    {
        (void)fsm;
        (void)isHoldingBtn;
        (void)holdProgressPct;
        (void)nowMs;
    }

protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
