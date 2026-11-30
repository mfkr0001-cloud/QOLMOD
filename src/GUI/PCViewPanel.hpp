#pragma once

#include <Geode/Geode.hpp>
#include "../Client/CategoryNode.hpp"
#include "../Utils/AdvancedLabel/AdvLabelBMFont.hpp"
#include <Button.hpp>

using namespace geode::prelude;

// One category in PC View: a flat red header (title + collapse button)
// with the category's own CategoryNode as the body underneath.
// The panel is anchored at its top left corner.
class PCViewPanel : public CCMenu
{
    protected:
        // remembered between menu reopens
        static inline std::unordered_map<std::string, bool> collapsedState = {};

        std::string panelID = "";
        CategoryNode* body = nullptr;
        CCLayerColor* headerBG = nullptr;
        AdvLabelBMFont* titleLabel = nullptr;
        CCLabelBMFont* collapseLabel = nullptr;
        qolmod::Button* collapseBtn = nullptr;
        std::function<void()> layoutCallback = nullptr;

        bool init(const std::string& id, const std::string& title, CategoryNode* body);

    public:
        static constexpr float headerHeight = 13.0f;

        static PCViewPanel* create(const std::string& id, const std::string& title, CategoryNode* body);

        // called after the panel was collapsed or expanded so the columns can be rebuilt
        void setLayoutCallback(std::function<void()> callback);

        // lays out the header and the body for the given width / body height
        void setPanelSize(float width, float bodyHeight);

        void onToggleCollapse(CCObject* sender);

        bool isCollapsed();
        float getPanelHeight();
        CategoryNode* getBody();
};
