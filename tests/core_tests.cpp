// Plain C++ tests for src/core (no Geode needed).
// Run: cmake -S tests -B tests/build && cmake --build tests/build && ctest --test-dir tests/build --output-on-failure

#include "../src/core/Core.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace sad::core;

static int g_failed = 0;

#define CHECK(cond)                                                                  \
    do {                                                                             \
        if (!(cond)) {                                                               \
            std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond);            \
            ++g_failed;                                                              \
        }                                                                            \
    } while (0)

static bool near(float a, float b) { return std::fabs(a - b) < 0.001f; }

static std::vector<Slot> sampleSlots() {
    // Deliberately unsorted: buildSlots must sort by X.
    return buildSlots({
        {5000.f, 50.f, 48.f},
        {1000.f, 10.f, 9.f},
        {9000.f, 90.f, 91.f},
    });
}

static void testBuildSlots() {
    auto slots = sampleSlots();
    CHECK(slots.size() == 4);
    CHECK(slots[0].key == "from0");
    CHECK(slots[0].label == "From 0");
    CHECK(slots[1].label == "StartPos 1");
    CHECK(slots[1].key == "x:1000");
    CHECK(near(slots[1].auto21, 10.f) && near(slots[1].auto22, 9.f));
    CHECK(slots[2].label == "StartPos 2");
    CHECK(slots[3].label == "StartPos 3");
    CHECK(slots[3].key == "x:9000");

    CHECK(buildSlots({}).size() == 1);  // only "From 0" in a level without startpos
}

static void testSerializeRoundTrip() {
    LevelConfig cfg;
    cfg.mode = PercentMode::V22;
    cfg.slots["from0"] = {true, 32.5f, std::nullopt, std::nullopt};
    cfg.slots["x:1000"] = {false, 68.f, 45.3f, std::nullopt};
    cfg.slots["x:5000"] = {true, 85.f, std::nullopt, 50.25f};

    auto text = serialize(cfg);
    auto back = parse(text);

    CHECK(back.mode == PercentMode::V22);
    CHECK(back.slots.size() == 3);
    CHECK(back.slots["from0"].active);
    CHECK(near(back.slots["from0"].deafenAt, 32.5f));
    CHECK(!back.slots["from0"].start21.has_value());
    CHECK(!back.slots["x:1000"].active);
    CHECK(back.slots["x:1000"].start21.has_value() && near(*back.slots["x:1000"].start21, 45.3f));
    CHECK(!back.slots["x:1000"].start22.has_value());
    CHECK(back.slots["x:5000"].start22.has_value() && near(*back.slots["x:5000"].start22, 50.25f));
}

static void testParseIsTolerant() {
    CHECK(parse("").slots.empty());
    CHECK(parse("garbage").slots.empty());
    CHECK(parse("\n\n\n").slots.empty());

    auto cfg = parse("v1\r\nmode,22\r\nx:10,1,abc,,\r\nx:20,1,50,,\r\n,1,5,,\r\nx:30,1\r\n");
    CHECK(cfg.mode == PercentMode::V22);
    CHECK(cfg.slots.size() == 1);          // only x:20 is valid
    CHECK(cfg.slots.count("x:20") == 1);
    CHECK(cfg.slots["x:20"].active);

    auto wild = parse("x:1,1,9999,-5,nan\n");
    CHECK(near(wild.slots["x:1"].deafenAt, 100.f));   // clamped
    CHECK(near(*wild.slots["x:1"].start21, 0.f));     // clamped
    CHECK(!wild.slots["x:1"].start22.has_value());    // "nan" is rejected
}

static void testEffectiveStart() {
    auto slots = sampleSlots();
    SlotConfig manual;
    manual.start21 = 12.5f;

    CHECK(near(effectiveStart(slots[1], nullptr, PercentMode::V21), 10.f));
    CHECK(near(effectiveStart(slots[1], &manual, PercentMode::V21), 12.5f));
    CHECK(near(effectiveStart(slots[1], &manual, PercentMode::V22), 9.f));   // manual value is per mode
    CHECK(hasManualStart(&manual, PercentMode::V21));
    CHECK(!hasManualStart(&manual, PercentMode::V22));
    CHECK(!hasManualStart(nullptr, PercentMode::V21));
}

static void testMatchSlot() {
    auto slots = sampleSlots();   // starts: 0, 10, 50, 90 (2.1)
    LevelConfig cfg;

    CHECK(matchSlot(slots, cfg, 0.f) == 0);
    CHECK(matchSlot(slots, cfg, 9.8f) == 0);      // clearly before StartPos 1
    CHECK(matchSlot(slots, cfg, 9.9f) == 1);      // 9.9 is within the 0.15 tolerance of 10
    CHECK(matchSlot(slots, cfg, 10.f) == 1);
    CHECK(matchSlot(slots, cfg, 49.95f) == 2);    // within tolerance of 50
    CHECK(matchSlot(slots, cfg, 50.f) == 2);
    CHECK(matchSlot(slots, cfg, 97.f) == 3);
    CHECK(matchSlot({}, cfg, 10.f) == -1);

    // 2.2 mode uses the 2.2 numbers (9 / 48 / 91).
    cfg.mode = PercentMode::V22;
    CHECK(matchSlot(slots, cfg, 9.f) == 1);
    CHECK(matchSlot(slots, cfg, 48.f) == 2);
    CHECK(matchSlot(slots, cfg, 90.f) == 2);      // 91 not reached yet
    CHECK(matchSlot(slots, cfg, 91.f) == 3);

    // A manual Start % moves the slot: StartPos 1 now starts at 20.
    cfg.mode = PercentMode::V21;
    cfg.slots["x:1000"].start21 = 20.f;
    CHECK(matchSlot(slots, cfg, 10.f) == 0);
    CHECK(matchSlot(slots, cfg, 20.f) == 1);
}

static void testShouldDeafen() {
    SlotConfig cfg;
    cfg.active = true;
    cfg.deafenAt = 60.f;

    CHECK(!shouldDeafen(&cfg, 59.99f));
    CHECK(shouldDeafen(&cfg, 60.f));
    CHECK(shouldDeafen(&cfg, 100.f));
    CHECK(!shouldDeafen(nullptr, 100.f));

    cfg.active = false;
    CHECK(!shouldDeafen(&cfg, 100.f));
}

void testCombo() {
    using sad::core::KeyStroke;

    std::vector<KeyStroke> keys = {{17, 17}, {16, 16}, {68, 68}};
    auto text = sad::core::serializeCombo(keys);
    CHECK(text == "17/17;16/16;68/68");

    auto back = sad::core::parseCombo(text);
    CHECK(back.size() == 3);
    CHECK(back[2].vk == 68 && back[2].key == 68);

    CHECK(sad::core::parseCombo("").empty());
    CHECK(sad::core::parseCombo("garbage;1;/;x/y;999/1;0/0").empty());
    CHECK(sad::core::parseCombo("33/33;oops;34/34").size() == 2);
    CHECK(sad::core::parseCombo("1/1;2/2;3/3;4/4;5/5;6/6").size() == sad::core::kMaxComboKeys);
}

void testShouldUndeafen() {
    CHECK(!sad::core::shouldUndeafen(40.f, 100.f, 99.9f));
    CHECK(sad::core::shouldUndeafen(40.f, 100.f, 100.f));
    CHECK(sad::core::shouldUndeafen(40.f, 80.f, 85.f));
    CHECK(!sad::core::shouldUndeafen(40.f, 40.f, 90.f));    // not after the deafen point
    CHECK(!sad::core::shouldUndeafen(60.f, 30.f, 90.f));
}

void testSpeedSampler() {
    using sad::core::SpeedSampler;
    constexpr double frame = 1.0 / 60.0;

    // Normal speed, even with a bit of jitter: never detected.
    SpeedSampler normal;
    for (int i = 0; i < 600; ++i) {
        double jitter = (i % 2 == 0 ? 1.02 : 0.98);
        CHECK(!normal.add(frame * jitter, frame * jitter));
    }

    // Game runs twice as fast as the wall clock: detected.
    SpeedSampler fast;
    bool seen = false;
    for (int i = 0; i < 100 && !seen; ++i) seen = fast.add(frame, frame * 2.0);
    CHECK(seen);
    CHECK(fast.detected());
    fast.resetAll();
    CHECK(!fast.detected());

    // Slow motion (0.5x) is detected too.
    SpeedSampler slow;
    seen = false;
    for (int i = 0; i < 100 && !seen; ++i) seen = slow.add(frame, frame * 0.5);
    CHECK(seen);

    // A time warp trigger that the level itself uses is expected, not a speedhack.
    SpeedSampler warp;
    warp.setExpected(0.5);
    for (int i = 0; i < 300; ++i) CHECK(!warp.add(frame, frame * 0.5));

    // A long freeze (loading screen) is ignored and the samples are dropped.
    SpeedSampler freeze;
    for (int i = 0; i < 50; ++i) freeze.add(frame, frame);
    CHECK(!freeze.add(3.0, 0.016));
    for (int i = 0; i < 100; ++i) CHECK(!freeze.add(frame, frame));
}

void testManualSameAsAuto() {
    using namespace sad::core;
    Slot slot;
    slot.auto21 = 22.62f;
    slot.auto22 = 23.1f;
    SlotConfig cfg;
    cfg.start21 = 22.62f;
    CHECK(!hasManualStart(slot, &cfg, PercentMode::V21));   // typed back the same number
    cfg.start21 = 22.621f;
    CHECK(!hasManualStart(slot, &cfg, PercentMode::V21));   // same when shown with two decimals
    cfg.start21 = 25.f;
    CHECK(hasManualStart(slot, &cfg, PercentMode::V21));
    CHECK(!hasManualStart(slot, &cfg, PercentMode::V22));
}

int main() {
    testBuildSlots();
    testSerializeRoundTrip();
    testParseIsTolerant();
    testEffectiveStart();
    testMatchSlot();
    testShouldDeafen();
    testCombo();
    testShouldUndeafen();
    testSpeedSampler();
    testManualSameAsAuto();

    if (g_failed) {
        std::printf("%d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
