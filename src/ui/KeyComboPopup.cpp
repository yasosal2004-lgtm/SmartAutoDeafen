#include "KeyComboPopup.hpp"

#include <algorithm>

#include "../game/GameApi.hpp"
#include "UiKit.hpp"

using namespace geode::prelude;

namespace sad {

namespace {
constexpr float kW = 340.f;
constexpr float kH = 190.f;
}  // namespace

KeyComboPopup* KeyComboPopup::create(std::function<void()> onSaved) {
    auto ret = new KeyComboPopup();
    if (ret->init(std::move(onSaved))) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool KeyComboPopup::init(std::function<void()> onSaved) {
    if (!Popup::init(kW, kH)) return false;
    this->setTitle("Deafen key");
    m_onSaved = std::move(onSaved);

    m_mainLayer->addChild(ui::makeLabel(
        "Press the key, or several keys together.", "chatFont.fnt", 0.6f, {0.5f, 0.5f}, {kW / 2.f, kH - 52.f}
    ));

    // Starts with the key that is saved now.
    m_combo = deafenCombo();
    m_comboLabel = ui::makeLabel("", "bigFont.fnt", 0.6f, {0.5f, 0.5f}, {kW / 2.f, kH / 2.f});
    m_mainLayer->addChild(m_comboLabel);
    this->updateLabel();

    m_mainLayer->addChild(ui::makeLabel(
        "In Discord, set the same keys for Toggle Deafen.", "chatFont.fnt", 0.5f, {0.5f, 0.5f}, {kW / 2.f, 62.f}
    ));

    auto save = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Save", 0, 0, "goldFont.fnt", "GJ_button_01.png", 0.f, 0.8f),
        this, menu_selector(KeyComboPopup::onSave)
    );
    save->setPosition({kW / 2.f, 30.f});
    m_buttonMenu->addChild(save);

    // Same way Geode's own key editor listens for keys. Escape is left alone, it closes the window.
    this->addEventListener(KeyboardInputEvent(), [this](KeyboardInputData& data) {
        int vk = static_cast<int>(data.native.code);   // Windows virtual-key code
        if (vk <= 0 || vk > 255) return;
        if (data.key == KEY_Escape || data.key == KEY_Unknown) return;

        if (data.action == KeyboardInputData::Action::Press) {
            // The first key after everything was released starts a new combination.
            if (m_held.empty()) m_combo.clear();
            if (std::find(m_held.begin(), m_held.end(), vk) == m_held.end()) m_held.push_back(vk);

            bool known = std::any_of(m_combo.begin(), m_combo.end(), [vk](core::KeyStroke const& s) {
                return s.vk == vk;
            });
            if (!known && m_combo.size() < core::kMaxComboKeys) {
                m_combo.push_back({vk, static_cast<int>(data.key)});
            }
            this->updateLabel();
        }
        else if (data.action == KeyboardInputData::Action::Release) {
            m_held.erase(std::remove(m_held.begin(), m_held.end(), vk), m_held.end());
        }
    });

    return true;
}

void KeyComboPopup::updateLabel() {
    m_comboLabel->setString(comboName(m_combo).c_str());
    // Long combinations must not stick out of the window.
    m_comboLabel->setScale(0.6f);
    float maxWidth = kW - 40.f;
    float width = m_comboLabel->getContentSize().width * m_comboLabel->getScale();
    if (width > maxWidth) m_comboLabel->setScale(0.6f * maxWidth / width);
}

void KeyComboPopup::onSave(CCObject*) {
    if (m_combo.empty()) return;
    saveDeafenCombo(m_combo);
    if (m_onSaved) m_onSaved();
    this->onClose(nullptr);
}

}  // namespace sad
