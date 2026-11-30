#pragma once

#include "../../Client/FloatSliderModule.hpp"

using namespace geode::prelude;

class ButtonOpacity : public FloatSliderModule
{
    public:
        MODULE_SETUP(ButtonOpacity)
        {
            setName("Opacity:");
            setID("button-opacity");
            setCategory("Config/Button");
            setDefaultValue(0.4f);
            setSnapValues({ 0.4f });
            setRange(0.0f, 1.0f);
        }
};

SUBMIT_HACK(ButtonOpacity);
