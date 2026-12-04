#include "stdafx.h"
#include "doctest.h"

#include "Engine/Object/Movement/WasdWalk.h"
#include "Engine/Object/WasdMovement.h"

namespace
{
struct Step
{
    int x = 9;
    int y = 9;
};

Step StepFor(int forward, int strafe, float yawDeg)
{
    Step s;
    Engine::Characters::ComputeWasdTileStep(forward, strafe, yawDeg, s.x, s.y);
    return s;
}
} // namespace

TEST_CASE("WASD: no key held is no step")
{
    const Step s = StepFor(0, 0, 37.f);
    CHECK(s.x == 0);
    CHECK(s.y == 0);
}

TEST_CASE("WASD: with the camera at yaw 0, W walks +Y and D walks +X")
{
    const Step w = StepFor(1, 0, 0.f);
    CHECK(w.x == 0);
    CHECK(w.y == 1);

    const Step d = StepFor(0, 1, 0.f);
    CHECK(d.x == 1);
    CHECK(d.y == 0);

    const Step sKey = StepFor(-1, 0, 0.f);
    CHECK(sKey.x == 0);
    CHECK(sKey.y == -1);
}

TEST_CASE("WASD: the step turns with the camera")
{
    const Step w90 = StepFor(1, 0, 90.f);
    CHECK(w90.x == 1);
    CHECK(w90.y == 0);

    const Step w45 = StepFor(1, 0, 45.f);
    CHECK(w45.x == 1);
    CHECK(w45.y == 1);
}

TEST_CASE("WASD: two keys walk the diagonal, snapped to a tile direction")
{
    const Step wd = StepFor(1, 1, 0.f);
    CHECK(wd.x == 1);
    CHECK(wd.y == 1);

    // 10 degrees off still lands on the nearest of the 8 tile directions.
    const Step w10 = StepFor(1, 0, 10.f);
    CHECK(w10.x == 0);
    CHECK(w10.y == 1);
}

TEST_CASE("WASD: the option is off unless the build turns it on")
{
#ifdef MU_DEFAULT_WASD_MOVEMENT
    CHECK(CfgDefaults::CfgDefaultWasdMovement);
#else
    CHECK_FALSE(CfgDefaults::CfgDefaultWasdMovement);
#endif
    const bool before = Engine::Characters::WasdMovementEnabled();
    Engine::Characters::SetWasdMovementEnabled(true);
    CHECK(Engine::Characters::WasdMovementEnabled());
    Engine::Characters::SetWasdMovementEnabled(before);
}

TEST_CASE("WASD: with the option on, Shift + letter runs the letter's hotkey")
{
    using Engine::Characters::WasdLetterHotkeyAllowed;
    CHECK(WasdLetterHotkeyAllowed(false, false));
    CHECK(WasdLetterHotkeyAllowed(false, true));
    CHECK_FALSE(WasdLetterHotkeyAllowed(true, false));
    CHECK(WasdLetterHotkeyAllowed(true, true));
}
