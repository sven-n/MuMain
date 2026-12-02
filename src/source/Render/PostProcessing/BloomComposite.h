#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

// The arithmetic of the post-processing composite (post_composite.frag.hlsl and the bloom chain),
// kept free of the GPU so it can be checked on its own.
namespace Render::PostProcessing
{

// The summed weight of `levelCount` bloom levels, each added at `levelFalloff` times the weight of
// the next larger one (1, f, f^2, ...). The composite divides by it, so the bloom strength is the
// glow's brightness whatever the falloff.
[[nodiscard]] float BloomWeightSum(std::size_t levelCount, float levelFalloff);

// Where the composite's grading table comes from.
enum class GradingTableSource : std::uint8_t
{
    None,
    Map,       // the map's table, blended in at the look profile's strength
    Extension, // a frame extension's table, used whole: it bakes its own strength
};

// The grading strength the composite gets: 0 (ungraded) without a table or while a diagnostic
// view is shown; the look profile's strength for the map's table; 1 for a frame extension's.
[[nodiscard]] float CompositeGradingStrength(GradingTableSource source, bool diagnosticView, float strength);

// A frame extension's grading table as the composite knows it: which table it is and its revision.
struct GradingTableKey
{
    const void* table = nullptr;
    std::uint64_t revision = 0;
    bool operator==(const GradingTableKey&) const = default;
};

enum class GradingUpload : std::uint8_t
{
    UseUploaded, // the texture already holds it
    Upload,
    Skip, // its upload failed before: the map's table stands in until it changes
};

// What to do with the extension table `wanted`, given the one last uploaded and the one whose upload last failed.
[[nodiscard]] GradingUpload ExtensionGradingUpload(const std::optional<GradingTableKey>& uploaded,
                                                   const std::optional<GradingTableKey>& failed,
                                                   const GradingTableKey& wanted);

// CPU mirror of the composite's grading blend: the colour channel between its ungraded (strength
// 0) and fully graded (strength 1) value. The shader is the implementation.
[[nodiscard]] float BlendGrading(float ungraded, float graded, float strength);

} // namespace Render::PostProcessing
