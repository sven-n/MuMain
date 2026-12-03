#include "SdlGpuUiModelAtlas.h"

#include "Core/Utilities/Log/MuLogger.h"

namespace mu
{
namespace
{
// Three vertices cover the target with one triangle (post_fullscreen.vert.hlsl).
constexpr Uint32 FullscreenVertexCount = 3u;
// The scene's HDR format: the models draw with the scene pipelines' HDR twins.
constexpr SDL_GPUTextureFormat AtlasFormat = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
constexpr SDL_GPUTextureFormat DisplayFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

SDL_GPUTexture* CreateTexture(SDL_GPUDevice* device, SDL_GPUTextureFormat format, Uint32 width, Uint32 height,
                              SDL_GPUSampleCount samples, SDL_GPUTextureUsageFlags usage)
{
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = usage;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1u;
    info.num_levels = 1u;
    info.sample_count = samples;
    return SDL_CreateGPUTexture(device, &info);
}

// Writes alpha only, where the depth test passes: a fragment at depth 1 (the viewport puts it there)
// passes over anything drawn, never over the cleared depth.
SDL_GPUGraphicsPipeline* BuildCoveragePipeline(SDL_GPUDevice* device, SDL_GPUShader* fullscreenVertex,
                                               SDL_GPUShader* coverage, SDL_GPUSampleCount samples)
{
    SDL_GPUColorTargetDescription colorTarget{};
    colorTarget.format = AtlasFormat;
    colorTarget.blend_state.enable_color_write_mask = true;
    colorTarget.blend_state.color_write_mask = SDL_GPU_COLORCOMPONENT_A;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = fullscreenVertex;
    info.fragment_shader = coverage;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    info.multisample_state.sample_count = samples;
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = false;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_GREATER;
    info.target_info.color_target_descriptions = &colorTarget;
    info.target_info.num_color_targets = 1;
    info.target_info.has_depth_stencil_target = true;
    info.target_info.depth_stencil_format = SdlGpuDepthFormat;
    return SDL_CreateGPUGraphicsPipeline(device, &info);
}

void ReleasePipeline(SDL_GPUDevice* device, SDL_GPUGraphicsPipeline*& pipeline)
{
    if (pipeline)
    {
        SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
        pipeline = nullptr;
    }
}

void ReleaseTexture(SDL_GPUDevice* device, SDL_GPUTexture*& texture)
{
    if (texture)
    {
        SDL_ReleaseGPUTexture(device, texture);
        texture = nullptr;
    }
}
} // namespace

bool SdlGpuUiModelAtlas::CreatePipeline(SDL_GPUDevice* device, SDL_GPUShader* fullscreenVertex, SDL_GPUShader* resolve,
                                        SDL_GPUShader* resolveVariant, SDL_GPUShader* coverage,
                                        SDL_GPUSampleCount samples)
{
    if (m_device && m_device != device)
    {
        // Handles of an earlier device, destroyed with it: forget them.
        *this = SdlGpuUiModelAtlas{};
    }
    DestroyPipeline();
    if (!device || !fullscreenVertex || !resolve || !coverage)
    {
        return false;
    }
    m_device = device;

    SDL_GPUColorTargetDescription colorTarget{};
    colorTarget.format = DisplayFormat;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = fullscreenVertex;
    info.fragment_shader = resolve;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    info.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    info.target_info.color_target_descriptions = &colorTarget;
    info.target_info.num_color_targets = 1;
    m_resolvePipeline = SDL_CreateGPUGraphicsPipeline(device, &info);
    if (resolveVariant)
    {
        // Optional: without it the UI models keep the base tone map.
        info.fragment_shader = resolveVariant;
        m_resolveVariantPipeline = SDL_CreateGPUGraphicsPipeline(device, &info);
    }
    m_coveragePipeline = BuildCoveragePipeline(device, fullscreenVertex, coverage, samples);
    m_pipelineSamples = samples;
    if (!m_pointSampler)
    {
        SDL_GPUSamplerCreateInfo sampler{};
        sampler.min_filter = SDL_GPU_FILTER_NEAREST;
        sampler.mag_filter = SDL_GPU_FILTER_NEAREST;
        sampler.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
        sampler.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        sampler.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        m_pointSampler = SDL_CreateGPUSampler(device, &sampler);
    }
    if (!IsAvailable())
    {
        log::Get("render")->warn("SDL_gpu -- UI model atlas unavailable: {}", SDL_GetError());
        DestroyPipeline();
        return false;
    }
    return true;
}

void SdlGpuUiModelAtlas::DestroyPipeline()
{
    ReleasePipeline(m_device, m_resolvePipeline);
    ReleasePipeline(m_device, m_resolveVariantPipeline);
    ReleasePipeline(m_device, m_coveragePipeline);
}

bool SdlGpuUiModelAtlas::IsAvailable() const
{
    return m_resolvePipeline && m_coveragePipeline && m_pointSampler;
}

bool SdlGpuUiModelView::Prepare(SDL_GPUDevice* device, Uint32 width, Uint32 height, SDL_GPUSampleCount samples)
{
    if (m_color && m_device == device && m_width == width && m_height == height && m_samples == samples)
    {
        return true;
    }
    const Shape shape{device, width, height, samples};
    if (m_failed == shape)
    {
        return false;
    }
    Release();
    if (!device || width == 0u || height == 0u)
    {
        return false;
    }
    m_device = device;
    const bool multisampled = samples != SDL_GPU_SAMPLECOUNT_1;
    m_color = CreateTexture(device, AtlasFormat, width, height, samples,
                            multisampled ? SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
                                         : SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    if (multisampled)
    {
        m_resolved = CreateTexture(device, AtlasFormat, width, height, SDL_GPU_SAMPLECOUNT_1,
                                   SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    }
    m_depth =
        CreateTexture(device, SdlGpuDepthFormat, width, height, samples, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
    m_display = CreateTexture(device, DisplayFormat, width, height, SDL_GPU_SAMPLECOUNT_1,
                              SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    if (!m_color || (multisampled && !m_resolved) || !m_depth || !m_display)
    {
        log::Get("render")->error("SDL_gpu -- UI model textures failed ({}x{}): {}", width, height, SDL_GetError());
        Release();
        m_failed = shape;
        return false;
    }
    m_failed.reset();
    m_width = width;
    m_height = height;
    m_samples = samples;
    return true;
}

SDL_GPURenderPass* SdlGpuUiModelView::BeginDraw(SDL_GPUCommandBuffer* commandBuffer) const
{
    if (!m_color)
    {
        return nullptr;
    }
    SDL_GPUColorTargetInfo colorTarget{};
    colorTarget.texture = m_color;
    colorTarget.clear_color = SDL_FColor{0.0f, 0.0f, 0.0f, 0.0f};
    colorTarget.load_op = SDL_GPU_LOADOP_CLEAR;
    colorTarget.cycle = true;
    if (m_resolved)
    {
        colorTarget.store_op = SDL_GPU_STOREOP_RESOLVE;
        colorTarget.resolve_texture = m_resolved;
        colorTarget.cycle_resolve_texture = true;
    }
    else
    {
        colorTarget.store_op = SDL_GPU_STOREOP_STORE;
    }
    SDL_GPUDepthStencilTargetInfo depthTarget{};
    depthTarget.texture = m_depth;
    depthTarget.clear_depth = 1.0f;
    depthTarget.load_op = SDL_GPU_LOADOP_CLEAR;
    depthTarget.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depthTarget.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    depthTarget.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    depthTarget.cycle = true;
    SDL_GPURenderPass* const pass = SDL_BeginGPURenderPass(commandBuffer, &colorTarget, 1, &depthTarget);
    if (pass)
    {
        const SDL_GPUViewport viewport{0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height),
                                       0.0f, 1.0f};
        SDL_SetGPUViewport(pass, &viewport);
    }
    return pass;
}

void SdlGpuUiModelView::Release()
{
    ReleaseTexture(m_device, m_color);
    ReleaseTexture(m_device, m_resolved);
    ReleaseTexture(m_device, m_depth);
    ReleaseTexture(m_device, m_display);
    m_width = 0u;
    m_height = 0u;
    m_samples = SDL_GPU_SAMPLECOUNT_1;
}

bool SdlGpuUiModelAtlas::PrepareView(SdlGpuUiModelView& view, Uint32 width, Uint32 height,
                                     SDL_GPUSampleCount samples) const
{
    // The coverage pipeline is built for the sample count the pipelines were last built at.
    return IsAvailable() && samples == m_pipelineSamples && view.Prepare(m_device, width, height, samples);
}

void SdlGpuUiModelAtlas::MarkCoverage(SDL_GPURenderPass* pass, const SdlGpuUiModelView& view) const
{
    if (!m_coveragePipeline)
    {
        return;
    }
    const SDL_GPUViewport atDepthOne{0.0f, 0.0f, static_cast<float>(view.Width()), static_cast<float>(view.Height()),
                                     1.0f, 1.0f};
    const SDL_Rect scissor{0, 0, static_cast<int>(view.Width()), static_cast<int>(view.Height())};
    SDL_SetGPUViewport(pass, &atDepthOne);
    SDL_SetGPUScissor(pass, &scissor);
    SDL_BindGPUGraphicsPipeline(pass, m_coveragePipeline);
    SDL_DrawGPUPrimitives(pass, FullscreenVertexCount, 1, 0, 0);
}

bool SdlGpuUiModelAtlas::ToneMap(SDL_GPUCommandBuffer* commandBuffer, const SdlGpuUiModelView& view,
                                 const SdlGpuUiModelResolveUniform& uniform, bool variant) const
{
    SDL_GPUGraphicsPipeline* const resolve =
        variant && m_resolveVariantPipeline ? m_resolveVariantPipeline : m_resolvePipeline;
    if (!view.Display() || !resolve)
    {
        return false;
    }
    SDL_GPUColorTargetInfo colorTarget{};
    colorTarget.texture = view.Display();
    colorTarget.load_op = SDL_GPU_LOADOP_DONT_CARE;
    colorTarget.store_op = SDL_GPU_STOREOP_STORE;
    colorTarget.cycle = true;
    SDL_GPURenderPass* const pass = SDL_BeginGPURenderPass(commandBuffer, &colorTarget, 1, nullptr);
    if (!pass)
    {
        return false;
    }
    const SDL_GPUViewport viewport{0.0f, 0.0f, static_cast<float>(view.Width()), static_cast<float>(view.Height()),
                                   0.0f, 1.0f};
    const SDL_Rect scissor{0, 0, static_cast<int>(view.Width()), static_cast<int>(view.Height())};
    SDL_SetGPUViewport(pass, &viewport);
    SDL_SetGPUScissor(pass, &scissor);
    SDL_BindGPUGraphicsPipeline(pass, resolve);
    const SDL_GPUTextureSamplerBinding drawn{view.Drawn(), m_pointSampler};
    SDL_BindGPUFragmentSamplers(pass, 0, &drawn, 1);
    SDL_PushGPUFragmentUniformData(commandBuffer, 0, &uniform, sizeof(uniform));
    SDL_DrawGPUPrimitives(pass, FullscreenVertexCount, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
    return true;
}

bool SdlGpuUiModelAtlas::Prepare(Uint32 size, SDL_GPUSampleCount samples)
{
    return PrepareView(m_atlas, size, size, samples);
}

void SdlGpuUiModelAtlas::Release()
{
    DestroyPipeline();
    ReleaseTargets();
    if (m_pointSampler)
    {
        SDL_ReleaseGPUSampler(m_device, m_pointSampler);
        m_pointSampler = nullptr;
    }
    m_device = nullptr;
}

void SdlGpuUiModelAtlas::ReleaseTargets()
{
    m_atlas.Release();
}

} // namespace mu
