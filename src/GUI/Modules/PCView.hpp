#pragma once

#include "../../Client/ModBoolModule.hpp"
#include "../AndroidUI.hpp"

using namespace geode::prelude;

// Switches between the mobile menu and the desktop-style PC View.
// The value is stored in the "pc-view" setting of mod.json (the same value that
// AndroidUI::create() reads), so the menu toggle and the Geode settings page always agree.
class PCView : public ModBoolModule
{
public:
    MODULE_SETUP(PCView)
    {
        setName("PC View");
        setID("pc-view");
        setCategory("Config/Menu");
        setDescription("Use the wide desktop-style layout with every category shown side by side. The menu reopens when this is toggled.");
        setOptionPointer(Mod::get()->getID(), "pc-view");
    }

    virtual void onToggle()
    {
        // The layout is built when the menu opens, so reopen it using the new view.
        Loader::get()->queueInMainThread([]
        {
            if (!AndroidUI::get())
                return;

            AndroidUI::get()->close();

            if (auto ui = AndroidUI::addToScene())
                ui->playAnimation(qolmod::MenuAnimation::None);
        });
    }
};
