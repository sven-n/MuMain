#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "Render/Renderer/SurfaceMaterial.h"

// A graphics feature kept out of the renderer's own code: the renderer asks every registered
// extension, in order, at fixed points of the frame. With none registered (the default) every frame is
// drawn as before. An extension registers itself once at startup, from its own source file (a static
// registrar; MuClient links as a whole archive, so the file is kept). Every hook but NeedsHdrScene, ShaderVariant and
// UsesShaderVariant gets the
// frame's mu::FrameDescription, so an extension never assumes an HDR scene or a feature the frame lacks.
namespace mu
{

enum class BlendMode : std::uint8_t;
struct FrameDescription;
struct SceneLightingUniform;
struct DynamicLightsUniform;

// Per-draw values for the Enhanced shaders, in FogUniform's padding (fogPadding in the shaders).
using DrawParameters = std::array<float, 2>;
// Per-frame values for the composite's tone_map.hlsli (CompositeUniforms::toneMapParameters).
using ToneMapParameters = std::array<float, 4>;
// A colour grading table an extension supplies in place of the map's: the 32x32x32 cube in
// Render::PostProcessing::ColorGradingTable.h's layout, as RGBA half floats, rows top to bottom.
// color_grading.hlsli reads it whole (grading strength 1: the table bakes its own). A table and revision fix
// the texels: the composite uploads them only when either changes, so new texels need a new revision.
struct GradingTable
{
    std::span<const std::uint16_t> rgbaHalf;
    std::uint64_t revision = 0;
};

class FrameExtension
{
public:
    virtual ~FrameExtension() = default;

    // The scene goes through the HDR scene texture and the composite even with post-processing off.
    [[nodiscard]] virtual bool NeedsHdrScene() const
    {
        return false;
    }
    // The shader variant the extension draws with (src/shaders/variants/<name>/), or empty for none: name one only
    // while it may be used, as its pipelines cost start-up time and memory. Asked every frame; the renderer loads the
    // named variant's shaders (at start-up, and between frames when the name changes) and builds the HDR scene's
    // pipelines again with its fragment shaders, and the composite's and UI models' tone map with theirs, wherever the
    // variant has one. Frames draw with it only while it is still the one named.
    [[nodiscard]] virtual std::string_view ShaderVariant() const
    {
        return {};
    }
    // Whether the next frames draw with the variant. Only an HDR scene does (FrameDescription::shaderVariant).
    [[nodiscard]] virtual bool UsesShaderVariant() const
    {
        return false;
    }
    // After the frame's scene lighting (sun shadow included) and point lights are fully packed, just
    // before the shaders get them: may change the values they carry
    // and set the lanes the shaders leave unused (SceneLightingUniform::lightingParameters x, z and w).
    virtual void AdjustSceneLighting(const FrameDescription& /*frame*/, SceneLightingUniform& /*lighting*/) const {}
    virtual void AdjustDynamicLights(const FrameDescription& /*frame*/, DynamicLightsUniform& /*lights*/) const {}
    // Sets the lanes of a draw's parameters it owns, from the draw's blend state. They start at 0.
    virtual void AdjustDrawParameters(const FrameDescription& /*frame*/, bool /*blendEnabled*/, BlendMode /*mode*/,
                                      DrawParameters& /*parameters*/) const
    {
    }
    // Sets the lanes of the composite's tone-map parameters it owns. They start at 0. The composite shows
    // the HDR scene when frame.hdrScene and frame.view is PostProcessingView::Scene.
    virtual void AdjustToneMapParameters(const FrameDescription& /*frame*/, ToneMapParameters& /*parameters*/) const {}
    // The scene lighting the models drawn for the UI through the UI model atlas and its render-target views
    // (frame.uiModelAtlas) are lit with, starting as the scene's: may give them a light of their own. Without the
    // atlas, or when a view can't be drawn, they take the scene's lighting and tone map.
    virtual void AdjustUiModelLighting(const FrameDescription& /*frame*/, SceneLightingUniform& /*lighting*/) const {}
    // The tone-map parameters the UI models are resolved with, starting as the composite's.
    virtual void AdjustUiModelToneMap(const FrameDescription& /*frame*/, ToneMapParameters& /*parameters*/) const {}
    // Sets the lanes y to w of an Enhanced lit model draw's surface material it owns; they start at 0. Lane x is
    // the model's specular strength. `source.model` is only valid during the call.
    virtual void AdjustSurfaceMaterial(const FrameDescription& /*frame*/, const SurfaceSource& /*source*/,
                                       SurfaceMaterial& /*material*/) const
    {
    }
    // The grading table the composite reads in place of the map's, or null to leave the map's. It must stay
    // valid until the next call.
    [[nodiscard]] virtual const GradingTable* ProvideGradingTable(const FrameDescription& /*frame*/) const
    {
        return nullptr;
    }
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

// Whether any extension asks for the HDR scene (FrameRequest::extensionNeedsHdrScene).
[[nodiscard]] bool AnyNeedsHdrScene(std::span<FrameExtension* const> extensions);
// The shader variant of the first extension that names one, in order; empty for none. One variant at a time: the
// others' are left out.
[[nodiscard]] std::string_view NamedShaderVariant(std::span<FrameExtension* const> extensions);
// Whether the extension NamedShaderVariant takes the variant from uses it (FrameRequest::shaderVariant).
[[nodiscard]] bool UsesNamedShaderVariant(std::span<FrameExtension* const> extensions);
// A draw's parameters: zeros, then each extension's adjustment in order.
[[nodiscard]] DrawParameters DrawParametersFor(const FrameDescription& frame, bool blendEnabled, BlendMode mode,
                                               std::span<FrameExtension* const> extensions);
// The composite's tone-map parameters: zeros, then each extension's adjustment in order.
[[nodiscard]] ToneMapParameters ToneMapParametersFor(const FrameDescription& frame,
                                                     std::span<FrameExtension* const> extensions);
// The UI models' scene lighting: `lighting` (the scene's) after each extension's adjustment in order.
void AdjustUiModelLightingFor(const FrameDescription& frame, SceneLightingUniform& lighting,
                              std::span<FrameExtension* const> extensions);
// The UI models' tone-map parameters: the composite's, then each extension's adjustment in order.
[[nodiscard]] ToneMapParameters UiModelToneMapParametersFor(const FrameDescription& frame,
                                                            std::span<FrameExtension* const> extensions);
// A draw's surface material: the source's specular strength in x, then each extension's adjustment in order.
[[nodiscard]] SurfaceMaterial SurfaceMaterialFor(const FrameDescription& frame, const SurfaceSource& source,
                                                 std::span<FrameExtension* const> extensions);
// The first extension's grading table, in order; null when none supplies one.
[[nodiscard]] const GradingTable* GradingTableFor(const FrameDescription& frame,
                                                  std::span<FrameExtension* const> extensions);
// Offers a developer command to each extension in order; true once one owns it.
[[nodiscard]] bool HandleFrameExtensionCommand(std::wstring_view command);

} // namespace mu
