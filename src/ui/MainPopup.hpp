#pragma once

#include <Geode/Geode.hpp>

#include <vector>

#include "../core/Core.hpp"

namespace sad {

// Main window, opened from the pause menu:
// deafen key, and one row per startpos with its Start %, "Deafen at %" and "Active".
class MainPopup : public geode::Popup {
public:
    static MainPopup* create();

    // Re-reads the saved config and rebuilds the list (used after Preview changed a Start %).
    void reload();

protected:
    bool init();
    void fillRows();
    cocos2d::CCNode* makeRow(size_t index, float width);

    void updateKeyLabel();
    void onGear(cocos2d::CCObject*);
    void onSetKey(cocos2d::CCObject*);
    void onToggleActive(cocos2d::CCObject* sender);

private:
    geode::Ref<GJGameLevel> m_level;
    core::LevelConfig m_cfg;
    std::vector<core::Slot> m_slots;
    geode::ScrollLayer* m_scroll = nullptr;
    cocos2d::CCLabelBMFont* m_keyLabel = nullptr;   // shows the deafen key combination
};

}  // namespace sad
