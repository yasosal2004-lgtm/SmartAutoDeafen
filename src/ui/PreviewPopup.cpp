#include "PreviewPopup.hpp"

#include "../game/GameApi.hpp"
#include "UiKit.hpp"

using namespace geode::prelude;

namespace sad {

namespace {
constexpr float kW = 420.f;
constexpr float kH = 300.f;
constexpr float kListX = 20.f;
constexpr float kListY = 62.f;
constexpr float kListW = 370.f;
constexpr float kListH = 150.f;
constexpr float kRowH = 32.f;
constexpr int kTagMode21 = 21;
constexpr int kTagMode22 = 22;
}  // namespace

PreviewPopup* PreviewPopup::create(std::function<void()> onChanged) {
    auto ret = new PreviewPopup();
    if (ret->init(std::move(onChanged))) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool PreviewPopup::init(std::function<void()> onChanged) {
    if (!Popup::init(kW, kH)) return false;
    this->setTitle("Preview");

    auto layer = PlayLayer::get();
    if (!layer || !layer->m_level) return false;

    m_onChanged = std::move(onChanged);
    m_level = layer->m_level;
    m_cfg = loadConfig(m_level.data());
    m_slots = scanSlots(layer);

    m_content = CCNode::create();
    m_content->setContentSize({kW, kH});
    m_mainLayer->addChild(m_content);

    // Confirm closes the window. Everything is already saved while you edit.
    auto confirm = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Confirm", 0, 0, "goldFont.fnt", "GJ_button_01.png", 0.f, 0.8f),
        this, menu_selector(PreviewPopup::onConfirm)
    );
    confirm->setPosition({kW / 2.f, 30.f});
    m_buttonMenu->addChild(confirm);

    this->rebuild();
    return true;
}

void PreviewPopup::rebuild() {
    m_content->removeAllChildrenWithCleanup(true);
    m_editInput = nullptr;

    bool is22 = m_cfg.mode == core::PercentMode::V22;

    // Mode switch: 2.1 % / 2.2 %
    m_content->addChild(ui::makeLabel("Percentage mode", "goldFont.fnt", 0.6f, {0.f, 0.5f}, {kListX, kH - 56.f}));

    auto modeMenu = CCMenu::create();
    modeMenu->setPosition({0.f, 0.f});
    modeMenu->setContentSize({kW, kH});
    struct ModeButton { char const* text; int tag; bool selected; float x; };
    ModeButton buttons[] = {
        {"2.1 %", kTagMode21, !is22, kW - 130.f},
        {"2.2 %", kTagMode22, is22, kW - 60.f},
    };
    for (auto const& b : buttons) {
        auto sprite = ButtonSprite::create(
            b.text, 0, 0, "goldFont.fnt", b.selected ? "GJ_button_01.png" : "GJ_button_04.png", 0.f, 0.7f
        );
        auto item = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(PreviewPopup::onMode));
        item->setTag(b.tag);
        item->setPosition({b.x, kH - 56.f});
        modeMenu->addChild(item);
    }
    m_content->addChild(modeMenu);

    // Header
    int startposCount = static_cast<int>(m_slots.size()) - 1;
    m_content->addChild(ui::makeLabel(
        fmt::format("{} startpos found", startposCount), "chatFont.fnt", 0.6f, {0.f, 0.5f}, {kListX + 10.f, kListY + kListH + 14.f}
    ));
    m_content->addChild(ui::makeLabel(
        is22 ? "Start % (2.2)" : "Start % (2.1)", "goldFont.fnt", 0.45f, {0.f, 0.5f}, {kListX + 175.f, kListY + kListH + 14.f}
    ));

    // List
    auto scroll = ui::addScrollList(m_content, {kListX, kListY}, {kListW, kListH});
    for (size_t i = 0; i < m_slots.size(); ++i) {
        scroll->m_contentLayer->addChild(this->makeRow(i, kListW));
    }
    scroll->m_contentLayer->updateLayout();
    scroll->moveToTop();

    if (startposCount == 0) {
        m_content->addChild(ui::makeLabel(
            "No startpos in this level, only \"From 0\" can be used.", "chatFont.fnt", 0.5f, {0.5f, 0.5f}, {kW / 2.f, kListY - 12.f}
        ));
    }
}

CCNode* PreviewPopup::makeRow(size_t index, float width) {
    auto const& slot = m_slots[index];
    auto found = m_cfg.slots.find(slot.key);
    core::SlotConfig const* slotCfg = found == m_cfg.slots.end() ? nullptr : &found->second;
    bool isZero = slot.key == core::kFromZeroKey;
    bool editing = m_editIndex == static_cast<int>(index);

    auto row = CCNode::create();
    row->setContentSize({width, kRowH});
    row->addChild(ui::makeRowBackground(index, width, kRowH));
    row->addChild(ui::makeLabel(slot.label, "bigFont.fnt", 0.4f, {0.f, 0.5f}, {10.f, kRowH / 2.f}));

    // "From 0" is always 0, nothing to edit.
    if (isZero) {
        auto zero = ui::makeLabel("0%", "bigFont.fnt", 0.4f, {0.f, 0.5f}, {175.f, kRowH / 2.f});
        zero->setColor({170, 170, 170});
        row->addChild(zero);
        return row;
    }

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({width, kRowH});

    if (editing) {
        // Inline editing: input + check (apply) + cross (cancel).
        float current = core::effectiveStart(slot, slotCfg, m_cfg.mode);
        m_editInput = TextInput::create(80.f, ui::formatNumber(core::autoStart(slot, m_cfg.mode)), "bigFont.fnt");
        m_editInput->setFilter("0123456789.");
        m_editInput->setMaxCharCount(6);
        m_editInput->setScale(0.75f);
        m_editInput->setPosition({215.f, kRowH / 2.f});
        m_editInput->setString(ui::formatNumber(current));
        row->addChild(m_editInput);

        auto check = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"), this, menu_selector(PreviewPopup::onApply)
        );
        check->setPosition({width - 56.f, kRowH / 2.f});
        check->setScale(0.75f);
        check->m_baseScale = 0.75f;
        menu->addChild(check);

        auto cross = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"), this, menu_selector(PreviewPopup::onCancelEdit)
        );
        cross->setPosition({width - 22.f, kRowH / 2.f});
        cross->setScale(0.5f);
        cross->m_baseScale = 0.5f;
        menu->addChild(cross);
    } else {
        float start = core::effectiveStart(slot, slotCfg, m_cfg.mode);
        auto label = ui::makeLabel(ui::formatNumber(start) + "%", "bigFont.fnt", 0.4f, {0.f, 0.5f}, {175.f, kRowH / 2.f});
        if (core::hasManualStart(slotCfg, m_cfg.mode)) label->setColor({120, 255, 120});
        row->addChild(label);

        auto pencil = CCMenuItemSpriteExtra::create(
            CCSprite::create("pencil.png"_spr), this, menu_selector(PreviewPopup::onPencil)
        );
        pencil->setScale(0.42f);
        pencil->m_baseScale = 0.42f;
        pencil->setTag(static_cast<int>(index));
        pencil->setPosition({width - 30.f, kRowH / 2.f});
        menu->addChild(pencil);
    }

    row->addChild(menu);
    return row;
}

// ---- callbacks. They change rows/buttons, so the rebuild is postponed to the next frame:
// ---- tearing down a button from inside its own callback is not safe.

void PreviewPopup::rebuildLater() {
    this->scheduleOnce(schedule_selector(PreviewPopup::onRebuildLater), 0.f);
}

void PreviewPopup::onRebuildLater(float) {
    this->rebuild();
}

void PreviewPopup::onMode(CCObject* sender) {
    int tag = static_cast<CCNode*>(sender)->getTag();
    auto mode = tag == kTagMode22 ? core::PercentMode::V22 : core::PercentMode::V21;
    if (mode == m_cfg.mode) return;

    m_cfg.mode = mode;
    m_editIndex = -1;
    saveConfig(m_level.data(), m_cfg);
    this->notifyChanged();
    this->rebuildLater();
}

void PreviewPopup::onPencil(CCObject* sender) {
    m_editIndex = static_cast<CCNode*>(sender)->getTag();
    this->rebuildLater();
}

void PreviewPopup::onApply(CCObject*) {
    if (m_editIndex < 0 || m_editIndex >= static_cast<int>(m_slots.size())) return;
    auto const& key = m_slots[m_editIndex].key;
    auto& manual = m_cfg.mode == core::PercentMode::V22 ? m_cfg.slots[key].start22 : m_cfg.slots[key].start21;

    std::string text = m_editInput ? m_editInput->getString() : std::string();
    if (text.empty()) {
        manual.reset();     // empty = back to the percent taken from the startpos
    } else if (auto value = ui::parsePercent(text)) {
        manual = core::clampPercent(*value);
    } else {
        return;             // not a number, keep editing
    }

    m_editIndex = -1;
    saveConfig(m_level.data(), m_cfg);
    this->notifyChanged();
    this->rebuildLater();
}

void PreviewPopup::onCancelEdit(CCObject*) {
    m_editIndex = -1;
    this->rebuildLater();
}

void PreviewPopup::onConfirm(CCObject*) {
    this->onClose(nullptr);
}

void PreviewPopup::notifyChanged() {
    if (m_onChanged) m_onChanged();
}

}  // namespace sad
