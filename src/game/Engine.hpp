#pragma once

#include <Geode/Geode.hpp>

#include <vector>

#include "../core/Core.hpp"

namespace sad {

// Decides when to press the deafen key during a level.
//
//   attempt starts -> onAttemptStart()  : finds which startpos this run is from, arms the mod
//   every frame    -> onTick()          : presses the key once when the set percent is reached
//   death / win / quit -> onStop()      : presses the key again (undeafen) if we deafened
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

private:
    std::vector<core::Slot> const& slotsFor(PlayLayer* layer);

    bool m_armed = false;       // this attempt should deafen at m_deafenAt
    bool m_deafened = false;    // we pressed the key and have not undone it yet
    bool m_paused = false;      // the game is paused right now
    bool m_pauseUndeafened = false;   // we undeafened because of the pause, deafen again on resume
    float m_deafenAt = 0.f;
    core::PercentMode m_mode = core::PercentMode::V21;

    // Cache of the level's startpos: scanning every object on each death would be slow.
    // It is only valid for the PlayLayer and level it was built for.
    std::vector<core::Slot> m_slots;
    bool m_slotsValid = false;
    PlayLayer* m_slotsLayer = nullptr;
    GJGameLevel* m_slotsLevel = nullptr;
};

}  // namespace sad
