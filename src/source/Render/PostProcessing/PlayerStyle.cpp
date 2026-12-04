#include "stdafx.h"

#include "Render/PostProcessing/PlayerStyle.h"

#include <algorithm>
#include <cmath>

namespace Render::PostProcessing
{

int ClampStyleStep(int step)
{
    return std::clamp(step, MinStyleStep, MaxStyleStep);
}

std::array<float, 4> StyleParameters(const PlayerStyle& style)
{
    // At the ends: a display gamma of about 1.4 or 0.7, a 10% white balance shift, 20% more or less contrast.
    const float exponent = std::pow(2.0f, -0.1f * static_cast<float>(ClampStyleStep(style.brightness)));
    const float warmth = 0.02f * static_cast<float>(ClampStyleStep(style.warmth));
    const float contrast = 1.0f + 0.04f * static_cast<float>(ClampStyleStep(style.contrast));
    const bool changes = style.brightness != 0 || style.warmth != 0 || style.contrast != 0;
    return {exponent, warmth, contrast, changes ? 1.0f : 0.0f};
}

} // namespace Render::PostProcessing
