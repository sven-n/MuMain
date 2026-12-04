#include "stdafx.h"

#include "doctest.h"

#include "Render/PostProcessing/PlayerStyle.h"

using Render::PostProcessing::PlayerStyle;
using Render::PostProcessing::StyleParameters;

TEST_CASE("the player's default style leaves the composite's colour alone [render][post][style]")
{
    const auto parameters = StyleParameters({});
    CHECK(parameters[0] == 1.0f);
    CHECK(parameters[1] == 0.0f);
    CHECK(parameters[2] == 1.0f);
    CHECK(parameters[3] == 0.0f);
}

TEST_CASE("each style step moves its parameter the same way, and steps past the ends are clamped "
          "[render][post][style]")
{
    for (int step = Render::PostProcessing::MinStyleStep; step < Render::PostProcessing::MaxStyleStep; ++step)
    {
        CHECK(StyleParameters({.brightness = step + 1})[0] < StyleParameters({.brightness = step})[0]);
        CHECK(StyleParameters({.warmth = step + 1})[1] > StyleParameters({.warmth = step})[1]);
        CHECK(StyleParameters({.contrast = step + 1})[2] > StyleParameters({.contrast = step})[2]);
    }
    CHECK(StyleParameters({.contrast = 40}) == StyleParameters({.contrast = Render::PostProcessing::MaxStyleStep}));
    CHECK(StyleParameters({.warmth = -1})[3] == 1.0f);
}
