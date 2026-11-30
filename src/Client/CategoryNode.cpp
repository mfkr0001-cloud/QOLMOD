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

    auto node = create();

    if (node)
        node->plainCategory = true;

    return node;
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
    nativeSize = getContentSize();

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

bool CategoryNode::supportsCompactPCView()
{
    return plainCategory;
}

cocos2d::CCSize CategoryNode::getNativeSize()
{
    return nativeSize;
}

float CategoryNode::getPCBodyHeight(float maxHeight)
{
    if (!supportsCompactPCView())
        return nativeSize.height;

    const float minHeight = pcRowHeight * 3.0f;
    const float rows = std::max<float>(static_cast<float>(modules.size()), 3.0f);

    // rows * rowHeight + the 2 * 3 units of scroll padding used in updateUILayout
    return std::clamp(rows * pcRowHeight + 6.0f, minHeight, std::max(maxHeight, minHeight));
}

void CategoryNode::setPCViewLayout(float width, float height, bool compact)
{
    pcViewMode = compact;
    this->setAnchorPoint(ccp(0.0f, 1.0f));

    if (bg)
    {
        auto slice = bg->getBG();

        if (slice)
        {
            slice->setColor(ccc3(32, 32, 36));
            slice->setOpacity(compact ? 240 : 215);
        }
    }

    if (compact)
        this->setContentSize(ccp(width, height));

    layoutIsDirty = true;
}

void CategoryNode::updateUILayout()
{
    scroll->setContentSize(ccp(getContentWidth() + scrollSizeAddition.width, getContentHeight() + scrollSizeAddition.height));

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
            const float fit = std::min(pcRowHeight / 28.0f, (usableWidth - 4.0f) / 165.0f);

            n->setScale(std::max(fit, 0.1f));
            n->setAnchorPoint(ccp(0.5f, 0.5f));
            n->setPosition(ccp(
                usableWidth / 2.0f,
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
    layoutIsDirty = true;
}
