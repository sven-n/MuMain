#pragma once

#include <array>
#include <optional>

// Graphics quality tiers; the tier shown is whichever one the saved settings match, or none (Custom).
namespace Render::Look
{

enum class GraphicsQuality
{
    Low,
    Medium,
    High,
    Ultra,
};
inline constexpr std::array GraphicsQualities{GraphicsQuality::Low, GraphicsQuality::Medium, GraphicsQuality::High,
                                              GraphicsQuality::Ultra};

struct GraphicsQualitySettings
{
    // [Render] Antialiasing: 0 (off), 2, 4 or 8.
    int antialiasing = 0;
    // In effect: chosen, with Enhanced lighting and dynamic lights, which it needs.
    bool sunlight = false;
    bool ambientOcclusion = false;
    bool bloom = false;

    bool operator==(const GraphicsQualitySettings&) const = default;
};

[[nodiscard]] GraphicsQualitySettings QualitySettings(GraphicsQuality quality);
[[nodiscard]] std::optional<GraphicsQuality> MatchingQuality(const GraphicsQualitySettings& settings);
// The tier's settings as config.ini holds them now.
[[nodiscard]] GraphicsQualitySettings SavedQualitySettings();

} // namespace Render::Look
