#include "SettingsPopup.hpp"

#include "../game/GameApi.hpp"
#include "PreviewPopup.hpp"
#include "UiKit.hpp"

using namespace geode::prelude;

namespace sad {

namespace {
constexpr float kW = 340.f;
constexpr float kH = 272.f;
constexpr int kTagModEnabled = 1;
constexpr int kTagDeafenInPractice = 2;
constexpr int kTagDeafenOnPause = 3;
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
    Entry entries[] = {
        {kTagModEnabled, "Mod enabled", "Turn the whole mod on or off.", modEnabled()},
        {kTagDeafenInPractice, "Deafen in practice", "Also deafen in practice mode.", deafenInPractice()},
        {kTagDeafenOnPause, "Deafen on pause", "Stay deafened in the pause menu.", deafenOnPause()},
    };

    float y = kH - 62.f;
    for (auto const& entry : entries) {
        auto toggler = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(SettingsPopup::onToggle), 0.8f
        );
        toggler->setTag(entry.tag);
        toggler->toggle(entry.value);
        toggler->setPosition({34.f, y});
        m_buttonMenu->addChild(toggler);

        m_mainLayer->addChild(ui::makeLabel(entry.title, "bigFont.fnt", 0.5f, {0.f, 0.5f}, {62.f, y + 8.f}));
        m_mainLayer->addChild(ui::makeLabel(entry.hint, "chatFont.fnt", 0.5f, {0.f, 0.5f}, {62.f, y - 10.f}));
        y -= 52.f;
    }

    // Percentages -> Edit (opens Preview, where the Start % of every startpos can be changed)
    m_mainLayer->addChild(ui::makeLabel("Percentages", "bigFont.fnt", 0.5f, {0.f, 0.5f}, {62.f, y + 8.f}));
    m_mainLayer->addChild(ui::makeLabel("2.1 / 2.2 and Start % of each startpos.", "chatFont.fnt", 0.5f, {0.f, 0.5f}, {62.f, y - 10.f}));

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

    // The callback runs before the toggler flips itself, so the new state is the opposite.
    Mod::get()->setSettingValue<bool>(key, !toggler->isToggled());
}

void SettingsPopup::onEdit(CCObject*) {
    if (auto popup = PreviewPopup::create(m_onPercentsChanged)) {
        popup->show();
    }
}

}  // namespace sad
