#include "AndroidUI.hpp"
#include "AndroidBall.hpp"
#include "../Client/ExtensionManager.hpp"
#include "Modules/FavouritesTab.hpp"
#include "Modules/SearchBox.hpp"
#include "Modules/PCView.hpp"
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

    m_mainLayer->addChildAtPosition(catMenu, Anchor::Left, ccp(12.5f, 0));
    m_mainLayer->addChild(bg, -1);
    m_mainLayer->setZOrder(80085);
    this->addChildAtPosition(backMenu, Anchor::TopLeft, ccp(24, -23));

    return true;
}

void AndroidUI::applyCategoryLayout(CategoryNode* node)
{
    if (!node || !pcView || !categoryMenu)
        return;

    // Keep the mobile dimensions untouched. In PC View, use the space gained
    // from the wider popup for a wider module grid and a taller scroll area.
    const float width = std::max(340.0f, categoryMenu->getContentWidth() - 175.0f);
    const float height = std::max(220.0f, categoryMenu->getContentHeight() - 30.0f);
    node->setContentSize(ccp(width, height));
}

void AndroidUI::populateModules()
{
    categoryMenu = CCNode::create();
    categoryMenu->setContentSize(pcView ? ccp(m_size.width - 20.0f, m_size.height - 20.0f) : ccp(475.0f, 280.0f));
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
                applyCategoryLayout(cat);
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
            auto cat = CategoryNode::getNode(module->getCategory());
            cat->setID(module->getCategory());
            applyCategoryLayout(cat);
            categories.emplace(module->getCategory(), cat);

            categoryMenu->addChildAtPosition(cat, Anchor::Right, ccp(-10, 0));
        }

        categories[module->getCategory()]->addModule(module);
    }

    m_mainLayer->addChild(categoryMenu);
}

void AndroidUI::populateTabs()
{
    auto bg = EasyBG::create();
    bg->setContentSize(ccp(pcView ? 165.0f : 110.0f, m_size.height - 20.0f));
    bg->setAnchorPoint(ccp(0, 0.5f));
    m_mainLayer->addChildAtPosition(bg, Anchor::Left, ccp(10, 0));

    bool bottom = false;

    for (auto category : categoryOrders)
    {
        if (category == "spacer")
        {
            bottom = true;
            continue;
        }

        if (!categories.contains(category))
        {
            auto cat = CategoryNode::getNode(category);
            cat->setID(category);
            applyCategoryLayout(cat);

            categories.emplace(category, cat);
            categoryMenu->addChildAtPosition(cat, Anchor::Right, ccp(-10, 0));
        }

        catMenu->addCategory(LocalisationManager::get()->getLocalisedString(fmt::format("categories/{}", utils::string::toLower(category))), fmt::format("{}{}.png", ""_spr, utils::string::toLower(category)), category, bottom ? CategoryType::Bottom : CategoryType::Standard);
    }

    for (qolmod::ext::CategoryData& cat : ExtensionManager::get()->getCategories())
    {
        if (!categories.contains(cat.categoryID))
        {
            auto cat2 = ExtensionCategory::create(&cat);
            cat2->setID(cat.categoryID);
            applyCategoryLayout(cat2);

            categories.emplace(cat.categoryID, cat2);
            categoryMenu->addChildAtPosition(cat2, Anchor::Right, ccp(-10, 0));
        }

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

void AndroidUI::updateTabs()
{
    for (auto category : categories)
    {
        category.second->setVisible(category.first == selectedCategory);
    }

    if (auto search = catMenu->getButton("Search"))
        search->setVisible(SearchBox::get()->getRealEnabled());

    if (auto favourites = catMenu->getButton("Favourites"))
        favourites->setVisible(FavouritesTab::get()->getRealEnabled());
}

AndroidUI* AndroidUI::create()
{
    auto pRet = new AndroidUI();
    const bool usePCView = PCView::get()->getRealEnabled();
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
