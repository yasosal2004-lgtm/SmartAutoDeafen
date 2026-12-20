#pragma once

#include <Geode/Geode.hpp>

#include <functional>

namespace sad {

// "Settings" window: Mod enabled, Deafen in practice, Deafen on pause, Ignore noclip / speedhack, Undeafen at %, and the "Edit" button that opens Preview.
class SettingsPopup : public geode::Popup {
public:
    // `onPercentsChanged` is called when the Preview window changed a Start %.
    static SettingsPopup* create(std::function<void()> onPercentsChanged);

protected:
    bool init(std::function<void()> onPercentsChanged);

    void onToggle(cocos2d::CCObject* sender);
    void onEdit(cocos2d::CCObject*);

private:
    std::function<void()> m_onPercentsChanged;
};

}  // namespace sad
