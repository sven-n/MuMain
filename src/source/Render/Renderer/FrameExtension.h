#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

// A graphics feature kept out of the renderer's own code: the renderer asks every registered
// extension, in order, at fixed points of the frame. With none registered (the default) every frame is
// drawn as before. An extension registers itself once at startup, from its own source file (a static
// registrar; MuClient links as a whole archive, so the file is kept).
namespace mu
{

enum class BlendMode : std::uint8_t;
struct SceneLightingUniform;
struct DynamicLightsUniform;

// Per-draw values for the Enhanced shaders, in FogUniform's padding (fogPadding in the shaders).
using DrawParameters = std::array<float, 2>;
// Per-frame values for the composite's tone_map.hlsli (CompositeUniforms::toneMapParameters).
using ToneMapParameters = std::array<float, 4>;

class FrameExtension
{
public:
    virtual ~FrameExtension() = default;

    // The scene goes through the HDR scene texture and the composite even with post-processing off.
    [[nodiscard]] virtual bool NeedsHdrScene() const
    {
        return false;
    }
    // After the frame's scene lighting (sun shadow included) and point lights are fully packed, just
    // before the shaders get them: may change the values they carry
    // and set the lanes the shaders leave unused (SceneLightingUniform::lightingParameters x).
    virtual void AdjustSceneLighting(SceneLightingUniform& /*lighting*/) const {}
    virtual void AdjustDynamicLights(DynamicLightsUniform& /*lights*/) const {}
    // Sets the lanes of a draw's parameters it owns, from the draw's blend state. They start at 0.
    virtual void AdjustDrawParameters(bool /*blendEnabled*/, BlendMode /*mode*/, DrawParameters& /*parameters*/) const
    {
    }
    // Sets the lanes of the composite's tone-map parameters it owns. hdrScene: the composite shows the
    // HDR scene (not a debug view). They start at 0.
    virtual void AdjustToneMapParameters(bool /*hdrScene*/, ToneMapParameters& /*parameters*/) const {}
    // A developer `$` command the extension owns; false for any other text.
    [[nodiscard]] virtual bool HandleDeveloperCommand(std::wstring_view /*command*/)
    {
        return false;
    }
};

// Adds an extension; lower order runs first, equal orders in registration order. Not owned; it must
// outlive the renderer's use. Registering one twice does nothing.
void RegisterFrameExtension(FrameExtension* extension, int order = 0);
void UnregisterFrameExtension(FrameExtension* extension);
// The registered extensions, in the order they run.
[[nodiscard]] std::span<FrameExtension* const> FrameExtensions();

// Whether the frame's scene is HDR: post-processing on, or an extension asks for it.
[[nodiscard]] bool NeedsHdrScene(bool postProcessing, std::span<FrameExtension* const> extensions);
// A draw's parameters: zeros, then each extension's adjustment in order.
[[nodiscard]] DrawParameters DrawParametersFor(bool blendEnabled, BlendMode mode,
                                               std::span<FrameExtension* const> extensions);
// The composite's tone-map parameters: zeros, then each extension's adjustment in order.
[[nodiscard]] ToneMapParameters ToneMapParametersFor(bool hdrScene, std::span<FrameExtension* const> extensions);
// Offers a developer command to each extension in order; true once one owns it.
[[nodiscard]] bool HandleFrameExtensionCommand(std::wstring_view command);

} // namespace mu
