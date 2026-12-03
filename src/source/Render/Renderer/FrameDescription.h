#pragma once

#include "Render/PostProcessing/RenderScale.h"

#include <array>
#include <cstdint>

// How one frame is drawn, decided once at the start of the frame (BeginFrame) from the settings
// requested so far and what the renderer can do, and read unchanged by everything that draws it.
// A setting changed during a frame applies from the next one. Everything the description turns on
// is allocated before it is published.
namespace mu
{

enum class PostProcessingView : std::uint8_t;

// The look profile's post-processing values (Render::Look): the bloom strength
// (0: no bloom), the weight each wider bloom level adds to the next narrower one,
// and how much of the map's colour grading applies (0.1 to 1).
struct PostProcessingLook
{
    float bloomStrength = 0.0f;
    float bloomLevelFalloff = 0.5f;
    float gradingStrength = 1.0f;
    // Ambient occlusion: how much it darkens (0: none) and how far it looks, in world units.
    float ambientOcclusionStrength = 0.0f;
    float ambientOcclusionRadius = 60.0f;
    // The player's style (Render::PostProcessing::StyleParameters); the default changes nothing.
    std::array<float, 4> style{1.0f, 0.0f, 1.0f, 0.0f};

    friend bool operator==(const PostProcessingLook&, const PostProcessingLook&) = default;
};

// The player's and developer's settings as they stand when the frame starts.
struct FrameRequest
{
    bool postProcessing = false;
    // A registered frame extension asks for the HDR scene (mu::NeedsHdrScene).
    bool extensionNeedsHdrScene = false;
    PostProcessingView view{}; // Scene
    bool edgeSmoothing = false;
    int renderScalePercent = Render::PostProcessing::MaxRenderScalePercent;
    int sharpnessPercent = Render::PostProcessing::MinSharpnessPercent;
    bool enhancedLighting = false;
    // The look's post-processing values: the frame decides bloom and ambient occlusion from their
    // strengths and draws with these values, whatever is submitted while it is recorded.
    PostProcessingLook look;
    // The sun shadow map's size the last scene lighting asked for; 0 for none.
    std::uint32_t sunShadowResolution = 0u;
    // The frame extensions' shader variant is in use (mu::UsesNamedShaderVariant).
    bool shaderVariant = false;

    friend bool operator==(const FrameRequest&, const FrameRequest&) = default;
};

// What the renderer can draw this frame: the pipelines it built, less what failed to allocate for the
// current request.
struct FrameCapabilities
{
    Render::PostProcessing::FrameSize window;
    bool postProcessing = false;   // the scene texture and composite pipelines
    bool compositeToImage = false; // the composite can draw into an image for the final passes
    bool edgeSmoothing = false;
    bool upscale = false;
    bool sharpen = false;
    bool hdrScenePipelines = false; // the HDR twins of the scene pipelines
    bool enhancedLighting = false;
    bool bloom = false;
    bool ambientOcclusion = false;
    bool sunShadows = false;
    bool uiModelAtlas = false;  // the atlas and its tone-map pass
    bool shaderVariant = false; // the shader variant's HDR scene pipelines, or a variant without scene shaders
};

struct FrameDescription
{
    Render::PostProcessing::FrameSize windowSize;
    // The size the 3D scene is drawn at: the render size while it is upscaled, else the window's.
    Render::PostProcessing::FrameSize sceneSize;
    // The scene is drawn into the scene texture and composited.
    bool postProcessed = false;
    // The composite applies the look (bloom, grading, ambient occlusion); false while only final passes
    // take the frame.
    bool compositeLook = false;
    // The scene is drawn in the HDR format: the frame is post-processed, post-processing or an
    // extension wants it and the HDR pipelines exist.
    bool hdrScene = false;
    PostProcessingView view{}; // Scene
    Render::PostProcessing::FinalPassPlan finalPasses;
    // The sharpening's strength while finalPasses.sharpen.
    int sharpnessPercent = Render::PostProcessing::MinSharpnessPercent;
    bool enhancedLighting = false;
    // The composite adds the blurred bloom.
    bool bloom = false;
    // The scene's additive draws are drawn again into the bloom source: for the bloom, and for the
    // ambient occlusion, which leaves that light alone.
    bool bloomSource = false;
    bool ambientOcclusion = false;
    // The sun shadow map drawn this frame and its size a side; 0 for none.
    std::uint32_t sunShadowResolution = 0u;
    // Models drawn for the UI (inventory items) are drawn into the HDR atlas and tone mapped like the
    // scene, instead of straight into the UI where their light clips.
    bool uiModelAtlas = false;
    // The HDR scene, the composite and the UI models' tone map draw with the frame extensions' shader variant.
    bool shaderVariant = false;
    // Bumped whenever any value above changes: the key for anything cached from the description.
    std::uint32_t revision = 0u;

    friend bool operator==(const FrameDescription&, const FrameDescription&) = default;
};

[[nodiscard]] FrameDescription ResolveFrame(const FrameRequest& request, const FrameCapabilities& capabilities);
// `next` with its revision: the previous one, bumped when any decision differs from `previous`.
[[nodiscard]] FrameDescription WithRevision(FrameDescription next, const FrameDescription& previous);

} // namespace mu
