#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include "ModState.hpp"
#include <functional>
#include <string>
#include <vector>

class ModMenuPopup : public geode::Popup {
protected:
    struct SliderBinding {
        cocos2d::CCLabelBMFont* valueLabel = nullptr;
        std::function<void(float)> onChange;
        std::function<std::string(float)> formatValue;
    };

    cocos2d::CCNode* m_leftPanel = nullptr;
    cocos2d::CCNode* m_rightPanel = nullptr;
    geode::ScrollLayer* m_leftScroll = nullptr;
    geode::ScrollLayer* m_rightScroll = nullptr;
    cocos2d::CCLabelBMFont* m_rightTitleLbl = nullptr;

    std::vector<SliderBinding> m_sliderBindings;

    float m_winW = 0.f;
    float m_winH = 0.f;
    float m_leftW = 0.f;
    float m_rightW = 0.f;
    float m_rightX = 0.f;

    bool init();
    void onExit() override;
    void onClose(cocos2d::CCObject* sender) override;
    void onSliderChanged(cocos2d::CCObject* sender);

    void rebuildLayout();
    void buildLeftSidebar();
    void buildRightPanel();
    void rebuildLeftList();
    void rebuildRightContent();

    void addLeftSectionBar(std::string const& title, float width);
    void addLeftCategoryBtn(std::string const& title, bool active, std::function<void()> onTap, float width);

    void addRightToggle(
        std::string const& label,
        std::string const& infoText,
        bool value,
        std::function<void(bool)> onToggle,
        float width,
        bool highlighted = false
    );
    void addRightSectionBar(std::string const& title, float width);
    void addRightCyclerBox(
        std::string const& headerTitle,
        std::string const& valueText,
        std::function<void()> onTap,
        float width
    );
    void addRightSlider(
        std::string const& label,
        float normalizedValue,
        std::function<std::string(float)> formatValue,
        std::function<void(float)> onChange,
        float width
    );
    void addRightColorRow(std::string const& label, int& colorIdx, float width);
    void addRightFontStepperRow(std::string const& label, int& fontIdx, float width);
    void addRightIconCountStepper(
        std::string const& label,
        int& countVal,
        int minVal,
        int maxVal,
        float width
    );
    void addRightInputApplyRow(
        std::string const& title,
        std::string const& initialText,
        std::string const& placeholder,
        geode::CommonFilter filter,
        std::function<void(std::string const&)> onApply,
        float width
    );
    void addRightGreenButton(std::string const& caption, std::function<void()> onPress, float width);
    void addRightNoteText(std::string const& text, cocos2d::ccColor3B color, float width, float height = 22.f);

    void renderHudSettingsPage(
        HudElementSettings& hud,
        bool allowDefaultPos,
        bool hasColor,
        bool hasFont,
        bool hasTransparency,
        float width
    );

    void showInfoAlert(std::string const& title, std::string const& body);

public:
    static ModMenuPopup* create();
    static void open();
    static void toggle();
    static bool isOpen();
};
