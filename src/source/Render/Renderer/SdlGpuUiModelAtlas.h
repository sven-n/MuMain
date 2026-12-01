// SdlGpuUiModelAtlas.h: the textures the models drawn for the UI render into while the scene is HDR,
// and the pass that tone maps them for the UI (Render::UiModelAtlas places the cells).
#pragma once

#include "SdlGpuPixelFormat.h"

#include <SDL3/SDL_gpu.h>

#include <cstddef>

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

// A square HDR atlas (multisampled like the frame, with its own depth) the models draw into, and its
// tone-mapped copy in display colour, premultiplied by coverage, that the UI samples.
class SdlGpuUiModelAtlas
{
public:
    // Built with the frame's sample count: the atlas is drawn with the scene's pipelines.
    [[nodiscard]] bool CreatePipeline(SDL_GPUDevice* device, SDL_GPUShader* fullscreenVertex, SDL_GPUShader* resolve,
                                      SDL_GPUShader* coverage, SDL_GPUSampleCount samples);
    void DestroyPipeline();
    [[nodiscard]] bool IsAvailable() const;

    // The textures for an atlas of `size` a side drawn with `samples` per pixel. False when they
    // cannot be created, or the pipelines were built for another sample count.
    [[nodiscard]] bool Prepare(Uint32 size, SDL_GPUSampleCount samples);
    [[nodiscard]] Uint32 Size() const
    {
        return m_size;
    }

    // Opens the pass drawing into the atlas, cleared to transparent, with its viewport over the whole
    // atlas; null when it cannot be opened.
    [[nodiscard]] SDL_GPURenderPass* BeginDraw(SDL_GPUCommandBuffer* commandBuffer) const;
    // In the open draw pass, after the models: alpha 1 wherever one wrote depth. Draws with blending off
    // leave their texture's alpha, which is not coverage.
    void MarkCoverage(SDL_GPURenderPass* pass) const;
    // Tone maps the drawn atlas into the display copy. False when the pass could not run.
    [[nodiscard]] bool ToneMap(SDL_GPUCommandBuffer* commandBuffer, const SdlGpuUiModelResolveUniform& uniform) const;
    // What the UI samples: the display copy, the atlas's size.
    [[nodiscard]] SDL_GPUTexture* Display() const
    {
        return m_display;
    }

    // Everything, at shutdown.
    void Release();
    // The textures, while the atlas is off.
    void ReleaseTargets();

private:
    SDL_GPUDevice* m_device = nullptr;
    SDL_GPUGraphicsPipeline* m_resolvePipeline = nullptr;
    SDL_GPUGraphicsPipeline* m_coveragePipeline = nullptr;
    SDL_GPUSampleCount m_pipelineSamples = SDL_GPU_SAMPLECOUNT_1;
    SDL_GPUSampler* m_pointSampler = nullptr;
    Uint32 m_size = 0u;
    SDL_GPUSampleCount m_samples = SDL_GPU_SAMPLECOUNT_1;
    SDL_GPUTexture* m_color = nullptr;    // drawn into; multisampled like the frame
    SDL_GPUTexture* m_resolved = nullptr; // m_color resolved, while multisampled
    SDL_GPUTexture* m_depth = nullptr;
    SDL_GPUTexture* m_display = nullptr;
};

} // namespace mu
