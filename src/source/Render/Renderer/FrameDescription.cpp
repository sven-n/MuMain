#include "Render/Renderer/FrameDescription.h"

#include "Render/PostProcessing/EdgeSmoothing.h"

namespace mu
{

FrameDescription ResolveFrame(const FrameRequest& request, const FrameCapabilities& capabilities)
{
    using namespace Render::PostProcessing;
    FrameDescription frame;
    frame.windowSize = capabilities.window;
    frame.view = request.view;
    frame.compositeLook = request.postProcessing;
    frame.enhancedLighting = request.enhancedLighting && capabilities.enhancedLighting;

    if (capabilities.compositeToImage)
    {
        const FrameSize scaled = ScaledSize(capabilities.window, request.renderScalePercent);
        FinalPassPlan plan =
            PlanFinalPasses(request.edgeSmoothing, scaled, capabilities.window, request.sharpnessPercent);
        plan.edgeSmoothing = plan.edgeSmoothing && capabilities.edgeSmoothing;
        plan.upscale = plan.upscale && capabilities.upscale;
        plan.sharpen = plan.sharpen && capabilities.sharpen;
        frame.finalPasses = plan;
        frame.sharpnessPercent = plan.sharpen ? request.sharpnessPercent : MinSharpnessPercent;
    }
    frame.sceneSize =
        frame.finalPasses.upscale ? ScaledSize(capabilities.window, request.renderScalePercent) : capabilities.window;

    const bool wantsHdrScene = request.postProcessing || request.extensionNeedsHdrScene;
    frame.postProcessed = UsesPostProcessedFrame(wantsHdrScene, frame.finalPasses.Any()) && capabilities.postProcessing;
    frame.hdrScene = frame.postProcessed && wantsHdrScene && capabilities.hdrScenePipelines;
    return frame;
}

FrameDescription WithRevision(FrameDescription next, const FrameDescription& previous)
{
    next.revision = previous.revision;
    if (!(next == previous))
    {
        ++next.revision;
    }
    return next;
}

} // namespace mu
