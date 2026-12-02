#pragma once

#include <array>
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
};

} // namespace mu
