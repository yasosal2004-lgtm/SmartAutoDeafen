#include "Engine.hpp"

#include "Deafen.hpp"
#include "GameApi.hpp"

#include <cmath>

using namespace geode::prelude;

namespace sad {

Engine& Engine::get() {
    static Engine instance;
    return instance;
}

void Engine::onLevelChanged() {
    onStop();
    m_paused = false;
    m_noclipSeen = false;
    m_damageIgnored = false;
    m_firstHitObject = nullptr;
    m_speed.resetAll();
    m_speed.setExpected(1.0);
    m_lastFrame.reset();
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

std::string Engine::cheatReason() const {
    if (m_speed.detected()) return "speedhack";
    if (m_noclipSeen) return "noclip";
    if (m_damageIgnored) return "Ignore Damage";
    return "";
}

bool Engine::cheatDetected() const {
    return ignoreCheats() && !this->cheatReason().empty();
}

void Engine::resetSpeedCheck(PlayLayer* layer) {
    m_speed.reset();
    m_lastFrame.reset();
    m_speedArmed = false;
    m_speedStartX = (layer && layer->m_player1) ? layer->m_player1->getPositionX() : 0.f;
}

void Engine::updateSpeedCheck(PlayLayer* layer, float dt) {
    auto now = std::chrono::steady_clock::now();

    // The first frames of an attempt are not real gameplay yet: wait until the player has moved.
    if (!m_speedArmed) {
        float moved = std::fabs(layer->m_player1->getPositionX() - m_speedStartX);
        if (moved >= 5.f) {
            m_speedArmed = true;
            m_speed.reset();
        }
        m_lastFrame = now;
        return;
    }

    if (m_lastFrame) {
        std::chrono::duration<double> elapsed = now - *m_lastFrame;
        if (m_speed.add(elapsed.count(), static_cast<double>(dt)) && ignoreCheats()) {
            log::info("Speedhack detected, Smart Auto Deafen will not deafen this attempt.");
        }
    }
    m_lastFrame = now;
}

std::optional<Engine::Target> Engine::decide(PlayLayer* layer) {
    if (!layer || !modEnabled()) return std::nullopt;
    if (layer->m_ignoreDamage) m_damageIgnored = true;

    auto* level = layer->m_level;
    if (!level || level->isPlatformer()) return std::nullopt;   // platformer levels have no percent
    if (layer->m_isPracticeMode && !deafenInPractice()) return std::nullopt;
    if (cheatDetected()) return std::nullopt;

    auto cfg = loadConfig(level);
    auto const& slots = slotsFor(layer);

    float startPercent = cfg.mode == core::PercentMode::V22 ? m_start22 : m_start21;
    int index = core::matchSlot(slots, cfg, startPercent);
    if (index < 0) return std::nullopt;

    auto it = cfg.slots.find(slots[index].key);
    if (it == cfg.slots.end() || !it->second.active) return std::nullopt;   // this startpos is not set up

    return Target{it->second.deafenAt, cfg.mode};
}

void Engine::undeafenNow() {
    if (m_deafened) {
        deafen::pressToggleKey();
        m_deafened = false;
    }
}

void Engine::onAttemptStart(PlayLayer* layer) {
    onStop();   // the previous attempt may have left us deafened
    m_paused = false;   // a restart from the pause menu also ends the pause
    m_finished = false;

    // A new attempt starts clean: the checks begin again.
    m_noclipSeen = false;
    m_firstHitObject = nullptr;
    m_damageIgnored = false;
    m_speed.resetAll();
    this->resetSpeedCheck(layer);
    if (!layer) return;

    m_start21 = currentPercent(layer, core::PercentMode::V21);
    m_start22 = currentPercent(layer, core::PercentMode::V22);
    m_attemptRunning = true;

    if (auto target = decide(layer)) {
        m_deafenAt = target->deafenAt;
        m_mode = target->mode;
        m_armed = true;
    }
}

void Engine::onTick(PlayLayer* layer, float dt) {
    if (!layer || !m_attemptRunning || m_paused || m_finished) return;
    if (layer->m_levelEndAnimationStarted) return;
    if (!layer->m_player1 || layer->m_player1->m_isDead) return;

    if (layer->m_ignoreDamage) m_damageIgnored = true;
    this->updateSpeedCheck(layer, dt);

    // Noclip or speedhack showed up in the middle of the attempt.
    if (cheatDetected()) {
        this->undeafenNow();
        m_armed = false;
        return;
    }

    float percent = currentPercent(layer, m_mode);

    if (m_deafened) {
        if (core::shouldUndeafen(m_deafenAt, undeafenAt(), percent)) {
            this->undeafenNow();
            m_finished = true;
        }
        return;
    }

    if (m_armed && percent >= m_deafenAt) {
        // Only remember the deafen if the key was really pressed.
        m_deafened = deafen::pressToggleKey();
        m_armed = false;
    }
}

void Engine::onStop() {
    this->undeafenNow();
    m_armed = false;
    m_attemptRunning = false;
    m_pauseUndeafened = false;   // already undeafened by the pause, nothing to restore
}

void Engine::onPause() {
    m_paused = true;
    m_speed.reset();      // a paused game is not a speedhack
    m_lastFrame.reset();
    if (deafenOnPause()) return;    // the user wants to stay deafened in the pause menu

    if (m_deafened) {
        deafen::pressToggleKey();
        m_deafened = false;
        m_pauseUndeafened = true;
    }
}

void Engine::onResume() {
    m_paused = false;
    m_speed.reset();
    m_lastFrame.reset();
    if (m_pauseUndeafened) {
        m_pauseUndeafened = false;
        // Only remember the deafen if the key was really pressed.
        m_deafened = deafen::pressToggleKey();
    }
}

void Engine::onConfigChanged() {
    auto layer = PlayLayer::get();
    if (!layer || !m_attemptRunning || m_finished) return;

    auto target = decide(layer);
    if (!target) {
        // This attempt is not supposed to deafen any more: give the sound back.
        this->undeafenNow();
        m_pauseUndeafened = false;
        m_armed = false;
    }
    else {
        m_deafenAt = target->deafenAt;
        m_mode = target->mode;

        bool deafenedNow = m_deafened || m_pauseUndeafened;
        if (!deafenedNow) {
            // Turned on after the point was passed: onTick deafens on the next frame.
            m_armed = true;
        }
        else if (currentPercent(layer, m_mode) < m_deafenAt) {
            // The point was moved ahead of us: wait for it again.
            this->undeafenNow();
            m_pauseUndeafened = false;
            m_armed = true;
        }
    }

    // "Deafen on pause" was switched while the pause menu is open.
    if (m_paused) {
        if (!deafenOnPause() && m_deafened) {
            deafen::pressToggleKey();
            m_deafened = false;
            m_pauseUndeafened = true;
        }
        else if (deafenOnPause() && m_pauseUndeafened) {
            m_pauseUndeafened = false;
            m_deafened = deafen::pressToggleKey();
        }
    }
}

void Engine::onPlayerHit(bool died, GameObject* object, bool levelEnding) {
    m_speed.reset();    // death and respawn break the rhythm of the frames
    m_lastFrame.reset();

    // The game may call destroyPlayer once without a kill, so the first hazard is not enough.
    // Touching a second, different hazard and still living means noclip (same idea as Blitzkrieg Tracker).
    if (!m_firstHitObject) m_firstHitObject = object;
    if (!m_noclipSeen && !died && !levelEnding && m_firstHitObject != object) {
        m_noclipSeen = true;
        if (ignoreCheats()) log::info("Noclip detected, Smart Auto Deafen will not deafen this attempt.");
    }
}

void Engine::onTimeWarp(float speed) {
    m_speed.setExpected(static_cast<double>(speed));
    m_speed.reset();
    m_lastFrame.reset();
}

}  // namespace sad
