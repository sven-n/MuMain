#include "stdafx.h"

#include "Render/Look/GraphicsQuality.h"

#include "Data/GameConfig/GameConfig.h"

namespace Render::Look
{

GraphicsQualitySettings QualitySettings(GraphicsQuality quality)
{
    switch (quality)
    {
    case GraphicsQuality::Low:
        return {0, false, false, false};
    case GraphicsQuality::Medium:
        return {2, true, false, true};
    case GraphicsQuality::High:
        return {4, true, true, true};
    case GraphicsQuality::Ultra:
        return {8, true, true, true};
    }
    return {};
}

std::optional<GraphicsQuality> MatchingQuality(const GraphicsQualitySettings& settings)
{
    for (const GraphicsQuality quality : GraphicsQualities)
    {
        if (QualitySettings(quality) == settings)
        {
            return quality;
        }
    }
    return std::nullopt;
}

GraphicsQualitySettings SavedQualitySettings()
{
    const GameConfig& config = GameConfig::GetInstance();
    const bool sunlight = config.GetEnhancedLighting() && config.GetDynamicLights() && config.GetSunlight();
    return {config.GetAntialiasing(), sunlight, config.GetAmbientOcclusion(), config.GetBloom()};
}

} // namespace Render::Look
