#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include "ModState.hpp"
#include "FloatingButton.hpp"
#include "ModMenuPopup.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    ModState::get().load();
}

class $modify(IadMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        FloatingButton::ensureCreated();
        FloatingButton::refreshVisibility();
        return true;
    }
};

class $modify(IadPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        FloatingButton::ensureCreated();
        FloatingButton::bumpTouchPriority();
    }
};

class $modify(IadKeyboardDispatcher, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool isKeyDown, bool isKeyRepeat, double timestamp) {
        if (key == enumKeyCodes::KEY_Tab && isKeyDown && !isKeyRepeat) {
            ModState::get().killedForSession = false;
            ModMenuPopup::toggle();
            return true;
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, isKeyDown, isKeyRepeat, timestamp);
    }
};
