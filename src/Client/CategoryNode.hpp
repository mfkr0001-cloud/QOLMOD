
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
        static inline std::map<
            std::string,
            std::function<CategoryNode*()>
        > advCategories = {};

        static inline std::unordered_map<
            std::string,
            CCPoint
        > categoryScrolls = {};

        std::unordered_map<Module*, ModuleNode*> modules = {};

        ScrollLayer* scroll = nullptr;
        BetterScrollbar* scrollbar = nullptr;
        EasyBG* bg = nullptr;

        bool alwaysShowScrollbar = false;
        bool pcViewMode = false;
        bool plainCategory = false;

        // PC View: высота одной строки модуля и внутренний отступ панели.
        static constexpr float pcRowHeight = 18.0f;
        static constexpr float pcPadding = 3.0f;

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

        static void addAdvanced(
            std::string name,
            std::function<CategoryNode*()> func
        );

        static CategoryNode* getNode(std::string category);

        virtual void setContentSize(const CCSize& contentSize);

        bool supportsCompactPCView();
        cocos2d::CCSize getNativeSize();

        // Полная высота тела панели в PC View (все строки, без внутренней прокрутки).
        float getPCBodyHeight();

        void setPCViewLayout(
            float width,
            float height,
            bool compact
        );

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
