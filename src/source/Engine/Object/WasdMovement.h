#pragma once

#include "Data/GameConfig/GameConfigConstants.h"

// WASD keyboard movement ([Render] WasdMovement, the "WASD movement" checkbox of the options window).
// On, W/A/S/D walk the hero relative to the camera yaw, and the single-letter hotkeys they would
// otherwise press (A master tree, D commands, S personal shop, W item slot) stay quiet. Off by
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
} // namespace Engine::Characters
