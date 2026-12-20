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
std::optional<geode::Keybind> deafenKeybind();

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
