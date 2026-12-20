#include "Deafen.hpp"

#include <Geode/Geode.hpp>

#include "GameApi.hpp"

#ifdef GEODE_IS_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>
#endif

using namespace geode::prelude;

namespace sad::deafen {

#ifdef GEODE_IS_WINDOWS

namespace {

bool isExtendedKey(WORD vk) {
    switch (vk) {
        case VK_PRIOR: case VK_NEXT: case VK_END: case VK_HOME:
        case VK_LEFT: case VK_UP: case VK_RIGHT: case VK_DOWN:
        case VK_INSERT: case VK_DELETE: case VK_DIVIDE: case VK_NUMLOCK:
        case VK_RCONTROL: case VK_RMENU:
            return true;
        default:
            return false;
    }
}

INPUT makeInput(WORD vk, bool release) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
    in.ki.dwFlags = (release ? KEYEVENTF_KEYUP : 0) | (isExtendedKey(vk) ? KEYEVENTF_EXTENDEDKEY : 0);
    return in;
}

// All keys go to Windows in ONE call, so a combination is pressed (almost) at the same moment.
void sendAll(std::vector<WORD> const& keys, bool release) {
    std::vector<INPUT> inputs;
    inputs.reserve(keys.size());
    if (release) {
        for (auto it = keys.rbegin(); it != keys.rend(); ++it) inputs.push_back(makeInput(*it, true));
    }
    else {
        for (auto vk : keys) inputs.push_back(makeInput(vk, false));
    }
    SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
}

// One long-living worker thread. Starting a new thread for every press cost time, this one is
// already waiting and reacts at once. Presses are done one after another, in order.
std::mutex g_mutex;
std::condition_variable g_wake;
std::deque<std::vector<WORD>> g_queue;
bool g_workerStarted = false;

void workerLoop() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    for (;;) {
        std::vector<WORD> keys;
        {
            std::unique_lock lock(g_mutex);
            g_wake.wait(lock, [] { return !g_queue.empty(); });
            keys = std::move(g_queue.front());
            g_queue.pop_front();
        }
        sendAll(keys, false);
        Sleep(20);   // the key is held a moment so Discord surely sees it
        sendAll(keys, true);
    }
}

}  // namespace

bool pressToggleKey() {
    // All keys of the combination are pressed together, held for a moment, then released.
    auto combo = deafenCombo();
    std::vector<WORD> keys;
    for (auto const& stroke : combo) {
        if (stroke.vk > 0 && stroke.vk <= 255) keys.push_back(static_cast<WORD>(stroke.vk));
    }
    if (keys.empty()) {
        log::warn("No deafen key is set in Smart Auto Deafen.");
        return false;
    }

    {
        std::lock_guard lock(g_mutex);
        if (!g_workerStarted) {
            std::thread(workerLoop).detach();
            g_workerStarted = true;
        }
        g_queue.push_back(std::move(keys));
    }
    g_wake.notify_one();
    return true;
}

#else

bool pressToggleKey() {
    log::warn("Smart Auto Deafen can only press the deafen key on Windows.");
    return false;
}

#endif

}  // namespace sad::deafen
