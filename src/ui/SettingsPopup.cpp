#include "SettingsPopup.hpp"

#include <algorithm>
#include <string>

#include "../game/Engine.hpp"
#include "../game/GameApi.hpp"
#include "PreviewPopup.hpp"
#include "UiKit.hpp"

using namespace geode::prelude;

namespace sad {

namespace {
constexpr float kW = 340.f;
constexpr float kH = 262.f;
constexpr float kRowStep = 32.f;
constexpr int kTagModEnabled = 1;
constexpr int kTagDeafenInPractice = 2;
constexpr int kTagDeafenOnPause = 3;
constexpr int kTagIgnoreCheats = 4;
}  // namespace

SettingsPopup* SettingsPopup::create(std::function<void()> onPercentsChanged) {
    auto ret = new SettingsPopup();
    if (ret->init(std::move(onPercentsChanged))) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool SettingsPopup::init(std::function<void()> onPercentsChanged) {
    if (!Popup::init(kW, kH)) return false;
    this->setTitle("Settings");
    m_onPercentsChanged = std::move(onPercentsChanged);

    // What the cheat check sees right now is added to its "i" text, so a wrong detection can be noticed.
    std::string cheatInfo =
        "Do not deafen while a speedhack, a noclip or the game's Ignore Damage option is detected.\n\n"
        "Noclip is noticed only after you touch two hazards without dying.";
    if (auto reason = Engine::get().cheatReason(); !reason.empty()) {
        cheatInfo += "\n\n<cr>Detected right now: " + reason + "</c>";
    }

    struct Entry {
        int tag;
        char const* title;
        std::string info;
        bool value;
    };
    Entry entries[] = {
        {kTagModEnabled, "Enabled", "Turns the whole mod on or off.", modEnabled()},
        {kTagDeafenInPractice, "Deafen in practice", "Also deafen in practice mode.", deafenInPractice()},
        {kTagDeafenOnPause, "Deafen on pause",
            "Stay deafened while the game is paused. When off, pausing gives the sound back until you resume.",
            deafenOnPause()},
        {kTagIgnoreCheats, "Ignore noclip / speedhack", cheatInfo, ignoreCheats()},
    };

    constexpr float kLeft = 30.f;
    float y = kH - 58.f;
    for (auto const& entry : entries) {
        auto toggler = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(SettingsPopup::onToggle), 0.7f
        );
        toggler->setTag(entry.tag);
        toggler->toggle(entry.value);
        toggler->setPosition({kLeft, y});
        m_buttonMenu->addChild(toggler);

        auto label = ui::makeLabel(entry.title, "bigFont.fnt", 0.45f, {0.f, 0.5f}, {kLeft + 22.f, y});
        m_mainLayer->addChild(label);

        auto info = ui::makeInfoButton(entry.title, entry.info);
        info->setPosition({kLeft + 22.f + label->getScaledContentSize().width + 12.f, y + 1.f});
        m_buttonMenu->addChild(info);
        y -= kRowStep;
    }

    y -= 6.f;

    // Undeafen at %
    auto undeafenLabel = ui::makeLabel("Undeafen at", "bigFont.fnt", 0.45f, {0.f, 0.5f}, {kLeft - 10.f, y});
    m_mainLayer->addChild(undeafenLabel);
    auto undeafenInfo = ui::makeInfoButton(
        "Undeafen at",
        "The sound comes back at this percent. 100 = at the end of the level.\n\n"
        "It has to be higher than Deafen of the startpos. You are always undeafened when you die."
    );
    undeafenInfo->setPosition({kLeft - 10.f + undeafenLabel->getScaledContentSize().width + 12.f, y + 1.f});
    m_buttonMenu->addChild(undeafenInfo);

    auto undeafenInput = TextInput::create(64.f, "100", "bigFont.fnt");
    undeafenInput->setFilter("0123456789.");
    undeafenInput->setMaxCharCount(6);
    undeafenInput->setScale(0.75f);
    undeafenInput->setPosition({kW - 62.f, y});
    undeafenInput->setString(ui::formatNumber(undeafenAt()));
    undeafenInput->setCallback([](std::string const& text) {
        auto value = ui::parsePercent(text);
        if (!value) return;
        float percent = std::clamp(*value, 1.f, 100.f);
        Mod::get()->setSettingValue<double>("undeafen-at", percent);
    });
    m_mainLayer->addChild(undeafenInput);
    m_mainLayer->addChild(ui::makeLabel("%", "bigFont.fnt", 0.45f, {0.f, 0.5f}, {kW - 34.f, y}));
    y -= kRowStep + 2.f;

    // Percentages -> Edit
    m_mainLayer->addChild(ui::makeLabel("Percentages", "bigFont.fnt", 0.45f, {0.f, 0.5f}, {kLeft - 10.f, y}));
    auto edit = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Edit", 0, 0, "goldFont.fnt", "GJ_button_01.png", 0.f, 0.65f),
        this, menu_selector(SettingsPopup::onEdit)
    );
    edit->setPosition({kW - 52.f, y});
    m_buttonMenu->addChild(edit);

    return true;
}

void SettingsPopup::onToggle(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    char const* key = "mod-enabled";
    if (toggler->getTag() == kTagDeafenInPractice) key = "deafen-in-practice";
    if (toggler->getTag() == kTagDeafenOnPause) key = "deafen-on-pause";
    if (toggler->getTag() == kTagIgnoreCheats) key = "ignore-cheats";

    // The callback runs before the toggler flips itself, so the new state is the opposite.
    Mod::get()->setSettingValue<bool>(key, !toggler->isToggled());

    // The attempt that is running right now must follow the switch (for example undeafen at once).
    Engine::get().onConfigChanged();
}

void SettingsPopup::onEdit(CCObject*) {
    if (auto popup = PreviewPopup::create(m_onPercentsChanged)) {
        popup->show();
    }
}

}  // namespace sad
