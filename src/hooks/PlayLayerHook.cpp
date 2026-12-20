#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "../game/Engine.hpp"

using namespace geode::prelude;

class $modify(SadPlayLayer, PlayLayer) {
    // A level has just been loaded and is about to run.
    void startGame() {
        sad::Engine::get().invalidateCache();
        PlayLayer::startGame();
    }

    // Every attempt (start, respawn after death, restart, practice checkpoint).
    void resetLevel() {
        PlayLayer::resetLevel();
        sad::Engine::get().onAttemptStart(this);
    }

    // Every frame: press the key when the set percent is reached.
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        sad::Engine::get().onTick(this);
    }

    // Paused / resumed (pause button, Escape, or the window losing focus).
    void pauseGame(bool unfocused) {
        PlayLayer::pauseGame(unfocused);
        sad::Engine::get().onPause();
    }

    void resume() {
        PlayLayer::resume();
        sad::Engine::get().onResume();
    }

    // Died: undeafen right away so you can hear your friends.
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (player && player->m_isDead) {
            sad::Engine::get().onStop();
        }
    }

    // Beat the level: undeafen.
    void levelComplete() {
        PlayLayer::levelComplete();
        sad::Engine::get().onStop();
    }

    // Left the level: undeafen and forget the level.
    void onQuit() {
        sad::Engine::get().onLevelChanged();
        PlayLayer::onQuit();
    }
};
