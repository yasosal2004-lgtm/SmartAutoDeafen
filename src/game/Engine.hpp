#pragma once

#include <Geode/Geode.hpp>

#include <optional>
#include <vector>

#include "../core/Core.hpp"

namespace sad {

// Decides when to press the deafen key during a level.
//
//   attempt starts -> onAttemptStart()  : finds which startpos this run is from, arms the mod
//   every frame    -> onTick()          : deafens at "Deafen at %", undeafens at "Undeafen at %"
//   death / win / quit -> onStop()      : undeafens if we deafened
//   settings or config changed -> onConfigChanged() : re-checks the current attempt
//
// Discord's deafen is a toggle, so the engine remembers whether *it* deafened you.
class Engine {
public:
    static Engine& get();

    // The player left the level: undeafen and forget everything about it.
    void onLevelChanged();

    // A level is starting: drop the startpos cache (it is rebuilt on the next attempt).
    // Does NOT disarm, the first attempt may already have been armed before this is called.
    void invalidateCache();

    void onAttemptStart(PlayLayer* layer);
    void onTick(PlayLayer* layer);
    void onStop();

    // The game was paused / resumed. Unless "Deafen on pause" is on, pausing undeafens you
    // and resuming deafens you again.
    void onPause();
    void onResume();

    // Something the engine depends on was changed while the attempt is running (Active, Deafen at %,
    // Start %, 2.1/2.2, or a switch in Settings). The running attempt is re-checked right away.
    void onConfigChanged();

    // PlayLayer::destroyPlayer finished: did the player really die?
    // A hit that does not kill means noclip is probably on.
    void onPlayerHit(bool died);

private:
    struct Target {
        float deafenAt = 0.f;
        core::PercentMode mode = core::PercentMode::V21;
    };

    // What the current attempt should do according to the settings, or nothing.
    std::optional<Target> decide(PlayLayer* layer);
    bool cheatDetected() const;
    void undeafenNow();     // presses the key if we are deafened

    std::vector<core::Slot> const& slotsFor(PlayLayer* layer);

    bool m_attemptRunning = false;    // an attempt is in progress (between respawn and death/win)
    bool m_armed = false;             // this attempt should deafen at m_deafenAt
    bool m_deafened = false;          // we pressed the key and have not undone it yet
    bool m_finished = false;          // already undeafened at "Undeafen at %", nothing more this attempt
    bool m_paused = false;            // the game is paused right now
    bool m_pauseUndeafened = false;   // we undeafened because of the pause, deafen again on resume
    bool m_noclipSeen = false;        // a hit did not kill: noclip is probably on
    float m_deafenAt = 0.f;
    core::PercentMode m_mode = core::PercentMode::V21;

    // Where this attempt started, in both modes (the mode can be switched while playing).
    float m_start21 = 0.f;
    float m_start22 = 0.f;

    // Cache of the level's startpos: scanning every object on each death would be slow.
    // It is only valid for the PlayLayer and level it was built for.
    std::vector<core::Slot> m_slots;
    bool m_slotsValid = false;
    PlayLayer* m_slotsLayer = nullptr;
    GJGameLevel* m_slotsLevel = nullptr;
};

}  // namespace sad
