
#include "PCViewPanel.hpp"

using namespace qolmod;

PCViewPanel* PCViewPanel::create(const std::string& id, const std::string& title, CategoryNode* body)
{
    auto pRet = new PCViewPanel();

    if (pRet && pRet->init(id, title, body))
    {
        pRet->autorelease();
        return pRet;
    }

    CC_SAFE_DELETE(pRet);
    return nullptr;
}

bool PCViewPanel::init(const std::string& id, const std::string& title, CategoryNode* body)
{
    if (!CCMenu::init())
        return false;

    this->panelID = id;
    this->body = body;

    this->ignoreAnchorPointForPosition(false);
    this->setAnchorPoint(ccp(0.0f, 1.0f));

    bodyBG = CCLayerColor::create(ccc4(32, 32, 36, 235));
    this->addChild(bodyBG, -1);

    headerBG = CCLayerColor::create(ccc4(232, 52, 85, 255));
    this->addChild(headerBG, 1);

    titleLabel = AdvLabelBMFont::createWithString(title, "bigFont.fnt");
    titleLabel->setAnchorPoint(ccp(0.5f, 0.5f));
    this->addChild(titleLabel, 2);

    // holder даёт кнопке квадратную область нажатия, целиком лежащую внутри заголовка
    auto holder = CCNode::create();
    holder->setContentSize(ccp(headerHeight, headerHeight));

    collapseLabel = CCLabelBMFont::create("-", "bigFont.fnt");
    collapseLabel->setScale(0.4f);
    collapseLabel->setPosition(holder->getContentSize() / 2.0f);
    holder->addChild(collapseLabel);

    collapseBtn = qolmod::Button::create(holder, this, menu_selector(PCViewPanel::onToggleCollapse));
    collapseBtn->m_scaleMultiplier = 1.1f;
    this->addChild(collapseBtn, 3);

    this->addChild(body, 0);
    return true;
}

void PCViewPanel::setLayoutCallback(std::function<void()> callback)
{
    this->layoutCallback = callback;
}

bool PCViewPanel::isCollapsed()
{
    auto it = collapsedState.find(panelID);

    return it != collapsedState.end() && it->second;
}

float PCViewPanel::getPanelHeight()
{
    return getContentHeight();
}

CategoryNode* PCViewPanel::getBody()
{
    return body;
}

void PCViewPanel::setPanelSize(float width, float bodyHeight)
{
    const bool collapsed = isCollapsed();
    const bool compact = body->supportsCompactPCView();
    const float totalHeight = headerHeight + (collapsed ? 0.0f : bodyHeight);

    this->setContentSize(ccp(width, totalHeight));

    headerBG->setContentSize(ccp(width, headerHeight));
    headerBG->setPosition(ccp(0.0f, totalHeight - headerHeight));

    bodyBG->setContentSize(ccp(width, std::max(totalHeight - headerHeight, 0.0f)));
    bodyBG->setPosition(ccp(0.0f, 0.0f));
    bodyBG->setVisible(!collapsed);

    titleLabel->limitLabelWidth(width - headerHeight * 2.0f, 0.3f, 0.1f);
    titleLabel->setPosition(ccp(width / 2.0f, totalHeight - headerHeight / 2.0f));

    collapseBtn->setPosition(ccp(headerHeight / 2.0f + 1.0f, totalHeight - headerHeight / 2.0f));
    collapseLabel->setString(collapsed ? "+" : "-");

    float bodyX = 0.0f;

    if (compact)
    {
        body->setPCViewLayout(width, bodyHeight, true);
    }
    else
    {
        const float nativeWidth = body->getNativeSize().width;

        body->setPCViewLayout(nativeWidth, bodyHeight, false);
        bodyX = std::max((width - nativeWidth) / 2.0f, 0.0f);
    }

    body->setPosition(ccp(bodyX, totalHeight - headerHeight));
    body->setVisible(!collapsed);
}

void PCViewPanel::onToggleCollapse(CCObject* sender)
{
    collapsedState[panelID] = !isCollapsed();

    if (layoutCallback)
        layoutCallback();
}
