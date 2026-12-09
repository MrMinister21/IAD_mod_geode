#include "ModState.hpp"
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

ModState& ModState::get() {
    static ModState instance;
    return instance;
}

ccColor3B ModState::getColorByIndex(int idx) {
    switch (std::clamp(idx, 0, 6)) {
        case 0: return { 255, 255, 255 }; // White
        case 1: return { 90, 240, 120 };  // Green
        case 2: return { 90, 220, 255 };  // Cyan
        case 3: return { 255, 225, 80 };  // Yellow
        case 4: return { 255, 155, 65 };  // Orange
        case 5: return { 255, 85, 95 };   // Red
        case 6: return { 205, 130, 255 }; // Purple
    }
    return { 255, 255, 255 };
}

const char* ModState::getColorName(int idx) {
    switch (std::clamp(idx, 0, 6)) {
        case 0: return "White";
        case 1: return "Green";
        case 2: return "Cyan";
        case 3: return "Yellow";
        case 4: return "Orange";
        case 5: return "Red";
        case 6: return "Purple";
    }
    return "White";
}

const char* ModState::getFontByIndex(int idx) {
    switch (std::clamp(idx, 0, 3)) {
        case 0: return "chatFont.fnt";
        case 1: return "bigFont.fnt";
        case 2: return "goldFont.fnt";
        case 3: return "gjFont01.fnt";
    }
    return "chatFont.fnt";
}

const char* ModState::getFontLabel(int idx) {
    switch (std::clamp(idx, 0, 3)) {
        case 0: return "Font 1";
        case 1: return "Font 2";
        case 2: return "Font 3";
        case 3: return "Font 4";
    }
    return "Font 1";
}

const char* ModState::getPosName(int pos, bool allowDefault) {
    if (allowDefault && pos == 4) return "Default";
    switch (std::clamp(pos, 0, 3)) {
        case 0: return "Left Top";
        case 1: return "Right Top";
        case 2: return "Left Bottom";
        case 3: return "Right Bottom";
    }
    return "Left Top";
}

namespace {
    void loadHud(Mod* mod, std::string const& key, HudElementSettings& h, int defaultPos) {
        h.enabled = mod->getSavedValue<bool>(key + ".enabled", false);
        h.pos = std::clamp<int>(mod->getSavedValue<int64_t>(key + ".pos", defaultPos), 0, 4);
        h.posX = std::clamp<int>(mod->getSavedValue<int64_t>(key + ".posX", 50), 0, 100);
        h.posY = std::clamp<int>(mod->getSavedValue<int64_t>(key + ".posY", 50), 0, 100);
        h.colorIdx = std::clamp<int>(mod->getSavedValue<int64_t>(key + ".color", 0), 0, 6);
        h.fontIdx = std::clamp<int>(mod->getSavedValue<int64_t>(key + ".font", 0), 0, 3);
        h.transparency = std::clamp<int>(mod->getSavedValue<int64_t>(key + ".alpha", 80), 0, 100);
    }

    void saveHud(Mod* mod, std::string const& key, HudElementSettings const& h) {
        mod->setSavedValue(key + ".enabled", h.enabled);
        mod->setSavedValue<int64_t>(key + ".pos", h.pos);
        mod->setSavedValue<int64_t>(key + ".posX", h.posX);
        mod->setSavedValue<int64_t>(key + ".posY", h.posY);
        mod->setSavedValue<int64_t>(key + ".color", h.colorIdx);
        mod->setSavedValue<int64_t>(key + ".font", h.fontIdx);
        mod->setSavedValue<int64_t>(key + ".alpha", h.transparency);
    }
}

void ModState::load() {
    auto* mod = Mod::get();

    // Rgb
    rgbIcons = mod->getSavedValue<bool>("rgb.icons", false);
    rgbSpeed = std::clamp<float>(static_cast<float>(mod->getSavedValue<double>("rgb.speed", 0.5)), 0.05f, 5.0f);
    rgbProgressBar = mod->getSavedValue<bool>("rgb.progressBar", false);
    rgbWave = mod->getSavedValue<bool>("rgb.wave", false);

    // WaveFix
    waveFix = mod->getSavedValue<bool>("waveFix", false);

    // Speed Hax
    speedhackEnabled = mod->getSavedValue<bool>("speed.enabled", false);
    speedhackOnlyPlaying = mod->getSavedValue<bool>("speed.onlyPlaying", false);
    speedhackMusic = mod->getSavedValue<bool>("speed.music", false);
    freezeGame = mod->getSavedValue<bool>("speed.freeze", false);
    speedhackValue = std::clamp<float>(static_cast<float>(mod->getSavedValue<double>("speed.value", 1.0)), 0.1f, 5.0f);
    customSpeedEnabled = mod->getSavedValue<bool>("speed.custom", false);

    // Player Mods
    noclip = mod->getSavedValue<bool>("player.noclip", false);
    noRotation = mod->getSavedValue<bool>("player.noRotation", false);
    safeMode = mod->getSavedValue<bool>("player.safeMode", false);
    betterShipPhysics = mod->getSavedValue<bool>("player.betterShip", false);
    jumpHack = mod->getSavedValue<bool>("player.jumpHack", false);
    instantRespawn = mod->getSavedValue<bool>("player.instantRespawn", false);
    practiceMusic = mod->getSavedValue<bool>("player.practiceMusic", false);
    hideAttempts = mod->getSavedValue<bool>("player.hideAttempts", false);
    freeFly = mod->getSavedValue<bool>("player.freeFly", false);
    noWavePulse = mod->getSavedValue<bool>("player.noWavePulse", false);
    solidWaveTrail = mod->getSavedValue<bool>("player.solidWaveTrail", false);
    flashlightMod = mod->getSavedValue<bool>("player.flashlight", false);
    respawnSpeed = std::clamp<float>(static_cast<float>(mod->getSavedValue<double>("player.respawnSpeed", 1.0)), 0.0f, 2.0f);
    invisibleDualFix = mod->getSavedValue<bool>("player.invisibleDualFix", false);
    replayLastCheckpoint = mod->getSavedValue<bool>("player.replayCheckpoint", false);
    noTrail = mod->getSavedValue<bool>("player.noTrail", false);
    noWaveTrail = mod->getSavedValue<bool>("player.noWaveTrail", false);
    noParticles = mod->getSavedValue<bool>("player.noParticles", false);
    noDeathEffect = mod->getSavedValue<bool>("player.noDeathEffect", false);
    noGlow = mod->getSavedValue<bool>("player.noGlow", false);

    // GamePlay UI
    hidePauseButton = mod->getSavedValue<bool>("gpui.hidePause", false);
    accuratePercentage = mod->getSavedValue<bool>("gpui.accuratePct", false);
    bestRecordWithPercentage = mod->getSavedValue<bool>("gpui.bestPct", false);
    onlyPercentage = mod->getSavedValue<bool>("gpui.onlyPct", false);
    reversePercentage = mod->getSavedValue<bool>("gpui.reversePct", false);
    percentageColorIdx = std::clamp<int>(mod->getSavedValue<int64_t>("gpui.pctColor", 0), 0, 6);
    customTextPosition = mod->getSavedValue<bool>("gpui.customTextPos", false);
    customTextPosX = std::clamp<int>(mod->getSavedValue<int64_t>("gpui.customTextPosX", 50), 0, 100);
    customTextPosY = std::clamp<int>(mod->getSavedValue<int64_t>("gpui.customTextPosY", 95), 0, 100);

    // Level Mods -> Mods
    copyHack = mod->getSavedValue<bool>("level.copyHack", false);
    verifyHack = mod->getSavedValue<bool>("level.verifyHack", false);
    objectLimitBypass = mod->getSavedValue<bool>("level.objectLimit", false);
    zoomBypass = mod->getSavedValue<bool>("level.zoomBypass", false);

    // Level Mods -> HitboxMod
    showHitboxes = mod->getSavedValue<bool>("hitbox.show", false);
    fillHitboxes = mod->getSavedValue<bool>("hitbox.fill", false);
    hidePlayerHitbox = mod->getSavedValue<bool>("hitbox.hidePlayer", false);
    hitboxesOnDeath = mod->getSavedValue<bool>("hitbox.onDeath", false);
    coinFinder = mod->getSavedValue<bool>("hitbox.coinFinder", false);
    showOnlyNextCoin = mod->getSavedValue<bool>("hitbox.onlyNextCoin", false);

    // Level Mods -> LayoutMode
    showLayout = mod->getSavedValue<bool>("layout.show", false);
    useDefaultBackground = mod->getSavedValue<bool>("layout.defaultBg", false);
    useDefaultGround = mod->getSavedValue<bool>("layout.defaultGround", false);

    // Add More Icons
    moreIconsEnabled = mod->getSavedValue<bool>("moreIcons.enabled", false);
    moreCubeCount = std::clamp<int>(mod->getSavedValue<int64_t>("moreIcons.cube", 142), 1, 999);
    moreShipCount = std::clamp<int>(mod->getSavedValue<int64_t>("moreIcons.ship", 51), 1, 999);
    moreBallCount = std::clamp<int>(mod->getSavedValue<int64_t>("moreIcons.ball", 43), 1, 999);
    moreUfoCount = std::clamp<int>(mod->getSavedValue<int64_t>("moreIcons.ufo", 35), 1, 999);
    moreWaveCount = std::clamp<int>(mod->getSavedValue<int64_t>("moreIcons.wave", 35), 1, 999);
    moreRobotCount = std::clamp<int>(mod->getSavedValue<int64_t>("moreIcons.robot", 26), 1, 999);
    moreSpiderCount = std::clamp<int>(mod->getSavedValue<int64_t>("moreIcons.spider", 17), 1, 999);
    moreTrailsCount = std::clamp<int>(mod->getSavedValue<int64_t>("moreIcons.trails", 7), 1, 999);

    // Gameplay Stats Mods (ALL off by default!)
    loadHud(mod, "hud.cheat", cheatIndicatorHud, 0);
    loadHud(mod, "hud.noclipAcc", noClipAccuracyHud, 0);
    disableAccuracyBar = mod->getSavedValue<bool>("hud.noclipAcc.noBar", false);
    accuracyPercentOnly = mod->getSavedValue<bool>("hud.noclipAcc.pctOnly", false);

    loadHud(mod, "hud.runInfo", runInfoHud, 0);
    runShowIcon = mod->getSavedValue<bool>("hud.runInfo.icon", true);
    runShowStatus = mod->getSavedValue<bool>("hud.runInfo.status", true);
    runShowInfo = mod->getSavedValue<bool>("hud.runInfo.info", true);
    runShowStartPos = mod->getSavedValue<bool>("hud.runInfo.startPos", true);

    loadHud(mod, "hud.fps", fpsHud, 4);
    loadHud(mod, "hud.realFps", realFpsHud, 4);

    loadHud(mod, "hud.tps", tpsHud, 0);
    tpsHideText = mod->getSavedValue<bool>("hud.tps.hideText", false);
    tpsHideTotal = mod->getSavedValue<bool>("hud.tps.hideTotal", false);

    loadHud(mod, "hud.clickDelay", clickDelayHud, 0);
    clickDelayHideText = mod->getSavedValue<bool>("hud.clickDelay.hideText", false);

    loadHud(mod, "hud.timeLeft", timeLeftHud, 0);

    // Settings
    leftSpace = std::clamp<int>(mod->getSavedValue<int64_t>("ui.leftSpace", 10), 0, 100);
    rightSpace = std::clamp<int>(mod->getSavedValue<int64_t>("ui.rightSpace", 10), 0, 100);
    centerTopSpace = std::clamp<int>(mod->getSavedValue<int64_t>("ui.centerTopSpace", 10), 0, 100);
    centerBottomSpace = std::clamp<int>(mod->getSavedValue<int64_t>("ui.centerBottomSpace", 10), 0, 100);
    showFloatingInGameplay = mod->getSavedValue<bool>("ui.showFloatingInGameplay", false);
    buttonPosX = static_cast<float>(mod->getSavedValue<double>("ui.buttonPosX", -1.0));
    buttonPosY = static_cast<float>(mod->getSavedValue<double>("ui.buttonPosY", -1.0));

    // General Mods
    unlockAll = mod->getSavedValue<bool>("gen.unlockAll", false);
    mainLevelsBypass = mod->getSavedValue<bool>("gen.mainLevels", false);
    guardBypass = mod->getSavedValue<bool>("gen.guardBypass", false);
    treasureRoomBypass = mod->getSavedValue<bool>("gen.treasureRoom", false);
    communityShopBypass = mod->getSavedValue<bool>("gen.communityShop", false);
    shopBypass = mod->getSavedValue<bool>("gen.shopBypass", false);
    vaultBypass = mod->getSavedValue<bool>("gen.vaultBypass", false);
    locksBypass = mod->getSavedValue<bool>("gen.locksBypass", false);
}

void ModState::save() {
    auto* mod = Mod::get();

    mod->setSavedValue("rgb.icons", rgbIcons);
    mod->setSavedValue<double>("rgb.speed", rgbSpeed);
    mod->setSavedValue("rgb.progressBar", rgbProgressBar);
    mod->setSavedValue("rgb.wave", rgbWave);

    mod->setSavedValue("waveFix", waveFix);

    mod->setSavedValue("speed.enabled", speedhackEnabled);
    mod->setSavedValue("speed.onlyPlaying", speedhackOnlyPlaying);
    mod->setSavedValue("speed.music", speedhackMusic);
    mod->setSavedValue("speed.freeze", freezeGame);
    mod->setSavedValue<double>("speed.value", speedhackValue);
    mod->setSavedValue("speed.custom", customSpeedEnabled);

    mod->setSavedValue("player.noclip", noclip);
    mod->setSavedValue("player.noRotation", noRotation);
    mod->setSavedValue("player.safeMode", safeMode);
    mod->setSavedValue("player.betterShip", betterShipPhysics);
    mod->setSavedValue("player.jumpHack", jumpHack);
    mod->setSavedValue("player.instantRespawn", instantRespawn);
    mod->setSavedValue("player.practiceMusic", practiceMusic);
    mod->setSavedValue("player.hideAttempts", hideAttempts);
    mod->setSavedValue("player.freeFly", freeFly);
    mod->setSavedValue("player.noWavePulse", noWavePulse);
    mod->setSavedValue("player.solidWaveTrail", solidWaveTrail);
    mod->setSavedValue("player.flashlight", flashlightMod);
    mod->setSavedValue<double>("player.respawnSpeed", respawnSpeed);
    mod->setSavedValue("player.invisibleDualFix", invisibleDualFix);
    mod->setSavedValue("player.replayCheckpoint", replayLastCheckpoint);
    mod->setSavedValue("player.noTrail", noTrail);
    mod->setSavedValue("player.noWaveTrail", noWaveTrail);
    mod->setSavedValue("player.noParticles", noParticles);
    mod->setSavedValue("player.noDeathEffect", noDeathEffect);
    mod->setSavedValue("player.noGlow", noGlow);

    mod->setSavedValue("gpui.hidePause", hidePauseButton);
    mod->setSavedValue("gpui.accuratePct", accuratePercentage);
    mod->setSavedValue("gpui.bestPct", bestRecordWithPercentage);
    mod->setSavedValue("gpui.onlyPct", onlyPercentage);
    mod->setSavedValue("gpui.reversePct", reversePercentage);
    mod->setSavedValue<int64_t>("gpui.pctColor", percentageColorIdx);
    mod->setSavedValue("gpui.customTextPos", customTextPosition);
    mod->setSavedValue<int64_t>("gpui.customTextPosX", customTextPosX);
    mod->setSavedValue<int64_t>("gpui.customTextPosY", customTextPosY);

    mod->setSavedValue("level.copyHack", copyHack);
    mod->setSavedValue("level.verifyHack", verifyHack);
    mod->setSavedValue("level.objectLimit", objectLimitBypass);
    mod->setSavedValue("level.zoomBypass", zoomBypass);

    mod->setSavedValue("hitbox.show", showHitboxes);
    mod->setSavedValue("hitbox.fill", fillHitboxes);
    mod->setSavedValue("hitbox.hidePlayer", hidePlayerHitbox);
    mod->setSavedValue("hitbox.onDeath", hitboxesOnDeath);
    mod->setSavedValue("hitbox.coinFinder", coinFinder);
    mod->setSavedValue("hitbox.onlyNextCoin", showOnlyNextCoin);

    mod->setSavedValue("layout.show", showLayout);
    mod->setSavedValue("layout.defaultBg", useDefaultBackground);
    mod->setSavedValue("layout.defaultGround", useDefaultGround);

    mod->setSavedValue("moreIcons.enabled", moreIconsEnabled);
    mod->setSavedValue<int64_t>("moreIcons.cube", moreCubeCount);
    mod->setSavedValue<int64_t>("moreIcons.ship", moreShipCount);
    mod->setSavedValue<int64_t>("moreIcons.ball", moreBallCount);
    mod->setSavedValue<int64_t>("moreIcons.ufo", moreUfoCount);
    mod->setSavedValue<int64_t>("moreIcons.wave", moreWaveCount);
    mod->setSavedValue<int64_t>("moreIcons.robot", moreRobotCount);
    mod->setSavedValue<int64_t>("moreIcons.spider", moreSpiderCount);
    mod->setSavedValue<int64_t>("moreIcons.trails", moreTrailsCount);

    saveHud(mod, "hud.cheat", cheatIndicatorHud);
    saveHud(mod, "hud.noclipAcc", noClipAccuracyHud);
    mod->setSavedValue("hud.noclipAcc.noBar", disableAccuracyBar);
    mod->setSavedValue("hud.noclipAcc.pctOnly", accuracyPercentOnly);

    saveHud(mod, "hud.runInfo", runInfoHud);
    mod->setSavedValue("hud.runInfo.icon", runShowIcon);
    mod->setSavedValue("hud.runInfo.status", runShowStatus);
    mod->setSavedValue("hud.runInfo.info", runShowInfo);
    mod->setSavedValue("hud.runInfo.startPos", runShowStartPos);

    saveHud(mod, "hud.fps", fpsHud);
    saveHud(mod, "hud.realFps", realFpsHud);
    saveHud(mod, "hud.tps", tpsHud);
    mod->setSavedValue("hud.tps.hideText", tpsHideText);
    mod->setSavedValue("hud.tps.hideTotal", tpsHideTotal);
    saveHud(mod, "hud.clickDelay", clickDelayHud);
    mod->setSavedValue("hud.clickDelay.hideText", clickDelayHideText);
    saveHud(mod, "hud.timeLeft", timeLeftHud);

    mod->setSavedValue<int64_t>("ui.leftSpace", leftSpace);
    mod->setSavedValue<int64_t>("ui.rightSpace", rightSpace);
    mod->setSavedValue<int64_t>("ui.centerTopSpace", centerTopSpace);
    mod->setSavedValue<int64_t>("ui.centerBottomSpace", centerBottomSpace);
    mod->setSavedValue("ui.showFloatingInGameplay", showFloatingInGameplay);
    mod->setSavedValue<double>("ui.buttonPosX", buttonPosX);
    mod->setSavedValue<double>("ui.buttonPosY", buttonPosY);

    mod->setSavedValue("gen.unlockAll", unlockAll);
    mod->setSavedValue("gen.mainLevels", mainLevelsBypass);
    mod->setSavedValue("gen.guardBypass", guardBypass);
    mod->setSavedValue("gen.treasureRoom", treasureRoomBypass);
    mod->setSavedValue("gen.communityShop", communityShopBypass);
    mod->setSavedValue("gen.shopBypass", shopBypass);
    mod->setSavedValue("gen.vaultBypass", vaultBypass);
    mod->setSavedValue("gen.locksBypass", locksBypass);
}

void ModState::resetFloatingButtonPosition() {
    buttonPosX = -1.f;
    buttonPosY = -1.f;
    save();
    if (onFloatingButtonPositionReset) {
        onFloatingButtonPositionReset();
    }
}

CheatStatus ModState::getCheatStatus() const {
    bool hasSpeed = speedhackEnabled && (freezeGame || std::abs(speedhackValue - 1.0f) > 0.01f);
    if (noclip || jumpHack || freeFly || hasSpeed || showHitboxes || coinFinder || noRotation || betterShipPhysics) {
        return CheatStatus::Cheats;
    }
    if (hitboxesOnDeath || noTrail || noWaveTrail || noDeathEffect || noParticles || noGlow ||
        practiceMusic || noWavePulse || solidWaveTrail || showLayout || flashlightMod) {
        return CheatStatus::Visual;
    }
    return CheatStatus::Safe;
}

void ModState::syncActivePlayLayer() {
    auto* pl = PlayLayer::get();
    if (!pl) return;

    auto syncPlayerTrails = [this](PlayerObject* player) {
        if (!player) return;
        if (player->m_regularTrail) {
            player->m_regularTrail->setVisible(!noTrail);
        }
        if (player->m_waveTrail) {
            bool hideWave = noTrail || noWaveTrail;
            player->m_waveTrail->setVisible(!hideWave);
            if (hideWave) {
                player->m_waveTrail->clear();
            } else {
                player->m_waveTrail->m_isSolid = solidWaveTrail;
            }
        }
        player->m_hasNoEffects = noParticles;
        player->m_hasNoGlow = noGlow;
    };

    syncPlayerTrails(pl->m_player1);
    syncPlayerTrails(pl->m_player2);

    if (pl->m_uiLayer && pl->m_uiLayer->m_pauseBtn) {
        pl->m_uiLayer->m_pauseBtn->setVisible(!hidePauseButton);
    }

    if (pl->m_attemptLabel) {
        pl->m_attemptLabel->setVisible(!hideAttempts);
    }

    bool shouldDraw = showHitboxes || (hitboxesOnDeath && diedThisAttempt) || pl->m_isDebugDrawEnabled;
    if (pl->m_debugDrawNode) {
        pl->m_debugDrawNode->setVisible(shouldDraw);
        if (!shouldDraw) {
            pl->m_debugDrawNode->clear();
        } else {
            pl->updateDebugDraw();
        }
    }
}
