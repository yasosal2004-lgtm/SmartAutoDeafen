#include "PlainInput.hpp"

using namespace geode::prelude;

namespace sad::ui {

PlainInput* PlainInput::create(float width, std::string placeholder, char const* font) {
    auto ret = new PlainInput();
    if (ret->initWithWidth(width, std::move(placeholder), font)) {
        ret->autorelease();
        ret->schedule(schedule_selector(PlainInput::dropSelection));
        return ret;
    }
    delete ret;
    return nullptr;
}

bool PlainInput::rightClick(float, float) {
    return false;   // no menu
}

void PlainInput::ccTouchMoved(CCTouch*, CCEvent*) {
    // Dragging over the text would select it: do nothing.
}

void PlainInput::dropSelection(float) {
    if (!this->getSelectedText().empty()) {
        this->setCursorPos(this->getCursorPos());
    }
}

}  // namespace sad::ui
