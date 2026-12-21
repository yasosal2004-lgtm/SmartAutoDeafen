#pragma once

#include <Geode/Geode.hpp>

#include <chrono>
#include <optional>
#include <string>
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
    void onTick(PlayLayer* layer, float dt);
    void onStop();

    // The game was paused / resumed. Unless "Deafen on pause" is on, pausing undeafens you
    // and resuming deafens you again.
    void onPause();
    void onResume();

    // Something the engine depends on was changed while the attempt is running (Active, Deafen at %,
    // Start %, 2.1/2.2, or a switch in Settings). The running attempt is re-checked right away.
    void onConfigChanged();

    // PlayLayer::destroyPlayer finished. `died`: the player really died.
    // Touching two different hazards without dying means noclip is on.
    void onPlayerHit(bool died, GameObject* object, bool levelEnding);

    // The level's own time warp trigger changed the speed (1 = normal). It is not a speedhack.
    void onTimeWarp(float speed);

    // Why the mod would not deafen right now: "speedhack", "noclip", "Ignore Damage", or "" if all is fine.
    std::string cheatReason() const;

private:
    struct Target {
        float deafenAt = 0.f;
        core::PercentMode mode = core::PercentMode::V21;
    };

    // What the current attempt should do according to the settings, or nothing.
    std::optional<Target> decide(PlayLayer* layer);
    bool cheatDetected() const;
    void updateSpeedCheck(PlayLayer* layer, float dt);
    void resetSpeedCheck(PlayLayer* layer);
    void undeafenNow();     // presses the key if we are deafened

    std::vector<core::Slot> const& slotsFor(PlayLayer* layer);

    bool m_attemptRunning = false;    // an attempt is in progress (between respawn and death/win)
    bool m_armed = false;             // this attempt should deafen at m_deafenAt
    bool m_deafened = false;          // we pressed the key and have not undone it yet
    bool m_finished = false;          // already undeafened at "Undeafen at %", nothing more this attempt
    bool m_paused = false;            // the game is paused right now
    bool m_pauseUndeafened = false;   // we undeafened because of the pause, deafen again on resume
    bool m_noclipSeen = false;        // two different hazards were touched without dying
    bool m_damageIgnored = false;     // the game's "Ignore Damage" option is on
    GameObject* m_firstHitObject = nullptr;   // the first hazard of the attempt (only compared, never used)
    float m_deafenAt = 0.f;
    core::PercentMode m_mode = core::PercentMode::V21;

    // Speedhack check: real time against game time (see core::SpeedSampler).
    core::SpeedSampler m_speed;
    bool m_speedArmed = false;        // the player has moved, so the frames are real gameplay
    float m_speedStartX = 0.f;
    std::optional<std::chrono::steady_clock::time_point> m_lastFrame;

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
