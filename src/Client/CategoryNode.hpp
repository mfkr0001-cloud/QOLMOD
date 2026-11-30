#pragma once

#include <Geode/Geode.hpp>
#include "Module.hpp"
#include "ModuleNode.hpp"
#include "../GUI/BetterScrollbar.hpp"
#include "../GUI/EasyBG.hpp"
#include "../Utils/AdvancedLabel/AdvLabelBMFont.hpp"

using namespace geode::prelude;

class CategoryNode : public CCMenu
{
    friend class AndroidUI;
    friend class SubCategoryNode;

    protected:
        static inline std::map<std::string, std::function<CategoryNode*()>> advCategories = {};
        static inline std::unordered_map<std::string, CCPoint> categoryScrolls = {};
        std::unordered_map<Module*, ModuleNode*> modules = {};
        ScrollLayer* scroll = nullptr;
        BetterScrollbar* scrollbar = nullptr;
        EasyBG* bg = nullptr;
        bool alwaysShowScrollbar = false;
        // true when the compact one-row-per-module PC View list is active
        bool pcViewMode = false;
        // true for plain module-list categories (not built from a custom node class)
        bool plainCategory = false;
        float pcRowHeight = 11.0f;
        cocos2d::CCSize nativeSize = cocos2d::CCSizeZero;
        cocos2d::CCSize scrollSizeAddition = cocos2d::CCSizeZero;

        float lastUpdatedHeight = -1;
        bool layoutIsDirty = true;

        virtual void visit();
        virtual bool init();

        bool shouldScrollbarShow();
        virtual void updateUILayout();

    public:
        static CategoryNode* create();
        static void addAdvanced(std::string name, std::function<CategoryNode*()> func);
        static CategoryNode* getNode(std::string category);

        virtual void setContentSize(const CCSize& contentSize);

        // PC View helpers. Plain module-list categories become narrow compact columns,
        // categories with a custom layout keep their native size.
        bool supportsCompactPCView();
        cocos2d::CCSize getNativeSize();
        float getPCBodyHeight(float maxHeight);
        void setPCViewLayout(float width, float height, bool compact);

        virtual void addModule(Module* module);
        void removeModule(Module* module);
        void removeAll();
};

#define SUBMIT_CATEGORY(name, func) \
$execute \
{ \
    CategoryNode::addAdvanced(name, []{ \
        return func::create(); \
    }); \
}
