#pragma once

#include "SdlGpuPixelFormat.h"
#include "MuRenderer.h"
#include "Render/PostProcessing/BloomComposite.h"
#include "Render/PostProcessing/ColorGradingTable.h"

#include <SDL3/SDL_gpu.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace mu
{

// Shaders of the post-processing passes. The caller owns them; they are needed
// only while the pipelines are built.
struct SdlGpuPostShaders
{
    SDL_GPUShader* fullscreenVertex = nullptr;
    SDL_GPUShader* bloomDown = nullptr;
    SDL_GPUShader* bloomUp = nullptr;
    SDL_GPUShader* composite = nullptr;
    // The shader variant's composite, or null: drawn in its place while FrameDescription::shaderVariant.
    SDL_GPUShader* compositeVariant = nullptr;
};

// Mirrors BloomUniforms in post_bloom_down.frag.hlsl and post_bloom_up.frag.hlsl.
struct SdlGpuBloomUniform
{
    float sourceTexelSize[2];
    float levelWeight;
    float padding;
};
static_assert(sizeof(SdlGpuBloomUniform) == 16);

// Mirrors CompositeUniforms in post_composite.frag.hlsl.
struct SdlGpuCompositeUniform
{
    float inverseTargetSize[2];
    float bloomScale;
    // 0: ungraded; otherwise the blend of the graded colour with the ungraded one
    // (Render::PostProcessing::CompositeGradingStrength).
    float gradingStrength;
    // Scene channels above it roll off towards 1 (the HDR scene); 1 leaves the scene as it is.
    float toneMapKnee;
    // Amplitude of the ordered dither added before the 8-bit target; 0 for none.
    float ditherAmount;
    // How much the ambient occlusion darkens the scene; 0 for none.
    float ambientOcclusionStrength;
    // 1 when the bloom source holds this frame's additive light, which the occlusion leaves alone.
    float ambientOcclusionEffects;
    // mu::ToneMapParameters from the frame extensions, for tone_map.hlsli; zeros without one.
    float toneMapParameters[4];
    // Render::PostProcessing::StyleParameters: the player's style, applied after grading.
    float styleParameters[4];
};
static_assert(offsetof(SdlGpuCompositeUniform, bloomScale) == 8);
static_assert(offsetof(SdlGpuCompositeUniform, gradingStrength) == 12);
static_assert(offsetof(SdlGpuCompositeUniform, toneMapKnee) == 16);
static_assert(offsetof(SdlGpuCompositeUniform, toneMapParameters) == 32);
static_assert(offsetof(SdlGpuCompositeUniform, styleParameters) == 48);
static_assert(sizeof(SdlGpuCompositeUniform) == 64);

// Where the composite draws: inside the frame's UI pass (multisampled like it, with its depth), or
// alone into a single-sample image of the frame's format that a later pass reads (edge smoothing).
enum class SdlGpuCompositeTarget : unsigned char
{
    FramePass,
    Image,
};

// Where the HDR scene's tone map starts rolling channels off: below it the scene is unchanged.
inline constexpr float HdrToneMapKnee = 0.9f;

// The textures and passes that turn the rendered 3D scene into the processed
// image the UI is then drawn on: the scene texture the scene pass resolves into,
// the bloom source the additive draws are replayed into, the bloom blur chain
// and the composite with colour grading.
class SdlGpuPostProcessing
{
public:
    static constexpr std::size_t BloomLevelCount = 5;
    // The built-in level falloff (look profile bloom.levelFalloff): each wider
    // level adds this share of itself to the next narrower one, so a level's
    // weight in the final glow falls with its radius (1, 0.5, 0.25, ...): the
    // glow stays near its effect instead of veiling the frame.
    static constexpr float BloomLevelWeight = 0.5f;

    // Builds the pipelines for frames of `frameFormat` with `sampleCount`
    // samples per pixel. The composite draws inside the frame's UI pass, which
    // has a depth target, or into an image (SdlGpuCompositeTarget). False when
    // any pipeline of the UI pass is missing: post-processing is then unavailable.
    [[nodiscard]] bool CreatePipelines(SDL_GPUDevice* device, const SdlGpuPostShaders& shaders,
                                       SDL_GPUTextureFormat frameFormat, SDL_GPUSampleCount sampleCount);
    void DestroyPipelines();
    [[nodiscard]] bool IsAvailable() const;
    // The composite can also draw into an image (SdlGpuCompositeTarget::Image).
    [[nodiscard]] bool CanCompositeToImage() const;

    // The scene texture for frames of `size` in `sceneFormat` (INVALID: the frame's format; another
    // one makes an HDR scene, which the composite tone maps and dithers), recreated when either changed.
    [[nodiscard]] bool EnsureTargets(SdlGpuTargetSize size, SDL_GPUTextureFormat sceneFormat);
    // The bloom source (in the scene's format) and the bloom chain, at the scene's size; only bloom
    // uses them. False when they cannot be created.
    [[nodiscard]] bool EnsureBloomTargets();
    void ReleaseBloomTargets();
    [[nodiscard]] bool IsHdrScene() const;
    [[nodiscard]] SDL_GPUTexture* GetSceneTexture() const;
    [[nodiscard]] SDL_GPUTexture* GetBloomSourceTexture() const;

    // Blurs the bloom source down and back up the chain, each level added to the
    // next larger one at `levelFalloff`; the composite of the same frame adds the result.
    void RenderBloom(SDL_GPUCommandBuffer* commandBuffer, float levelFalloff);
    // The bloom source holds this frame's additive light, blurred or not: the composite's ambient
    // occlusion leaves that light alone even with bloom off.
    void MarkBloomSourceRendered();
    // Every composite adds the bloom RenderBloom made until this is called: call it before the
    // frame's own bloom, so a frame without one never adds the last frame's. A composite that is
    // drawn again in the same frame (a final pass that could not run) keeps the bloom.
    void ForgetBloom();

    // Draws the processed scene over the whole target of `pass`: the scene,
    // plus this frame's bloom scaled by the look's bloom strength when
    // RenderBloom ran (with the same level falloff), graded through the grading
    // table at the look's grading strength when one is set. The diagnostic
    // views show the bloom source or the bloom instead, ungraded.
    // `ambientOcclusion` (SdlGpuAmbientOcclusion, or null for none) darkens the scene at the look's
    // strength. `frame` gives the view shown and what the frame extensions see. `target` says what kind
    // of pass `pass` is.
    void DrawComposite(SDL_GPUCommandBuffer* commandBuffer, SDL_GPURenderPass* pass, SdlGpuTargetSize size,
                       const PostProcessingLook& look, const FrameDescription& frame, SDL_GPUTexture* ambientOcclusion,
                       SdlGpuCompositeTarget target = SdlGpuCompositeTarget::FramePass);

    // Replaces the grading table (Render::PostProcessing::LoadGradingTable's
    // RGBA8 texels), or empty for none. False (and no table) when it cannot be uploaded.
    [[nodiscard]] bool SetGradingTable(std::span<const std::uint8_t> rgba);
    [[nodiscard]] bool HasGradingTable() const;

    // Everything, at shutdown.
    void Release();

private:
    struct BloomLevel
    {
        SDL_GPUTexture* texture = nullptr;
        SdlGpuTargetSize size{};
    };

    [[nodiscard]] bool CreateSamplers();
    [[nodiscard]] bool CreateGradingTexture();
    // Uploads a whole grading table's `texels` into `texture`, on its own command buffer submitted at once.
    [[nodiscard]] bool UploadGradingTable(SDL_GPUTexture* texture, const void* texels, Uint32 byteCount);
    // The grading table a frame extension supplies for `frame`, uploaded when its revision changed; null
    // when none supplies one or it cannot be uploaded.
    [[nodiscard]] SDL_GPUTexture* ExtensionGradingTexture(const FrameDescription& frame);
    void ReleaseTargets();
    void RunBloomPass(SDL_GPUCommandBuffer* commandBuffer, SDL_GPUGraphicsPipeline* pipeline, const BloomLevel& target,
                      SDL_GPULoadOp loadOp, SDL_GPUTexture* source, SdlGpuTargetSize sourceSize, float levelWeight);

    SDL_GPUDevice* m_device = nullptr;
    SDL_GPUTextureFormat m_frameFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUTextureFormat m_bloomFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUTextureFormat m_sceneFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUGraphicsPipeline* m_bloomDownPipeline = nullptr;
    SDL_GPUGraphicsPipeline* m_bloomUpPipeline = nullptr;
    SDL_GPUGraphicsPipeline* m_compositePipeline = nullptr;
    SDL_GPUGraphicsPipeline* m_compositeVariantPipeline = nullptr;
    SDL_GPUGraphicsPipeline* m_compositeImageVariantPipeline = nullptr;
    SDL_GPUGraphicsPipeline* m_compositeImagePipeline = nullptr;
    SDL_GPUSampler* m_pointSampler = nullptr;
    SDL_GPUSampler* m_linearSampler = nullptr;

    SdlGpuTargetSize m_targetSize{};
    SDL_GPUTexture* m_sceneTexture = nullptr;
    SDL_GPUTexture* m_bloomSourceTexture = nullptr;
    std::array<BloomLevel, BloomLevelCount> m_bloomLevels{};
    bool m_bloomRendered = false;
    bool m_bloomSourceRendered = false;

    SDL_GPUTexture* m_gradingTexture = nullptr;
    bool m_gradingEnabled = false;
    // A frame extension's table (mu::GradingTable), half floats: the one it holds, and the one whose upload failed.
    SDL_GPUTexture* m_extensionGradingTexture = nullptr;
    std::optional<Render::PostProcessing::GradingTableKey> m_extensionGradingUploaded;
    std::optional<Render::PostProcessing::GradingTableKey> m_extensionGradingFailed;
};

} // namespace mu
