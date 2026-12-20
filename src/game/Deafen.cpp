#include "Deafen.hpp"

#include <Geode/Geode.hpp>

#include "GameApi.hpp"

#ifdef GEODE_IS_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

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

void send(INPUT in) {
    SendInput(1, &in, sizeof(INPUT));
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

    // Done on a separate thread so the short "key held" pause never freezes the game.
    std::thread([keys]() {
        for (auto vk : keys) send(makeInput(vk, false));
        Sleep(40);
        for (auto it = keys.rbegin(); it != keys.rend(); ++it) send(makeInput(*it, true));
    }).detach();

    return true;
}

#else

bool pressToggleKey() {
    log::warn("Smart Auto Deafen can only press the deafen key on Windows.");
    return false;
}

#endif

}  // namespace sad::deafen
