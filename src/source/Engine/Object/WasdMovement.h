#pragma once

#include "Data/GameConfig/GameConfigConstants.h"

// WASD keyboard movement ([Render] WasdMovement, the "WASD movement" checkbox of the options window).
// On, W/A/S/D walk the hero relative to the camera yaw, and the single-letter hotkeys they would
// otherwise press (A master tree, D commands, S personal shop, W item slot) need Shift held. Off by
// default; a build that wants it on for new players sets MU_DEFAULT_WASD_MOVEMENT.
namespace Engine::Characters
{
namespace Detail
{
inline bool s_wasdMovement = CfgDefaults::CfgDefaultWasdMovement;
} // namespace Detail

[[nodiscard]] inline bool WasdMovementEnabled()
{
    return Detail::s_wasdMovement;
}

inline void SetWasdMovementEnabled(bool enabled)
{
    Detail::s_wasdMovement = enabled;
}

// Whether a W/A/S/D letter hotkey runs: always with WASD movement off; with it on, only while Shift
// is held (the hero does not walk then), so no hotkey is lost to the movement keys.
[[nodiscard]] constexpr bool WasdLetterHotkeyAllowed(bool wasdMovement, bool shiftHeld)
{
    return !wasdMovement || shiftHeld;
}

// WasdLetterHotkeyAllowed with the option and the Shift key as they are now (WasdWalk.cpp).
[[nodiscard]] bool WasdLetterHotkeyAllowedNow();
} // namespace Engine::Characters
