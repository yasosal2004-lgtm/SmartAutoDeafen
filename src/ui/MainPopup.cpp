#include "MainPopup.hpp"

#include "../game/GameApi.hpp"
#include "KeyComboPopup.hpp"
#include "SettingsPopup.hpp"
#include "UiKit.hpp"

using namespace geode::prelude;

namespace sad {

namespace {
constexpr float kPopupW = 440.f;
constexpr float kPopupH = 280.f;
constexpr float kListX = 20.f;
constexpr float kListY = 30.f;
constexpr float kListW = 390.f;
constexpr float kListH = 160.f;
constexpr float kRowH = 34.f;
}  // namespace

MainPopup* MainPopup::create() {
    auto ret = new MainPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MainPopup::init() {
    if (!Popup::init(kPopupW, kPopupH)) return false;
    this->setTitle("Smart Auto Deafen");

    auto layer = PlayLayer::get();
    if (!layer || !layer->m_level) return false;

    m_level = layer->m_level;
    m_cfg = loadConfig(m_level.data());
    m_slots = scanSlots(layer);

    // Settings (gear) in the top right corner.
    auto gear = CCMenuItemSpriteExtra::create(
        CCSprite::create("gear.png"_spr), this, menu_selector(MainPopup::onGear)
    );
    gear->setScale(0.45f);
    gear->m_baseScale = 0.45f;
    gear->setPosition({kPopupW - 28.f, kPopupH - 28.f});
    m_buttonMenu->addChild(gear);

    if (m_level->isPlatformer()) {
        auto note = ui::makeLabel(
            "Platformer levels have no percentage,\nso there is nothing to set up here.",
            "bigFont.fnt", 0.5f, {0.5f, 0.5f}, {kPopupW / 2.f, kPopupH / 2.f - 10.f}
        );
        m_mainLayer->addChild(note);
        return true;
    }

    // Deafen key row. "Set" opens a window that records one key or several keys pressed together.
    m_mainLayer->addChild(ui::makeLabel("Deafen key", "goldFont.fnt", 0.6f, {0.f, 0.5f}, {kListX, kPopupH - 56.f}));
    m_keyLabel = ui::makeLabel("", "bigFont.fnt", 0.45f, {0.f, 0.5f}, {kListX + 110.f, kPopupH - 56.f});
    m_mainLayer->addChild(m_keyLabel);
    this->updateKeyLabel();

    auto setKey = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Set", 0, 0, "goldFont.fnt", "GJ_button_01.png", 0.f, 0.7f),
        this, menu_selector(MainPopup::onSetKey)
    );
    setKey->setPosition({kListX + 250.f, kPopupH - 56.f});
    m_buttonMenu->addChild(setKey);

    // Column headers. They line up with the columns made in makeRow().
    float headerY = kListY + kListH + 14.f;
    m_mainLayer->addChild(ui::makeLabel("Startpos", "goldFont.fnt", 0.45f, {0.f, 0.5f}, {kListX + 10.f, headerY}));
    m_mainLayer->addChild(ui::makeLabel("Start %", "goldFont.fnt", 0.45f, {0.f, 0.5f}, {kListX + 140.f, headerY}));
    m_mainLayer->addChild(ui::makeLabel("Deafen at %", "goldFont.fnt", 0.45f, {0.5f, 0.5f}, {kListX + 250.f, headerY}));
    m_mainLayer->addChild(ui::makeLabel("Active", "goldFont.fnt", 0.45f, {0.5f, 0.5f}, {kListX + kListW - 30.f, headerY}));

    m_scroll = ui::addScrollList(m_mainLayer, {kListX, kListY}, {kListW, kListH});
    this->fillRows();

    m_mainLayer->addChild(ui::makeLabel(
        "Deafen turns on when you reach the % while playing from that startpos.",
        "chatFont.fnt", 0.5f, {0.5f, 0.5f}, {kPopupW / 2.f, 14.f}
    ));
    return true;
}

void MainPopup::updateKeyLabel() {
    if (!m_keyLabel) return;
    m_keyLabel->setString(comboName(deafenCombo()).c_str());

    // A long combination must not run into the "Set" button.
    constexpr float kMaxWidth = 125.f;
    m_keyLabel->setScale(0.45f);
    float width = m_keyLabel->getContentSize().width * m_keyLabel->getScale();
    if (width > kMaxWidth) m_keyLabel->setScale(0.45f * kMaxWidth / width);
}

void MainPopup::reload() {
    this->updateKeyLabel();
    if (!m_scroll) return;
    m_cfg = loadConfig(m_level.data());
    m_scroll->m_contentLayer->removeAllChildrenWithCleanup(true);
    this->fillRows();
}

void MainPopup::fillRows() {
    for (size_t i = 0; i < m_slots.size(); ++i) {
        m_scroll->m_contentLayer->addChild(this->makeRow(i, kListW));
    }
    m_scroll->m_contentLayer->updateLayout();
    m_scroll->moveToTop();
}

CCNode* MainPopup::makeRow(size_t index, float width) {
    auto const& slot = m_slots[index];
    auto found = m_cfg.slots.find(slot.key);
    core::SlotConfig const* slotCfg = found == m_cfg.slots.end() ? nullptr : &found->second;
    bool isZero = slot.key == core::kFromZeroKey;

    auto row = CCNode::create();
    row->setContentSize({width, kRowH});
    row->addChild(ui::makeRowBackground(index, width, kRowH));

    // Name
    row->addChild(ui::makeLabel(slot.label, "bigFont.fnt", 0.4f, {0.f, 0.5f}, {10.f, kRowH / 2.f}));

    // Start % (taken from the startpos; green when the user typed their own number in Preview)
    float start = isZero ? 0.f : core::effectiveStart(slot, slotCfg, m_cfg.mode);
    auto startLabel = ui::makeLabel(
        ui::formatNumber(start) + "%", "bigFont.fnt", 0.4f, {0.f, 0.5f}, {140.f, kRowH / 2.f}
    );
    if (core::hasManualStart(slotCfg, m_cfg.mode)) startLabel->setColor({120, 255, 120});
    else if (isZero) startLabel->setColor({170, 170, 170});
    row->addChild(startLabel);

    // Deafen at %
    auto input = TextInput::create(70.f, "0", "bigFont.fnt");
    input->setFilter("0123456789.");
    input->setMaxCharCount(6);
    input->setScale(0.8f);
    input->setPosition({250.f, kRowH / 2.f});
    input->setString(ui::formatNumber(slotCfg ? slotCfg->deafenAt : 0.f));
    input->setCallback([this, key = slot.key](std::string const& text) {
        auto value = ui::parsePercent(text);
        if (!value) return;
        m_cfg.slots[key].deafenAt = core::clampPercent(*value);
        saveConfig(m_level.data(), m_cfg);
    });
    row->addChild(input);

    // Active checkbox
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({width, kRowH});

    auto toggler = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(MainPopup::onToggleActive), 0.65f
    );
    toggler->setPosition({width - 30.f, kRowH / 2.f});
    toggler->setTag(static_cast<int>(index));
    toggler->toggle(slotCfg && slotCfg->active);
    menu->addChild(toggler);
    row->addChild(menu);

    return row;
}

void MainPopup::onToggleActive(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    size_t index = static_cast<size_t>(toggler->getTag());
    if (index >= m_slots.size()) return;

    // The callback runs before the toggler flips itself, so the new state is the opposite.
    m_cfg.slots[m_slots[index].key].active = !toggler->isToggled();
    saveConfig(m_level.data(), m_cfg);
}

void MainPopup::onGear(CCObject*) {
    Ref<MainPopup> self = this;
    if (auto popup = SettingsPopup::create([self]() { self->reload(); })) {
        popup->show();
    }
}

void MainPopup::onSetKey(CCObject*) {
    Ref<MainPopup> self = this;
    if (auto popup = KeyComboPopup::create([self]() { self->reload(); })) {
        popup->show();
    }
}

}  // namespace sad
