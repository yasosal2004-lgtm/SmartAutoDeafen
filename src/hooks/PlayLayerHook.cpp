#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "../game/Engine.hpp"

using namespace geode::prelude;

class $modify(SadPlayLayer, PlayLayer) {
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
        sad::Engine::get().onTick(this, dt);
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
        if (!player) return;

        bool died = player->m_isDead;
        sad::Engine::get().onPlayerHit();
        if (died) {
            sad::Engine::get().onStop();
        }
    }

    // The level's own time warp trigger. Its speed is expected, not a speedhack.
    void updateTimeWarp(float timeWarp) {
        PlayLayer::updateTimeWarp(timeWarp);
        sad::Engine::get().onTimeWarp(timeWarp);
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
