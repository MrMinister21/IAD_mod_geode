#include "ModMenuPopup.hpp"
#include "FloatingButton.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fmt/format.h>

using namespace geode::prelude;

namespace {
    ModMenuPopup* s_openPopup = nullptr;

    const ccColor4B kPanelBgColor = { 8, 10, 14, 218 };
    const ccColor4B kHeaderBlueColor = { 10, 75, 143, 245 };
    const ccColor4B kActiveBlueColor = { 29, 123, 224, 248 };
    const ccColor4B kInnerBlueColor = { 7, 50, 98, 245 };

    std::string toLowerCopy(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return s;
    }

    int parseIntSafe(std::string const& str, int fallback = 0) {
        if (str.empty()) return fallback;
        char* endPtr = nullptr;
        long v = std::strtol(str.c_str(), &endPtr, 10);
        if (endPtr == str.c_str()) return fallback;
        return static_cast<int>(v);
    }

    float parseFloatSafe(std::string const& str, float fallback = 1.f) {
        if (str.empty()) return fallback;
        char* endPtr = nullptr;
        float v = std::strtof(str.c_str(), &endPtr);
        if (endPtr == str.c_str()) return fallback;
        return v;
    }

    CCNode* createCheckboxNode(bool checked, float size) {
        auto* root = CCNode::create();
        root->setContentSize({ size, size });

        if (checked) {
            if (auto* spr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png")) {
                spr->setScale(size / std::max(spr->getContentWidth(), 1.f));
                spr->setPosition({ size / 2.f, size / 2.f });
                root->addChild(spr);
                return root;
            }
        }

        auto* box = CCLayerColor::create(
            checked ? ccColor4B{ 45, 185, 75, 245 } : ccColor4B{ 118, 122, 128, 245 },
            size,
            size
        );
        box->setPosition({ 0.f, 0.f });
        root->addChild(box, 0);

        auto* border = CCDrawNode::create();
        CCPoint verts[4] = {
            { 0.5f, 0.5f },
            { size - 0.5f, 0.5f },
            { size - 0.5f, size - 0.5f },
            { 0.5f, size - 0.5f }
        };
        border->drawPolygon(verts, 4, { 0.f, 0.f, 0.f, 0.f }, 0.8f, { 1.f, 1.f, 1.f, 0.9f });
        root->addChild(border, 1);

        return root;
    }

    const char* getCategoryTitle(MenuCategory cat) {
        switch (cat) {
            case MenuCategory::SearchMod: return "Search Mod";
            case MenuCategory::RgbIcons: return "Rgb Icons";
            case MenuCategory::WaveFix: return "WaveFix";
            case MenuCategory::SpeedHax: return "Speed Hax";
            case MenuCategory::LevelEdit: return "Level Edit";
            case MenuCategory::PlayerMods: return "Player Mods";
            case MenuCategory::GamePlayUI: return "GamePlay UI";
            case MenuCategory::AddMoreIcons: return "Add More Icons";
            case MenuCategory::Settings: return "Settings";
            case MenuCategory::GeneralMods: return "General Mods";
            case MenuCategory::AchievementsManager: return "Achievements Manager";
            case MenuCategory::StatsManager: return "Stats Manager";
            case MenuCategory::LevelMods_Mods: return "Mods";
            case MenuCategory::LevelMods_HitboxMod: return "HitboxMod";
            case MenuCategory::LevelMods_LayoutMode: return "LayoutMode";
            case MenuCategory::Stats_CheatIndicator: return "Cheat Indicator";
            case MenuCategory::Stats_NoClipAccuracy: return "No Clip Accuracy";
            case MenuCategory::Stats_RunInfo: return "Run Info";
            case MenuCategory::Stats_FPSCounter: return "FPS Counter";
            case MenuCategory::Stats_RealFPSCounter: return "Real FPS Counter";
            case MenuCategory::Stats_TPSCounter: return "Tps Counter";
            case MenuCategory::Stats_ClickDelay: return "Click Delay";
            case MenuCategory::Stats_TimeLeft: return "Time Left";
        }
        return "Mod Menu";
    }
}

ModMenuPopup* ModMenuPopup::create() {
    auto winSize = CCDirector::get()->getWinSize();
    auto* ret = new ModMenuPopup();
    ret->m_winW = winSize.width;
    ret->m_winH = winSize.height;
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

void ModMenuPopup::open() {
    if (s_openPopup) return;
    if (auto* popup = ModMenuPopup::create()) {
        s_openPopup = popup;
        popup->show();
        FloatingButton::refreshVisibility();
    }
}

void ModMenuPopup::toggle() {
    if (s_openPopup) {
        s_openPopup->onClose(nullptr);
    } else {
        open();
    }
}

bool ModMenuPopup::isOpen() {
    return s_openPopup != nullptr;
}

void ModMenuPopup::onExit() {
    if (s_openPopup == this) {
        s_openPopup = nullptr;
    }
    Popup::onExit();
    FloatingButton::refreshVisibility();
}

void ModMenuPopup::onClose(CCObject* sender) {
    if (s_openPopup == this) {
        s_openPopup = nullptr;
    }
    Popup::onClose(sender);
    FloatingButton::refreshVisibility();
}

bool ModMenuPopup::init() {
    if (!Popup::init(m_winW, m_winH)) {
        return false;
    }

    // Remove FLAlertLayer dimming so the center gap stays completely clear like IAD 0.7.5
    this->setOpacity(0);
    if (m_bgSprite) m_bgSprite->setVisible(false);
    if (m_closeBtn) m_closeBtn->setVisible(false);

    rebuildLayout();
    return true;
}

void ModMenuPopup::rebuildLayout() {
    m_mainLayer->removeAllChildren();
    m_leftPanel = nullptr;
    m_rightPanel = nullptr;
    m_leftScroll = nullptr;
    m_rightScroll = nullptr;
    m_rightTitleLbl = nullptr;
    m_sliderBindings.clear();

    auto const& s = ModState::get();
    float leftMargin = std::clamp(static_cast<float>(s.leftSpace - 10) * 0.45f, 0.f, 40.f);
    float rightMargin = std::clamp(static_cast<float>(s.rightSpace - 10) * 0.45f, 0.f, 40.f);

    m_leftW = std::max(140.f, m_winW * 0.30f - leftMargin);
    m_rightW = std::max(190.f, m_winW * 0.40f - rightMargin);
    m_rightX = m_winW - m_rightW;

    buildLeftSidebar();
    buildRightPanel();
}

void ModMenuPopup::buildLeftSidebar() {
    auto& s = ModState::get();

    m_leftPanel = CCNode::create();
    m_leftPanel->setContentSize({ m_leftW, m_winH });
    m_leftPanel->setPosition({ 0.f, 0.f });
    m_mainLayer->addChild(m_leftPanel, 1);

    auto* bg = CCLayerColor::create(kPanelBgColor, m_leftW, m_winH);
    m_leftPanel->addChild(bg, 0);

    float topMargin = std::clamp(static_cast<float>(s.centerTopSpace - 10) * 0.25f, 0.f, 20.f);
    float bottomMargin = std::clamp(static_cast<float>(s.centerBottomSpace - 10) * 0.25f, 0.f, 20.f);

    // Top branding header
    float headerH = 30.f;
    float topY = m_winH - topMargin;

    auto* titleLbl = CCLabelBMFont::create("Gd Mega Mod Menu", "chatFont.fnt");
    titleLbl->setColor({ 65, 165, 255 });
    titleLbl->limitLabelWidth(m_leftW - 12.f, 0.62f, 0.24f);
    titleLbl->setPosition({ m_leftW / 2.f, topY - 9.f });
    m_leftPanel->addChild(titleLbl, 2);

    auto* subLbl = CCLabelBMFont::create("Modded by Italian Apk Downloader | v0.7.5", "chatFont.fnt");
    subLbl->setColor({ 238, 242, 248 });
    subLbl->limitLabelWidth(m_leftW - 10.f, 0.46f, 0.18f);
    subLbl->setPosition({ m_leftW / 2.f, topY - 21.f });
    m_leftPanel->addChild(subLbl, 2);

    float listTopY = topY - headerH;

    // Submenu Back Navigation Bar
    if (s.sidebarSection != SidebarSection::Root) {
        float subBarH = 26.f;
        float barCenterY = listTopY - subBarH / 2.f;

        auto* backMenu = CCMenu::create();
        backMenu->setPosition({ 0.f, 0.f });
        m_leftPanel->addChild(backMenu, 3);

        CCNode* arrowNode = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        if (arrowNode) {
            arrowNode->setScale(0.48f);
        } else {
            auto* fallback = CCLabelBMFont::create("<", "bigFont.fnt");
            fallback->setScale(0.45f);
            arrowNode = fallback;
        }
        auto* backItem = CCMenuItemExt::createSpriteExtra(arrowNode, [this](CCMenuItemSpriteExtra*) {
            auto& st = ModState::get();
            st.sidebarSection = SidebarSection::Root;
            buildLeftSidebar();
        });
        backItem->setPosition({ 15.f, barCenterY });
        backMenu->addChild(backItem);

        const char* subTitle = (s.sidebarSection == SidebarSection::LevelMods)
            ? "Level Mods"
            : "Gameplay Stats Mods";
        auto* subTitleLbl = CCLabelBMFont::create(subTitle, "bigFont.fnt");
        subTitleLbl->limitLabelWidth(m_leftW - 38.f, 0.42f, 0.16f);
        subTitleLbl->setAnchorPoint({ 0.f, 0.5f });
        subTitleLbl->setPosition({ 30.f, barCenterY });
        m_leftPanel->addChild(subTitleLbl, 2);

        listTopY -= subBarH;
    }

    // Bottom footer: Hide Menu / Kill Menu
    float footerH = 34.f + bottomMargin;
    auto* footerMenu = CCMenu::create();
    footerMenu->setPosition({ 0.f, 0.f });
    m_leftPanel->addChild(footerMenu, 3);

    float btnW = std::min(68.f, (m_leftW - 18.f) / 2.f);
    auto* hideSpr = ButtonSprite::create("Hide Menu", static_cast<int>(btnW), 0, 0.45f, true, "chatFont.fnt", "GJ_button_04.png", 24.f);
    auto* hideBtn = CCMenuItemExt::createSpriteExtra(hideSpr, [this](CCMenuItemSpriteExtra*) {
        this->onClose(nullptr);
    });
    hideBtn->setPosition({ 6.f + btnW / 2.f, bottomMargin + 17.f });
    footerMenu->addChild(hideBtn);

    auto* killSpr = ButtonSprite::create("Kill Menu", static_cast<int>(btnW), 0, 0.45f, true, "chatFont.fnt", "GJ_button_04.png", 24.f);
    auto* killBtn = CCMenuItemExt::createSpriteExtra(killSpr, [this](CCMenuItemSpriteExtra*) {
        ModState::get().killedForSession = true;
        this->onClose(nullptr);
    });
    killBtn->setPosition({ 12.f + btnW * 1.5f, bottomMargin + 17.f });
    footerMenu->addChild(killBtn);

    float scrollH = std::max(60.f, listTopY - footerH);
    m_leftScroll = ScrollLayer::create({ 0.f, 0.f, m_leftW, scrollH }, true, true);
    m_leftScroll->setPosition({ 0.f, footerH });
    m_leftPanel->addChild(m_leftScroll, 2);

    rebuildLeftList();
}

void ModMenuPopup::addLeftSectionBar(std::string const& title, float width) {
    float h = 18.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    auto* bg = CCLayerColor::create(kHeaderBlueColor, width, h);
    row->addChild(bg, 0);

    auto* lbl = CCLabelBMFont::create(title.c_str(), "chatFont.fnt");
    lbl->limitLabelWidth(width - 10.f, 0.56f, 0.24f);
    lbl->setPosition({ width / 2.f, h / 2.f });
    lbl->setColor({ 245, 248, 255 });
    row->addChild(lbl, 1);

    m_leftScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addLeftCategoryBtn(std::string const& title, bool active, std::function<void()> onTap, float width) {
    float h = 25.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    auto* btnNode = CCNode::create();
    btnNode->setContentSize({ width, h });
    auto* bg = CCLayerColor::create(active ? kActiveBlueColor : ccColor4B{ 0, 0, 0, 0 }, width, h);
    btnNode->addChild(bg, 0);

    auto* lbl = CCLabelBMFont::create(title.c_str(), "chatFont.fnt");
    lbl->limitLabelWidth(width - 12.f, 0.56f, 0.24f);
    lbl->setPosition({ width / 2.f, h / 2.f });
    lbl->setColor({ 245, 248, 255 });
    btnNode->addChild(lbl, 1);

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    auto* item = CCMenuItemExt::createSpriteExtra(btnNode, [onTap](CCMenuItemSpriteExtra*) {
        onTap();
    });
    item->setPosition({ width / 2.f, h / 2.f });
    menu->addChild(item);
    row->addChild(menu);

    m_leftScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::rebuildLeftList() {
    if (!m_leftScroll) return;
    m_leftScroll->m_contentLayer->removeAllChildren();

    m_leftScroll->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setGap(2.f)
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)
            ->setAutoGrowAxis(m_leftScroll->getContentHeight())
    );

    auto& s = ModState::get();
    float w = m_leftW;

    auto selectCategory = [this](MenuCategory cat) {
        ModState::get().activeCategory = cat;
        rebuildLeftList();
        rebuildRightContent();
    };

    if (s.sidebarSection == SidebarSection::Root) {
        addLeftSectionBar("Search", w);
        addLeftCategoryBtn("Search Mod", s.activeCategory == MenuCategory::SearchMod,
            [=]() { selectCategory(MenuCategory::SearchMod); }, w);

        addLeftSectionBar("Gameplay Mods", w);
        addLeftCategoryBtn("Rgb Icons", s.activeCategory == MenuCategory::RgbIcons,
            [=]() { selectCategory(MenuCategory::RgbIcons); }, w);
        addLeftCategoryBtn("WaveFix", s.activeCategory == MenuCategory::WaveFix,
            [=]() { selectCategory(MenuCategory::WaveFix); }, w);
        addLeftCategoryBtn("Speed Hax", s.activeCategory == MenuCategory::SpeedHax,
            [=]() { selectCategory(MenuCategory::SpeedHax); }, w);
        addLeftCategoryBtn("Level Edit", s.activeCategory == MenuCategory::LevelEdit,
            [=]() { selectCategory(MenuCategory::LevelEdit); }, w);
        addLeftCategoryBtn("Player Mods", s.activeCategory == MenuCategory::PlayerMods,
            [=]() { selectCategory(MenuCategory::PlayerMods); }, w);
        addLeftCategoryBtn("GamePlay UI", s.activeCategory == MenuCategory::GamePlayUI,
            [=]() { selectCategory(MenuCategory::GamePlayUI); }, w);
        addLeftCategoryBtn("Level Mods", false, [this]() {
            auto& st = ModState::get();
            st.sidebarSection = SidebarSection::LevelMods;
            st.activeCategory = MenuCategory::LevelMods_HitboxMod;
            buildLeftSidebar();
            rebuildRightContent();
        }, w);
        addLeftCategoryBtn("Add More Icons", s.activeCategory == MenuCategory::AddMoreIcons,
            [=]() { selectCategory(MenuCategory::AddMoreIcons); }, w);

        addLeftSectionBar("Gameplay Stats", w);
        addLeftCategoryBtn("Gameplay Stats Mods", false, [this]() {
            auto& st = ModState::get();
            st.sidebarSection = SidebarSection::GameplayStatsMods;
            st.activeCategory = MenuCategory::Stats_CheatIndicator;
            buildLeftSidebar();
            rebuildRightContent();
        }, w);
        addLeftCategoryBtn("Settings", s.activeCategory == MenuCategory::Settings,
            [=]() { selectCategory(MenuCategory::Settings); }, w);

        addLeftSectionBar("Stats", w);
        addLeftCategoryBtn("General Mods", s.activeCategory == MenuCategory::GeneralMods,
            [=]() { selectCategory(MenuCategory::GeneralMods); }, w);
        addLeftCategoryBtn("Achievements Manager", s.activeCategory == MenuCategory::AchievementsManager,
            [=]() { selectCategory(MenuCategory::AchievementsManager); }, w);
        addLeftCategoryBtn("Stats Manager", s.activeCategory == MenuCategory::StatsManager,
            [=]() { selectCategory(MenuCategory::StatsManager); }, w);
    } else if (s.sidebarSection == SidebarSection::LevelMods) {
        addLeftCategoryBtn("Mods", s.activeCategory == MenuCategory::LevelMods_Mods,
            [=]() { selectCategory(MenuCategory::LevelMods_Mods); }, w);
        addLeftCategoryBtn("HitboxMod", s.activeCategory == MenuCategory::LevelMods_HitboxMod,
            [=]() { selectCategory(MenuCategory::LevelMods_HitboxMod); }, w);
        addLeftCategoryBtn("LayoutMode", s.activeCategory == MenuCategory::LevelMods_LayoutMode,
            [=]() { selectCategory(MenuCategory::LevelMods_LayoutMode); }, w);
    } else {
        addLeftSectionBar("Stats", w);
        addLeftCategoryBtn("Cheat Indicator", s.activeCategory == MenuCategory::Stats_CheatIndicator,
            [=]() { selectCategory(MenuCategory::Stats_CheatIndicator); }, w);
        addLeftCategoryBtn("No Clip Accuracy", s.activeCategory == MenuCategory::Stats_NoClipAccuracy,
            [=]() { selectCategory(MenuCategory::Stats_NoClipAccuracy); }, w);
        addLeftCategoryBtn("Run Info", s.activeCategory == MenuCategory::Stats_RunInfo,
            [=]() { selectCategory(MenuCategory::Stats_RunInfo); }, w);
        addLeftCategoryBtn("FPS Counter", s.activeCategory == MenuCategory::Stats_FPSCounter,
            [=]() { selectCategory(MenuCategory::Stats_FPSCounter); }, w);
        addLeftCategoryBtn("Real FPS Counter", s.activeCategory == MenuCategory::Stats_RealFPSCounter,
            [=]() { selectCategory(MenuCategory::Stats_RealFPSCounter); }, w);
        addLeftCategoryBtn("Tps Counter", s.activeCategory == MenuCategory::Stats_TPSCounter,
            [=]() { selectCategory(MenuCategory::Stats_TPSCounter); }, w);
        addLeftCategoryBtn("Click Delay", s.activeCategory == MenuCategory::Stats_ClickDelay,
            [=]() { selectCategory(MenuCategory::Stats_ClickDelay); }, w);
        addLeftCategoryBtn("Time Left", s.activeCategory == MenuCategory::Stats_TimeLeft,
            [=]() { selectCategory(MenuCategory::Stats_TimeLeft); }, w);
    }

    m_leftScroll->m_contentLayer->updateLayout();
    m_leftScroll->scrollToTop();
}

void ModMenuPopup::buildRightPanel() {
    m_rightPanel = CCNode::create();
    m_rightPanel->setContentSize({ m_rightW, m_winH });
    m_rightPanel->setPosition({ m_rightX, 0.f });
    m_mainLayer->addChild(m_rightPanel, 1);

    auto* bg = CCLayerColor::create(kPanelBgColor, m_rightW, m_winH);
    m_rightPanel->addChild(bg, 0);

    float barH = 20.f;
    auto* topBar = CCLayerColor::create(kHeaderBlueColor, m_rightW, barH);
    topBar->setPosition({ 0.f, m_winH - barH });
    m_rightPanel->addChild(topBar, 2);

    m_rightTitleLbl = CCLabelBMFont::create(getCategoryTitle(ModState::get().activeCategory), "chatFont.fnt");
    m_rightTitleLbl->limitLabelWidth(m_rightW - 14.f, 0.58f, 0.24f);
    m_rightTitleLbl->setPosition({ m_rightW / 2.f, m_winH - barH / 2.f });
    m_rightTitleLbl->setColor({ 245, 248, 255 });
    m_rightPanel->addChild(m_rightTitleLbl, 3);

    float scrollH = std::max(80.f, m_winH - barH - 4.f);
    m_rightScroll = ScrollLayer::create({ 0.f, 0.f, m_rightW, scrollH }, true, true);
    m_rightScroll->setPosition({ 0.f, 2.f });
    m_rightPanel->addChild(m_rightScroll, 2);

    rebuildRightContent();
}

void ModMenuPopup::showInfoAlert(std::string const& title, std::string const& body) {
    FLAlertLayer::create(nullptr, title.c_str(), body.c_str(), "OK", nullptr, 300.f)->show();
}

void ModMenuPopup::onSliderChanged(CCObject* sender) {
    auto* node = typeinfo_cast<CCNode*>(sender);
    if (!node) return;
    int idx = node->getTag();
    if (idx < 0 || idx >= static_cast<int>(m_sliderBindings.size())) return;

    float val = 0.f;
    if (auto* thumb = typeinfo_cast<SliderThumb*>(sender)) {
        val = std::clamp(thumb->getValue(), 0.f, 1.f);
    }

    auto& binding = m_sliderBindings[idx];
    if (binding.onChange) {
        binding.onChange(val);
    }
    if (binding.valueLabel && binding.formatValue) {
        binding.valueLabel->setString(binding.formatValue(val).c_str());
    }
    ModState::get().save();
    ModState::get().syncActivePlayLayer();
}

void ModMenuPopup::addRightToggle(
    std::string const& label,
    std::string const& infoText,
    bool value,
    std::function<void(bool)> onToggle,
    float width,
    bool highlighted
) {
    float rowH = 32.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, rowH });

    if (highlighted) {
        auto* hl = CCLayerColor::create(kHeaderBlueColor, width, rowH);
        row->addChild(hl, 0);
    }

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    row->addChild(menu, 2);

    // Info icon (top-left of row, matching IAD 0.7.5)
    CCNode* infoSpr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    if (infoSpr) {
        infoSpr->setScale(0.46f);
    } else {
        auto* fallback = CCLabelBMFont::create("i", "bigFont.fnt");
        fallback->setScale(0.35f);
        infoSpr = fallback;
    }
    auto* infoBtn = CCMenuItemExt::createSpriteExtra(infoSpr, [this, label, infoText](CCMenuItemSpriteExtra*) {
        showInfoAlert(label, infoText);
    });
    infoBtn->setPosition({ 11.f, rowH - 7.f });
    menu->addChild(infoBtn);

    auto* nameLbl = CCLabelBMFont::create(label.c_str(), "chatFont.fnt");
    nameLbl->limitLabelWidth(width - 48.f, 0.58f, 0.22f);
    nameLbl->setAnchorPoint({ 0.f, 0.5f });
    nameLbl->setPosition({ 13.f, 10.f });
    nameLbl->setColor({ 244, 247, 252 });
    row->addChild(nameLbl, 1);

    auto* checkVis = createCheckboxNode(value, 16.f);
    auto* checkBtn = CCMenuItemExt::createSpriteExtra(checkVis, [this, value, onToggle](CCMenuItemSpriteExtra*) {
        onToggle(!value);
        ModState::get().save();
        ModState::get().syncActivePlayLayer();
        rebuildRightContent();
    });
    checkBtn->setPosition({ width - 16.f, rowH / 2.f });
    menu->addChild(checkBtn);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightSectionBar(std::string const& title, float width) {
    float h = 18.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    auto* bg = CCLayerColor::create(kHeaderBlueColor, width, h);
    row->addChild(bg, 0);

    auto* lbl = CCLabelBMFont::create(title.c_str(), "chatFont.fnt");
    lbl->limitLabelWidth(width - 18.f, 0.54f, 0.22f);
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->setPosition({ 10.f, h / 2.f });
    lbl->setColor({ 245, 248, 255 });
    row->addChild(lbl, 1);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightCyclerBox(
    std::string const& headerTitle,
    std::string const& valueText,
    std::function<void()> onTap,
    float width
) {
    float h = 44.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    auto* outer = CCLayerColor::create(kHeaderBlueColor, width, h);
    row->addChild(outer, 0);

    auto* hdrLbl = CCLabelBMFont::create(headerTitle.c_str(), "chatFont.fnt");
    hdrLbl->limitLabelWidth(width - 20.f, 0.54f, 0.22f);
    hdrLbl->setAnchorPoint({ 0.f, 0.5f });
    hdrLbl->setPosition({ 10.f, h - 9.f });
    hdrLbl->setColor({ 245, 248, 255 });
    row->addChild(hdrLbl, 1);

    float boxW = width - 16.f;
    float boxH = 22.f;
    auto* btnNode = CCNode::create();
    btnNode->setContentSize({ boxW, boxH });
    auto* inner = CCLayerColor::create(kInnerBlueColor, boxW, boxH);
    btnNode->addChild(inner, 0);

    auto* valLbl = CCLabelBMFont::create(valueText.c_str(), "bigFont.fnt");
    valLbl->limitLabelWidth(boxW - 14.f, 0.44f, 0.18f);
    valLbl->setAnchorPoint({ 0.f, 0.5f });
    valLbl->setPosition({ 6.f, boxH / 2.f });
    valLbl->setColor({ 255, 255, 255 });
    btnNode->addChild(valLbl, 1);

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    auto* item = CCMenuItemExt::createSpriteExtra(btnNode, [this, onTap](CCMenuItemSpriteExtra*) {
        onTap();
        ModState::get().save();
        ModState::get().syncActivePlayLayer();
        rebuildRightContent();
    });
    item->setPosition({ width / 2.f, 13.f });
    menu->addChild(item);
    row->addChild(menu, 2);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightSlider(
    std::string const& label,
    float normalizedValue,
    std::function<std::string(float)> formatValue,
    std::function<void(float)> onChange,
    float width
) {
    float h = 38.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    auto* lbl = CCLabelBMFont::create(label.c_str(), "chatFont.fnt");
    lbl->limitLabelWidth(width * 0.45f, 0.54f, 0.22f);
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->setPosition({ 10.f, h / 2.f });
    lbl->setColor({ 240, 244, 250 });
    row->addChild(lbl, 1);

    float sliderCenterX = width * 0.75f;
    auto* valLbl = CCLabelBMFont::create(formatValue(std::clamp(normalizedValue, 0.f, 1.f)).c_str(), "chatFont.fnt");
    valLbl->limitLabelWidth(76.f, 0.56f, 0.24f);
    valLbl->setPosition({ sliderCenterX, h - 10.f });
    valLbl->setColor({ 255, 255, 255 });
    row->addChild(valLbl, 2);

    int bindIdx = static_cast<int>(m_sliderBindings.size());
    m_sliderBindings.push_back({ valLbl, onChange, formatValue });

    if (auto* slider = Slider::create(
        this,
        menu_selector(ModMenuPopup::onSliderChanged),
        "slidergroove.png",
        "sliderBar.png",
        "sliderthumb.png",
        "sliderthumbsel.png",
        0.48f
    )) {
        slider->setPosition({ sliderCenterX, 12.f });
        slider->setValue(std::clamp(normalizedValue, 0.f, 1.f));
        if (slider->m_touchLogic && slider->m_touchLogic->m_thumb) {
            slider->m_touchLogic->m_thumb->setTag(bindIdx);
        }
        row->addChild(slider, 3);
    }

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightColorRow(std::string const& label, int& colorIdx, float width) {
    float h = 32.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    auto* lbl = CCLabelBMFont::create(label.c_str(), "chatFont.fnt");
    lbl->limitLabelWidth(width - 56.f, 0.56f, 0.22f);
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->setPosition({ 10.f, h / 2.f });
    row->addChild(lbl, 1);

    ccColor3B c = ModState::getColorByIndex(colorIdx);
    auto* swatch = CCNode::create();
    swatch->setContentSize({ 24.f, 24.f });
    auto* fill = CCLayerColor::create({ c.r, c.g, c.b, 255 }, 24.f, 24.f);
    swatch->addChild(fill, 0);
    auto* border = CCDrawNode::create();
    CCPoint verts[4] = { {0.5f, 0.5f}, {23.5f, 0.5f}, {23.5f, 23.5f}, {0.5f, 23.5f} };
    border->drawPolygon(verts, 4, {0.f, 0.f, 0.f, 0.f}, 1.0f, {0.f, 0.f, 0.f, 0.9f});
    swatch->addChild(border, 1);

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    auto* item = CCMenuItemExt::createSpriteExtra(swatch, [this, &colorIdx](CCMenuItemSpriteExtra*) {
        colorIdx = (colorIdx + 1) % 7;
        ModState::get().save();
        ModState::get().syncActivePlayLayer();
        rebuildRightContent();
    });
    item->setPosition({ width - 20.f, h / 2.f });
    menu->addChild(item);
    row->addChild(menu, 2);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightFontStepperRow(std::string const& label, int& fontIdx, float width) {
    float h = 36.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    auto* lbl = CCLabelBMFont::create(label.c_str(), "chatFont.fnt");
    lbl->limitLabelWidth(width - 20.f, 0.54f, 0.22f);
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->setPosition({ 10.f, h - 8.f });
    row->addChild(lbl, 1);

    auto* valLbl = CCLabelBMFont::create(ModState::getFontLabel(fontIdx), "chatFont.fnt");
    valLbl->limitLabelWidth(80.f, 0.58f, 0.24f);
    valLbl->setPosition({ width / 2.f, 12.f });
    row->addChild(valLbl, 1);

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    row->addChild(menu, 2);

    auto makeArrow = [](bool flipX) -> CCNode* {
        if (auto* spr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png")) {
            spr->setScale(0.55f);
            spr->setFlipX(flipX);
            return spr;
        }
        auto* fallback = CCLabelBMFont::create(flipX ? ">" : "<", "bigFont.fnt");
        fallback->setScale(0.45f);
        return fallback;
    };

    auto* prevItem = CCMenuItemExt::createSpriteExtra(makeArrow(false), [this, &fontIdx](CCMenuItemSpriteExtra*) {
        fontIdx = (fontIdx + 3) % 4;
        ModState::get().save();
        ModState::get().syncActivePlayLayer();
        rebuildRightContent();
    });
    prevItem->setPosition({ 16.f, 12.f });
    menu->addChild(prevItem);

    auto* nextItem = CCMenuItemExt::createSpriteExtra(makeArrow(true), [this, &fontIdx](CCMenuItemSpriteExtra*) {
        fontIdx = (fontIdx + 1) % 4;
        ModState::get().save();
        ModState::get().syncActivePlayLayer();
        rebuildRightContent();
    });
    nextItem->setPosition({ width - 16.f, 12.f });
    menu->addChild(nextItem);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightIconCountStepper(
    std::string const& label,
    int& countVal,
    int minVal,
    int maxVal,
    float width
) {
    float h = 28.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    auto* lbl = CCLabelBMFont::create(label.c_str(), "goldFont.fnt");
    lbl->limitLabelWidth(width * 0.45f, 0.54f, 0.24f);
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->setPosition({ 10.f, h / 2.f });
    row->addChild(lbl, 1);

    auto* valLbl = CCLabelBMFont::create(fmt::format("{}", countVal).c_str(), "bigFont.fnt");
    valLbl->limitLabelWidth(44.f, 0.48f, 0.22f);
    valLbl->setPosition({ width - 46.f, h / 2.f });
    row->addChild(valLbl, 1);

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    row->addChild(menu, 2);

    auto makeArrow = [](bool flipX) -> CCNode* {
        if (auto* spr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png")) {
            spr->setScale(0.45f);
            spr->setFlipX(flipX);
            return spr;
        }
        auto* fallback = CCLabelBMFont::create(flipX ? ">" : "<", "bigFont.fnt");
        fallback->setScale(0.42f);
        return fallback;
    };

    auto* dec = CCMenuItemExt::createSpriteExtra(makeArrow(false), [this, &countVal, minVal](CCMenuItemSpriteExtra*) {
        countVal = std::max(minVal, countVal - 1);
        ModState::get().save();
        rebuildRightContent();
    });
    dec->setPosition({ width - 78.f, h / 2.f });
    menu->addChild(dec);

    auto* inc = CCMenuItemExt::createSpriteExtra(makeArrow(true), [this, &countVal, maxVal](CCMenuItemSpriteExtra*) {
        countVal = std::min(maxVal, countVal + 1);
        ModState::get().save();
        rebuildRightContent();
    });
    inc->setPosition({ width - 14.f, h / 2.f });
    menu->addChild(inc);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightInputApplyRow(
    std::string const& title,
    std::string const& initialText,
    std::string const& placeholder,
    CommonFilter filter,
    std::function<void(std::string const&)> onApply,
    float width
) {
    float h = 46.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    float applyW = 54.f;
    float inputW = std::max(80.f, width - applyW - 22.f);

    auto* titleLbl = CCLabelBMFont::create(title.c_str(), "goldFont.fnt");
    titleLbl->limitLabelWidth(inputW, 0.50f, 0.22f);
    titleLbl->setPosition({ 10.f + inputW / 2.f, h - 9.f });
    row->addChild(titleLbl, 2);

    auto* input = TextInput::create(inputW, placeholder, "bigFont.fnt");
    input->setCommonFilter(filter);
    input->setString(initialText);
    input->setScale(0.84f);
    input->setPosition({ 10.f + inputW / 2.f, 15.f });
    row->addChild(input, 2);

    auto* applySpr = ButtonSprite::create("APPLY", 46, 0, 0.45f, true, "bigFont.fnt", "GJ_button_04.png", 24.f);
    auto* applyBtn = CCMenuItemExt::createSpriteExtra(applySpr, [input, onApply](CCMenuItemSpriteExtra*) {
        onApply(input->getString());
    });
    applyBtn->setPosition({ width - applyW / 2.f - 6.f, 15.f });

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    menu->addChild(applyBtn);
    row->addChild(menu, 3);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightGreenButton(std::string const& caption, std::function<void()> onPress, float width) {
    float h = 38.f;
    auto* row = CCNode::create();
    row->setContentSize({ width, h });

    int btnW = static_cast<int>(std::clamp(width - 28.f, 120.f, 220.f));
    auto* spr = ButtonSprite::create(caption.c_str(), btnW, 0, 0.44f, true, "bigFont.fnt", "GJ_button_01.png", 28.f);
    auto* item = CCMenuItemExt::createSpriteExtra(spr, [onPress](CCMenuItemSpriteExtra*) {
        onPress();
    });
    item->setPosition({ width / 2.f, h / 2.f });

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    menu->addChild(item);
    row->addChild(menu, 2);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::addRightNoteText(std::string const& text, ccColor3B color, float width, float height) {
    auto* row = CCNode::create();
    row->setContentSize({ width, height });

    auto* lbl = CCLabelBMFont::create(text.c_str(), "chatFont.fnt");
    lbl->limitLabelWidth(width - 16.f, 0.48f, 0.18f);
    lbl->setPosition({ width / 2.f, height / 2.f });
    lbl->setColor(color);
    row->addChild(lbl, 1);

    m_rightScroll->m_contentLayer->addChild(row);
}

void ModMenuPopup::renderHudSettingsPage(
    HudElementSettings& hud,
    bool allowDefaultPos,
    bool hasColor,
    bool hasFont,
    bool hasTransparency,
    float width
) {
    addRightCyclerBox(
        "Position",
        ModState::getPosName(hud.pos, allowDefaultPos),
        [&hud, allowDefaultPos]() {
            int maxModes = allowDefaultPos ? 5 : 4;
            hud.pos = (hud.pos + 1) % maxModes;
        },
        width
    );

    addRightSlider(
        "Text Position X",
        static_cast<float>(hud.posX) / 100.f,
        [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
        [&hud](float n) { hud.posX = static_cast<int>(std::round(n * 100.f)); },
        width
    );

    addRightSlider(
        "Text Position Y",
        static_cast<float>(hud.posY) / 100.f,
        [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
        [&hud](float n) { hud.posY = static_cast<int>(std::round(n * 100.f)); },
        width
    );

    if (hasColor) {
        addRightColorRow("Text color", hud.colorIdx, width);
    }
    if (hasFont) {
        addRightFontStepperRow("Font", hud.fontIdx, width);
    }
    if (hasTransparency) {
        addRightSlider(
            "Trasparency",
            static_cast<float>(hud.transparency) / 100.f,
            [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
            [&hud](float n) { hud.transparency = static_cast<int>(std::round(n * 100.f)); },
            width
        );
    }
}

void ModMenuPopup::rebuildRightContent() {
    if (!m_rightScroll) return;
    auto& s = ModState::get();

    if (m_rightTitleLbl) {
        m_rightTitleLbl->setString(getCategoryTitle(s.activeCategory));
        m_rightTitleLbl->limitLabelWidth(m_rightW - 14.f, 0.58f, 0.24f);
    }

    m_sliderBindings.clear();
    m_rightScroll->m_contentLayer->removeAllChildren();
    m_rightScroll->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setGap(2.f)
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)
            ->setAutoGrowAxis(m_rightScroll->getContentHeight())
    );

    float w = m_rightW;

    switch (s.activeCategory) {
        case MenuCategory::SearchMod: {
            addRightInputApplyRow(
                "SEARCH",
                s.searchQuery,
                "Insert the value of Search",
                CommonFilter::Any,
                [this](std::string const& q) {
                    ModState::get().searchQuery = q;
                    rebuildRightContent();
                },
                w
            );

            std::string qLow = toLowerCopy(s.searchQuery);
            if (qLow.empty()) {
                addRightNoteText("Enter mod name and tap APPLY", { 170, 185, 205 }, w, 26.f);
            } else {
                struct SearchItem {
                    const char* name;
                    const char* info;
                    bool* ptr;
                };
                std::vector<SearchItem> allItems = {
                    { "Rgb icons", "Cycle cube/ship icon colors smoothly.", &s.rgbIcons },
                    { "Rgb ProgressBar", "Rainbow tint for level progress bar.", &s.rgbProgressBar },
                    { "RGB wave", "Rainbow tint for wave trail.", &s.rgbWave },
                    { "Fix wave trail bug", "Prevent wave trail glitches on teleports/restarts.", &s.waveFix },
                    { "Enable Speed hack", "Scale gameplay update speed.", &s.speedhackEnabled },
                    { "Enable only while you play", "Only speedhack inside active PlayLayer.", &s.speedhackOnlyPlaying },
                    { "Speed hack music", "Scale FMOD background music pitch with speedhack.", &s.speedhackMusic },
                    { "Freeze Game", "Pause simulation updates in PlayLayer.", &s.freezeGame },
                    { "No Clip", "Ignore obstacle collisions during gameplay.", &s.noclip },
                    { "No rotation", "Keep player sprite upright.", &s.noRotation },
                    { "Safe Mode", "Prevent progress/stats submission on completion.", &s.safeMode },
                    { "Better ship Physics", "Slightly tighter responsive ship gravity.", &s.betterShipPhysics },
                    { "Jump hack", "Allow jumping mid-air in cube/robot/etc.", &s.jumpHack },
                    { "Instant Respawn", "Skip death delay and restart immediately.", &s.instantRespawn },
                    { "Practice Music hack", "Play the level song during Practice Mode.", &s.practiceMusic },
                    { "Hide Attempts", "Hide attempt counter label in level.", &s.hideAttempts },
                    { "Free Fly", "Allow flying outside normal vehicle ceiling.", &s.freeFly },
                    { "No Wave Pulse", "Lock wave trail thickness.", &s.noWavePulse },
                    { "Solid wave trail", "Render solid non-blended wave trail.", &s.solidWaveTrail },
                    { "Enable FlashLight Mod", "Dim screen around player during gameplay.", &s.flashlightMod },
                    { "No Trail", "Hide regular player trail.", &s.noTrail },
                    { "No Trail behind", "Hide wave trail behind player.", &s.noWaveTrail },
                    { "Disable Particles", "Hide extra gameplay particles.", &s.noParticles },
                    { "Disable Death effect", "Skip player death explosion burst.", &s.noDeathEffect },
                    { "No Glow", "Disable glow around player and objects.", &s.noGlow },
                    { "Hide Pause Button", "Hide top-right pause button during level.", &s.hidePauseButton },
                    { "Accurate percentage", "Display decimal precision in percentage text.", &s.accuratePercentage },
                    { "Add best record with percentage", "Append best record next to live percentage.", &s.bestRecordWithPercentage },
                    { "Only percentage", "Hide progress bar fill and keep percentage text.", &s.onlyPercentage },
                    { "Reverse percentage", "Show remaining percentage down from 100%.", &s.reversePercentage },
                    { "Copy Hack", "Bypass level copy password.", &s.copyHack },
                    { "Verify Hack", "Allow sharing unverified levels.", &s.verifyHack },
                    { "Object Limit Bypass", "Remove editor object count limit.", &s.objectLimitBypass },
                    { "Zoom Bypass", "Unlock wider editor zoom bounds.", &s.zoomBypass },
                    { "Show Hitbox", "Always render hitboxes in PlayLayer.", &s.showHitboxes },
                    { "Fill hitbox", "Draw semi-filled hitbox shapes.", &s.fillHitboxes },
                    { "Hide Player hitbox", "Hide player box while showing hazard hitboxes.", &s.hidePlayerHitbox },
                    { "Show Only On Death", "Show hitboxes only after crashing.", &s.hitboxesOnDeath },
                    { "Coin Finder", "Draw tracer line to coins in level.", &s.coinFinder },
                    { "Show Layout", "Hide decoration objects and show layout.", &s.showLayout },
                    { "Enable cheat indicator", "Show Safe/Visual/Cheats indicator dot.", &s.cheatIndicatorHud.enabled },
                    { "No Clip Accuracy", "Show live noclip survival accuracy HUD.", &s.noClipAccuracyHud.enabled },
                    { "Run Info", "Show current run info HUD.", &s.runInfoHud.enabled },
                    { "Show FPS", "Show live FPS counter HUD.", &s.fpsHud.enabled },
                    { "Show Real FPS", "Show unscaled frame FPS HUD.", &s.realFpsHud.enabled },
                    { "Enable Tps text", "Show physics ticks per second HUD.", &s.tpsHud.enabled },
                    { "Enable Click Delay text", "Show input click delay in ms.", &s.clickDelayHud.enabled },
                    { "Time Left", "Show remaining level time HUD.", &s.timeLeftHud.enabled },
                    { "Unlock All", "Unlock all icons and colors.", &s.unlockAll },
                    { "Main levels", "Unlock all official main levels.", &s.mainLevelsBypass },
                    { "Guard Bypass", "Unlock Vault / Gatekeeper access.", &s.guardBypass },
                    { "Treasure Room", "Unlock Treasure Room.", &s.treasureRoomBypass },
                    { "Comunity Shop", "Unlock Community Shop.", &s.communityShopBypass },
                    { "Shop Bypass", "Unlock Secret Shop.", &s.shopBypass },
                    { "Vault of secrets", "Unlock Vault of Secrets.", &s.vaultBypass },
                    { "Locks bypass", "Bypass misc menu locks.", &s.locksBypass }
                };

                int found = 0;
                for (auto& item : allItems) {
                    if (toLowerCopy(item.name).find(qLow) != std::string::npos) {
                        bool* p = item.ptr;
                        addRightToggle(item.name, item.info, *p, [p](bool v) { *p = v; }, w);
                        found++;
                    }
                }
                if (found == 0) {
                    addRightNoteText("No matching mods found", { 255, 130, 130 }, w, 24.f);
                }
            }
            break;
        }

        case MenuCategory::RgbIcons: {
            addRightToggle("Rgb icons", "Smoothly cycle player primary and secondary colors.", s.rgbIcons,
                [](bool v) { ModState::get().rgbIcons = v; }, w, true);
            addRightInputApplyRow(
                "RGB SPEED",
                fmt::format("{:.3f}", s.rgbSpeed),
                "0.500",
                CommonFilter::Float,
                [this](std::string const& txt) {
                    float val = std::clamp(parseFloatSafe(txt, 0.5f), 0.05f, 5.0f);
                    ModState::get().rgbSpeed = val;
                    ModState::get().save();
                    rebuildRightContent();
                },
                w
            );
            addRightToggle("Rgb ProgressBar", "Animate the level progress bar with RGB colors.", s.rgbProgressBar,
                [](bool v) { ModState::get().rgbProgressBar = v; }, w);
            addRightToggle("RGB wave", "Animate the wave HardStreak trail with RGB colors.", s.rgbWave,
                [](bool v) { ModState::get().rgbWave = v; }, w);
            break;
        }

        case MenuCategory::WaveFix: {
            addRightToggle("Fix wave trail bug", "Keeps wave HardStreak clean on teleports, duals and high refresh rates.", s.waveFix,
                [](bool v) { ModState::get().waveFix = v; }, w);
            break;
        }

        case MenuCategory::SpeedHax: {
            addRightToggle("Enable Speed hack", "Enable speed scaling for gameplay simulation.", s.speedhackEnabled,
                [](bool v) { ModState::get().speedhackEnabled = v; }, w);
            addRightToggle("Enable only while you play", "Applies speedhack only inside PlayLayer.", s.speedhackOnlyPlaying,
                [](bool v) { ModState::get().speedhackOnlyPlaying = v; }, w);
            addRightToggle("Speed hack music", "Syncs background music pitch with speedhack value.", s.speedhackMusic,
                [](bool v) { ModState::get().speedhackMusic = v; }, w);
            addRightToggle("Freeze Game", "Freezes gameplay delta updates completely.", s.freezeGame,
                [](bool v) { ModState::get().freezeGame = v; }, w);

            float norm = std::clamp((s.speedhackValue - 0.1f) / 4.9f, 0.f, 1.f);
            addRightSlider(
                "Speed Hax",
                norm,
                [](float n) {
                    float v = 0.1f + n * 4.9f;
                    return fmt::format("{:.1f}", std::round(v * 10.f) / 10.f);
                },
                [](float n) {
                    float v = 0.1f + n * 4.9f;
                    ModState::get().speedhackValue = std::round(v * 10.f) / 10.f;
                },
                w
            );

            addRightToggle("Custom speed hax speed", "Type an exact speed multiplier value.", s.customSpeedEnabled,
                [](bool v) { ModState::get().customSpeedEnabled = v; }, w, true);

            if (s.customSpeedEnabled) {
                addRightInputApplyRow(
                    "CUSTOM SPEED",
                    fmt::format("{:.2f}", s.speedhackValue),
                    "1.00",
                    CommonFilter::Float,
                    [this](std::string const& txt) {
                        ModState::get().speedhackValue = std::clamp(parseFloatSafe(txt, 1.0f), 0.1f, 5.0f);
                        ModState::get().save();
                        rebuildRightContent();
                    },
                    w
                );
            }
            break;
        }

        case MenuCategory::LevelEdit: {
            auto getTargetLevel = []() -> GJGameLevel* {
                if (auto* pl = PlayLayer::get()) return pl->m_level;
                if (auto* scene = CCDirector::get()->getRunningScene()) {
                    if (auto* info = scene->getChildByType<LevelInfoLayer>(0)) return info->m_level;
                    if (auto* edit = scene->getChildByType<EditLevelLayer>(0)) return edit->m_level;
                }
                return nullptr;
            };

            auto* lvl = getTargetLevel();
            std::string curNorm = lvl ? fmt::format("{}", lvl->m_normalPercent.value()) : "0";
            std::string curPrac = lvl ? fmt::format("{}", lvl->m_practicePercent) : "0";
            std::string curAtt = lvl ? fmt::format("{}", lvl->m_attempts.value()) : "0";
            std::string curJmp = lvl ? fmt::format("{}", lvl->m_jumps.value()) : "0";

            addRightInputApplyRow("NORMAL PERCENTAGE", curNorm, "0", CommonFilter::Uint,
                [this, getTargetLevel](std::string const& txt) {
                    if (auto* l = getTargetLevel()) {
                        l->m_normalPercent = std::clamp(parseIntSafe(txt, 0), 0, 100);
                        showInfoAlert("Level Edit", "Updated Normal Percentage.");
                    } else {
                        showInfoAlert("Level Edit", "Open a level first to edit its values.");
                    }
                }, w);

            addRightInputApplyRow("PRACTICE PERCENTAGE", curPrac, "0", CommonFilter::Uint,
                [this, getTargetLevel](std::string const& txt) {
                    if (auto* l = getTargetLevel()) {
                        l->m_practicePercent = std::clamp(parseIntSafe(txt, 0), 0, 100);
                        showInfoAlert("Level Edit", "Updated Practice Percentage.");
                    } else {
                        showInfoAlert("Level Edit", "Open a level first to edit its values.");
                    }
                }, w);

            addRightInputApplyRow("ATTEMPTS", curAtt, "0", CommonFilter::Uint,
                [this, getTargetLevel](std::string const& txt) {
                    if (auto* l = getTargetLevel()) {
                        l->m_attempts = std::max(0, parseIntSafe(txt, 0));
                        showInfoAlert("Level Edit", "Updated Attempts.");
                    } else {
                        showInfoAlert("Level Edit", "Open a level first to edit its values.");
                    }
                }, w);

            addRightInputApplyRow("JUMPS", curJmp, "0", CommonFilter::Uint,
                [this, getTargetLevel](std::string const& txt) {
                    if (auto* l = getTargetLevel()) {
                        l->m_jumps = std::max(0, parseIntSafe(txt, 0));
                        showInfoAlert("Level Edit", "Updated Jumps.");
                    } else {
                        showInfoAlert("Level Edit", "Open a level first to edit its values.");
                    }
                }, w);

            addRightGreenButton("UN-COMPLETE LEVEL", [this, getTargetLevel]() {
                if (auto* l = getTargetLevel()) {
                    l->m_normalPercent = 0;
                    l->m_practicePercent = 0;
                    l->m_orbCompletion = 0;
                    l->m_newNormalPercent2 = 0;
                    l->m_isCompletionLegitimate = false;
                    showInfoAlert("Level Edit", "Level completion stats reset to 0%.");
                    rebuildRightContent();
                } else {
                    showInfoAlert("Level Edit", "Open a level first to un-complete it.");
                }
            }, w);
            break;
        }

        case MenuCategory::PlayerMods: {
            addRightToggle("No Clip", "Ignore fatal hazard and solid collisions.", s.noclip,
                [](bool v) { ModState::get().noclip = v; }, w);
            addRightToggle("No rotation", "Lock player rotation to 0 degrees.", s.noRotation,
                [](bool v) { ModState::get().noRotation = v; }, w);
            addRightToggle("Safe Mode", "Prevents saving completion progress or stats.", s.safeMode,
                [](bool v) { ModState::get().safeMode = v; }, w);
            addRightToggle("Better ship Physics", "Slightly tighter responsive ship gravity.", s.betterShipPhysics,
                [](bool v) { ModState::get().betterShipPhysics = v; }, w);
            addRightToggle("Jump hack", "Allows jumping while airborne.", s.jumpHack,
                [](bool v) { ModState::get().jumpHack = v; }, w);
            addRightToggle("Instant Respawn", "Reset attempt immediately upon death.", s.instantRespawn,
                [](bool v) { ModState::get().instantRespawn = v; }, w);
            addRightToggle("Practice Music hack", "Play the level song during Practice Mode.", s.practiceMusic,
                [](bool v) { ModState::get().practiceMusic = v; }, w);
            addRightToggle("Hide Attempts", "Hide the attempt label inside PlayLayer.", s.hideAttempts,
                [](bool v) { ModState::get().hideAttempts = v; }, w);
            addRightToggle("Free Fly", "Allows flying above/below standard vehicle bounds.", s.freeFly,
                [](bool v) { ModState::get().freeFly = v; }, w);
            addRightToggle("No Wave Pulse", "Disable wave trail pulsing with music.", s.noWavePulse,
                [](bool v) { ModState::get().noWavePulse = v; }, w);
            addRightToggle("Solid wave trail", "Render wave HardStreak solid without alpha blend.", s.solidWaveTrail,
                [](bool v) { ModState::get().solidWaveTrail = v; }, w);
            addRightToggle("Enable FlashLight Mod", "Adds a dark vignette focused around the player.", s.flashlightMod,
                [](bool v) { ModState::get().flashlightMod = v; }, w, true);

            addRightSlider(
                "Custom Respawn Speed",
                std::clamp(s.respawnSpeed / 2.0f, 0.f, 1.f),
                [](float n) { return fmt::format("{:.1f} s", std::round((n * 2.0f) * 10.f) / 10.f); },
                [](float n) { ModState::get().respawnSpeed = std::round((n * 2.0f) * 10.f) / 10.f; },
                w
            );

            addRightToggle("Invisible dual bug fix", "Keep dual player sprites visible cleanly.", s.invisibleDualFix,
                [](bool v) { ModState::get().invisibleDualFix = v; }, w);
            addRightToggle("Replay from the last checkpoint", "Keep checkpoint position active on restart.", s.replayLastCheckpoint,
                [](bool v) { ModState::get().replayLastCheckpoint = v; }, w);
            addRightToggle("No Trail", "Hide regular player trail.", s.noTrail,
                [](bool v) { ModState::get().noTrail = v; }, w);
            addRightToggle("No Trail behind", "Hide wave HardStreak trail behind player.", s.noWaveTrail,
                [](bool v) { ModState::get().noWaveTrail = v; }, w);
            addRightToggle("Disable Particles", "Hide extra gameplay particle effects.", s.noParticles,
                [](bool v) { ModState::get().noParticles = v; }, w);
            addRightToggle("Disable Death effect", "Skip player death explosion burst.", s.noDeathEffect,
                [](bool v) { ModState::get().noDeathEffect = v; }, w);
            addRightToggle("No Glow", "Disable player and object glow sprites.", s.noGlow,
                [](bool v) { ModState::get().noGlow = v; }, w);
            break;
        }

        case MenuCategory::GamePlayUI: {
            addRightToggle("Hide Pause Button", "Hide the pause button during gameplay.", s.hidePauseButton,
                [](bool v) { ModState::get().hidePauseButton = v; }, w);
            addRightToggle("Accurate percentage", "Show two decimal places in level percentage.", s.accuratePercentage,
                [](bool v) { ModState::get().accuratePercentage = v; }, w);
            addRightToggle("Add best record with percentage", "Show live / best percentage together.", s.bestRecordWithPercentage,
                [](bool v) { ModState::get().bestRecordWithPercentage = v; }, w);
            addRightToggle("Only percentage", "Hide progress bar and show percentage text only.", s.onlyPercentage,
                [](bool v) { ModState::get().onlyPercentage = v; }, w);
            addRightToggle("Reverse percentage", "Count percentage down from 100% to 0%.", s.reversePercentage,
                [](bool v) { ModState::get().reversePercentage = v; }, w);

            addRightCyclerBox(
                "Percentage color",
                ModState::getColorName(s.percentageColorIdx),
                []() {
                    auto& st = ModState::get();
                    st.percentageColorIdx = (st.percentageColorIdx + 1) % 7;
                },
                w
            );

            addRightToggle("Custom Text Position", "Move the percentage label to custom screen coordinates.", s.customTextPosition,
                [](bool v) { ModState::get().customTextPosition = v; }, w);

            if (s.customTextPosition) {
                addRightSlider("Text Position X", s.customTextPosX / 100.f,
                    [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
                    [](float n) { ModState::get().customTextPosX = static_cast<int>(std::round(n * 100.f)); }, w);
                addRightSlider("Text Position Y", s.customTextPosY / 100.f,
                    [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
                    [](float n) { ModState::get().customTextPosY = static_cast<int>(std::round(n * 100.f)); }, w);
            }
            break;
        }

        case MenuCategory::LevelMods_Mods: {
            addRightToggle("Copy Hack", "Copy any online level without password.", s.copyHack,
                [](bool v) { ModState::get().copyHack = v; }, w);
            addRightToggle("Verify Hack", "Allow uploading unverified local levels.", s.verifyHack,
                [](bool v) { ModState::get().verifyHack = v; }, w);
            addRightToggle("Object Limit Bypass", "Remove standard editor object limit.", s.objectLimitBypass,
                [](bool v) { ModState::get().objectLimitBypass = v; }, w);
            addRightToggle("Zoom Bypass", "Remove editor zoom min/max constraints.", s.zoomBypass,
                [](bool v) { ModState::get().zoomBypass = v; }, w);
            break;
        }

        case MenuCategory::LevelMods_HitboxMod: {
            addRightToggle("Show Hitbox", "Render player and object hitboxes always.", s.showHitboxes,
                [](bool v) { ModState::get().showHitboxes = v; }, w);
            addRightToggle("Fill hitbox", "Shade solid/hazard hitbox rectangles.", s.fillHitboxes,
                [](bool v) { ModState::get().fillHitboxes = v; }, w);
            addRightToggle("Hide Player hitbox", "Hide player box while showing object hitboxes.", s.hidePlayerHitbox,
                [](bool v) { ModState::get().hidePlayerHitbox = v; }, w);
            addRightToggle("Show Only On Death", "Display hitboxes only after crashing.", s.hitboxesOnDeath,
                [](bool v) { ModState::get().hitboxesOnDeath = v; }, w);
            addRightToggle("Coin Finder", "Draw tracer lines from player to coins.", s.coinFinder,
                [](bool v) { ModState::get().coinFinder = v; }, w);
            addRightToggle("Show only the next coin", "Only trace the nearest upcoming coin.", s.showOnlyNextCoin,
                [](bool v) { ModState::get().showOnlyNextCoin = v; }, w);
            break;
        }

        case MenuCategory::LevelMods_LayoutMode: {
            addRightToggle("Show Layout", "Hide decoration objects so gameplay layout is clear.", s.showLayout,
                [](bool v) { ModState::get().showLayout = v; }, w);
            addRightToggle("Use default Background", "Force darker neutral background color in level.", s.useDefaultBackground,
                [](bool v) { ModState::get().useDefaultBackground = v; }, w);
            addRightToggle("Use default Ground", "Force neutral ground tint in level.", s.useDefaultGround,
                [](bool v) { ModState::get().useDefaultGround = v; }, w);
            break;
        }

        case MenuCategory::AddMoreIcons: {
            addRightNoteText("Requires matching texture pack for custom extra icons!", { 255, 110, 110 }, w, 20.f);
            addRightToggle("Enable More Icons", "Extend icon count limits reported by GameManager.", s.moreIconsEnabled,
                [](bool v) { ModState::get().moreIconsEnabled = v; }, w);
            addRightGreenButton("CALCULATE VALUES", [this]() {
                auto* gm = GameManager::sharedState();
                auto& st = ModState::get();
                if (gm) {
                    bool prev = st.moreIconsEnabled;
                    st.moreIconsEnabled = false;
                    st.moreCubeCount = std::max(1, gm->countForType(IconType::Cube));
                    st.moreShipCount = std::max(1, gm->countForType(IconType::Ship));
                    st.moreBallCount = std::max(1, gm->countForType(IconType::Ball));
                    st.moreUfoCount = std::max(1, gm->countForType(IconType::Ufo));
                    st.moreWaveCount = std::max(1, gm->countForType(IconType::Wave));
                    st.moreRobotCount = std::max(1, gm->countForType(IconType::Robot));
                    st.moreSpiderCount = std::max(1, gm->countForType(IconType::Spider));
                    st.moreTrailsCount = std::max(1, gm->countForType(IconType::Special));
                    st.moreIconsEnabled = prev;
                    st.save();
                    rebuildRightContent();
                }
            }, w);

            addRightIconCountStepper("CUBE", s.moreCubeCount, 1, 999, w);
            addRightIconCountStepper("SHIP", s.moreShipCount, 1, 999, w);
            addRightIconCountStepper("BALL", s.moreBallCount, 1, 999, w);
            addRightIconCountStepper("UFO", s.moreUfoCount, 1, 999, w);
            addRightIconCountStepper("WAVE", s.moreWaveCount, 1, 999, w);
            addRightIconCountStepper("ROBOT", s.moreRobotCount, 1, 999, w);
            addRightIconCountStepper("SPIDER", s.moreSpiderCount, 1, 999, w);
            addRightIconCountStepper("TRAILS", s.moreTrailsCount, 1, 999, w);
            break;
        }

        case MenuCategory::Stats_CheatIndicator: {
            addRightToggle("Enable cheat indicator", "Show Safe / Visual / Cheats dot on screen.", s.cheatIndicatorHud.enabled,
                [](bool v) { ModState::get().cheatIndicatorHud.enabled = v; }, w);
            renderHudSettingsPage(s.cheatIndicatorHud, false, false, false, false, w);
            break;
        }

        case MenuCategory::Stats_NoClipAccuracy: {
            addRightToggle("No Clip Accuracy", "Display live noclip accuracy percentage.", s.noClipAccuracyHud.enabled,
                [](bool v) { ModState::get().noClipAccuracyHud.enabled = v; }, w);
            addRightToggle("Disable Accuracy Bar", "Hide accuracy progress bar.", s.disableAccuracyBar,
                [](bool v) { ModState::get().disableAccuracyBar = v; }, w);
            addRightToggle("Percentage only", "Display numeric accuracy percentage only.", s.accuracyPercentOnly,
                [](bool v) { ModState::get().accuracyPercentOnly = v; }, w);
            renderHudSettingsPage(s.noClipAccuracyHud, false, false, false, true, w);
            break;
        }

        case MenuCategory::Stats_RunInfo: {
            addRightToggle("Run Info", "Show current attempt run summary overlay.", s.runInfoHud.enabled,
                [](bool v) { ModState::get().runInfoHud.enabled = v; }, w);
            addRightToggle("Show Icon", "Include gamemode/icon label.", s.runShowIcon,
                [](bool v) { ModState::get().runShowIcon = v; }, w);
            addRightToggle("Show Status", "Include Safe/Visual/Cheat status.", s.runShowStatus,
                [](bool v) { ModState::get().runShowStatus = v; }, w);
            addRightToggle("Show Info", "Include start/current percentage range.", s.runShowInfo,
                [](bool v) { ModState::get().runShowInfo = v; }, w);
            addRightToggle("Show Start Pos icon", "Indicate practice/start-pos run.", s.runShowStartPos,
                [](bool v) { ModState::get().runShowStartPos = v; }, w);
            addRightFontStepperRow("Font", s.runInfoHud.fontIdx, w);
            renderHudSettingsPage(s.runInfoHud, false, false, false, true, w);
            break;
        }

        case MenuCategory::Stats_FPSCounter: {
            addRightToggle("Show FPS", "Display smoothed frame rate counter.", s.fpsHud.enabled,
                [](bool v) { ModState::get().fpsHud.enabled = v; }, w);
            renderHudSettingsPage(s.fpsHud, true, true, true, true, w);
            break;
        }

        case MenuCategory::Stats_RealFPSCounter: {
            addRightToggle("Show Real FPS", "Display instantaneous frame rate counter.", s.realFpsHud.enabled,
                [](bool v) { ModState::get().realFpsHud.enabled = v; }, w);
            renderHudSettingsPage(s.realFpsHud, true, true, true, true, w);
            break;
        }

        case MenuCategory::Stats_TPSCounter: {
            addRightToggle("Enable Tps text", "Display physics ticks per second.", s.tpsHud.enabled,
                [](bool v) { ModState::get().tpsHud.enabled = v; }, w);
            addRightToggle("Hide Text", "Show numeric TPS value only.", s.tpsHideText,
                [](bool v) { ModState::get().tpsHideText = v; }, w);
            addRightToggle("Hide Total Tps", "Hide total tick count suffix.", s.tpsHideTotal,
                [](bool v) { ModState::get().tpsHideTotal = v; }, w);
            renderHudSettingsPage(s.tpsHud, false, true, true, true, w);
            break;
        }

        case MenuCategory::Stats_ClickDelay: {
            addRightToggle("Enable Click Delay text", "Display time between recent inputs in ms.", s.clickDelayHud.enabled,
                [](bool v) { ModState::get().clickDelayHud.enabled = v; }, w);
            addRightToggle("Hide Text", "Show numeric ms value only.", s.clickDelayHideText,
                [](bool v) { ModState::get().clickDelayHideText = v; }, w);
            renderHudSettingsPage(s.clickDelayHud, false, true, true, true, w);
            break;
        }

        case MenuCategory::Stats_TimeLeft: {
            addRightToggle("Time Left", "Display remaining time in the current level.", s.timeLeftHud.enabled,
                [](bool v) { ModState::get().timeLeftHud.enabled = v; }, w);
            renderHudSettingsPage(s.timeLeftHud, false, true, true, true, w);
            break;
        }

        case MenuCategory::Settings: {
            addRightNoteText("Change how much space you leave from edges", { 235, 240, 248 }, w, 20.f);
            addRightSlider("Left Space", s.leftSpace / 100.f,
                [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
                [](float n) { ModState::get().leftSpace = static_cast<int>(std::round(n * 100.f)); }, w);
            addRightSlider("Right Space", s.rightSpace / 100.f,
                [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
                [](float n) { ModState::get().rightSpace = static_cast<int>(std::round(n * 100.f)); }, w);
            addRightSlider("Center Top Space", s.centerTopSpace / 100.f,
                [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
                [](float n) { ModState::get().centerTopSpace = static_cast<int>(std::round(n * 100.f)); }, w);
            addRightSlider("Center Bottom Space", s.centerBottomSpace / 100.f,
                [](float n) { return fmt::format("{}", static_cast<int>(std::round(n * 100.f))); },
                [](float n) { ModState::get().centerBottomSpace = static_cast<int>(std::round(n * 100.f)); }, w);

            addRightToggle("Floating Icon in Gameplay", "Keep floating toggle icon visible during unpaused gameplay (off by default).", s.showFloatingInGameplay,
                [](bool v) {
                    ModState::get().showFloatingInGameplay = v;
                    FloatingButton::refreshVisibility();
                }, w);

            addRightGreenButton("RESET FLOATING ICON", []() {
                ModState::get().resetFloatingButtonPosition();
            }, w);
            break;
        }

        case MenuCategory::GeneralMods: {
            addRightToggle("Unlock All", "Unlock all icons, ships, colors and trails client-side.", s.unlockAll,
                [](bool v) { ModState::get().unlockAll = v; }, w);
            addRightToggle("Main levels", "Unlock locked Demon/official main levels.", s.mainLevelsBypass,
                [](bool v) { ModState::get().mainLevelsBypass = v; }, w);
            addRightToggle("Guard Bypass", "Unlock gatekeeper / basement dialog gates.", s.guardBypass,
                [](bool v) { ModState::get().guardBypass = v; }, w);
            addRightToggle("Treasure Room", "Unlock Treasure Room access.", s.treasureRoomBypass,
                [](bool v) { ModState::get().treasureRoomBypass = v; }, w);
            addRightToggle("Comunity Shop", "Unlock Community Shop access.", s.communityShopBypass,
                [](bool v) { ModState::get().communityShopBypass = v; }, w);
            addRightToggle("Shop Bypass", "Unlock Secret Shop access.", s.shopBypass,
                [](bool v) { ModState::get().shopBypass = v; }, w);
            addRightToggle("Vault of secrets", "Unlock Vault of Secrets access.", s.vaultBypass,
                [](bool v) { ModState::get().vaultBypass = v; }, w);
            addRightToggle("Locks bypass", "Bypass remaining menu lock checks.", s.locksBypass,
                [](bool v) { ModState::get().locksBypass = v; }, w);
            break;
        }

        case MenuCategory::AchievementsManager: {
            addRightGreenButton("UNLOCK ALL ACHIEVEMENTS", [this]() {
                auto* gm = GameManager::sharedState();
                auto* am = AchievementManager::sharedState();
                int count = 0;
                if (gm && am) {
                    if (auto* arr = am->getAllAchievementsSorted(false)) {
                        for (auto* obj : CCArrayExt<CCDictionary*>(arr)) {
                            if (!obj) continue;
                            auto idStr = obj->valueForKey("identifier")->getCString();
                            if (idStr && idStr[0] != '\0') {
                                gm->completedAchievement(idStr);
                                gm->reportAchievementWithID(idStr, 100, true);
                                count++;
                            }
                        }
                    }
                }
                showInfoAlert("Achievements Manager", fmt::format("Unlocked {} achievements.", count));
            }, w);
            break;
        }

        case MenuCategory::StatsManager: {
            auto* gsm = GameStatsManager::sharedState();
            auto applyStatKey = [this, gsm](char const* key, std::string const& txt) {
                if (!gsm) return;
                int v = std::max(0, parseIntSafe(txt, 1));
                gsm->setStat(key, v);
                showInfoAlert("Stats Manager", fmt::format("Stat {} set to {}.", key, v));
            };

            addRightInputApplyRow("EVERYTHING", "1", "1", CommonFilter::Uint,
                [this, gsm](std::string const& txt) {
                    if (!gsm) return;
                    int v = std::max(0, parseIntSafe(txt, 1));
                    for (int k = 1; k <= 22; ++k) {
                        gsm->setStat(fmt::format("{}", k).c_str(), v);
                    }
                    showInfoAlert("Stats Manager", fmt::format("Set all core stats to {}.", v));
                }, w);

            struct StatRowDef {
                const char* title;
                const char* key;
            };
            const std::vector<StatRowDef> statRows = {
                { "JUMPS", "1" },
                { "ATTEMPTS", "2" },
                { "STARS", "6" },
                { "DIAMONDS", "13" },
                { "TOTAL ORBS", "14" },
                { "COMPLETED LEVELS", "3" },
                { "COMPLETED ONLINE LEVELS", "4" },
                { "COMPLETED DEMON LEVELS", "5" },
                { "COMPLETED DAILY LEVELS", "15" },
                { "SECRET COINS", "8" },
                { "USER COINS", "12" },
                { "MAP PACKS", "7" },
                { "LIKES", "10" },
                { "RATED LEVELS", "11" },
                { "PLAYERS DESTROYED", "9" },
                { "FIRE SHARDS", "18" },
                { "ICE SHARDS", "19" },
                { "POISON SHARDS", "17" },
                { "SHADOW SHARDS", "16" },
                { "LAVA SHARDS", "20" }
            };

            for (auto const& sr : statRows) {
                std::string cur = gsm ? fmt::format("{}", gsm->getStat(sr.key)) : "1";
                addRightInputApplyRow(sr.title, cur, "1", CommonFilter::Uint,
                    [applyStatKey, key = sr.key](std::string const& txt) {
                        applyStatKey(key, txt);
                    }, w);
            }
            break;
        }
    }

    m_rightScroll->m_contentLayer->updateLayout();
    m_rightScroll->scrollToTop();
}
