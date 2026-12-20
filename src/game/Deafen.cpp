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
    auto bind = deafenKeybind();
    if (!bind) {
        log::warn("No deafen key is set in the Smart Auto Deafen settings.");
        return false;
    }

    // The enumKeyCodes values of Geometry Dash on Windows are Windows virtual-key codes.
    WORD key = static_cast<WORD>(bind->key);

    std::vector<WORD> mods;
    if (bind->modifiers.value & KeyboardModifier::Control) mods.push_back(VK_CONTROL);
    if (bind->modifiers.value & KeyboardModifier::Shift) mods.push_back(VK_SHIFT);
    if (bind->modifiers.value & KeyboardModifier::Alt) mods.push_back(VK_MENU);
    if (bind->modifiers.value & KeyboardModifier::Super) mods.push_back(VK_LWIN);

    // Done on a separate thread so the short "key held" pause never freezes the game.
    std::thread([key, mods]() {
        for (auto mod : mods) send(makeInput(mod, false));
        send(makeInput(key, false));
        Sleep(40);
        send(makeInput(key, true));
        for (auto it = mods.rbegin(); it != mods.rend(); ++it) send(makeInput(*it, true));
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
