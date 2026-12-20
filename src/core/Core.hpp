#pragma once

// Pure C++ logic of Smart Auto Deafen. It does NOT depend on Geode or Geometry Dash,
// so it can be unit-tested on any machine (see tests/).

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sad::core {

// 2.1 percentage = by X position, 2.2 percentage = by time.
enum class PercentMode { V21, V22 };

// Key of the always-present "From 0" row (the level start, not a real startpos).
inline constexpr char const* kFromZeroKey = "from0";

// A run counts as "started from this slot" if its start percent is at least
// the slot's start minus this tolerance (percent points).
inline constexpr float kStartTolerance = 0.15f;

// What the user configured for one slot. Saved per level.
struct SlotConfig {
    bool active = false;                // checkbox "Active"
    float deafenAt = 0.f;               // "Deafen at %"
    std::optional<float> start21;       // manual "Start %" for the 2.1 mode (pencil in Preview)
    std::optional<float> start22;       // manual "Start %" for the 2.2 mode
};

struct LevelConfig {
    PercentMode mode = PercentMode::V21;
    std::map<std::string, SlotConfig> slots;    // key: "from0" or "x:1234"
};

// A slot detected in the level: "From 0", "StartPos 1", "StartPos 2", ...
struct Slot {
    std::string key;
    std::string label;
    float x = 0.f;          // X position of the startpos object
    float auto21 = 0.f;     // percent taken from the startpos (by position)
    float auto22 = 0.f;     // percent taken from the startpos (by time)
};

// A startpos object as found in the level, before it gets a label.
struct RawStartpos {
    float x = 0.f;
    float pct21 = 0.f;
    float pct22 = 0.f;
};

std::string slotKeyForX(float x);

// Builds the slot list: "From 0" first, then every startpos sorted by X as StartPos 1, 2, ...
std::vector<Slot> buildSlots(std::vector<RawStartpos> startposes);

// --- saving / loading -------------------------------------------------------

// Text format, one record per line:
//   v1
//   mode,21
//   <key>,<active 0/1>,<deafenAt>,<start21 or empty>,<start22 or empty>
std::string serialize(LevelConfig const& cfg);
LevelConfig parse(std::string const& text);     // never throws, bad lines are skipped

// --- deafen key combination -------------------------------------------------

// One key of the combination. `vk` is what gets sent to Windows (virtual-key code),
// `key` is Geometry Dash's own key code, only used to show the key's name.
struct KeyStroke {
    int vk = 0;
    int key = 0;
};

// No more keys than this can be recorded in one combination.
inline constexpr size_t kMaxComboKeys = 4;

// Text format: "vk/key;vk/key", for example Ctrl+Shift+D is "17/17;16/16;68/68".
std::string serializeCombo(std::vector<KeyStroke> const& keys);
std::vector<KeyStroke> parseCombo(std::string const& text);   // never throws, bad parts are skipped

// --- decisions --------------------------------------------------------------

float clampPercent(float value);

// Start % taken from the startpos itself.
float autoStart(Slot const& slot, PercentMode mode);

// Start % that is shown and used: the manual value if the user set one, otherwise the automatic one.
float effectiveStart(Slot const& slot, SlotConfig const* cfg, PercentMode mode);

// True if the user typed their own Start % for this slot in this mode.
bool hasManualStart(SlotConfig const* cfg, PercentMode mode);

// Which slot does a run that began at `runStartPercent` belong to?
// It is the slot with the biggest Start % that is not above the run's start.
// Returns -1 only if `slots` is empty.
int matchSlot(std::vector<Slot> const& slots, LevelConfig const& cfg, float runStartPercent);

// Should the deafen key be pressed right now?
bool shouldDeafen(SlotConfig const* cfg, float currentPercent);

// Should we undeafen now (we are deafened since `deafenAt`)? Only if "Undeafen at %" is
// really after the deafen point, otherwise the mod would mute and unmute you at once.
bool shouldUndeafen(float deafenAt, float undeafenAt, float currentPercent);

}  // namespace sad::core
