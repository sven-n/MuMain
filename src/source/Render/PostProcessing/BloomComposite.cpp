#include "Render/PostProcessing/BloomComposite.h"

namespace Render::PostProcessing
{

float BloomWeightSum(std::size_t levelCount, float levelFalloff)
{
    float sum = 0.0f;
    float weight = 1.0f;
    for (std::size_t level = 0; level < levelCount; ++level)
    {
        sum += weight;
        weight *= levelFalloff;
    }
    return sum;
}

float CompositeGradingStrength(GradingTableSource source, bool diagnosticView, float strength)
{
    if (source == GradingTableSource::None || diagnosticView)
    {
        return 0.0f;
    }
    return source == GradingTableSource::Extension ? 1.0f : strength;
}

GradingUpload ExtensionGradingUpload(const std::optional<GradingTableKey>& uploaded,
                                     const std::optional<GradingTableKey>& failed, const GradingTableKey& wanted)
{
    if (uploaded == wanted)
    {
        return GradingUpload::UseUploaded;
    }
    return failed == wanted ? GradingUpload::Skip : GradingUpload::Upload;
}

float BlendGrading(float ungraded, float graded, float strength)
{
    return ungraded + strength * (graded - ungraded);
}

} // namespace Render::PostProcessing
