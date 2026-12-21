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
constexpr float kH = 296.f;
constexpr float kRowStep = 38.f;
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

    struct Entry {
        int tag;
        char const* title;
        char const* hint;
        bool value;
    };
    // Under "Ignore noclip / speedhack" the window also tells what the mod sees right now,
    // so a wrong detection can be noticed (it is shown even when the switch is off).
    std::string cheatHint = "No deafen while a noclip or speedhack is detected.";
    if (auto reason = Engine::get().cheatReason(); !reason.empty()) {
        cheatHint = "Detected right now: " + reason;
    }

    Entry entries[] = {
        {kTagModEnabled, "Mod enabled", "Turn the whole mod on or off.", modEnabled()},
        {kTagDeafenInPractice, "Deafen in practice", "Also deafen in practice mode.", deafenInPractice()},
        {kTagDeafenOnPause, "Deafen on pause", "Stay deafened in the pause menu.", deafenOnPause()},
        {kTagIgnoreCheats, "Ignore noclip / speedhack", cheatHint.c_str(), ignoreCheats()},
    };

    float y = kH - 60.f;
    for (auto const& entry : entries) {
        auto toggler = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(SettingsPopup::onToggle), 0.7f
        );
        toggler->setTag(entry.tag);
        toggler->toggle(entry.value);
        toggler->setPosition({34.f, y});
        m_buttonMenu->addChild(toggler);

        m_mainLayer->addChild(ui::makeLabel(entry.title, "bigFont.fnt", 0.45f, {0.f, 0.5f}, {58.f, y + 7.f}));
        m_mainLayer->addChild(ui::makeLabel(entry.hint, "chatFont.fnt", 0.45f, {0.f, 0.5f}, {58.f, y - 9.f}));
        y -= kRowStep;
    }

    // Undeafen at %: the sound comes back at this percent (100 = at the end of the level).
    m_mainLayer->addChild(ui::makeLabel("Undeafen at %", "bigFont.fnt", 0.45f, {0.f, 0.5f}, {58.f, y + 7.f}));
    m_mainLayer->addChild(ui::makeLabel("Sound comes back here. 100 = level end.", "chatFont.fnt", 0.45f, {0.f, 0.5f}, {58.f, y - 9.f}));

    auto undeafenInput = TextInput::create(70.f, "100", "bigFont.fnt");
    undeafenInput->setFilter("0123456789.");
    undeafenInput->setMaxCharCount(6);
    undeafenInput->setScale(0.8f);
    undeafenInput->setPosition({kW - 76.f, y});
    undeafenInput->setString(ui::formatNumber(undeafenAt()));
    undeafenInput->setCallback([](std::string const& text) {
        auto value = ui::parsePercent(text);
        if (!value) return;
        float percent = std::clamp(*value, 1.f, 100.f);
        Mod::get()->setSettingValue<double>("undeafen-at", percent);
    });
    m_mainLayer->addChild(undeafenInput);
    m_mainLayer->addChild(ui::makeLabel("%", "bigFont.fnt", 0.5f, {0.f, 0.5f}, {kW - 38.f, y}));
    y -= kRowStep;

    // Percentages -> Edit (opens Preview, where the Start % of every startpos can be changed)
    m_mainLayer->addChild(ui::makeLabel("Percentages", "bigFont.fnt", 0.45f, {0.f, 0.5f}, {58.f, y + 7.f}));
    m_mainLayer->addChild(ui::makeLabel("2.1 / 2.2 and Start % of each startpos.", "chatFont.fnt", 0.45f, {0.f, 0.5f}, {58.f, y - 9.f}));

    auto edit = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Edit", 0, 0, "goldFont.fnt", "GJ_button_01.png", 0.f, 0.7f),
        this, menu_selector(SettingsPopup::onEdit)
    );
    edit->setPosition({kW - 56.f, y});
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
