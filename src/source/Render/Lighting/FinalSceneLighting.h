// FinalSceneLighting.h: the frame's lighting uniforms as the lit shaders read them, assembled from the
// scene's lighting, the frame's sun shadow map and the frame extensions. Backend-neutral: a renderer
// only uploads the result.
#pragma once

#include "Render/Renderer/FrameExtension.h"
#include "Render/Renderer/SceneLighting.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <span>

namespace Render::Lighting
{

struct FinalSceneLighting
{
    mu::SceneLightingUniform uniform{};
    // Turns the scene's matrices into the sun's, to draw the sun shadow map; identity without one.
    glm::mat4 sunFromScene{1.0f};
};

// `lighting` under `fog`, packed; with the sun shadow's view and parameters while this frame draws a sun
// shadow map `sunShadowResolution` texels a side (0: none) for the scene seen through
// `sceneViewProjection`; then `extensions` in order, which see and may change the whole uniform.
// `terrainSunLight`: the terrain's sunlight grid is bound.
[[nodiscard]] FinalSceneLighting FinalizeSceneLighting(const mu::SceneLighting& lighting, const mu::SceneFog& fog,
                                                       bool terrainSunLight, const glm::mat4& sceneViewProjection,
                                                       std::uint32_t sunShadowResolution,
                                                       const mu::FrameDescription& frame,
                                                       std::span<mu::FrameExtension* const> extensions);

// The frame's point lights after `extensions`, in order, with their grid filled (mu::FillDynamicLightGrid).
[[nodiscard]] mu::DynamicLightsUniform FinalizeDynamicLights(mu::DynamicLightsUniform lights,
                                                             const mu::FrameDescription& frame,
                                                             std::span<mu::FrameExtension* const> extensions);

} // namespace Render::Lighting
