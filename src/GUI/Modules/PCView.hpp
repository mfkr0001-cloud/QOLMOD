#pragma once

#include "../../Client/Module.hpp"

using namespace geode::prelude;

// Enables the wider desktop-style layout while keeping the original mobile
// layout available as the default.
class PCView : public Module
{
public:
    MODULE_SETUP(PCView)
    {
        setName("PC View");
        setID("pc-view");
        setCategory("Config/Menu");
        setDescription("Use a wider desktop-style menu layout. Takes effect when the menu is opened again.");
        setDefaultEnabled(false);
    }
};

SUBMIT_HACK(PCView);
