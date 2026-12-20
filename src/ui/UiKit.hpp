#pragma once

// Small UI helpers shared by the three windows.

#include <Geode/Geode.hpp>

#include <optional>
#include <string>

namespace sad::ui {

// 45.3 -> "45.3", 32 -> "32", 12.345 -> "12.35"
inline std::string formatNumber(float value) {
    std::string text = fmt::format("{:.2f}", value);
    if (text.find('.') != std::string::npos) {
        while (!text.empty() && text.back() == '0') text.pop_back();
        if (!text.empty() && text.back() == '.') text.pop_back();
    }
    return text.empty() ? "0" : text;
}

// "45.3" -> 45.3; anything that is not a plain number -> nullopt
inline std::optional<float> parsePercent(std::string const& text) {
    if (text.empty()) return std::nullopt;
    auto result = geode::utils::numFromString<float>(text);
    if (!result) return std::nullopt;
    return result.unwrap();
}

inline cocos2d::CCLabelBMFont* makeLabel(
    std::string const& text, char const* font, float scale,
    cocos2d::CCPoint anchor, cocos2d::CCPoint position
) {
    auto label = cocos2d::CCLabelBMFont::create(text.c_str(), font);
    label->setScale(scale);
    label->setAnchorPoint(anchor);
    label->setPosition(position);
    return label;
}

// A dark list panel with a scroll layer inside and a scrollbar on its right.
// `position` is the bottom-left corner of the list in `parent`'s coordinates.
inline geode::ScrollLayer* addScrollList(
    cocos2d::CCNode* parent, cocos2d::CCPoint position, cocos2d::CCSize size
) {
    using namespace cocos2d;
    using namespace cocos2d::extension;

    auto background = CCScale9Sprite::create("square02b_001.png");
    background->setColor({0, 0, 0});
    background->setOpacity(110);
    background->setContentSize(size);
    background->setAnchorPoint({0.f, 0.f});
    background->setPosition(position);
    parent->addChild(background);

    auto scroll = geode::ScrollLayer::create(size);
    scroll->ignoreAnchorPointForPosition(false);
    scroll->setAnchorPoint({0.f, 0.f});
    scroll->setPosition(position);
    scroll->m_contentLayer->setLayout(geode::ScrollLayer::createDefaultListLayout());
    parent->addChild(scroll);

    auto scrollbar = geode::Scrollbar::create(scroll);
    scrollbar->ignoreAnchorPointForPosition(false);
    scrollbar->setAnchorPoint({0.5f, 0.5f});
    scrollbar->setPosition({position.x + size.width + 12.f, position.y + size.height / 2.f});
    parent->addChild(scrollbar);

    return scroll;
}

// Every other row slightly lighter, so long lists are easier to read.
inline cocos2d::CCLayerColor* makeRowBackground(size_t index, float width, float height) {
    GLubyte alpha = index % 2 == 0 ? 28 : 12;
    return cocos2d::CCLayerColor::create(cocos2d::ccColor4B{255, 255, 255, alpha}, width, height);
}

}  // namespace sad::ui
