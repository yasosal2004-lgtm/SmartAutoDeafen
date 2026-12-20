#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "../ui/MainPopup.hpp"

using namespace geode::prelude;

class $modify(SadPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        // A small button in the bottom right corner of the pause screen.
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});

        auto sprite = ButtonSprite::create("Auto Deafen", 0, 0, "goldFont.fnt", "GJ_button_01.png", 0.f, 0.6f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(SadPauseLayer::onSadOpen));

        auto winSize = CCDirector::get()->getWinSize();
        button->setPosition({winSize.width - 70.f, 26.f});
        button->setID("smart-auto-deafen-button"_spr);

        menu->addChild(button);
        this->addChild(menu);
    }

    void onSadOpen(CCObject*) {
        if (auto popup = sad::MainPopup::create()) {
            popup->show();
        }
    }
};
