#include "Engine.hpp"

#include "Deafen.hpp"
#include "GameApi.hpp"

using namespace geode::prelude;

namespace sad {

Engine& Engine::get() {
    static Engine instance;
    return instance;
}

void Engine::onLevelChanged() {
    onStop();
    m_paused = false;
    this->invalidateCache();
}

void Engine::invalidateCache() {
    m_slots.clear();
    m_slotsValid = false;
    m_slotsLayer = nullptr;
    m_slotsLevel = nullptr;
}

std::vector<core::Slot> const& Engine::slotsFor(PlayLayer* layer) {
    // A different PlayLayer or level than the cached one means the cache is stale.
    if (m_slotsValid && (m_slotsLayer != layer || m_slotsLevel != layer->m_level)) {
        this->invalidateCache();
    }
    if (!m_slotsValid) {
        m_slots = scanSlots(layer);
        // Objects are loaded in stages. Only trust the scan once the level has objects.
        m_slotsValid = layer->m_objects && layer->m_objects->count() > 0;
        m_slotsLayer = layer;
        m_slotsLevel = layer->m_level;
    }
    return m_slots;
}

void Engine::onAttemptStart(PlayLayer* layer) {
    onStop();   // the previous attempt may have left us deafened
    m_paused = false;   // a restart from the pause menu also ends the pause

    if (!layer || !modEnabled()) return;

    auto* level = layer->m_level;
    if (!level || level->isPlatformer()) return;   // platformer levels have no percent
    if (layer->m_isPracticeMode && !deafenInPractice()) return;

    auto cfg = loadConfig(level);
    auto const& slots = slotsFor(layer);

    float startPercent = currentPercent(layer, cfg.mode);
    int index = core::matchSlot(slots, cfg, startPercent);
    if (index < 0) return;

    auto it = cfg.slots.find(slots[index].key);
    if (it == cfg.slots.end() || !it->second.active) return;   // this startpos is not set up

    m_deafenAt = it->second.deafenAt;
    m_mode = cfg.mode;
    m_armed = true;
}

void Engine::onTick(PlayLayer* layer) {
    if (!m_armed || m_deafened || m_paused || !layer) return;
    if (layer->m_levelEndAnimationStarted) return;
    if (layer->m_player1 && layer->m_player1->m_isDead) return;

    if (currentPercent(layer, m_mode) >= m_deafenAt) {
        // Only remember the deafen if the key was really pressed.
        m_deafened = deafen::pressToggleKey();
        m_armed = false;
    }
}

void Engine::onStop() {
    if (m_deafened) {
        deafen::pressToggleKey();
        m_deafened = false;
    }
    m_armed = false;
    m_pauseUndeafened = false;   // already undeafened by the pause, nothing to restore
}

void Engine::onPause() {
    m_paused = true;
    if (deafenOnPause()) return;    // the user wants to stay deafened in the pause menu

    if (m_deafened) {
        deafen::pressToggleKey();
        m_deafened = false;
        m_pauseUndeafened = true;
    }
}

void Engine::onResume() {
    m_paused = false;
    if (m_pauseUndeafened) {
        m_pauseUndeafened = false;
        // Only remember the deafen if the key was really pressed.
        m_deafened = deafen::pressToggleKey();
    }
}

}  // namespace sad
