#pragma once

#include <Geode/Geode.hpp>

class FloatingButton : public cocos2d::CCLayer {
protected:
    cocos2d::CCNode* m_badge = nullptr;
    cocos2d::CCDrawNode* m_borderNode = nullptr;
    cocos2d::CCPoint m_touchStart = { 0.f, 0.f };
    cocos2d::CCPoint m_badgeStart = { 0.f, 0.f };
    bool m_dragging = false;
    bool m_touchActive = false;

    bool init() override;
    void update(float dt) override;
    void registerWithTouchDispatcher() override;
    bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;

    cocos2d::CCPoint clampToScreen(cocos2d::CCPoint pos) const;
    void applySavedPosition();
    void updateVisualVisibility();

public:
    static FloatingButton* create();
    static void ensureCreated();
    static void refreshVisibility();
    static void bumpTouchPriority();
};
