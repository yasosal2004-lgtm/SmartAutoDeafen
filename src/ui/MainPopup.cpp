#include "MainPopup.hpp"

#include "../game/GameApi.hpp"
#include "KeyComboPopup.hpp"
#include "SettingsPopup.hpp"
#include "PlainInput.hpp"
#include "UiKit.hpp"

using namespace geode::prelude;

namespace sad {

namespace {
constexpr float kPopupW = 420.f;
constexpr float kPopupH = 272.f;
constexpr float kListX = 24.f;
constexpr float kListY = 22.f;
constexpr float kListW = 356.f;
constexpr float kListH = 146.f;
constexpr float kRowH = 32.f;

// Column centers inside a row (headers use the same numbers).
constexpr float kColName = 12.f;      // left edge of the name
constexpr float kColStart = 160.f;
constexpr float kColDeafen = 255.f;
constexpr float kColActive = kListW - 30.f;

constexpr float kKeyRowY = kPopupH - 60.f;
constexpr float kKeyBoxW = 150.f;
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

    // The game's own green settings button, in the top right corner.
    auto gearSprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
    auto gear = CCMenuItemSpriteExtra::create(gearSprite, this, menu_selector(MainPopup::onGear));
    gear->setScale(0.65f);
    gear->m_baseScale = 0.65f;
    gear->setPosition({kPopupW - 6.f, kPopupH - 6.f});
    m_buttonMenu->addChild(gear);

    if (m_level->isPlatformer()) {
        m_mainLayer->addChild(ui::makeLabel(
            "Not available in platformer levels", "bigFont.fnt", 0.45f, {0.5f, 0.5f}, {kPopupW / 2.f, kPopupH / 2.f - 10.f}
        ));
        return true;
    }

    // Key row, centered: "Key" [ PageUp ] [Set]
    float keyCenter = kPopupW / 2.f - 10.f;
    m_mainLayer->addChild(ui::makeLabel("Key", "goldFont.fnt", 0.65f, {1.f, 0.5f}, {keyCenter - kKeyBoxW / 2.f - 10.f, kKeyRowY}));
    m_mainLayer->addChild(ui::makeValueBox({kKeyBoxW, 28.f}, {keyCenter, kKeyRowY}));
    m_keyLabel = ui::makeLabel("", "bigFont.fnt", 0.45f, {0.5f, 0.5f}, {keyCenter, kKeyRowY});
    m_mainLayer->addChild(m_keyLabel);
    this->updateKeyLabel();

    auto setKey = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Set", 0, 0, "goldFont.fnt", "GJ_button_01.png", 0.f, 0.65f),
        this, menu_selector(MainPopup::onSetKey)
    );
    setKey->setPosition({keyCenter + kKeyBoxW / 2.f + 34.f, kKeyRowY});
    m_buttonMenu->addChild(setKey);

    // Column headers, only where a column needs one.
    float headerY = kListY + kListH + 16.f;
    m_mainLayer->addChild(ui::makeLabel("%", "goldFont.fnt", 0.55f, {0.5f, 0.5f}, {kListX + kColStart, headerY}));
    m_mainLayer->addChild(ui::makeLabel("Deafen", "goldFont.fnt", 0.55f, {0.5f, 0.5f}, {kListX + kColDeafen, headerY}));

    m_scroll = ui::addScrollList(m_mainLayer, {kListX, kListY}, {kListW, kListH});
    this->fillRows();
    return true;
}

void MainPopup::updateKeyLabel() {
    if (!m_keyLabel) return;
    m_keyLabel->setString(comboName(deafenCombo()).c_str());

    // A long combination must stay inside its box.
    constexpr float kMaxWidth = kKeyBoxW - 16.f;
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

    row->addChild(ui::makeLabel(slot.label, "bigFont.fnt", 0.4f, {0.f, 0.5f}, {kColName, kRowH / 2.f}));

    // Start % (green = changed by hand in the Percentages window)
    float start = isZero ? 0.f : core::effectiveStart(slot, slotCfg, m_cfg.mode);
    auto startLabel = ui::makeLabel(
        ui::formatNumber(start) + "%", "bigFont.fnt", 0.4f, {0.5f, 0.5f}, {kColStart, kRowH / 2.f}
    );
    if (core::hasManualStart(slot, slotCfg, m_cfg.mode)) startLabel->setColor({120, 255, 120});
    row->addChild(startLabel);

    // Deafen at %
    auto input = ui::PlainInput::create(70.f, "-", "bigFont.fnt");
    input->setFilter("0123456789.");
    input->setMaxCharCount(6);
    input->setScale(0.75f);
    input->setPosition({kColDeafen, kRowH / 2.f});
    input->setString(ui::formatNumber(slotCfg ? slotCfg->deafenAt : 0.f));
    input->setCallback([this, key = slot.key](std::string const& text) {
        auto value = ui::parsePercent(text);
        if (!value) return;
        m_cfg.slots[key].deafenAt = core::clampPercent(*value);
        saveConfig(m_level.data(), m_cfg);
    });
    row->addChild(input);

    // On / off for this startpos
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({width, kRowH});

    auto toggler = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(MainPopup::onToggleActive), 0.6f
    );
    toggler->setPosition({kColActive, kRowH / 2.f});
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
