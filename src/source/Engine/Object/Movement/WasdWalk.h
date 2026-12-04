#pragma once

struct CHARACTER;
struct OBJECT;

namespace Engine::Characters
{
/// Converts WASD input (forward/strafe in {-1, 0, 1}) and camera yaw (degrees)
/// into an 8-way integer tile step (outStepX, outStepY in {-1, 0, 1}).
void ComputeWasdTileStep(int forward, int strafe, float cameraYawDeg, int& outStepX, int& outStepY);

/// Processes one frame of WASD keyboard movement for the local Hero.
/// Returns true if WASD is actively steering the hero this frame.
bool UpdateWasdWalk(CHARACTER* c, OBJECT* o);

/// Resets internal WASD walk state (e.g. when leaving world or disabling option).
void ResetWasdWalk();
} // namespace Engine::Characters
