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
    background->setOpacity(80);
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

    // Frame around the list, drawn over the rows' edges.
    constexpr float kFramePad = 4.f;
    auto frame = CCScale9Sprite::create("list-border.png"_spr);
    frame->setContentSize({size.width + kFramePad * 2.f, size.height + kFramePad * 2.f});
    frame->setAnchorPoint({0.f, 0.f});
    frame->setPosition({position.x - kFramePad, position.y - kFramePad});
    parent->addChild(frame, 5);

    auto scrollbar = geode::Scrollbar::create(scroll);
    scrollbar->ignoreAnchorPointForPosition(false);
    scrollbar->setAnchorPoint({0.5f, 0.5f});
    scrollbar->setPosition({position.x + size.width + 16.f, position.y + size.height / 2.f});
    parent->addChild(scrollbar);

    return scroll;
}

// The two brown colors of Geometry Dash's own lists (level list, leaderboards).
inline cocos2d::CCLayerColor* makeRowBackground(size_t index, float width, float height) {
    auto color = index % 2 == 0 ? cocos2d::ccColor4B{161, 88, 44, 255} : cocos2d::ccColor4B{194, 114, 62, 255};
    return cocos2d::CCLayerColor::create(color, width, height);
}

// The round "i" button of the game. Opens a normal GD alert with the text.
inline CCMenuItemSpriteExtra* makeInfoButton(std::string title, std::string text) {
    auto button = geode::cocos::CCMenuItemExt::createSpriteExtra(
        cocos2d::CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png"),
        [title = std::move(title), text = std::move(text)](auto) {
            FLAlertLayer::create(title.c_str(), text, "OK")->show();
        }
    );
    button->setScale(0.55f);
    button->m_baseScale = 0.55f;
    return button;
}

// A dark rounded box, like the ones the game puts behind values.
inline cocos2d::extension::CCScale9Sprite* makeValueBox(cocos2d::CCSize size, cocos2d::CCPoint center) {
    auto box = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
    box->setColor({0, 0, 0});
    box->setOpacity(90);
    box->setContentSize(size);
    box->setPosition(center);
    return box;
}

}  // namespace sad::ui
