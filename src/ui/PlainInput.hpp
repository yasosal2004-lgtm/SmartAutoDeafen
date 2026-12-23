#pragma once

#include <Geode/Geode.hpp>

namespace sad::ui {

// Geode's text input without the extras: no right-click menu (Select All, Clear, Copy...),
// and no text selection at all (double / triple click, dragging, Ctrl+A, Shift+arrows).
// Only the cursor and typing are left.
class PlainInput : public geode::TextInput {
public:
    static PlainInput* create(float width, std::string placeholder, char const* font = "bigFont.fnt");

    bool rightClick(float x, float y) override;
    void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;

private:
    // Called every frame: any selection that appeared (for example by a double click) is removed at once.
    void dropSelection(float);
};

}  // namespace sad::ui
