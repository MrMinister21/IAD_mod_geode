#include "ModState.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/GameLevelManager.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace geode::prelude;

class $modify(IadGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (ModState::get().unlockAll) {
            return true;
        }
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (ModState::get().unlockAll) {
            return true;
        }
        return GameManager::isColorUnlocked(id, type);
    }

    int countForType(IconType type) {
        auto const& s = ModState::get();
        if (s.moreIconsEnabled) {
            switch (type) {
                case IconType::Cube: return s.moreCubeCount;
                case IconType::Ship: return s.moreShipCount;
                case IconType::Ball: return s.moreBallCount;
                case IconType::Ufo: return s.moreUfoCount;
                case IconType::Wave: return s.moreWaveCount;
                case IconType::Robot: return s.moreRobotCount;
                case IconType::Spider: return s.moreSpiderCount;
                case IconType::Special: return s.moreTrailsCount;
                default: break;
            }
        }
        return GameManager::countForType(type);
    }

    bool getUGV(char const* key) {
        auto const& s = ModState::get();
        if (key) {
            if (s.locksBypass) return true;
            if (s.vaultBypass && (std::strcmp(key, "4") == 0 || std::strcmp(key, "5") == 0)) return true;
            if (s.guardBypass && (std::strcmp(key, "4") == 0 || std::strcmp(key, "8") == 0 || std::strcmp(key, "9") == 0)) return true;
            if (s.treasureRoomBypass && std::strcmp(key, "6") == 0) return true;
            if (s.shopBypass && std::strcmp(key, "7") == 0) return true;
            if (s.communityShopBypass && std::strcmp(key, "11") == 0) return true;
        }
        return GameManager::getUGV(key);
    }
};

class $modify(IadGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        auto const& s = ModState::get();
        if (s.unlockAll) return true;
        if (s.practiceMusic && type == UnlockType::GJItem && id == 17) return true;
        if (s.locksBypass && type == UnlockType::GJItem) return true;
        return GameStatsManager::isItemUnlocked(type, id);
    }
};

class $modify(IadGameLevelManager, GameLevelManager) {
    GJGameLevel* getMainLevel(int levelID, bool dontGetLevelString) {
        auto* level = GameLevelManager::getMainLevel(levelID, dontGetLevelString);
        if (level && ModState::get().mainLevelsBypass) {
            level->m_requiredCoins = 0;
            level->m_isUnlocked = true;
        }
        return level;
    }
};

class $modify(IadLevelInfoLayer, LevelInfoLayer) {
    void tryCloneLevel(CCObject* sender) {
        if (ModState::get().copyHack) {
            this->confirmClone(sender);
            return;
        }
        LevelInfoLayer::tryCloneLevel(sender);
    }
};

class $modify(IadEditLevelLayer, EditLevelLayer) {
    void onShare(CCObject* sender) {
        if (ModState::get().verifyHack && m_level) {
            m_level->m_isVerified = 1;
            m_level->m_isVerifiedRaw = true;
        }
        EditLevelLayer::onShare(sender);
    }
};

class $modify(IadEditorUI, EditorUI) {
    void updateZoom(float zoom) {
        if (ModState::get().zoomBypass) {
            float safeZoom = std::clamp(zoom, 0.05f, 8.0f);
            EditorUI::updateZoom(safeZoom);
            return;
        }
        EditorUI::updateZoom(zoom);
    }

    void onCreateObject(int objectID) {
        if (ModState::get().objectLimitBypass && m_editorLayer && m_editorLayer->m_level) {
            m_editorLayer->m_level->m_unlimitedObjectsEnabled = true;
        }
        EditorUI::onCreateObject(objectID);
    }
};

class $modify(IadGJBaseGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        auto const& s = ModState::get();

        if (s.freezeGame) {
            return;
        }

        float scale = 1.0f;
        if (s.speedhackEnabled) {
            if (!s.speedhackOnlyPlaying || PlayLayer::get() != nullptr) {
                scale = std::clamp(s.speedhackValue, 0.1f, 5.0f);
            }
        }

        if (auto* fmod = FMODAudioEngine::sharedEngine()) {
            if (fmod->m_backgroundMusicChannel) {
                float targetPitch = (s.speedhackEnabled && s.speedhackMusic) ? scale : 1.0f;
                fmod->m_backgroundMusicChannel->setPitch(targetPitch);
            }
        }

        if (std::abs(scale - 1.0f) > 0.001f) {
            GJBaseGameLayer::update(dt * scale);
            return;
        }
        GJBaseGameLayer::update(dt);
    }
};
