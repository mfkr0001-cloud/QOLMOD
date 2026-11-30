#include "CategoryNode.hpp"
#include "../Utils/Casts.hpp"
#include "../GUI/BetterMouseDispatcher.hpp"
#include "../Utils/Num.hpp"
#include <ScrollLayer.hpp>

CategoryNode* CategoryNode::create()
{
    auto pRet = new CategoryNode();

    if (pRet && pRet->init())
    {
        pRet->autorelease();
        return pRet;
    }

    CC_SAFE_DELETE(pRet);
    return nullptr;
}

void CategoryNode::addAdvanced(std::string name, std::function<CategoryNode*()> func)
{
    advCategories.emplace(name, func);
}

CategoryNode* CategoryNode::getNode(std::string category)
{
    if (advCategories.contains(category))
        return advCategories[category]();

    return create();
}

void CategoryNode::addModule(Module* module)
{
    auto node = module->getNode();
    node->setTag(static_cast<int>(modules.size()));

    modules.emplace(module, node);

    scroll->m_contentLayer->addChild(node);
    layoutIsDirty = true;
}

void CategoryNode::removeModule(Module* module)
{
    if (!modules.contains(module))
        return;

    auto node = modules[module];
    node->removeFromParent();
    modules.erase(module);

    layoutIsDirty = true;
}

void CategoryNode::removeAll()
{
    for (auto node : modules)
    {
        if (node.second)
            node.second->removeFromParent();
    }

    modules.clear();
    layoutIsDirty = true;
}

bool CategoryNode::shouldScrollbarShow()
{
    return alwaysShowScrollbar || (scroll->m_contentLayer->getContentHeight() > scroll->getContentHeight());
}

bool CategoryNode::init()
{
    if (!CCNode::init())
        return false;

    this->setAnchorPoint(ccp(1, 0.5f));
    this->setContentSize(ccp(340, 280 - 10 * 2));
    this->ignoreAnchorPointForPosition(false);

    bg = EasyBG::create();
    bg->setContentSize(getContentSize());

    scroll = qolmod::ScrollLayer::create(this->getContentSize());
    scroll->setAnchorPoint(ccp(0.5f, 0));

    bg->setTargettingNode(scroll);

    scrollbar = BetterScrollbar::create(scroll);
    scrollbar->visit();
    scrollbar->setUseDynamicHandle(true);
    scrollbar->setVisible(shouldScrollbarShow());
    scrollbar->setAnchorPoint(ccp(1, 0));
    scrollbar->setDisabled(true);

    this->addChildAtPosition(bg, Anchor::Center);
    this->addChildAtPosition(scroll, Anchor::Bottom);
    this->addChildAtPosition(scrollbar, Anchor::BottomRight);
    return true;
}

void CategoryNode::setPCViewLayout(const std::string& title, float width, float height, bool showHeader)
{
    pcViewMode = true;
    pcHeaderHeight = showHeader ? 22.0f : 0.0f;
    setAnchorPoint(ccp(0.0f, 0.5f));

    if (showHeader)
    {
        if (!pcHeader)
        {
            pcHeader = CCScale9Sprite::create("square02b_small.png");
            pcHeader->setAnchorPoint(ccp(0.5f, 0.5f));
            pcHeader->setColor(ccc3(155, 28, 34));
            pcHeader->setOpacity(235);
            this->addChild(pcHeader, 5);

            pcHeaderLabel = AdvLabelBMFont::createWithString(title, "bigFont.fnt");
            pcHeaderLabel->setAnchorPoint(ccp(0.5f, 0.5f));
            pcHeaderLabel->setColor(ccc3(255, 255, 255));
            pcHeader->addChild(pcHeaderLabel);
        }
        else if (pcHeaderLabel)
        {
            pcHeaderLabel->setString(title.c_str());
        }
        pcHeader->setVisible(true);
    }
    else if (pcHeader)
    {
        pcHeader->setVisible(false);
    }

    this->setContentSize(ccp(width, height));
    updatePCViewHeader();
    layoutIsDirty = true;
}

void CategoryNode::updatePCViewHeader()
{
    if (!pcViewMode || !pcHeader || pcHeaderHeight <= 0.0f)
        return;

    pcHeader->setContentSize(ccp(getContentWidth() - 2.0f, pcHeaderHeight - 1.0f));
    pcHeader->setPosition(ccp(getContentWidth() / 2.0f, getContentHeight() - pcHeaderHeight / 2.0f));

    if (pcHeaderLabel)
    {
        pcHeaderLabel->limitLabelWidth(getContentWidth() - 12.0f, 0.48f, 0.30f);
        pcHeaderLabel->setPosition(pcHeader->getContentSize() / 2.0f);
    }
}

void CategoryNode::updateUILayout()
{
    const float scrollHeight = std::max(1.0f, getContentHeight() - (pcViewMode ? pcHeaderHeight : 0.0f));
    scroll->setContentSize(ccp(getContentWidth() + scrollSizeAddition.width, scrollHeight + scrollSizeAddition.height));

    if (pcViewMode)
    {
        scroll->setPosition(ccp(getContentWidth() / 2.0f, 0.0f));
        bg->setPosition(ccp(getContentWidth() / 2.0f, scrollHeight / 2.0f));
        updatePCViewHeader();
    }

    updateLayout();

    constexpr float scroll_padding = 3.0f;
    const float nodeHeight = pcViewMode ? pcRowHeight : 28.0f;
    const float rows = pcViewMode ? static_cast<float>(modules.size()) : std::ceil(modules.size() / 2.0f);

    float contentHeight = std::max<float>(
        rows * nodeHeight + scroll_padding * 2.0f,
        scroll->getContentHeight()
    );

    scroll->m_contentLayer->setContentHeight(contentHeight);
    bool showScrollbar = shouldScrollbarShow();
    bool canScroll = contentHeight > scroll->getContentHeight();
    float usableWidth = showScrollbar ? getContentWidth() - scrollbar->getScaledContentWidth() + 2.5f : getContentWidth();

    for (auto& node : modules)
    {
        auto n = node.second;
        if (!n)
            continue;

        const int i = n->getTag();

        if (pcViewMode)
        {
            // One compact module row per line, matching the narrow desktop columns.
            n->setScale(0.84f);
            n->setAnchorPoint(ccp(0.5f, 0.5f));
            n->setPosition(ccp(
                getContentWidth() / 2.0f,
                contentHeight - (static_cast<float>(i) + 0.5f) * nodeHeight - scroll_padding
            ));
        }
        else
        {
            const bool left = (i % 2 == 0);
            n->setAnchorPoint(ccp(static_cast<float>(!left), 0.5f));
            n->setPosition(ccp(
                left ? 2.5f : usableWidth - 2.5f,
                contentHeight - (std::floor(static_cast<float>(i) / 2.0f) + 0.5f) * nodeHeight - scroll_padding
            ));
        }
    }

    scroll->moveToTop();

    scroll->setTouchEnabled(canScroll);
    scroll->setMouseEnabled(canScroll);
    scrollbar->setVisible(showScrollbar);
    scrollbar->setDisabled(!canScroll);
}

void CategoryNode::visit()
{
    if (layoutIsDirty)
    {
        updateUILayout();
        layoutIsDirty = false;
    }

    CCNode::visit();
}

void CategoryNode::setContentSize(const CCSize& contentSize)
{
    CCMenu::setContentSize(contentSize);
    if (pcViewMode)
        updatePCViewHeader();
    layoutIsDirty = true;
}
