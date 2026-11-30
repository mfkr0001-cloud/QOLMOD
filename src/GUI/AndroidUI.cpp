#include "AndroidUI.hpp"
#include "AndroidBall.hpp"
#include "../Client/ExtensionManager.hpp"
#include "Modules/FavouritesTab.hpp"
#include "Modules/SearchBox.hpp"
#include "../Client/SubCategoryNode.hpp"
#include "Modules/DisableOpenInLevel.hpp"
#include "Modules/BlurBackground.hpp"
#include "../Utils/RealtimeAction.hpp"
#include "../Localisation/LocalisationManager.hpp"
#include "InputNode.hpp"
#include "Categories/ExtensionCategory.hpp"
#include "FloatingButton/FloatingUIManager.hpp"
#include "EasyBG.hpp"
#include <BlurAPI.hpp>
#include <Gestures/GestureManager.hpp>

using namespace qolmod;

bool AndroidUI::setup()
{
    instance = this;

    bottomLeft = VersionInfoNode::create(VersionInfoType::GeodeAndGD);
    bottomLeft->setAnchorPoint(ccp(0, 0));
    bottomLeft->setColor(ccc3(100, 100, 100));
    bottomLeft->setScale(0.5f);
    this->addChildAtPosition(bottomLeft, Anchor::BottomLeft, ccp(5, 2.5f));

    bottomRight = VersionInfoNode::create(VersionInfoType::QOLMod);
    bottomRight->setAnchorPoint(ccp(1, 0));
    bottomRight->setColor(ccc3(100, 100, 100));
    bottomRight->setScale(0.5f);
    this->addChildAtPosition(bottomRight, Anchor::BottomRight, ccp(-5, 2.5f));

    bg = BackgroundSprite::create();
    bg->setContentSize(m_size);
    bg->setAnchorPoint(ccp(0, 0));
    bg->updateLayout();

    m_bgSprite->setVisible(false);
    m_buttonMenu->setVisible(false);

    auto backMenu = CCMenu::create();

    backBtn = qolmod::Button::create(CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"), this, menu_selector(AndroidUI::onClose));
    backMenu->addChild(backBtn);

    catMenu = CategorySelectMenu::create();
    catMenu->setAnchorPoint(ccp(0, 0.5f));
    catMenu->setContentSize(ccp(pcView ? 155.0f : 105.0f, pcView ? m_size.height - 50.0f : 255.0f));

    populateModules();
    populateTabs();

    if (pcView)
    {
        buildPCViewLayout();
        catMenu->setVisible(false);
        m_mainLayer->addChild(pcCategoryScroll);
        pcCategoryScroll->setPosition(ccp(m_mainLayer->getContentWidth() / 2.0f, m_mainLayer->getContentHeight() / 2.0f));
        // Keep the menu alive because its category buttons are still used for feature visibility checks.
        m_mainLayer->addChild(catMenu);
        // PC View has no window, the columns sit directly on top of the game.
        bg->setVisible(false);
    }
    else
    {
        m_mainLayer->addChildAtPosition(catMenu, Anchor::Left, ccp(12.5f, 0));
        m_mainLayer->addChild(categoryMenu);
    }

    m_mainLayer->addChild(bg, -1);
    m_mainLayer->setZOrder(80085);

    if (pcView)
    {
        backMenu->setScale(0.7f);
        this->addChildAtPosition(backMenu, Anchor::BottomLeft, ccp(20, 20));
    }
    else
        this->addChildAtPosition(backMenu, Anchor::TopLeft, ccp(24, -23));

    return true;
}

void AndroidUI::registerCategory(const std::string& id, CategoryNode* node, const std::string& title)
{
    categoryTitles[id] = title;
    categories.emplace(id, node);

    if (pcView)
    {
        // PC View: every category lives in its own panel (red header + body)
        auto panel = PCViewPanel::create(id, title, node);
        panel->setLayoutCallback([this]
        {
            buildPCViewLayout();
        });

        pcPanels[id] = panel;
        categoryMenu->addChild(panel);
    }
    else
        categoryMenu->addChildAtPosition(node, Anchor::Right, ccp(-10, 0));
}

void AndroidUI::populateModules()
{
    if (pcView)
    {
        // the horizontal scroller covers the whole screen, so nothing needs clipping at its edges
        pcCategoryScroll = qolmod::ScrollLayer::create(m_size, true, false);
        pcCategoryScroll->setID("pc-category-horizontal-scroll");
        pcCategoryScroll->setAnchorPoint(ccp(0.5f, 0.5f));
        categoryMenu = pcCategoryScroll->m_contentLayer;
        categoryMenu->setContentSize(m_size);
    }
    else
    {
        categoryMenu = CCNode::create();
        categoryMenu->setContentSize(ccp(475.0f, 280.0f));
    }

    categoryMenu->setID("category-menu");

    for (auto module : Module::moduleMap)
    {
        if (module->getParent() || module->getCategory().empty())
            continue;

        if (utils::string::split(module->getCategory(), "/").size() > 1)
        {
            auto cat2 = utils::string::split(module->getCategory(), "/")[0];

            if (!categories.contains(cat2))
            {
                auto cat = CategoryNode::getNode(cat2);
                cat->setID(cat2);
                auto title = LocalisationManager::get()->getLocalisedString(fmt::format("categories/{}", utils::string::toLower(cat2)));
                registerCategory(cat2, cat, title);
            }

            if (auto sub = typeinfo_cast<SubCategoryNode*>(categories[cat2]))
            {
                sub->addModule(module, utils::string::split(module->getCategory(), "/")[1]);
            }

            continue;
        }

        if (!categories.contains(module->getCategory()))
        {
            auto categoryID = module->getCategory();
            auto cat = CategoryNode::getNode(categoryID);
            cat->setID(categoryID);
            auto title = LocalisationManager::get()->getLocalisedString(fmt::format("categories/{}", utils::string::toLower(categoryID)));
            registerCategory(categoryID, cat, title);
        }

        categories[module->getCategory()]->addModule(module);
    }
}

void AndroidUI::populateTabs()
{
    if (!pcView)
    {
        auto tabBG = EasyBG::create();
        tabBG->setContentSize(ccp(110.0f, m_size.height - 20.0f));
        tabBG->setAnchorPoint(ccp(0, 0.5f));
        m_mainLayer->addChildAtPosition(tabBG, Anchor::Left, ccp(10, 0));
    }

    bool bottom = false;

    for (auto category : categoryOrders)
    {
        if (category == "spacer")
        {
            bottom = true;
            continue;
        }

        auto title = LocalisationManager::get()->getLocalisedString(fmt::format("categories/{}", utils::string::toLower(category)));
        categoryTitles[category] = title;

        if (!categories.contains(category))
        {
            auto cat = CategoryNode::getNode(category);
            cat->setID(category);
            registerCategory(category, cat, title);
        }

        if (pcView)
            pcCategoryOrder.push_back(category);

        catMenu->addCategory(title, fmt::format("{}{}.png", ""_spr, utils::string::toLower(category)), category, bottom ? CategoryType::Bottom : CategoryType::Standard);
    }

    for (qolmod::ext::CategoryData& cat : ExtensionManager::get()->getCategories())
    {
        categoryTitles[cat.categoryID] = cat.displayName;

        if (!categories.contains(cat.categoryID))
        {
            auto cat2 = ExtensionCategory::create(&cat);
            cat2->setID(cat.categoryID);
            registerCategory(cat.categoryID, cat2, cat.displayName);
        }

        if (pcView)
            pcCategoryOrder.push_back(cat.categoryID);

        catMenu->addCategory(
            cat.displayName,
            cat.iconSpr,
            cat.categoryID,
            CategoryType::Extension
        );
    }

    catMenu->setSelectedCategory(selectedCategory);
    catMenu->setCallback([this](std::string tab)
    {
        categoryHistory.push_back(tab);
        selectedCategory = tab;
        updateTabs();
    });

    updateTabs();
}

void AndroidUI::buildPCViewLayout()
{
    if (!pcView || !pcCategoryScroll || !categoryMenu)
        return;

    // Add any module-defined categories that are not in the built-in order at the end.
    for (const auto& entry : pcPanels)
    {
        if (std::find(pcCategoryOrder.begin(), pcCategoryOrder.end(), entry.first) == pcCategoryOrder.end())
            pcCategoryOrder.push_back(entry.first);
    }

    const float viewWidth = m_size.width;
    const float viewHeight = m_size.height;
    const float availableHeight = std::max(60.0f, viewHeight - pcTopMargin - pcBottomReserve);

    float cursorX = pcSideMargin;
    float columnWidth = 0.0f;
    float columnUsed = 0.0f;
    float right = pcSideMargin;
    bool columnOpen = false;
    bool columnNative = false;

    for (const auto& id : pcCategoryOrder)
    {
        auto it = pcPanels.find(id);

        if (it == pcPanels.end())
            continue;

        auto panel = it->second;
        auto body = panel->getBody();

        bool visible = true;

        if (id == "Search")
            visible = SearchBox::get()->getRealEnabled();
        else if (id == "Favourites")
            visible = FavouritesTab::get()->getRealEnabled();

        panel->setVisible(visible);

        if (!visible)
            continue;

        // Plain module lists become narrow compact columns, categories with a custom
        // layout (Speedhack, Labels, Config, ...) keep their native size.
        const bool native = !body->supportsCompactPCView();
        const float width = native ? body->getNativeSize().width : pcColumnWidth;
        const float bodyHeight = native ? body->getNativeSize().height : body->getPCBodyHeight(availableHeight - PCViewPanel::headerHeight);

        panel->setPanelSize(width, bodyHeight);

        const float panelHeight = panel->getPanelHeight();

        // small compact panels are stacked under each other, like in the reference
        const bool fits = columnOpen && !native && !columnNative && (columnUsed + panelHeight <= availableHeight);

        if (!fits)
        {
            if (columnOpen)
                cursorX += columnWidth + pcGap;

            columnOpen = true;
            columnNative = native;
            columnWidth = width;
            columnUsed = 0.0f;
        }

        panel->setPosition(ccp(cursorX, viewHeight - pcTopMargin - columnUsed));

        columnUsed += panelHeight + pcGap;
        right = cursorX + columnWidth + pcSideMargin;
    }

    const float totalWidth = std::max(viewWidth, right);

    pcCategoryScroll->setContentSize(ccp(viewWidth, viewHeight));
    pcCategoryScroll->setTouchEnabled(true);
    pcCategoryScroll->setMouseEnabled(true);

    categoryMenu->setContentSize(ccp(totalWidth, viewHeight));

    // keep the current horizontal scroll position when the columns are rebuilt
    const float minX = std::min(0.0f, viewWidth - totalWidth);
    categoryMenu->setPosition(ccp(std::clamp(categoryMenu->getPositionX(), minX, 0.0f), 0.0f));
}

void AndroidUI::updateTabs()
{
    if (!pcView)
    {
        for (auto category : categories)
            category.second->setVisible(category.first == selectedCategory);
    }

    if (auto search = catMenu->getButton("Search"))
    {
        const bool enabled = SearchBox::get()->getRealEnabled();
        search->setVisible(enabled);
    }

    if (auto favourites = catMenu->getButton("Favourites"))
    {
        const bool enabled = FavouritesTab::get()->getRealEnabled();
        favourites->setVisible(enabled);
    }

    // Search / Favourites panels may have been shown or hidden, rebuild the columns
    if (pcView)
        buildPCViewLayout();
}

AndroidUI* AndroidUI::create()
{
    auto pRet = new AndroidUI();
    const bool usePCView = Mod::get()->getSettingValue<bool>("pc-view");
    pRet->pcView = usePCView;

    float width = 475.0f;
    float height = 280.0f;

    if (usePCView)
    {
        // PC View covers the whole screen, the columns are drawn directly on top of the game.
        const auto winSize = CCDirector::get()->getWinSize();
        const float uiScale = pRet->calcPopupScale();

        width = winSize.width / uiScale;
        height = winSize.height / uiScale;
    }

    if (pRet && pRet->initAnchored(width, height))
    {
        PlatformToolbox::showCursor();

        pRet->autorelease();
        return pRet;
    }

    CC_SAFE_DELETE(pRet);
    return nullptr;
}

AndroidUI* AndroidUI::addToScene()
{
    if (DisableOpenInLevel::get()->getRealEnabled())
    {
        if (PlayLayer::get() && !(PlayLayer::get()->m_isPaused || PlayLayer::get()->m_levelEndAnimationStarted))
            return nullptr;
    }

    auto pRet = create();
    if (pRet)
        pRet->show();

    return pRet;
}

AndroidUI* AndroidUI::get()
{
    return instance;
}

AndroidUI::~AndroidUI()
{
    if (instance == this)
        instance = nullptr;

    (void)Mod::get()->saveData();
}

void AndroidUI::close()
{
    if (PlayLayer::get() && !PlayLayer::get()->m_isPaused && !PlayLayer::get()->m_levelEndAnimationStarted && !GameManager::sharedState()->getGameVariable("0024"))
        PlatformToolbox::hideCursor();

    this->onClose(nullptr);
    instance = nullptr;
}

void AndroidUI::keyDown(cocos2d::enumKeyCodes key, double timestamp)
{
    PopupBase::keyDown(key, timestamp);

    auto old = selectedCategory;
    selectedCategory = old;
}

void AndroidUI::visit()
{
    FloatingUIManager::get()->visit();
    AndroidBall::get()->visit();
    GestureManager::get()->visit();

    PopupBase::visit();
}

void AndroidUI::switchTabTemp(std::string tab)
{
    if (!allow)
        return;

    auto old = selectedCategory;
    selectedCategory = tab;
    updateTabs();
    selectedCategory = old;
}

bool AndroidUI::altClickBegan(int button, cocos2d::CCPoint point)
{
    switch (button)
    {
        case 4:
            if (!categoryHistory.empty())
            {
                selectedCategory = categoryHistory[0];
                categoryHistory.erase(categoryHistory.begin());
            }
            return true;

        case 3:
            return true;

        default:
            return false;
    }
}
