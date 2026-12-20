#include "GameApi.hpp"

#include <cmath>

#include "Engine.hpp"

using namespace geode::prelude;

namespace sad {

// ---------------- settings ----------------

bool modEnabled() {
    return Mod::get()->getSettingValue<bool>("mod-enabled");
}

bool deafenInPractice() {
    return Mod::get()->getSettingValue<bool>("deafen-in-practice");
}

bool deafenOnPause() {
    return Mod::get()->getSettingValue<bool>("deafen-on-pause");
}

bool ignoreCheats() {
    return Mod::get()->getSettingValue<bool>("ignore-cheats");
}

float undeafenAt() {
    auto value = static_cast<float>(Mod::get()->getSettingValue<double>("undeafen-at"));
    return core::clampPercent(value);
}

bool speedhackActive() {
    // Speedhack mods change the time scale of the scheduler. 1 is normal speed.
    auto director = CCDirector::get();
    auto scheduler = director ? director->getScheduler() : nullptr;
    return scheduler && std::fabs(scheduler->getTimeScale() - 1.f) > 0.001f;
}

std::vector<core::KeyStroke> deafenCombo() {
    auto keys = core::parseCombo(Mod::get()->getSavedValue<std::string>("deafen-combo", ""));
    // 33 is PageUp, both as a Windows virtual-key code and as a Geometry Dash key code.
    if (keys.empty()) keys.push_back({33, 33});
    return keys;
}

void saveDeafenCombo(std::vector<core::KeyStroke> const& keys) {
    Mod::get()->setSavedValue<std::string>("deafen-combo", core::serializeCombo(keys));
}

std::string comboName(std::vector<core::KeyStroke> const& keys) {
    std::string out;
    for (auto const& stroke : keys) {
        if (!out.empty()) out += " + ";
        out += Keybind(static_cast<enumKeyCodes>(stroke.key), KeyboardModifier::None).toString();
    }
    return out.empty() ? "not set" : out;
}

// ---------------- per-level config ----------------

std::string levelKey(GJGameLevel* level) {
    if (!level) return "level-unknown";
    int id = level->m_levelID.value();
    if (id > 0) return fmt::format("level-{}", id);
    // Local / unpublished levels have no online ID, the name is the best we have.
    return fmt::format("local-{}", std::string(level->m_levelName));
}

core::LevelConfig loadConfig(GJGameLevel* level) {
    auto text = Mod::get()->getSavedValue<std::string>("cfg-" + levelKey(level), "");
    return core::parse(text);
}

void saveConfig(GJGameLevel* level, core::LevelConfig const& cfg) {
    Mod::get()->setSavedValue<std::string>("cfg-" + levelKey(level), core::serialize(cfg));
    // The attempt that is running right now must notice the change (for example Active turned on).
    Engine::get().onConfigChanged();
}

// ---------------- level data ----------------

std::vector<core::Slot> scanSlots(PlayLayer* layer) {
    std::vector<core::RawStartpos> found;

    if (layer && layer->m_objects && layer->m_levelLength > 0.f) {
        float levelLength = layer->m_levelLength;
        float levelTime = layer->timeForPos({levelLength, 0.f}, 0, 0, true, 0);

        for (auto obj : CCArrayExt<CCObject*>(layer->m_objects)) {
            auto startPos = typeinfo_cast<StartPosObject*>(obj);
            if (!startPos) continue;

            float x = startPos->getPositionX();
            float startTime = layer->timeForPos({x, 0.f}, 0, 0, true, 0);

            core::RawStartpos raw;
            raw.x = x;
            raw.pct21 = x / levelLength * 100.f;                              // by position
            raw.pct22 = levelTime > 0.f ? startTime / levelTime * 100.f : 0.f; // by time
            found.push_back(raw);
        }
    }
    return core::buildSlots(std::move(found));
}

float currentPercent(PlayLayer* layer, core::PercentMode mode) {
    if (!layer) return 0.f;
    if (mode == core::PercentMode::V22) return layer->getCurrentPercent();
    if (!layer->m_player1 || layer->m_levelLength <= 0.f) return 0.f;
    return core::clampPercent(layer->m_player1->getPositionX() / layer->m_levelLength * 100.f);
}

}  // namespace sad
