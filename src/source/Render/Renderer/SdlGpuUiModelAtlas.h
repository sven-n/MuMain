// SdlGpuUiModelAtlas.h: the textures the models drawn for the UI render into while the scene is HDR,
// and the pass that tone maps them for the UI (Render::UiModelAtlas places the cells).
#pragma once

#include "SdlGpuPixelFormat.h"

#include <SDL3/SDL_gpu.h>

#include <cstddef>
#include <optional>

namespace mu
{

// Mirrors UiModelUniforms in ui_model_resolve.frag.hlsl.
struct SdlGpuUiModelResolveUniform
{
    float toneMapKnee = 1.0f;
    float padding[3]{};
    float toneMapParameters[4]{};
};
static_assert(offsetof(SdlGpuUiModelResolveUniform, toneMapParameters) == 16);
static_assert(sizeof(SdlGpuUiModelResolveUniform) == 32);

// The colour format models draw into for the UI: HDR with alpha, which carries their coverage. The renderer builds
// its scene pipelines' twins for it when the scene's own HDR format differs.
inline constexpr SDL_GPUTextureFormat SdlGpuUiModelAtlasFormat = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;

// The textures models draw into for the UI while the scene is HDR: an HDR colour target multisampled like the
// frame, with its own depth, and its tone-mapped copy in display colour (premultiplied by coverage). The atlas
// has one; each RmlUi render target has its own, its size.
class SdlGpuUiModelView
{
public:
    // Opens the pass drawing into the colour target, cleared to transparent, with its viewport over all of it;
    // null when it cannot be opened.
    [[nodiscard]] SDL_GPURenderPass* BeginDraw(SDL_GPUCommandBuffer* commandBuffer) const;
    [[nodiscard]] Uint32 Width() const
    {
        return m_width;
    }
    [[nodiscard]] Uint32 Height() const
    {
        return m_height;
    }
    // What the tone map reads: the colour target, resolved when multisampled.
    [[nodiscard]] SDL_GPUTexture* Drawn() const
    {
        return m_resolved ? m_resolved : m_color;
    }
    // What the UI samples: the tone-mapped copy.
    [[nodiscard]] SDL_GPUTexture* Display() const
    {
        return m_display;
    }
    void Release();

private:
    friend class SdlGpuUiModelAtlas;

    struct Shape
    {
        SDL_GPUDevice* device = nullptr;
        Uint32 width = 0u;
        Uint32 height = 0u;
        SDL_GPUSampleCount samples = SDL_GPU_SAMPLECOUNT_1;
        bool operator==(const Shape&) const = default;
    };

    // Textures of `width` x `height` drawn with `samples` per pixel (SdlGpuUiModelAtlas::PrepareView); kept when they
    // already are. False when they cannot be created; a shape that failed is not tried again until it changes.
    [[nodiscard]] bool Prepare(SDL_GPUDevice* device, Uint32 width, Uint32 height, SDL_GPUSampleCount samples);

    std::optional<Shape> m_failed;
    SDL_GPUDevice* m_device = nullptr;
    Uint32 m_width = 0u;
    Uint32 m_height = 0u;
    SDL_GPUSampleCount m_samples = SDL_GPU_SAMPLECOUNT_1;
    SDL_GPUTexture* m_color = nullptr;    // drawn into; multisampled like the frame
    SDL_GPUTexture* m_resolved = nullptr; // m_color resolved, while multisampled
    SDL_GPUTexture* m_depth = nullptr;
    SDL_GPUTexture* m_display = nullptr;
};

// The pipelines that finish a view (coverage and tone map), and the square atlas the models drawn in the UI's
// own passes share.
class SdlGpuUiModelAtlas
{
public:
    // Built with the frame's sample count: the views are drawn with the scene's pipelines. `resolveVariant` is the
    // shader variant's tone map, or null.
    [[nodiscard]] bool CreatePipeline(SDL_GPUDevice* device, SDL_GPUShader* fullscreenVertex, SDL_GPUShader* resolve,
                                      SDL_GPUShader* resolveVariant, SDL_GPUShader* coverage,
                                      SDL_GPUSampleCount samples);
    void DestroyPipeline();
    [[nodiscard]] bool IsAvailable() const;

    // `view`'s textures at `width` x `height` with `samples` per pixel. False when they cannot be created, or the
    // pipelines were built for another sample count.
    [[nodiscard]] bool PrepareView(SdlGpuUiModelView& view, Uint32 width, Uint32 height,
                                   SDL_GPUSampleCount samples) const;
    // In `view`'s open draw pass, after the models: alpha 1 wherever one wrote depth. Draws with blending off
    // leave their texture's alpha, which is not coverage.
    void MarkCoverage(SDL_GPURenderPass* pass, const SdlGpuUiModelView& view) const;
    // Tone maps what was drawn into `view` into its display copy, with the shader variant's tone map when `variant`
    // and there is one. False when the pass could not run.
    [[nodiscard]] bool ToneMap(SDL_GPUCommandBuffer* commandBuffer, const SdlGpuUiModelView& view,
                               const SdlGpuUiModelResolveUniform& uniform, bool variant) const;

    // The atlas of `size` a side drawn with `samples` per pixel.
    [[nodiscard]] bool Prepare(Uint32 size, SDL_GPUSampleCount samples);
    [[nodiscard]] Uint32 Size() const
    {
        return m_atlas.Width();
    }
    [[nodiscard]] const SdlGpuUiModelView& Atlas() const
    {
        return m_atlas;
    }

    // Everything, at shutdown.
    void Release();
    // The atlas's textures, while the atlas is off.
    void ReleaseTargets();

private:
    SDL_GPUDevice* m_device = nullptr;
    SDL_GPUGraphicsPipeline* m_resolvePipeline = nullptr;
    SDL_GPUGraphicsPipeline* m_resolveVariantPipeline = nullptr;
    SDL_GPUGraphicsPipeline* m_coveragePipeline = nullptr;
    SDL_GPUSampleCount m_pipelineSamples = SDL_GPU_SAMPLECOUNT_1;
    SDL_GPUSampler* m_pointSampler = nullptr;
    SdlGpuUiModelView m_atlas;
};

} // namespace mu
