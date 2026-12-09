#pragma once

#include <Geode/Geode.hpp>
#include <array>
#include <functional>
#include <string>

enum class CheatStatus {
    Safe = 0,
    Visual = 1,
    Cheats = 2
};

enum class MenuCategory {
    SearchMod = 0,
    RgbIcons,
    WaveFix,
    SpeedHax,
    LevelEdit,
    PlayerMods,
    GamePlayUI,
    AddMoreIcons,
    Settings,
    GeneralMods,
    AchievementsManager,
    StatsManager,

    // Level Mods submenu
    LevelMods_Mods,
    LevelMods_HitboxMod,
    LevelMods_LayoutMode,

    // Gameplay Stats Mods submenu
    Stats_CheatIndicator,
    Stats_NoClipAccuracy,
    Stats_RunInfo,
    Stats_FPSCounter,
    Stats_RealFPSCounter,
    Stats_TPSCounter,
    Stats_ClickDelay,
    Stats_TimeLeft
};

enum class SidebarSection {
    Root = 0,
    LevelMods = 1,
    GameplayStatsMods = 2
};

struct HudElementSettings {
    bool enabled = false;
    int pos = 0;       // 0=Left Top, 1=Right Top, 2=Left Bottom, 3=Right Bottom, 4=Default (for FPS/RealFPS)
    int posX = 50;     // 0..100
    int posY = 50;     // 0..100
    int colorIdx = 0;  // 0=White, 1=Green, 2=Cyan, 3=Yellow, 4=Orange, 5=Red, 6=Purple
    int fontIdx = 0;   // 0..3 -> Font 1..4
    int transparency = 80; // 0..100
};

class ModState {
public:
    static ModState& get();

    void load();
    void save();
    void resetFloatingButtonPosition();

    CheatStatus getCheatStatus() const;
    void syncActivePlayLayer();

    static cocos2d::ccColor3B getColorByIndex(int idx);
    static const char* getColorName(int idx);
    static const char* getFontByIndex(int idx);
    static const char* getFontLabel(int idx);
    static const char* getPosName(int pos, bool allowDefault);

    // Search
    std::string searchQuery;

    // Rgb Icons
    bool rgbIcons = false;
    float rgbSpeed = 0.5f;
    bool rgbProgressBar = false;
    bool rgbWave = false;

    // WaveFix
    bool waveFix = false;

    // Speed Hax
    bool speedhackEnabled = false;
    bool speedhackOnlyPlaying = false;
    bool speedhackMusic = false;
    bool freezeGame = false;
    float speedhackValue = 1.0f;
    bool customSpeedEnabled = false;

    // Player Mods
    bool noclip = false;
    bool noRotation = false;
    bool safeMode = false;
    bool betterShipPhysics = false;
    bool jumpHack = false;
    bool instantRespawn = false;
    bool practiceMusic = false;
    bool hideAttempts = false;
    bool freeFly = false;
    bool noWavePulse = false;
    bool solidWaveTrail = false;
    bool flashlightMod = false;
    float respawnSpeed = 1.0f;
    bool invisibleDualFix = false;
    bool replayLastCheckpoint = false;
    bool noTrail = false;
    bool noWaveTrail = false; // "No Trail behind"
    bool noParticles = false;
    bool noDeathEffect = false;
    bool noGlow = false;

    // GamePlay UI
    bool hidePauseButton = false;
    bool accuratePercentage = false;
    bool bestRecordWithPercentage = false;
    bool onlyPercentage = false;
    bool reversePercentage = false;
    int percentageColorIdx = 0;
    bool customTextPosition = false;
    int customTextPosX = 50;
    int customTextPosY = 95;

    // Level Mods -> Mods
    bool copyHack = false;
    bool verifyHack = false;
    bool objectLimitBypass = false;
    bool zoomBypass = false;

    // Level Mods -> HitboxMod
    bool showHitboxes = false;
    bool fillHitboxes = false;
    bool hidePlayerHitbox = false;
    bool hitboxesOnDeath = false;
    bool coinFinder = false;
    bool showOnlyNextCoin = false;

    // Level Mods -> LayoutMode
    bool showLayout = false;
    bool useDefaultBackground = false;
    bool useDefaultGround = false;

    // Add More Icons
    bool moreIconsEnabled = false;
    int moreCubeCount = 142;
    int moreShipCount = 51;
    int moreBallCount = 43;
    int moreUfoCount = 35;
    int moreWaveCount = 35;
    int moreRobotCount = 26;
    int moreSpiderCount = 17;
    int moreTrailsCount = 7;

    // Gameplay Stats Mods (ALL disabled by default!)
    HudElementSettings cheatIndicatorHud { false, 0, 50, 50, 0, 0, 80 };
    HudElementSettings noClipAccuracyHud { false, 0, 50, 50, 0, 0, 80 };
    bool disableAccuracyBar = false;
    bool accuracyPercentOnly = false;

    HudElementSettings runInfoHud { false, 0, 50, 50, 0, 0, 80 };
    bool runShowIcon = true;
    bool runShowStatus = true;
    bool runShowInfo = true;
    bool runShowStartPos = true;

    HudElementSettings fpsHud { false, 4, 50, 50, 0, 0, 80 };
    HudElementSettings realFpsHud { false, 4, 50, 50, 0, 0, 80 };

    HudElementSettings tpsHud { false, 0, 50, 50, 0, 0, 80 };
    bool tpsHideText = false;
    bool tpsHideTotal = false;

    HudElementSettings clickDelayHud { false, 0, 50, 50, 0, 0, 80 };
    bool clickDelayHideText = false;

    HudElementSettings timeLeftHud { false, 0, 50, 50, 0, 0, 80 };

    // Settings (IAD space sliders + floating button)
    int leftSpace = 10;
    int rightSpace = 10;
    int centerTopSpace = 10;
    int centerBottomSpace = 10;
    bool showFloatingInGameplay = false; // Must be OFF by default!
    float buttonPosX = -1.f;
    float buttonPosY = -1.f;

    // General Mods
    bool unlockAll = false;
    bool mainLevelsBypass = false;
    bool guardBypass = false;
    bool treasureRoomBypass = false;
    bool communityShopBypass = false;
    bool shopBypass = false;
    bool vaultBypass = false;
    bool locksBypass = false;

    // Navigation state
    SidebarSection sidebarSection = SidebarSection::Root;
    MenuCategory activeCategory = MenuCategory::SpeedHax;

    // Runtime transient state (not saved)
    bool diedThisAttempt = false;
    bool killedForSession = false;
    float rgbHue = 0.f;
    std::function<void()> onFloatingButtonPositionReset;
};
