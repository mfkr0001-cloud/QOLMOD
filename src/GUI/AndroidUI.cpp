
#include "AndroidUI.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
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

    pcBuiltWinSize = CCDirector::get()->getWinSize();
    pcBuiltUIScale = calcPopupScale();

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

    backBtn = qolmod::Button::create(
        CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"),
        this,
        menu_selector(AndroidUI::onClose)
    );
    backMenu->addChild(backBtn);

    catMenu = CategorySelectMenu::create();
    catMenu->setAnchorPoint(ccp(0, 0.5f));
    catMenu->setContentSize(ccp(
        pcView ? 155.0f : 105.0f,
        pcView ? m_size.height - 50.0f : 255.0f
    ));

    populateModules();
    populateTabs();

    if (pcView)
    {
        buildPCViewLayout();
        catMenu->setVisible(false);

        m_mainLayer->addChild(pcCategoryScroll);
        pcCategoryScroll->setPosition(ccp(
            m_mainLayer->getContentWidth() / 2.0f,
            m_mainLayer->getContentHeight() / 2.0f
        ));

        m_mainLayer->addChild(catMenu);
        bg->setVisible(false);
    }
    else
    {
        m_mainLayer->addChildAtPosition(
            catMenu,
            Anchor::Left,
            ccp(12.5f, 0)
        );

        m_mainLayer->addChild(categoryMenu);
    }

    m_mainLayer->addChild(bg, -1);
    m_mainLayer->setZOrder(80085);

    if (pcView)
    {
        backMenu->setScale(0.7f);
        this->addChildAtPosition(
            backMenu,
            Anchor::BottomLeft,
            ccp(20, 20)
        );
    }
    else
    {
        this->addChildAtPosition(
            backMenu,
            Anchor::TopLeft,
            ccp(24, -23)
        );
    }

    return true;
}

void AndroidUI::registerCategory(
    const std::string& id,
    CategoryNode* node,
    const std::string& title
)
{
    categoryTitles[id] = title;
    categories.emplace(id, node);

    if (pcView)
    {
        auto panel = PCViewPanel::create(id, title, node);

        panel->setLayoutCallback([this]
        {
            buildPCViewLayout();
        });

        pcPanels[id] = panel;
        categoryMenu->addChild(panel);
    }
    else
    {
        categoryMenu->addChildAtPosition(
            node,
            Anchor::Right,
            ccp(-10, 0)
        );
    }
}

void AndroidUI::populateModules()
{
    if (pcView)
    {
        // Вертикальная прокрутка вместо горизонтальной.
        pcCategoryScroll = qolmod::ScrollLayer::create(
            m_size,
            true,
            true
        );

        pcCategoryScroll->setID("pc-category-vertical-scroll");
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
            auto cat2 = utils::string::split(
                module->getCategory(),
                "/"
            )[0];

            if (!categories.contains(cat2))
            {
                auto cat = CategoryNode::getNode(cat2);
                cat->setID(cat2);

                auto title = LocalisationManager::get()->getLocalisedString(
                    fmt::format(
                        "categories/{}",
                        utils::string::toLower(cat2)
                    )
                );

                registerCategory(cat2, cat, title);
            }

            if (auto sub = typeinfo_cast<SubCategoryNode*>(categories[cat2]))
            {
                sub->addModule(
                    module,
                    utils::string::split(
                        module->getCategory(),
                        "/"
                    )[1]
                );
            }

            continue;
        }

        if (!categories.contains(module->getCategory()))
        {
            auto categoryID = module->getCategory();
            auto cat = CategoryNode::getNode(categoryID);

            cat->setID(categoryID);

            auto title = LocalisationManager::get()->getLocalisedString(
                fmt::format(
                    "categories/{}",
                    utils::string::toLower(categoryID)
                )
            );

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

        m_mainLayer->addChildAtPosition(
            tabBG,
            Anchor::Left,
            ccp(10, 0)
        );
    }

    bool bottom = false;

    for (auto category : categoryOrders)
    {
        if (category == "spacer")
        {
            bottom = true;
            continue;
        }

        auto title = LocalisationManager::get()->getLocalisedString(
            fmt::format(
                "categories/{}",
                utils::string::toLower(category)
            )
        );

        categoryTitles[category] = title;

        if (!categories.contains(category))
        {
            auto cat = CategoryNode::getNode(category);
            cat->setID(category);

            registerCategory(category, cat, title);
        }

        if (pcView)
            pcCategoryOrder.push_back(category);

        catMenu->addCategory(
            title,
            fmt::format(
                "{}{}.png",
                ""_spr,
                utils::string::toLower(category)
            ),
            category,
            bottom ? CategoryType::Bottom : CategoryType::Standard
        );
    }

    for (qolmod::ext::CategoryData& cat : ExtensionManager::get()->getCategories())
    {
        categoryTitles[cat.categoryID] = cat.displayName;

        if (!categories.contains(cat.categoryID))
        {
            auto cat2 = ExtensionCategory::create(&cat);
            cat2->setID(cat.categoryID);

            registerCategory(
                cat.categoryID,
                cat2,
                cat.displayName
            );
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

    // Категории, которых нет в основном списке порядка, добавляем в конец.
    for (const auto& entry : pcPanels)
    {
        if (std::find(
            pcCategoryOrder.begin(),
            pcCategoryOrder.end(),
            entry.first
        ) == pcCategoryOrder.end())
        {
            pcCategoryOrder.push_back(entry.first);
        }
    }

    const float viewWidth = m_size.width;
    const float viewHeight = m_size.height;
    const float availableWidth = std::max(1.0f, viewWidth - pcSideMargin * 2.0f);

    // Число колонок зависит только от ширины экрана. Категории с собственным
    // интерфейсом занимают несколько колонок, а не расширяют все остальные.
    const int columnCount = std::clamp(
        static_cast<int>((availableWidth + pcGap) / (pcMinColumnWidth + pcGap)),
        1,
        pcMaxColumns
    );

    const float columnWidth = std::max(
        1.0f,
        (availableWidth - (columnCount - 1) * pcGap) / columnCount
    );

    struct Item
    {
        PCViewPanel* panel;
        bool compact;
    };

    std::vector<Item> compactItems;
    std::vector<Item> nativeItems;

    for (const auto& id : pcCategoryOrder)
    {
        auto it = pcPanels.find(id);

        if (it == pcPanels.end())
            continue;

        bool visible = true;

        if (id == "Search")
            visible = SearchBox::get()->getRealEnabled();
        else if (id == "Favourites")
            visible = FavouritesTab::get()->getRealEnabled();

        it->second->setVisible(visible);

        if (!visible)
            continue;

        const bool compact = it->second->getBody()->supportsCompactPCView();

        (compact ? compactItems : nativeItems).push_back({ it->second, compact });
    }

    struct Placement
    {
        PCViewPanel* panel;
        int column;
        float offset;
        float scale;
    };

    std::vector<Placement> placements;
    std::vector<float> columnHeights(columnCount, 0.0f);

    // Обычные панели идут первыми (каждая в самую короткую колонку),
    // затем панели с собственным интерфейсом.
    std::vector<Item> ordered = compactItems;
    ordered.insert(ordered.end(), nativeItems.begin(), nativeItems.end());

    for (const auto& item : ordered)
    {
        auto panel = item.panel;
        auto body = panel->getBody();

        int span = 1;
        float scale = 1.0f;
        float panelWidth = columnWidth;
        float bodyHeight = 0.0f;

        if (item.compact)
        {
            bodyHeight = body->getPCBodyHeight();
        }
        else
        {
            const CCSize native = body->getNativeSize();

            // Допускаем небольшое уменьшение (до 85%), чтобы панель не занимала лишнюю колонку.
            span = std::clamp(
                static_cast<int>(std::ceil((native.width * pcNativeMinScale + pcGap) / (columnWidth + pcGap))),
                1,
                columnCount
            );

            const float spanWidth = span * columnWidth + (span - 1) * pcGap;

            // Если даже все колонки уже, чем родной размер, панель уменьшается целиком.
            scale = std::min(1.0f, spanWidth / std::max(native.width, 1.0f));
            panelWidth = spanWidth / scale;
            bodyHeight = native.height;
        }

        panel->setPanelSize(panelWidth, bodyHeight);
        panel->setScale(scale);

        const float panelHeight = panel->getPanelHeight() * scale;

        // Ищем место с минимальной высотой среди span соседних колонок.
        int bestColumn = 0;
        float bestOffset = std::numeric_limits<float>::max();

        for (int c = 0; c + span <= columnCount; c++)
        {
            float offset = 0.0f;

            for (int k = 0; k < span; k++)
                offset = std::max(offset, columnHeights[c + k]);

            if (offset < bestOffset - 0.01f)
            {
                bestOffset = offset;
                bestColumn = c;
            }
        }

        for (int k = 0; k < span; k++)
            columnHeights[bestColumn + k] = bestOffset + panelHeight + pcGap;

        placements.push_back({ panel, bestColumn, bestOffset, scale });
    }

    float usedHeight = 0.0f;

    for (float used : columnHeights)
        usedHeight = std::max(usedHeight, used);

    const float contentHeight = std::max(
        viewHeight,
        usedHeight + pcTopMargin + pcBottomReserve
    );

    for (const auto& placement : placements)
    {
        placement.panel->setPosition(ccp(
            pcSideMargin + placement.column * (columnWidth + pcGap),
            contentHeight - pcTopMargin - placement.offset
        ));
    }

    // Сохраняем положение прокрутки (расстояние от верха) при пересчёте,
    // например после сворачивания панели.
    const float oldViewHeight = pcCategoryScroll->getContentHeight();
    const float oldTopOffset = pcLayoutBuilt
        ? categoryMenu->getPositionY() - (oldViewHeight - categoryMenu->getContentHeight())
        : 0.0f;

    pcCategoryScroll->setContentSize(ccp(viewWidth, viewHeight));
    categoryMenu->setContentSize(ccp(viewWidth, contentHeight));

    const bool canScroll = contentHeight > viewHeight + 1.0f;

    pcCategoryScroll->setTouchEnabled(canScroll);
    pcCategoryScroll->setMouseEnabled(canScroll);
    pcCategoryScroll->moveToTop();

    if (pcLayoutBuilt && canScroll)
    {
        const float topY = viewHeight - contentHeight;

        categoryMenu->setPositionY(std::clamp(topY + oldTopOffset, topY, 0.0f));
    }

    pcLayoutBuilt = true;
}

void AndroidUI::updateTabs()
{
    if (!pcView)
    {
        for (auto category : categories)
        {
            category.second->setVisible(
                category.first == selectedCategory
            );
        }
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

    if (pcView)
        buildPCViewLayout();
}

AndroidUI* AndroidUI::create()
{
    auto pRet = new AndroidUI();

    const bool usePCView =
        Mod::get()->getSettingValue<bool>("pc-view");

    pRet->pcView = usePCView;

    float width = 475.0f;
    float height = 280.0f;

    if (usePCView)
    {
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
        if (
            PlayLayer::get() &&
            !(PlayLayer::get()->m_isPaused ||
              PlayLayer::get()->m_levelEndAnimationStarted)
        )
        {
            return nullptr;
        }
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
    if (
        PlayLayer::get() &&
        !PlayLayer::get()->m_isPaused &&
        !PlayLayer::get()->m_levelEndAnimationStarted &&
        !GameManager::sharedState()->getGameVariable("0024")
    )
    {
        PlatformToolbox::hideCursor();
    }

    this->onClose(nullptr);
    instance = nullptr;
}

void AndroidUI::keyDown(
    cocos2d::enumKeyCodes key,
    double timestamp
)
{
    PopupBase::keyDown(key, timestamp);

    auto old = selectedCategory;
    selectedCategory = old;
}

void AndroidUI::visit()
{
    // PC View: при смене размера окна или масштаба интерфейса пересоздаём меню,
    // чтобы колонки пересчитались под новый размер.
    if (pcView && !pcRelayoutQueued)
    {
        const CCSize win = CCDirector::get()->getWinSize();
        const float uiScale = calcPopupScale();

        if (
            std::abs(win.width - pcBuiltWinSize.width) > 0.5f ||
            std::abs(win.height - pcBuiltWinSize.height) > 0.5f ||
            std::abs(uiScale - pcBuiltUIScale) > 0.001f
        )
        {
            pcRelayoutQueued = true;

            Loader::get()->queueInMainThread([]
            {
                if (!AndroidUI::get())
                    return;

                AndroidUI::get()->close();

                if (auto ui = AndroidUI::addToScene())
                    ui->playAnimation(qolmod::MenuAnimation::None);
            });
        }
    }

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

bool AndroidUI::altClickBegan(
    int button,
    cocos2d::CCPoint point
)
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
