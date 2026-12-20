#pragma once

namespace sad::deafen {

// Presses the "deafen key" from the mod settings once (Windows only, no-op elsewhere).
// Discord's "Toggle Deafen" keybind has to be set to the same key.
// Returns false if there is no key set or the platform is not supported.
bool pressToggleKey();

}  // namespace sad::deafen
