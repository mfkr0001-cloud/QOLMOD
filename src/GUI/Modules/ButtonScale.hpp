#pragma once

#include "../../Client/FloatSliderModule.hpp"

using namespace geode::prelude;

class ButtonScale : public FloatSliderModule
{
public:
    MODULE_SETUP(ButtonScale)
    {
        setName("Scale:");
        setID("button-scale");
        setCategory("Config/Button");
        setDescription("Controls the floating QOLMod button size.");
        setDefaultValue(0.85f);
        setSnapValues({ 0.85f });
        setRange(0.3f, 3.0f);
    }
};

SUBMIT_HACK(ButtonScale);
