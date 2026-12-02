#pragma once

#include <array>
#include <optional>
#include <string_view>

namespace mu
{

// Per-draw values for skinned_lit's surface_shading.hlsli: x the model's specular strength, y to w lanes
// frame extensions own (FrameExtension::AdjustSurfaceMaterial).
using SurfaceMaterial = std::array<float, 4>;

// The mesh an Enhanced lit model draw shades, for looking up its surface material.
struct SurfaceSource
{
    std::string_view model; // the model's name (BMD::Name); valid only during the call that gets it
    int mesh = 0;           // the mesh's index in the model
    bool skinOrHair = false;
    float specularStrength = 0.0f; // Blinn-Phong strength the item model declares; 0 = no highlight
    // glTF metallic-roughness values the item model declares (0 to 1); nothing when it declares none, and for
    // skin or hair.
    std::optional<float> roughness;
    std::optional<float> metallic;
};

} // namespace mu
