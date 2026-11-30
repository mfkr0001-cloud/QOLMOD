
#pragma once

#include <Geode/Geode.hpp>
#include "../Client/CategoryNode.hpp"
#include "../Utils/AdvancedLabel/AdvLabelBMFont.hpp"
#include <Button.hpp>

using namespace geode::prelude;

class PCViewPanel : public CCMenu
{
    protected:
        static inline std::unordered_map<std::string, bool> collapsedState = {};

        std::string panelID = "";
        CategoryNode* body = nullptr;

        CCLayerColor* headerBG = nullptr;
        AdvLabelBMFont* titleLabel = nullptr;
        CCLabelBMFont* collapseLabel = nullptr;

        qolmod::Button* collapseBtn = nullptr;

        std::function<void()> layoutCallback = nullptr;

        bool init(
            const std::string& id,
            const std::string& title,
            CategoryNode* body
        );

    public:
        static constexpr float headerHeight = 20.0f;

        static PCViewPanel* create(
            const std::string& id,
            const std::string& title,
            CategoryNode* body
        );

        void setLayoutCallback(
            std::function<void()> callback
        );

        void setPanelSize(
            float width,
            float bodyHeight
        );

        void onToggleCollapse(CCObject* sender);

        bool isCollapsed();
        float getPanelHeight();
        CategoryNode* getBody();
};
