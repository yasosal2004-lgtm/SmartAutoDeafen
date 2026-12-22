#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "../ui/MainPopup.hpp"

using namespace geode::prelude;

class $modify(SadPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        // A round green button like the game's own, with the mod's headphones icon.
        auto sprite = CircleButtonSprite::create(
            CCSprite::create("deafen-icon.png"_spr), CircleBaseColor::Green, CircleBaseSize::Medium
        );
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(SadPauseLayer::onSadOpen));
        button->setID("smart-auto-deafen-button"_spr);

        // The right column of small buttons in the pause menu (named by the Node IDs mod).
        if (auto menu = this->getChildByIDRecursive("right-button-menu")) {
            button->setScale(0.7f);
            button->m_baseScale = 0.7f;
            menu->addChild(button);
            menu->updateLayout();
            return;
        }

        // Fallback if the menu was not found: bottom right corner.
        log::warn("PauseLayer: right-button-menu not found, the button goes to the corner.");
        button->setScale(0.62f);
        button->m_baseScale = 0.62f;
        auto winSize = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        button->setPosition({winSize.width - 32.f, 32.f});
        menu->addChild(button);
        this->addChild(menu);
    }

    void onSadOpen(CCObject*) {
        if (auto popup = sad::MainPopup::create()) {
            popup->show();
        }
    }
};
