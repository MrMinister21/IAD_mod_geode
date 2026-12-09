#include "ModState.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fmt/format.h>
#include <vector>

using namespace geode::prelude;

namespace {
    auto g_lastClickTime = std::chrono::steady_clock::now();
    double g_lastClickDelayMs = 0.0;
    bool g_hasClickedYet = false;

    ccColor3B hsvToRgb(float hDeg, float s = 0.88f, float v = 1.0f) {
        float h = std::fmod(std::max(0.f, hDeg), 360.f) / 60.f;
        int i = static_cast<int>(std::floor(h)) % 6;
        float f = h - std::floor(h);
        float p = v * (1.f - s);
        float q = v * (1.f - s * f);
        float t = v * (1.f - s * (1.f - f));
        float r = 0.f, g = 0.f, b = 0.f;
        switch (i) {
            case 0: r = v; g = t; b = p; break;
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            case 5: r = v; g = p; b = q; break;
        }
        return {
            static_cast<GLubyte>(std::clamp(r * 255.f, 0.f, 255.f)),
            static_cast<GLubyte>(std::clamp(g * 255.f, 0.f, 255.f)),
            static_cast<GLubyte>(std::clamp(b * 255.f, 0.f, 255.f))
        };
    }

    ccColor4F statusToColor4F(CheatStatus status) {
        switch (status) {
            case CheatStatus::Safe:   return { 0.31f, 0.90f, 0.47f, 0.95f };
            case CheatStatus::Visual: return { 0.96f, 0.78f, 0.27f, 0.95f };
            case CheatStatus::Cheats: return { 0.96f, 0.31f, 0.34f, 0.95f };
        }
        return { 0.31f, 0.90f, 0.47f, 0.95f };
    }

    const char* statusToText(CheatStatus status) {
        switch (status) {
            case CheatStatus::Safe:   return "Safe";
            case CheatStatus::Visual: return "Visual";
            case CheatStatus::Cheats: return "Cheat";
        }
        return "Safe";
    }

    const char* getPlayerModeName(PlayerObject* p) {
        if (!p) return "Cube";
        if (p->m_isShip) return "Ship";
        if (p->m_isBall) return "Ball";
        if (p->m_isBird) return "UFO";
        if (p->m_isDart) return "Wave";
        if (p->m_isRobot) return "Robot";
        if (p->m_isSpider) return "Spider";
        if (p->m_isSwing) return "Swing";
        return "Cube";
    }

    CCPoint computeHudPoint(HudElementSettings const& cfg, CCSize const& winSize, int slotOffsetIndex, bool allowDefault, CCPoint defaultPt, CCPoint& outAnchor) {
        if (allowDefault && cfg.pos == 4) {
            outAnchor = { 1.f, 1.f };
            return defaultPt;
        }

        float offsetX = (static_cast<float>(cfg.posX) - 50.f) * 2.0f;
        float offsetY = (static_cast<float>(cfg.posY) - 50.f) * 1.4f;
        float lineStep = static_cast<float>(slotOffsetIndex) * 13.f;

        switch (std::clamp(cfg.pos, 0, 3)) {
            case 0: // Left Top
                outAnchor = { 0.f, 1.f };
                return { 8.f + offsetX, winSize.height - 8.f - lineStep + offsetY };
            case 1: // Right Top
                outAnchor = { 1.f, 1.f };
                return { winSize.width - 8.f + offsetX, winSize.height - 8.f - lineStep + offsetY };
            case 2: // Left Bottom
                outAnchor = { 0.f, 0.f };
                return { 8.f + offsetX, 8.f + lineStep + offsetY };
            case 3: // Right Bottom
                outAnchor = { 1.f, 0.f };
                return { winSize.width - 8.f + offsetX, 8.f + lineStep + offsetY };
        }
        outAnchor = { 0.f, 1.f };
        return { 8.f, winSize.height - 8.f };
    }
}

class $modify(IadPlayerObject, PlayerObject) {
    void activateStreak() {
        auto const& s = ModState::get();
        if (s.noTrail) {
            if (m_regularTrail) m_regularTrail->setVisible(false);
            if (m_waveTrail) {
                m_waveTrail->setVisible(false);
                m_waveTrail->clear();
            }
            return;
        }

        PlayerObject::activateStreak();

        if (m_waveTrail) {
            m_waveTrail->m_isSolid = s.solidWaveTrail;
            if (s.noWaveTrail) {
                m_waveTrail->setVisible(false);
                m_waveTrail->clear();
            }
        }
    }

    void placeStreakPoint() {
        auto const& s = ModState::get();
        if (s.noTrail || s.noWaveTrail) {
            return;
        }
        PlayerObject::placeStreakPoint();
    }

    bool pushButton(PlayerButton button) {
        auto& s = ModState::get();
        auto now = std::chrono::steady_clock::now();
        if (g_hasClickedYet) {
            g_lastClickDelayMs = std::chrono::duration<double, std::milli>(now - g_lastClickTime).count();
        }
        g_lastClickTime = now;
        g_hasClickedYet = true;

        if (s.jumpHack) {
            m_isOnGround = true;
        }
        return PlayerObject::pushButton(button);
    }

    void update(float dt) {
        PlayerObject::update(dt);
        auto const& s = ModState::get();

        if (s.noRotation) {
            this->setRotation(0.f);
        }

        if (s.invisibleDualFix) {
            this->setVisible(true);
            if (m_iconSprite) m_iconSprite->setVisible(true);
        }

        if (s.noGlow) {
            m_hasNoGlow = true;
            if (m_iconGlow) m_iconGlow->setVisible(false);
            if (m_vehicleGlow) m_vehicleGlow->setVisible(false);
        }

        if (m_regularTrail) {
            m_regularTrail->setVisible(!s.noTrail);
        }

        if (m_waveTrail) {
            bool hideWave = s.noTrail || s.noWaveTrail;
            m_waveTrail->setVisible(!hideWave);
            if (hideWave) {
                m_waveTrail->clear();
            } else {
                m_waveTrail->m_isSolid = s.solidWaveTrail;
                if (s.noWavePulse) {
                    m_waveTrail->m_pulseSize = 1.0f;
                }
                if (s.rgbWave) {
                    m_waveTrail->setColor(hsvToRgb(s.rgbHue + 60.f));
                }
            }
        }

        if (s.rgbIcons) {
            this->setColor(hsvToRgb(s.rgbHue));
            this->setSecondColor(hsvToRgb(s.rgbHue + 180.f));
        }

        if (s.betterShipPhysics && m_isShip) {
            m_gravityMod = 1.12f;
        }
    }

    void playerDestroyed(bool noEffects) {
        if (ModState::get().noDeathEffect) {
            m_isDead = true;
            return;
        }
        PlayerObject::playerDestroyed(noEffects);
    }
};

class $modify(IadHardStreak, HardStreak) {
    void updateStroke(float dt) {
        auto const& s = ModState::get();
        if (s.noTrail || s.noWaveTrail) {
            this->clear();
            this->setVisible(false);
            return;
        }

        this->setVisible(true);
        m_isSolid = s.solidWaveTrail;
        if (s.noWavePulse) {
            m_pulseSize = 1.0f;
        }
        if (s.rgbWave) {
            this->setColor(hsvToRgb(s.rgbHue + 60.f));
        }
        HardStreak::updateStroke(dt);
    }
};

class $modify(IadParticleSystem, CCParticleSystem) {
    void update(float dt) {
        CCParticleSystem::update(dt);
        if (ModState::get().noParticles && PlayLayer::get() != nullptr) {
            this->setVisible(false);
        }
    }
};

class $modify(IadPlayLayer, PlayLayer) {
    struct Fields {
        CCNode* m_cheatHud = nullptr;
        CCDrawNode* m_cheatDot = nullptr;

        CCLabelBMFont* m_noclipAccLbl = nullptr;
        CCLabelBMFont* m_runInfoLbl = nullptr;
        CCLabelBMFont* m_fpsLbl = nullptr;
        CCLabelBMFont* m_realFpsLbl = nullptr;
        CCLabelBMFont* m_tpsLbl = nullptr;
        CCLabelBMFont* m_clickDelayLbl = nullptr;
        CCLabelBMFont* m_timeLeftLbl = nullptr;

        CCDrawNode* m_coinFinderDraw = nullptr;
        CCDrawNode* m_flashlightNode = nullptr;

        float m_fpsAccum = 0.f;
        int m_fpsFrames = 0;
        float m_lastSmoothFps = 60.f;

        std::chrono::steady_clock::time_point m_lastRealFrame = std::chrono::steady_clock::now();
        double m_realFpsAccum = 0.0;
        int m_realFrames = 0;
        double m_lastRealFps = 60.0;

        int m_tpsTicks = 0;
        int m_totalTicks = 0;
        double m_tpsAccum = 0.0;
        double m_lastTps = 240.0;

        int m_noclipTicks = 0;
        int m_noclipHits = 0;
        bool m_hitThisFrame = false;
        float m_runStartPercent = 0.f;
        bool m_forcedHitboxes = false;
    };

    void applyLayoutMode() {
        auto const& s = ModState::get();
        if (s.useDefaultBackground && m_background) {
            m_background->setColor({ 40, 125, 255 });
        }
        if (s.useDefaultGround) {
            if (m_groundLayer) {
                if (m_groundLayer->m_ground1Sprite) m_groundLayer->m_ground1Sprite->setColor({ 0, 102, 255 });
                if (m_groundLayer->m_ground2Sprite) m_groundLayer->m_ground2Sprite->setColor({ 0, 102, 255 });
            }
            if (m_groundLayer2) {
                if (m_groundLayer2->m_ground1Sprite) m_groundLayer2->m_ground1Sprite->setColor({ 0, 102, 255 });
                if (m_groundLayer2->m_ground2Sprite) m_groundLayer2->m_ground2Sprite->setColor({ 0, 102, 255 });
            }
        }
        if (s.showLayout && m_objects) {
            for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                if (!obj) continue;
                auto t = obj->m_objectType;
                if (t == GameObjectType::Decoration) {
                    obj->setVisible(false);
                }
            }
        }
        if (s.noGlow) {
            if (m_glowLayerB1) m_glowLayerB1->setVisible(false);
            if (m_glowLayerB2) m_glowLayerB2->setVisible(false);
            if (m_glowLayerB3) m_glowLayerB3->setVisible(false);
            if (m_glowLayerB4) m_glowLayerB4->setVisible(false);
            if (m_glowLayerB5) m_glowLayerB5->setVisible(false);
            if (m_glowLayerT1) m_glowLayerT1->setVisible(false);
            if (m_glowLayerT2) m_glowLayerT2->setVisible(false);
            if (m_glowLayerT3) m_glowLayerT3->setVisible(false);
            if (m_glowLayerT4) m_glowLayerT4->setVisible(false);
        }
    }

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        ModState::get().diedThisAttempt = false;
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        auto winSize = CCDirector::get()->getWinSize();
        auto* fields = m_fields.self();

        fields->m_cheatHud = CCNode::create();
        this->addChild(fields->m_cheatHud, 125);
        fields->m_cheatDot = CCDrawNode::create();
        fields->m_cheatHud->addChild(fields->m_cheatDot, 1);

        auto makeHudLbl = [this]() {
            auto* lbl = CCLabelBMFont::create("", "chatFont.fnt");
            lbl->setVisible(false);
            this->addChild(lbl, 125);
            return lbl;
        };

        fields->m_noclipAccLbl = makeHudLbl();
        fields->m_runInfoLbl = makeHudLbl();
        fields->m_fpsLbl = makeHudLbl();
        fields->m_realFpsLbl = makeHudLbl();
        fields->m_tpsLbl = makeHudLbl();
        fields->m_clickDelayLbl = makeHudLbl();
        fields->m_timeLeftLbl = makeHudLbl();

        fields->m_coinFinderDraw = CCDrawNode::create();
        this->addChild(fields->m_coinFinderDraw, 115);

        fields->m_flashlightNode = CCDrawNode::create();
        fields->m_flashlightNode->setVisible(false);
        this->addChild(fields->m_flashlightNode, 110);

        fields->m_lastRealFrame = std::chrono::steady_clock::now();
        fields->m_runStartPercent = this->getCurrentPercent();

        applyLayoutMode();
        updateAllHuds(0.f);
        ModState::get().syncActivePlayLayer();
        return true;
    }

    void updateHudLabelStyle(CCLabelBMFont* lbl, HudElementSettings const& cfg, std::string const& text, CCSize const& winSize, int slotIdx, bool allowDefault, CCPoint defaultPt) {
        if (!lbl) return;
        lbl->setVisible(cfg.enabled);
        if (!cfg.enabled) return;

        // Swap font bitmap safely if needed
        const char* fontFile = ModState::getFontByIndex(cfg.fontIdx);
        if (lbl->m_sFntFile != fontFile) {
            lbl->setFntFile(fontFile);
        }

        lbl->setString(text.c_str());
        lbl->setColor(ModState::getColorByIndex(cfg.colorIdx));
        lbl->setOpacity(static_cast<GLubyte>(std::clamp(cfg.transparency * 255 / 100, 15, 255)));
        lbl->limitLabelWidth(180.f, (cfg.fontIdx == 1 || cfg.fontIdx == 2) ? 0.34f : 0.54f, 0.20f);

        CCPoint anchor;
        CCPoint pt = computeHudPoint(cfg, winSize, slotIdx, allowDefault, defaultPt, anchor);
        lbl->setAnchorPoint(anchor);
        lbl->setPosition(pt);
    }

    void updateAllHuds(float dt) {
        auto& s = ModState::get();
        auto* fields = m_fields.self();
        auto winSize = CCDirector::get()->getWinSize();

        // Real clock measurement
        auto now = std::chrono::steady_clock::now();
        double realDt = std::chrono::duration<double>(now - fields->m_lastRealFrame).count();
        fields->m_lastRealFrame = now;
        fields->m_realFpsAccum += realDt;
        fields->m_realFrames++;
        if (fields->m_realFpsAccum >= 0.25) {
            fields->m_lastRealFps = static_cast<double>(fields->m_realFrames) / std::max(fields->m_realFpsAccum, 0.001);
            fields->m_realFpsAccum = 0.0;
            fields->m_realFrames = 0;
        }

        // Smoothed FPS
        fields->m_fpsAccum += dt;
        fields->m_fpsFrames++;
        if (fields->m_fpsAccum >= 0.25f) {
            fields->m_lastSmoothFps = static_cast<float>(fields->m_fpsFrames) / std::max(fields->m_fpsAccum, 0.001f);
            fields->m_fpsAccum = 0.f;
            fields->m_fpsFrames = 0;
        }

        // TPS estimate
        fields->m_tpsTicks++;
        fields->m_totalTicks++;
        fields->m_tpsAccum += realDt;
        if (fields->m_tpsAccum >= 0.25) {
            fields->m_lastTps = static_cast<double>(fields->m_tpsTicks) / std::max(fields->m_tpsAccum, 0.001);
            fields->m_tpsTicks = 0;
            fields->m_tpsAccum = 0.0;
        }

        // Cheat Indicator
        if (fields->m_cheatHud && fields->m_cheatDot) {
            fields->m_cheatHud->setVisible(s.cheatIndicatorHud.enabled);
            if (s.cheatIndicatorHud.enabled) {
                CCPoint anchor;
                CCPoint pt = computeHudPoint(s.cheatIndicatorHud, winSize, 0, false, { 12.f, winSize.height - 12.f }, anchor);
                pt.x += (anchor.x < 0.5f ? 5.f : -5.f);
                pt.y += (anchor.y > 0.5f ? -5.f : 5.f);
                fields->m_cheatHud->setPosition(pt);
                fields->m_cheatDot->clear();
                fields->m_cheatDot->drawDot({ 0.f, 0.f }, 4.5f, statusToColor4F(s.getCheatStatus()));
            }
        }

        int slot = s.cheatIndicatorHud.enabled ? 1 : 0;

        // No Clip Accuracy
        if (s.noClipAccuracyHud.enabled) {
            double acc = 100.0;
            if (fields->m_noclipTicks > 0) {
                acc = 100.0 * (1.0 - static_cast<double>(fields->m_noclipHits) / static_cast<double>(fields->m_noclipTicks));
            }
            std::string txt = s.accuracyPercentOnly
                ? fmt::format("{:.2f}%", acc)
                : fmt::format("Accuracy: {:.2f}%", acc);
            updateHudLabelStyle(fields->m_noclipAccLbl, s.noClipAccuracyHud, txt, winSize, slot++, false, { 8.f, winSize.height - 8.f });
        } else if (fields->m_noclipAccLbl) {
            fields->m_noclipAccLbl->setVisible(false);
        }

        // Run Info
        if (s.runInfoHud.enabled) {
            std::string runStr;
            if (s.runShowIcon) runStr += getPlayerModeName(m_player1);
            if (s.runShowStatus) {
                if (!runStr.empty()) runStr += " | ";
                runStr += statusToText(s.getCheatStatus());
            }
            if (s.runShowInfo) {
                if (!runStr.empty()) runStr += " | ";
                runStr += fmt::format("{:.0f}%-{:.0f}%", fields->m_runStartPercent, this->getCurrentPercent());
            }
            if (s.runShowStartPos && fields->m_runStartPercent > 1.f) {
                if (!runStr.empty()) runStr += " ";
                runStr += "[SP]";
            }
            if (runStr.empty()) runStr = "Run";
            updateHudLabelStyle(fields->m_runInfoLbl, s.runInfoHud, runStr, winSize, slot++, false, { 8.f, winSize.height - 8.f });
        } else if (fields->m_runInfoLbl) {
            fields->m_runInfoLbl->setVisible(false);
        }

        // FPS Counter
        updateHudLabelStyle(
            fields->m_fpsLbl,
            s.fpsHud,
            fmt::format("{:.0f} FPS", fields->m_lastSmoothFps),
            winSize,
            slot,
            true,
            { winSize.width - 10.f, winSize.height - 8.f }
        );
        if (s.fpsHud.enabled && s.fpsHud.pos != 4) slot++;

        // Real FPS Counter
        updateHudLabelStyle(
            fields->m_realFpsLbl,
            s.realFpsHud,
            fmt::format("{:.0f} RFPS", fields->m_lastRealFps),
            winSize,
            slot,
            true,
            { winSize.width - 10.f, winSize.height - 22.f }
        );
        if (s.realFpsHud.enabled && s.realFpsHud.pos != 4) slot++;

        // TPS Counter
        if (s.tpsHud.enabled) {
            std::string txt;
            if (s.tpsHideText) {
                txt = fmt::format("{:.0f}", fields->m_lastTps);
            } else {
                txt = fmt::format("{:.0f} TPS", fields->m_lastTps);
            }
            if (!s.tpsHideTotal) {
                txt += fmt::format(" ({})", fields->m_totalTicks);
            }
            updateHudLabelStyle(fields->m_tpsLbl, s.tpsHud, txt, winSize, slot++, false, { 8.f, winSize.height - 8.f });
        } else if (fields->m_tpsLbl) {
            fields->m_tpsLbl->setVisible(false);
        }

        // Click Delay
        if (s.clickDelayHud.enabled) {
            std::string txt = s.clickDelayHideText
                ? fmt::format("{:.1f}", g_lastClickDelayMs)
                : fmt::format("Click: {:.1f} ms", g_lastClickDelayMs);
            updateHudLabelStyle(fields->m_clickDelayLbl, s.clickDelayHud, txt, winSize, slot++, false, { 8.f, winSize.height - 8.f });
        } else if (fields->m_clickDelayLbl) {
            fields->m_clickDelayLbl->setVisible(false);
        }

        // Time Left
        if (s.timeLeftHud.enabled) {
            float pct = std::clamp(this->getCurrentPercent() / 100.f, 0.f, 1.f);
            float estTotal = (m_levelLength > 10.f) ? (m_levelLength / 311.58f) : 60.f;
            float rem = std::max(0.f, (1.f - pct) * estTotal);
            int mins = static_cast<int>(rem) / 60;
            int secs = static_cast<int>(rem) % 60;
            updateHudLabelStyle(
                fields->m_timeLeftLbl,
                s.timeLeftHud,
                fmt::format("{}:{:02d} left", mins, secs),
                winSize,
                slot++,
                false,
                { 8.f, winSize.height - 8.f }
            );
        } else if (fields->m_timeLeftLbl) {
            fields->m_timeLeftLbl->setVisible(false);
        }
    }

    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        auto const& s = ModState::get();

        if (m_uiLayer && m_uiLayer->m_pauseBtn) {
            m_uiLayer->m_pauseBtn->setVisible(!s.hidePauseButton);
        }

        if (m_progressBar) {
            m_progressBar->setVisible(!s.onlyPercentage);
        }

        if (s.rgbProgressBar && m_progressFill) {
            m_progressFill->setColor(hsvToRgb(s.rgbHue));
        }

        if (m_percentageLabel) {
            float pct = std::clamp(this->getCurrentPercent(), 0.f, 100.f);
            if (s.reversePercentage) {
                pct = std::max(0.f, 100.f - pct);
            }

            std::string str = s.accuratePercentage
                ? fmt::format("{:.2f}%", pct)
                : fmt::format("{:.0f}%", std::floor(pct));

            if (s.bestRecordWithPercentage && m_level) {
                str += fmt::format(" / {}%", m_level->m_normalPercent.value());
            }

            m_percentageLabel->setString(str.c_str());
            if (s.percentageColorIdx != 0) {
                m_percentageLabel->setColor(ModState::getColorByIndex(s.percentageColorIdx));
            }
            if (s.customTextPosition) {
                auto winSize = CCDirector::get()->getWinSize();
                m_percentageLabel->setPosition({
                    winSize.width * (static_cast<float>(s.customTextPosX) / 100.f),
                    winSize.height * (static_cast<float>(s.customTextPosY) / 100.f)
                });
            }
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto& s = ModState::get();
        if (object != m_anticheatSpike) {
            m_fields->m_hitThisFrame = true;
        }
        if (s.noclip && object != m_anticheatSpike) {
            return;
        }

        s.diedThisAttempt = true;
        PlayLayer::destroyPlayer(player, object);

        if (s.hitboxesOnDeath && m_debugDrawNode) {
            m_fields->m_forcedHitboxes = true;
            m_isDebugDrawEnabled = true;
            m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
        }

        if (s.instantRespawn && !m_isPracticeMode && object != m_anticheatSpike) {
            this->resetLevel();
        }
    }

    void levelComplete() {
        if (ModState::get().safeMode) {
            return;
        }
        PlayLayer::levelComplete();
    }

    void resetLevel() {
        auto& s = ModState::get();
        s.diedThisAttempt = false;
        PlayLayer::resetLevel();

        auto* fields = m_fields.self();
        fields->m_noclipTicks = 0;
        fields->m_noclipHits = 0;
        fields->m_hitThisFrame = false;
        fields->m_runStartPercent = this->getCurrentPercent();

        if (!s.showHitboxes && fields->m_forcedHitboxes) {
            fields->m_forcedHitboxes = false;
            m_isDebugDrawEnabled = false;
            if (m_debugDrawNode) {
                m_debugDrawNode->clear();
                m_debugDrawNode->setVisible(false);
            }
        }

        applyLayoutMode();
        s.syncActivePlayLayer();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto& s = ModState::get();
        auto* fields = m_fields.self();

        s.rgbHue = std::fmod(s.rgbHue + dt * s.rgbSpeed * 120.f, 360.f);

        // Noclip accuracy tracking
        if (!m_isPaused && !m_hasCompletedLevel) {
            fields->m_noclipTicks++;
            if (fields->m_hitThisFrame) {
                fields->m_noclipHits++;
                fields->m_hitThisFrame = false;
            }
        }

        // Hitboxes
        bool wantHitboxes = s.showHitboxes || (s.hitboxesOnDeath && s.diedThisAttempt);
        if (m_debugDrawNode) {
            if (wantHitboxes) {
                fields->m_forcedHitboxes = true;
                m_isDebugDrawEnabled = true;
                m_debugDrawNode->setVisible(true);
                this->updateDebugDraw();
            } else if (fields->m_forcedHitboxes) {
                fields->m_forcedHitboxes = false;
                m_isDebugDrawEnabled = false;
                m_debugDrawNode->clear();
                m_debugDrawNode->setVisible(false);
            }
        }

        // Coin Finder tracers
        if (fields->m_coinFinderDraw) {
            fields->m_coinFinderDraw->clear();
            if (s.coinFinder && m_player1 && m_objects) {
                CCPoint pWorld = m_player1->getParent()
                    ? m_player1->getParent()->convertToWorldSpace(m_player1->getPosition())
                    : m_player1->getPosition();

                float bestDist = 1e9f;
                CCPoint bestCoinWorld = pWorld;
                bool foundAny = false;

                for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                    if (!obj) continue;
                    if (obj->m_objectType == GameObjectType::SecretCoin || obj->m_objectType == GameObjectType::UserCoin) {
                        CCPoint cWorld = obj->getParent()
                            ? obj->getParent()->convertToWorldSpace(obj->getPosition())
                            : obj->getPosition();
                        if (cWorld.x + 20.f < pWorld.x) continue;

                        if (s.showOnlyNextCoin) {
                            float dx = cWorld.x - pWorld.x;
                            float dy = cWorld.y - pWorld.y;
                            float d = dx * dx + dy * dy;
                            if (d < bestDist) {
                                bestDist = d;
                                bestCoinWorld = cWorld;
                                foundAny = true;
                            }
                        } else {
                            fields->m_coinFinderDraw->drawSegment(pWorld, cWorld, 1.2f, { 1.0f, 0.85f, 0.15f, 0.85f });
                        }
                    }
                }
                if (s.showOnlyNextCoin && foundAny) {
                    fields->m_coinFinderDraw->drawSegment(pWorld, bestCoinWorld, 1.5f, { 1.0f, 0.85f, 0.15f, 0.95f });
                }
            }
        }

        // Flashlight Mod subtle dark frame
        if (fields->m_flashlightNode) {
            fields->m_flashlightNode->setVisible(s.flashlightMod);
            if (s.flashlightMod && m_player1) {
                fields->m_flashlightNode->clear();
                auto winSize = CCDirector::get()->getWinSize();
                CCPoint pWorld = m_player1->getParent()
                    ? m_player1->getParent()->convertToWorldSpace(m_player1->getPosition())
                    : winSize / 2.f;
                float r = 74.f;
                // Draw dark rectangles around player spotlight
                auto drawRect = [&](float x1, float y1, float x2, float y2) {
                    if (x2 <= x1 || y2 <= y1) return;
                    CCPoint pts[4] = { {x1, y1}, {x2, y1}, {x2, y2}, {x1, y2} };
                    fields->m_flashlightNode->drawPolygon(pts, 4, { 0.f, 0.f, 0.f, 0.92f }, 0.f, { 0.f, 0.f, 0.f, 0.f });
                };
                drawRect(0.f, 0.f, std::max(0.f, pWorld.x - r), winSize.height);
                drawRect(std::min(winSize.width, pWorld.x + r), 0.f, winSize.width, winSize.height);
                drawRect(std::max(0.f, pWorld.x - r), 0.f, std::min(winSize.width, pWorld.x + r), std::max(0.f, pWorld.y - r));
                drawRect(std::max(0.f, pWorld.x - r), std::min(winSize.height, pWorld.y + r), std::min(winSize.width, pWorld.x + r), winSize.height);
            }
        }

        updateAllHuds(dt);
    }
};
