#pragma once

#include <Geode/Geode.hpp>

#include <functional>
#include <vector>

#include "../core/Core.hpp"

namespace sad {

// Preview window: choose 2.1 % or 2.2 %, see every startpos with its Start %,
// and change a Start % with the pencil (empty input = back to the automatic value).
class PreviewPopup : public geode::Popup {
public:
    static PreviewPopup* create(std::function<void()> onChanged);

protected:
    bool init(std::function<void()> onChanged);

    void rebuild();                         // rebuilds everything that changes (mode buttons, list)
    void rebuildLater();                    // same, but on the next frame (safe inside a button callback)
    void onRebuildLater(float dt);
    cocos2d::CCNode* makeRow(size_t index, float width);

    void onMode(cocos2d::CCObject* sender);
    void onPencil(cocos2d::CCObject* sender);
    void onApply(cocos2d::CCObject*);
    void onCancelEdit(cocos2d::CCObject*);
    void onConfirm(cocos2d::CCObject*);

    void notifyChanged();

private:
    geode::Ref<GJGameLevel> m_level;
    core::LevelConfig m_cfg;
    std::vector<core::Slot> m_slots;
    std::function<void()> m_onChanged;

    cocos2d::CCNode* m_content = nullptr;   // holds everything that is rebuilt
    geode::TextInput* m_editInput = nullptr;
    int m_editIndex = -1;                   // which row is being edited, -1 = none
};

}  // namespace sad
