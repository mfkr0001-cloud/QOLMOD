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
        pcCategoryScroll->setPosition(ccp(m_mainLayer->getContentWidth() / 2.0f, m_mainLayer->getContentHeight() / 2.0f - 4.0f));
        // Keep the menu alive because its category buttons are still used for feature visibility checks.
        m_mainLayer->addChild(catMenu);
    }
    else
    {
        m_mainLayer->addChildAtPosition(catMenu, Anchor::Left, ccp(12.5f, 0));
        m_mainLayer->addChild(categoryMenu);
    }

    m_mainLayer->addChild(bg, -1);
    m_mainLayer->setZOrder(80085);
    this->addChildAtPosition(backMenu, Anchor::TopLeft, ccp(24, -23));

    return true;
}

void AndroidUI::applyCategoryLayout(CategoryNode* node, const std::string& title)
{
    if (!node || !pcView)
        return;

    const std::string displayTitle = title.empty() ? std::string(node->getID()) : title;
    const float width = 180.0f;
    const float height = std::max(180.0f, m_size.height - 55.0f);
    node->setPCViewLayout(displayTitle, width, height, true);
}

void AndroidUI::populateModules()
{
    if (pcView)
    {
        pcCategoryScroll = qolmod::ScrollLayer::create(ccp(
            std::max(240.0f, m_size.width - 30.0f),
            std::max(180.0f, m_size.height - 55.0f)
        ), true, false);
        pcCategoryScroll->setID("pc-category-horizontal-scroll");
        pcCategoryScroll->setAnchorPoint(ccp(0.5f, 0.5f));
        categoryMenu = pcCategoryScroll->m_contentLayer;
        categoryMenu->setContentSize(ccp(std::max(240.0f, m_size.width - 30.0f), std::max(180.0f, m_size.height - 55.0f)));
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
                categoryTitles[cat2] = title;
                applyCategoryLayout(cat, title);
                categories.emplace(cat2, cat);

                categoryMenu->addChildAtPosition(cat, Anchor::Right, ccp(-10, 0));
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
            categoryTitles[categoryID] = title;
            applyCategoryLayout(cat, title);
            categories.emplace(categoryID, cat);

            categoryMenu->addChildAtPosition(cat, Anchor::Right, ccp(-10, 0));
        }

        categories[module->getCategory()]->addModule(module);
    }

    if (!pcView)
        m_mainLayer->addChild(categoryMenu);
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
            applyCategoryLayout(cat, title);
            categories.emplace(category, cat);
            categoryMenu->addChildAtPosition(cat, Anchor::Right, ccp(-10, 0));
        }
        else
        {
            applyCategoryLayout(categories[category], title);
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
            applyCategoryLayout(cat2, cat.displayName);

            categories.emplace(cat.categoryID, cat2);
            categoryMenu->addChildAtPosition(cat2, Anchor::Right, ccp(-10, 0));
        }
        else
        {
            applyCategoryLayout(categories[cat.categoryID], cat.displayName);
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
    for (const auto& entry : categories)
    {
        if (std::find(pcCategoryOrder.begin(), pcCategoryOrder.end(), entry.first) == pcCategoryOrder.end())
            pcCategoryOrder.push_back(entry.first);
    }

    std::vector<CategoryNode*> panels;
    panels.reserve(pcCategoryOrder.size());

    for (const auto& id : pcCategoryOrder)
    {
        auto it = categories.find(id);
        if (it != categories.end())
            panels.push_back(it->second);
    }

    constexpr float panelWidth = 180.0f;
    constexpr float panelGap = 4.0f;
    const float panelHeight = std::max(180.0f, m_size.height - 55.0f);
    const float viewportWidth = std::max(240.0f, m_size.width - 30.0f);
    const float totalWidth = panels.empty() ? viewportWidth : panels.size() * panelWidth + (panels.size() - 1) * panelGap;

    pcCategoryScroll->setContentSize(ccp(viewportWidth, panelHeight));
    pcCategoryScroll->setTouchEnabled(true);
    pcCategoryScroll->setMouseEnabled(true);

    categoryMenu->setContentSize(ccp(totalWidth, panelHeight));
    categoryMenu->setPosition(CCPointZero);

    for (size_t i = 0; i < panels.size(); ++i)
    {
        auto node = panels[i];
        const auto id = pcCategoryOrder[i];
        auto titleIt = categoryTitles.find(id);
        const std::string title = titleIt != categoryTitles.end() ? titleIt->second : id;

        node->setPCViewLayout(title, panelWidth, panelHeight, true);
        node->setAnchorPoint(ccp(0.0f, 0.5f));
        node->setPosition(ccp(static_cast<float>(i) * (panelWidth + panelGap), panelHeight / 2.0f));
        node->setVisible(true);
    }

    pcCategoryScroll->m_contentLayer->setPositionX(0.0f);
}

void AndroidUI::updateTabs()
{
    for (auto category : categories)
        category.second->setVisible(pcView || category.first == selectedCategory);

    if (auto search = catMenu->getButton("Search"))
    {
        const bool enabled = SearchBox::get()->getRealEnabled();
        search->setVisible(enabled);
        if (pcView && categories.contains("Search"))
            categories["Search"]->setVisible(enabled);
    }

    if (auto favourites = catMenu->getButton("Favourites"))
    {
        const bool enabled = FavouritesTab::get()->getRealEnabled();
        favourites->setVisible(enabled);
        if (pcView && categories.contains("Favourites"))
            categories["Favourites"]->setVisible(enabled);
    }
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
        const auto winSize = CCDirector::get()->getWinSize();
        width = std::min(900.0f, winSize.width * 0.94f);
        height = std::min(560.0f, winSize.height * 0.88f);
        width = std::max(400.0f, width);
        height = std::max(260.0f, height);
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
