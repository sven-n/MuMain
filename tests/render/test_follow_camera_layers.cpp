#include "doctest.h"

#include "stdafx.h"

#include "Camera/FollowCameraLayers.h"

namespace
{
int g_asked = 0;

bool Leave(Camera::FollowCameraView&)
{
    ++g_asked;
    return false;
}

bool LookDown(Camera::FollowCameraView& view)
{
    ++g_asked;
    view.Angle[0] = -18.f;
    view.Position[2] += 5000.f;
    view.FarPlane = 8000.f;
    return true;
}

bool Never(Camera::FollowCameraView&)
{
    ++g_asked;
    FAIL("a layer after the one that took the frame was asked");
    return true;
}

Camera::FollowCameraView GameView()
{
    return {.Position = {100.f, 200.f, 300.f}, .Angle = {-48.5f, 0.f, -45.f}, .FarPlane = 2400.f};
}
} // namespace

TEST_CASE("Follow camera: without a layer that takes the frame the game's view stays [camera]")
{
    g_asked = 0;
    Camera::FollowCameraView view = GameView();
    CHECK_FALSE(Camera::ApplyFollowCameraLayers(view));

    const int leave = Camera::AddFollowCameraLayer(&Leave);
    CHECK_FALSE(Camera::ApplyFollowCameraLayers(view));
    CHECK(g_asked == 1);
    CHECK(view.Angle[0] == doctest::Approx(-48.5f));
    CHECK(view.Position[2] == doctest::Approx(300.f));
    CHECK(view.FarPlane == doctest::Approx(2400.f));
    Camera::RemoveFollowCameraLayer(leave);
}

TEST_CASE("Follow camera: layers are asked in order, the first that takes the frame wins, until removed [camera]")
{
    g_asked = 0;
    const int leave = Camera::AddFollowCameraLayer(&Leave);
    const int lookDown = Camera::AddFollowCameraLayer(&LookDown);
    const int never = Camera::AddFollowCameraLayer(&Never);

    Camera::FollowCameraView view = GameView();
    CHECK(Camera::ApplyFollowCameraLayers(view));
    CHECK(g_asked == 2);
    CHECK(view.Angle[0] == doctest::Approx(-18.f));
    CHECK(view.Position[2] == doctest::Approx(5300.f));
    CHECK(view.FarPlane == doctest::Approx(8000.f));

    Camera::RemoveFollowCameraLayer(lookDown);
    Camera::RemoveFollowCameraLayer(never);
    view = GameView();
    CHECK_FALSE(Camera::ApplyFollowCameraLayers(view));
    CHECK(view.Angle[0] == doctest::Approx(-48.5f));
    Camera::RemoveFollowCameraLayer(leave);
}
