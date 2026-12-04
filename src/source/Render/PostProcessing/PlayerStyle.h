#pragma once

#include <array>

// The player's style choices for the Enhanced look's display colour ([Render] StyleBrightness, StyleWarmth,
// StyleContrast): steps from MinStyleStep to MaxStyleStep, 0 leaving the image as the look made it. The composite
// applies them after grading.
namespace Render::PostProcessing
{

inline constexpr int MinStyleStep = -5;
inline constexpr int MaxStyleStep = 5;

struct PlayerStyle
{
    int brightness = 0;
    int warmth = 0;
    int contrast = 0;

    bool operator==(const PlayerStyle&) const = default;
};

[[nodiscard]] int ClampStyleStep(int step);
// CompositeUniforms::styleParameters: x the exponent on display colour (below 1 brightens), y the warmth (red up and
// blue down by it, luminance kept), z the contrast around mid grey, w 1 when any of them changes the image.
[[nodiscard]] std::array<float, 4> StyleParameters(const PlayerStyle& style);

} // namespace Render::PostProcessing
