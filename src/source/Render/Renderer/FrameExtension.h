#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

// A graphics feature kept out of the renderer's own code: the renderer asks every registered
// extension, in order, at fixed points of the frame. With none registered (the default) every frame is
// drawn as before. An extension registers itself once at startup, from its own source file (a static
// registrar; MuClient links as a whole archive, so the file is kept). Every hook but NeedsHdrScene gets the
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
// Per-draw values for skinned_lit's surface_shading.hlsli: x the model's specular strength, y to w lanes
// extensions own.
using SurfaceMaterial = std::array<float, 4>;

// A colour grading table an extension supplies in place of the map's: the 32x32x32 cube in
// Render::PostProcessing::ColorGradingTable.h's layout, as RGBA half floats, rows top to bottom.
// color_grading.hlsli reads it; `revision` changes whenever the texels do, and only then is it uploaded.
struct GradingTable
{
    std::span<const std::uint16_t> rgbaHalf;
    std::uint64_t revision = 0;
};

// The mesh an Enhanced lit model draw shades, for looking up its surface material.
struct SurfaceSource
{
    std::string_view model; // the model's name (BMD::Name)
    int mesh = 0;           // the mesh's index in the model
    bool skinOrHair = false;
    float specularStrength = 0.0f; // Blinn-Phong strength the item model declares; 0 = no highlight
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
    // After the frame's scene lighting (sun shadow included) and point lights are fully packed, just
    // before the shaders get them: may change the values they carry
    // and set the lanes the shaders leave unused (SceneLightingUniform::lightingParameters x).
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
    // Sets the lanes of an Enhanced lit model draw's surface material it owns. They start at 0.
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
// A draw's parameters: zeros, then each extension's adjustment in order.
[[nodiscard]] DrawParameters DrawParametersFor(const FrameDescription& frame, bool blendEnabled, BlendMode mode,
                                               std::span<FrameExtension* const> extensions);
// The composite's tone-map parameters: zeros, then each extension's adjustment in order.
[[nodiscard]] ToneMapParameters ToneMapParametersFor(const FrameDescription& frame,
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
