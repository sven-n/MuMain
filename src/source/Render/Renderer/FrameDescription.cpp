#include "Render/Renderer/FrameDescription.h"

#include "Render/PostProcessing/EdgeSmoothing.h"
#include "Render/Renderer/MuRenderer.h"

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

    const FrameSize scaled = ScaledSize(capabilities.window, request.renderScalePercent);
    // The final passes take the post-processed frame: without it they are not planned, and the scene keeps the
    // window's size.
    if (capabilities.postProcessing && capabilities.compositeToImage)
    {
        FinalPassPlan plan =
            PlanFinalPasses(request.edgeSmoothing, scaled, capabilities.window, request.sharpnessPercent);
        plan.edgeSmoothing = plan.edgeSmoothing && capabilities.edgeSmoothing;
        plan.upscale = plan.upscale && capabilities.upscale;
        plan.sharpen = plan.sharpen && capabilities.sharpen;
        frame.finalPasses = plan;
        frame.sharpnessPercent = plan.sharpen ? request.sharpnessPercent : MinSharpnessPercent;
    }
    frame.sceneSize = frame.finalPasses.upscale ? scaled : capabilities.window;

    const bool wantsHdrScene = request.postProcessing || request.extensionNeedsHdrScene;
    frame.postProcessed = UsesPostProcessedFrame(wantsHdrScene, frame.finalPasses.Any()) && capabilities.postProcessing;
    frame.hdrScene = frame.postProcessed && wantsHdrScene && capabilities.hdrScenePipelines;
    frame.shaderVariant = frame.hdrScene && request.shaderVariant && capabilities.shaderVariant;

    const bool look = frame.postProcessed && frame.compositeLook;
    frame.bloom = look && request.look.bloomStrength > 0.0f && capabilities.bloom;
    frame.ambientOcclusion = look && frame.view == PostProcessingView::Scene &&
                             request.look.ambientOcclusionStrength > 0.0f && capabilities.ambientOcclusion;
    frame.bloomSource = capabilities.bloom && (frame.bloom || frame.ambientOcclusion);
    frame.uiModelAtlas = frame.hdrScene && frame.view == PostProcessingView::Scene && capabilities.uiModelAtlas;
    frame.sunShadowResolution = frame.enhancedLighting && capabilities.sunShadows ? request.sunShadowResolution : 0u;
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
