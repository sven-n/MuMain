#include <doctest.h>

#include "Render/Renderer/FrameDescription.h"
#include "Render/Renderer/MuRenderer.h"

namespace
{
using Render::PostProcessing::FrameSize;

constexpr FrameSize kWindow{1920u, 1080u};

// A renderer that can draw everything.
mu::FrameCapabilities Everything()
{
    mu::FrameCapabilities capabilities;
    capabilities.window = kWindow;
    capabilities.postProcessing = true;
    capabilities.compositeToImage = true;
    capabilities.edgeSmoothing = true;
    capabilities.upscale = true;
    capabilities.sharpen = true;
    capabilities.hdrScenePipelines = true;
    capabilities.enhancedLighting = true;
    capabilities.bloom = true;
    capabilities.ambientOcclusion = true;
    capabilities.sunShadows = true;
    capabilities.uiModelAtlas = true;
    capabilities.shaderVariant = true;
    return capabilities;
}
} // namespace

TEST_CASE("a frame with nothing requested is drawn plainly at the window's size [render][frame_description]")
{
    const mu::FrameDescription frame = mu::ResolveFrame({}, Everything());
    CHECK_FALSE(frame.postProcessed);
    CHECK_FALSE(frame.compositeLook);
    CHECK_FALSE(frame.hdrScene);
    CHECK_FALSE(frame.finalPasses.Any());
    CHECK_FALSE(frame.enhancedLighting);
    CHECK(frame.windowSize == kWindow);
    CHECK(frame.sceneSize == kWindow);
    CHECK(frame.view == mu::PostProcessingView::Scene);
}

TEST_CASE("post-processing draws an HDR scene and composites the look [render][frame_description]")
{
    mu::FrameRequest request;
    request.postProcessing = true;
    request.view = mu::PostProcessingView::Bloom;
    const mu::FrameDescription frame = mu::ResolveFrame(request, Everything());
    CHECK(frame.postProcessed);
    CHECK(frame.compositeLook);
    CHECK(frame.hdrScene);
    CHECK(frame.view == mu::PostProcessingView::Bloom);

    mu::FrameCapabilities noHdr = Everything();
    noHdr.hdrScenePipelines = false;
    CHECK_FALSE(mu::ResolveFrame(request, noHdr).hdrScene);
    CHECK(mu::ResolveFrame(request, noHdr).postProcessed);

    mu::FrameCapabilities none = Everything();
    none.postProcessing = false;
    CHECK_FALSE(mu::ResolveFrame(request, none).postProcessed);
    CHECK_FALSE(mu::ResolveFrame(request, none).hdrScene);

    mu::FrameRequest extension;
    extension.extensionNeedsHdrScene = true;
    CHECK_FALSE(mu::ResolveFrame(extension, none).hdrScene);
}

TEST_CASE("an extension's HDR scene is post-processed without the look [render][frame_description]")
{
    mu::FrameRequest request;
    request.extensionNeedsHdrScene = true;
    const mu::FrameDescription frame = mu::ResolveFrame(request, Everything());
    CHECK(frame.postProcessed);
    CHECK(frame.hdrScene);
    CHECK_FALSE(frame.compositeLook);
}

TEST_CASE("a render scale below 100 draws the scene smaller and upscales it [render][frame_description]")
{
    mu::FrameRequest request;
    request.renderScalePercent = 50;
    const mu::FrameDescription frame = mu::ResolveFrame(request, Everything());
    CHECK(frame.finalPasses.upscale);
    CHECK(frame.postProcessed);
    CHECK_FALSE(frame.hdrScene);
    CHECK(frame.sceneSize == FrameSize{960u, 540u});

    mu::FrameCapabilities noUpscale = Everything();
    noUpscale.upscale = false;
    const mu::FrameDescription plain = mu::ResolveFrame(request, noUpscale);
    CHECK_FALSE(plain.finalPasses.upscale);
    CHECK(plain.sceneSize == kWindow);

    request.sharpnessPercent = 40;
    CHECK(mu::ResolveFrame(request, Everything()).sharpnessPercent == 40);
    CHECK(mu::ResolveFrame(request, noUpscale).sharpnessPercent == 40);

    mu::FrameCapabilities noImage = Everything();
    noImage.compositeToImage = false;
    CHECK_FALSE(mu::ResolveFrame(request, noImage).finalPasses.Any());
}

TEST_CASE("enhanced lighting needs both the request and the renderer [render][frame_description]")
{
    mu::FrameRequest request;
    request.enhancedLighting = true;
    CHECK(mu::ResolveFrame(request, Everything()).enhancedLighting);
    mu::FrameCapabilities classicOnly = Everything();
    classicOnly.enhancedLighting = false;
    CHECK_FALSE(mu::ResolveFrame(request, classicOnly).enhancedLighting);
}

TEST_CASE("the revision changes only when a decision does [render][frame_description]")
{
    mu::FrameDescription previous = mu::ResolveFrame({}, Everything());
    previous.revision = 7u;
    CHECK(mu::WithRevision(mu::ResolveFrame({}, Everything()), previous).revision == 7u);

    mu::FrameRequest request;
    request.postProcessing = true;
    CHECK(mu::WithRevision(mu::ResolveFrame(request, Everything()), previous).revision == 8u);

    mu::FrameCapabilities resized = Everything();
    resized.window = {1280u, 720u};
    CHECK(mu::WithRevision(mu::ResolveFrame({}, resized), previous).revision == 8u);
}

TEST_CASE("bloom and ambient occlusion are drawn only with the look composited [render][frame_description]")
{
    mu::FrameRequest request;
    request.look.bloomStrength = 0.5f;
    request.look.ambientOcclusionStrength = 0.5f;
    CHECK_FALSE(mu::ResolveFrame(request, Everything()).bloomSource);
    CHECK_FALSE(mu::ResolveFrame(request, Everything()).ambientOcclusion);

    request.postProcessing = true;
    const mu::FrameDescription frame = mu::ResolveFrame(request, Everything());
    CHECK(frame.bloom);
    CHECK(frame.bloomSource);
    CHECK(frame.ambientOcclusion);

    // The diagnostic views have no ambient occlusion; the bloom views still draw the bloom.
    request.view = mu::PostProcessingView::Bloom;
    CHECK_FALSE(mu::ResolveFrame(request, Everything()).ambientOcclusion);
    CHECK(mu::ResolveFrame(request, Everything()).bloomSource);
}

TEST_CASE("ambient occlusion alone still draws the bloom source, unless bloom cannot [render][frame_description]")
{
    mu::FrameRequest request;
    request.postProcessing = true;
    request.look.ambientOcclusionStrength = 0.5f;
    const mu::FrameDescription frame = mu::ResolveFrame(request, Everything());
    CHECK_FALSE(frame.bloom);
    CHECK(frame.bloomSource);
    CHECK(frame.ambientOcclusion);

    mu::FrameCapabilities noBloom = Everything();
    noBloom.bloom = false;
    const mu::FrameDescription withoutBloom = mu::ResolveFrame(request, noBloom);
    CHECK_FALSE(withoutBloom.bloomSource);
    CHECK(withoutBloom.ambientOcclusion);

    // Ambient occlusion that cannot be drawn leaves no bloom source behind.
    mu::FrameCapabilities noOcclusion = Everything();
    noOcclusion.ambientOcclusion = false;
    CHECK_FALSE(mu::ResolveFrame(request, noOcclusion).bloomSource);
}

TEST_CASE("the sun shadow map is drawn only with Enhanced lighting and a prepared map [render][frame_description]")
{
    mu::FrameRequest request;
    request.sunShadowResolution = 2048u;
    CHECK(mu::ResolveFrame(request, Everything()).sunShadowResolution == 0u);

    request.enhancedLighting = true;
    CHECK(mu::ResolveFrame(request, Everything()).sunShadowResolution == 2048u);

    mu::FrameCapabilities failed = Everything();
    failed.sunShadows = false;
    CHECK(mu::ResolveFrame(request, failed).sunShadowResolution == 0u);
}

TEST_CASE("a frame without post-processing runs no final pass and draws the scene at the window's size "
          "[render][frame_description]")
{
    // The scene target failed to allocate (post-processing marked unavailable); the composite can still
    // draw into an image.
    mu::FrameCapabilities sceneTargetFailed = Everything();
    sceneTargetFailed.postProcessing = false;
    mu::FrameRequest request;
    request.postProcessing = true;
    request.edgeSmoothing = true;
    request.renderScalePercent = 60;
    request.sharpnessPercent = 40;
    const mu::FrameDescription frame = mu::ResolveFrame(request, sceneTargetFailed);
    CHECK_FALSE(frame.postProcessed);
    CHECK_FALSE(frame.finalPasses.Any());
    CHECK(frame.sceneSize == frame.windowSize);
    CHECK(frame.sharpnessPercent == Render::PostProcessing::MinSharpnessPercent);
}

TEST_CASE("every frame that is not post-processed keeps the window's size and no final pass "
          "[render][frame_description]")
{
    for (int bits = 0; bits < (1 << 7); ++bits)
    {
        const auto on = [bits](int bit) { return (bits & (1 << bit)) != 0; };
        mu::FrameCapabilities capabilities = Everything();
        capabilities.postProcessing = on(0);
        capabilities.compositeToImage = on(1);
        capabilities.hdrScenePipelines = on(2);
        mu::FrameRequest request;
        request.postProcessing = on(3);
        request.extensionNeedsHdrScene = on(4);
        request.edgeSmoothing = on(5);
        request.renderScalePercent = on(6) ? 60 : Render::PostProcessing::MaxRenderScalePercent;
        const mu::FrameDescription frame = mu::ResolveFrame(request, capabilities);
        if (!frame.postProcessed)
        {
            CAPTURE(bits);
            CHECK_FALSE(frame.finalPasses.Any());
            CHECK(frame.sceneSize == frame.windowSize);
            CHECK_FALSE(frame.hdrScene);
        }
    }
}

TEST_CASE("the frame decides bloom and ambient occlusion from the look it was resolved with "
          "[render][frame_description]")
{
    mu::FrameRequest request;
    request.postProcessing = true;
    request.look.bloomStrength = 0.0f;
    request.look.ambientOcclusionStrength = 0.0f;
    const mu::FrameDescription before = mu::ResolveFrame(request, Everything());
    CHECK_FALSE(before.bloomSource);
    CHECK_FALSE(before.ambientOcclusion);

    // A strength that changes but switches nothing on or off decides the same frame.
    request.look.bloomStrength = 0.4f;
    const mu::FrameDescription bloom = mu::ResolveFrame(request, Everything());
    request.look.bloomStrength = 0.9f;
    CHECK(mu::ResolveFrame(request, Everything()) == bloom);
    CHECK(bloom.bloom);
}

TEST_CASE("models drawn for the UI go through the atlas whenever the scene is HDR [render][frame_description]")
{
    mu::FrameRequest request;
    request.postProcessing = true;
    CHECK(mu::ResolveFrame(request, Everything()).uiModelAtlas);

    mu::FrameRequest extension;
    extension.extensionNeedsHdrScene = true;
    CHECK(mu::ResolveFrame(extension, Everything()).uiModelAtlas);

    CHECK_FALSE(mu::ResolveFrame({}, Everything()).uiModelAtlas);

    mu::FrameRequest diagnostic = request;
    diagnostic.view = mu::PostProcessingView::Bloom;
    CHECK_FALSE(mu::ResolveFrame(diagnostic, Everything()).uiModelAtlas);

    mu::FrameCapabilities noHdr = Everything();
    noHdr.hdrScenePipelines = false;
    CHECK_FALSE(mu::ResolveFrame(request, noHdr).uiModelAtlas);

    mu::FrameCapabilities noAtlas = Everything();
    noAtlas.uiModelAtlas = false;
    CHECK_FALSE(mu::ResolveFrame(request, noAtlas).uiModelAtlas);
    CHECK(mu::ResolveFrame(request, noAtlas).hdrScene);
}

TEST_CASE("the shader variant draws only an HDR scene, when asked for and built [render][frame_description]")
{
    mu::FrameRequest request;
    request.extensionNeedsHdrScene = true;
    request.shaderVariant = true;
    CHECK(mu::ResolveFrame(request, Everything()).shaderVariant);

    mu::FrameRequest notUsed = request;
    notUsed.shaderVariant = false;
    CHECK_FALSE(mu::ResolveFrame(notUsed, Everything()).shaderVariant);

    mu::FrameRequest noHdrScene;
    noHdrScene.shaderVariant = true;
    CHECK_FALSE(mu::ResolveFrame(noHdrScene, Everything()).shaderVariant);

    mu::FrameCapabilities noVariant = Everything();
    noVariant.shaderVariant = false;
    CHECK_FALSE(mu::ResolveFrame(request, noVariant).shaderVariant);
    CHECK(mu::ResolveFrame(request, noVariant).hdrScene);
}
