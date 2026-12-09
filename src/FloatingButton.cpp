#include "FloatingButton.hpp"
#include "ModMenuPopup.hpp"
#include "ModState.hpp"
#include <Geode/ui/OverlayManager.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    FloatingButton* s_floatingButton = nullptr;
    constexpr float kBadgeSize = 36.f;
    constexpr int kFloatingTouchPrio = -2000;
}

FloatingButton* FloatingButton::create() {
    auto* ret = new FloatingButton();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

void FloatingButton::ensureCreated() {
    if (s_floatingButton) return;
    if (auto* overlay = OverlayManager::get()) {
        auto* btn = FloatingButton::create();
        if (btn) {
            overlay->addChild(btn, 1000);
            s_floatingButton = btn;
        }
    }
}

void FloatingButton::refreshVisibility() {
    if (s_floatingButton) {
        s_floatingButton->updateVisualVisibility();
    }
}

void FloatingButton::bumpTouchPriority() {
    if (!s_floatingButton) return;
    if (auto* disp = CCTouchDispatcher::get()) {
        disp->removeDelegate(s_floatingButton);
        disp->addPrioTargetedDelegate(s_floatingButton, kFloatingTouchPrio, true);
    }
    s_floatingButton->updateVisualVisibility();
}

bool FloatingButton::init() {
    if (!CCLayer::init()) return false;

    this->setTouchEnabled(true);
    this->setTouchMode(kCCTouchesOneByOne);
    this->setTouchPriority(kFloatingTouchPrio);

    // Custom clean floating toggle badge (agreed exception: clean vector badge)
    m_badge = CCNode::create();
    m_badge->setContentSize({ kBadgeSize, kBadgeSize });
    m_badge->setAnchorPoint({ 0.5f, 0.5f });

    auto* bg = CCLayerColor::create({ 14, 22, 38, 228 }, kBadgeSize, kBadgeSize);
    bg->ignoreAnchorPointForPosition(false);
    bg->setAnchorPoint({ 0.5f, 0.5f });
    bg->setPosition({ kBadgeSize / 2.f, kBadgeSize / 2.f });
    m_badge->addChild(bg, 0);

    m_borderNode = CCDrawNode::create();
    CCPoint rectVerts[4] = {
        { 1.f, 1.f },
        { kBadgeSize - 1.f, 1.f },
        { kBadgeSize - 1.f, kBadgeSize - 1.f },
        { 1.f, kBadgeSize - 1.f }
    };
    m_borderNode->drawPolygon(rectVerts, 4, { 0.f, 0.f, 0.f, 0.f }, 1.5f, { 0.11f, 0.48f, 0.88f, 0.98f });
    m_badge->addChild(m_borderNode, 1);

    auto* titleLbl = CCLabelBMFont::create("MM", "bigFont.fnt");
    titleLbl->limitLabelWidth(kBadgeSize - 8.f, 0.44f, 0.20f);
    titleLbl->setPosition({ kBadgeSize / 2.f, kBadgeSize * 0.62f });
    titleLbl->setColor({ 110, 215, 255 });
    m_badge->addChild(titleLbl, 2);

    auto* verLbl = CCLabelBMFont::create("0.7.5", "chatFont.fnt");
    verLbl->limitLabelWidth(kBadgeSize - 6.f, 0.45f, 0.20f);
    verLbl->setPosition({ kBadgeSize / 2.f, kBadgeSize * 0.25f });
    verLbl->setColor({ 220, 230, 245 });
    m_badge->addChild(verLbl, 2);

    this->addChild(m_badge);
    applySavedPosition();
    updateVisualVisibility();
    this->scheduleUpdate();

    ModState::get().onFloatingButtonPositionReset = [this]() {
        applySavedPosition();
    };

    return true;
}

void FloatingButton::update(float) {
    updateVisualVisibility();
}

void FloatingButton::registerWithTouchDispatcher() {
    if (auto* disp = CCTouchDispatcher::get()) {
        disp->addPrioTargetedDelegate(this, kFloatingTouchPrio, true);
    }
}

CCPoint FloatingButton::clampToScreen(CCPoint pos) const {
    auto winSize = CCDirector::get()->getWinSize();
    float half = kBadgeSize / 2.f + 6.f;
    pos.x = std::clamp(pos.x, half, std::max(half, winSize.width - half));
    pos.y = std::clamp(pos.y, half, std::max(half, winSize.height - half));
    return pos;
}

void FloatingButton::applySavedPosition() {
    if (!m_badge) return;
    auto winSize = CCDirector::get()->getWinSize();
    auto& state = ModState::get();

    if (state.buttonPosX < 0.f || state.buttonPosY < 0.f) {
        m_badge->setPosition(clampToScreen({ 36.f, winSize.height - 52.f }));
    } else {
        m_badge->setPosition(clampToScreen({ state.buttonPosX, state.buttonPosY }));
    }
}

void FloatingButton::updateVisualVisibility() {
    if (!m_badge) return;
    auto const& s = ModState::get();

    if (s.killedForSession || ModMenuPopup::isOpen()) {
        m_badge->setVisible(false);
        return;
    }

    auto* pl = PlayLayer::get();
    bool inUnpausedGameplay = (pl != nullptr && !pl->m_isPaused);
    if (inUnpausedGameplay && !s.showFloatingInGameplay) {
        m_badge->setVisible(false);
        return;
    }

    m_badge->setVisible(true);
}

bool FloatingButton::ccTouchBegan(CCTouch* touch, CCEvent*) {
    updateVisualVisibility();
    if (!m_badge || !m_badge->isVisible() || ModMenuPopup::isOpen()) {
        return false;
    }

    auto local = m_badge->convertTouchToNodeSpace(touch);
    CCRect bounds = { -4.f, -4.f, kBadgeSize + 8.f, kBadgeSize + 8.f };
    if (!bounds.containsPoint(local)) {
        return false;
    }

    m_touchActive = true;
    m_dragging = false;
    m_touchStart = touch->getLocation();
    m_badgeStart = m_badge->getPosition();
    m_badge->setScale(0.92f);
    return true;
}

void FloatingButton::ccTouchMoved(CCTouch* touch, CCEvent*) {
    if (!m_touchActive || !m_badge) return;

    auto curr = touch->getLocation();
    float dx = curr.x - m_touchStart.x;
    float dy = curr.y - m_touchStart.y;

    if (!m_dragging && (dx * dx + dy * dy) >= 36.f) {
        m_dragging = true;
    }

    if (m_dragging) {
        m_badge->setPosition(clampToScreen({ m_badgeStart.x + dx, m_badgeStart.y + dy }));
    }
}

void FloatingButton::ccTouchEnded(CCTouch*, CCEvent*) {
    if (!m_touchActive || !m_badge) return;
    m_touchActive = false;
    m_badge->setScale(1.0f);

    if (m_dragging) {
        auto pos = m_badge->getPosition();
        auto& state = ModState::get();
        state.buttonPosX = pos.x;
        state.buttonPosY = pos.y;
        state.save();
    } else {
        ModMenuPopup::open();
    }
    m_dragging = false;
}

void FloatingButton::ccTouchCancelled(CCTouch*, CCEvent*) {
    if (m_badge) {
        m_badge->setScale(1.0f);
    }
    m_touchActive = false;
    m_dragging = false;
}
