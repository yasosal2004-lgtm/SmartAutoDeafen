#pragma once

#include <Geode/Geode.hpp>

#include <functional>
#include <vector>

#include "../core/Core.hpp"

namespace sad {

// "Set" window for the deafen key. Press one key or several together (for example Ctrl + Shift + D),
// the window shows what it heard, "Save" keeps it.
class KeyComboPopup : public geode::Popup {
public:
    static KeyComboPopup* create(std::function<void()> onSaved);

protected:
    bool init(std::function<void()> onSaved);
    void onSave(cocos2d::CCObject*);
    void updateLabel();

private:
    std::function<void()> m_onSaved;
    cocos2d::CCLabelBMFont* m_comboLabel = nullptr;

    std::vector<core::KeyStroke> m_combo;   // everything pressed during the current attempt
    std::vector<int> m_held;                // virtual-key codes that are down right now
};

}  // namespace sad
