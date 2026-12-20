#pragma once

// Small helpers that talk to Geode / Geometry Dash. Everything "smart" lives in src/core.

#include <Geode/Geode.hpp>

#include <optional>
#include <string>
#include <vector>

#include "../core/Core.hpp"

namespace sad {

// ---- mod settings (mod.json) ----
bool modEnabled();
bool deafenInPractice();
bool deafenOnPause();
bool ignoreCheats();                // "Ignore noclip / speedhack"
float undeafenAt();                 // "Undeafen at %", 100 by default

// True while a speedhack changes the speed of the game.
bool speedhackActive();

// ---- the deafen key combination (one or several keys pressed together) ----
// Saved by the "Set" window, not by the Geode settings. PageUp if nothing was recorded yet.
std::vector<core::KeyStroke> deafenCombo();
void saveDeafenCombo(std::vector<core::KeyStroke> const& keys);
// "Ctrl + Shift + D" style text for the window.
std::string comboName(std::vector<core::KeyStroke> const& keys);

// ---- per-level saved config ----
std::string levelKey(GJGameLevel* level);
core::LevelConfig loadConfig(GJGameLevel* level);
void saveConfig(GJGameLevel* level, core::LevelConfig const& cfg);

// ---- level data ----
// All startpos of the level as slots ("From 0", "StartPos 1", ...). Needs a running PlayLayer.
std::vector<core::Slot> scanSlots(PlayLayer* layer);

// The percent the game would show right now, in the chosen mode.
float currentPercent(PlayLayer* layer, core::PercentMode mode);

}  // namespace sad
