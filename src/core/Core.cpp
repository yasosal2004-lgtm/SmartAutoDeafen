#include "Core.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <system_error>

namespace sad::core {

namespace {

std::string formatFloat(float value) {
    char buf[40];
    auto res = std::to_chars(buf, buf + sizeof(buf), value);
    if (res.ec != std::errc()) return "0";
    return std::string(buf, res.ptr);
}

std::optional<float> parseFloat(std::string const& text) {
    if (text.empty()) return std::nullopt;
    float value = 0.f;
    auto res = std::from_chars(text.data(), text.data() + text.size(), value);
    if (res.ec != std::errc() || res.ptr != text.data() + text.size()) return std::nullopt;
    if (!std::isfinite(value)) return std::nullopt;
    return value;
}

std::vector<std::string> split(std::string const& text, char sep) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t pos = text.find(sep, start);
        if (pos == std::string::npos) {
            parts.push_back(text.substr(start));
            break;
        }
        parts.push_back(text.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

std::string trim(std::string text) {
    while (!text.empty() && (text.back() == '\r' || text.back() == ' ')) text.pop_back();
    size_t i = 0;
    while (i < text.size() && text[i] == ' ') ++i;
    return text.substr(i);
}

}  // namespace

std::string slotKeyForX(float x) {
    return "x:" + std::to_string(static_cast<long long>(std::llround(x)));
}

std::vector<Slot> buildSlots(std::vector<RawStartpos> startposes) {
    std::stable_sort(startposes.begin(), startposes.end(),
                     [](RawStartpos const& a, RawStartpos const& b) { return a.x < b.x; });

    std::vector<Slot> slots;
    slots.reserve(startposes.size() + 1);

    Slot zero;
    zero.key = kFromZeroKey;
    zero.label = "From 0";
    slots.push_back(zero);

    int number = 1;
    for (auto const& raw : startposes) {
        Slot slot;
        slot.key = slotKeyForX(raw.x);
        slot.label = "StartPos " + std::to_string(number++);
        slot.x = raw.x;
        slot.auto21 = clampPercent(raw.pct21);
        slot.auto22 = clampPercent(raw.pct22);
        slots.push_back(std::move(slot));
    }
    return slots;
}

std::string serialize(LevelConfig const& cfg) {
    std::string out = "v1\n";
    out += cfg.mode == PercentMode::V22 ? "mode,22\n" : "mode,21\n";
    for (auto const& [key, slot] : cfg.slots) {
        out += key;
        out += ',';
        out += slot.active ? '1' : '0';
        out += ',';
        out += formatFloat(slot.deafenAt);
        out += ',';
        if (slot.start21) out += formatFloat(*slot.start21);
        out += ',';
        if (slot.start22) out += formatFloat(*slot.start22);
        out += '\n';
    }
    return out;
}

LevelConfig parse(std::string const& text) {
    LevelConfig cfg;
    for (auto const& rawLine : split(text, '\n')) {
        auto line = trim(rawLine);
        if (line.empty() || line == "v1") continue;

        auto fields = split(line, ',');
        if (fields[0] == "mode") {
            if (fields.size() >= 2 && trim(fields[1]) == "22") cfg.mode = PercentMode::V22;
            continue;
        }
        if (fields.size() < 3 || fields[0].empty()) continue;

        auto deafenAt = parseFloat(trim(fields[2]));
        if (!deafenAt) continue;

        SlotConfig slot;
        slot.active = trim(fields[1]) == "1";
        slot.deafenAt = clampPercent(*deafenAt);
        if (fields.size() >= 4) {
            if (auto v = parseFloat(trim(fields[3]))) slot.start21 = clampPercent(*v);
        }
        if (fields.size() >= 5) {
            if (auto v = parseFloat(trim(fields[4]))) slot.start22 = clampPercent(*v);
        }
        cfg.slots[fields[0]] = slot;
    }
    return cfg;
}

std::string serializeCombo(std::vector<KeyStroke> const& keys) {
    std::string out;
    for (auto const& stroke : keys) {
        if (stroke.vk <= 0) continue;
        if (!out.empty()) out += ';';
        out += std::to_string(stroke.vk) + "/" + std::to_string(stroke.key);
    }
    return out;
}

std::vector<KeyStroke> parseCombo(std::string const& text) {
    std::vector<KeyStroke> keys;
    for (auto const& part : split(text, ';')) {
        auto slash = part.find('/');
        if (slash == std::string::npos) continue;

        int vk = 0;
        int key = 0;
        auto a = std::from_chars(part.data(), part.data() + slash, vk);
        auto b = std::from_chars(part.data() + slash + 1, part.data() + part.size(), key);
        if (a.ec != std::errc() || a.ptr != part.data() + slash) continue;
        if (b.ec != std::errc() || b.ptr != part.data() + part.size()) continue;
        if (vk <= 0 || vk > 255) continue;

        keys.push_back({vk, key});
        if (keys.size() >= kMaxComboKeys) break;
    }
    return keys;
}

float clampPercent(float value) {
    if (!std::isfinite(value)) return 0.f;
    return std::clamp(value, 0.f, 100.f);
}

float autoStart(Slot const& slot, PercentMode mode) {
    return mode == PercentMode::V22 ? slot.auto22 : slot.auto21;
}

bool hasManualStart(SlotConfig const* cfg, PercentMode mode) {
    if (!cfg) return false;
    return mode == PercentMode::V22 ? cfg->start22.has_value() : cfg->start21.has_value();
}

bool sameAsAuto(Slot const& slot, PercentMode mode, float value) {
    // The windows show two decimals, so what looks the same is the same.
    return std::lround(autoStart(slot, mode) * 100.f) == std::lround(value * 100.f);
}

bool hasManualStart(Slot const& slot, SlotConfig const* cfg, PercentMode mode) {
    if (!hasManualStart(cfg, mode)) return false;
    float manual = mode == PercentMode::V22 ? *cfg->start22 : *cfg->start21;
    return !sameAsAuto(slot, mode, manual);
}

float effectiveStart(Slot const& slot, SlotConfig const* cfg, PercentMode mode) {
    if (cfg) {
        auto const& manual = mode == PercentMode::V22 ? cfg->start22 : cfg->start21;
        if (manual) return *manual;
    }
    return autoStart(slot, mode);
}

int matchSlot(std::vector<Slot> const& slots, LevelConfig const& cfg, float runStartPercent) {
    int best = -1;
    float bestStart = -1.f;
    for (size_t i = 0; i < slots.size(); ++i) {
        auto it = cfg.slots.find(slots[i].key);
        SlotConfig const* slotCfg = it == cfg.slots.end() ? nullptr : &it->second;
        float start = slots[i].key == kFromZeroKey ? 0.f : effectiveStart(slots[i], slotCfg, cfg.mode);
        if (start <= runStartPercent + kStartTolerance && start >= bestStart) {
            best = static_cast<int>(i);
            bestStart = start;
        }
    }
    return best;
}

bool shouldDeafen(SlotConfig const* cfg, float currentPercent) {
    if (!cfg || !cfg->active) return false;
    return currentPercent >= cfg->deafenAt;
}

bool shouldUndeafen(float deafenAt, float undeafenAt, float currentPercent) {
    return undeafenAt > deafenAt && currentPercent >= undeafenAt;
}

void SpeedSampler::reset() {
    m_real.clear();
    m_game.clear();
    m_realSum = 0.0;
    m_gameSum = 0.0;
    m_violations = 0;
}

void SpeedSampler::resetAll() {
    this->reset();
    m_detected = false;
}

bool SpeedSampler::add(double realDelta, double gameDelta) {
    if (m_detected) return true;
    if (realDelta <= 0.0) return false;
    if (realDelta > 0.2) {          // the game froze for a moment (loading, alt-tab): not a sample
        this->reset();
        return false;
    }

    constexpr size_t kMaxSamples = 30;
    constexpr size_t kMinSamples = 12;
    constexpr double kSoftTolerance = 0.05;
    constexpr double kHardTolerance = 0.15;
    constexpr int kRequiredViolations = 4;

    m_real.push_back(realDelta);
    m_game.push_back(gameDelta);
    m_realSum += realDelta;
    m_gameSum += gameDelta;

    if (m_real.size() > kMaxSamples) {
        m_realSum -= m_real.front();
        m_gameSum -= m_game.front();
        m_real.pop_front();
        m_game.pop_front();
    }
    if (m_real.size() < kMinSamples || m_realSum <= 0.0) return false;

    double difference = std::abs(m_gameSum / m_realSum - m_expected);
    if (difference > kHardTolerance) m_violations += 2;
    else if (difference > kSoftTolerance) m_violations += 1;
    else m_violations = 0;

    if (m_violations >= kRequiredViolations) m_detected = true;
    return m_detected;
}

}  // namespace sad::core
