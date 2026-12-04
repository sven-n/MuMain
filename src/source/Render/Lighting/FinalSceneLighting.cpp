#include "Render/Lighting/FinalSceneLighting.h"

#include "Render/Lighting/SunShadow.h"

#include <glm/gtc/type_ptr.hpp>

#include <cstring>

namespace Render::Lighting
{

FinalSceneLighting FinalizeSceneLighting(const mu::SceneLighting& lighting, const mu::SceneFog& fog,
                                         bool terrainSunLight, const glm::mat4& sceneViewProjection,
                                         std::uint32_t sunShadowResolution, const mu::FrameDescription& frame,
                                         std::span<mu::FrameExtension* const> extensions)
{
    FinalSceneLighting result;
    result.uniform = mu::PackSceneLightingUniform(lighting, fog);
    result.uniform.lightingParameters[1] = terrainSunLight ? 1.0f : 0.0f;
    if (sunShadowResolution > 0u)
    {
        const glm::vec3 toSun(lighting.sunDirection[0], lighting.sunDirection[1], lighting.sunDirection[2]);
        const SunShadowView sun = BuildSunShadowView(toSun, sceneViewProjection, lighting.groundLow,
                                                     lighting.groundHigh, sunShadowResolution);
        result.sunFromScene = sun.sunFromScene;
        std::memcpy(result.uniform.sunViewProjection, glm::value_ptr(sun.viewProjection),
                    sizeof(result.uniform.sunViewProjection));
        const float texel = 1.0f / static_cast<float>(sunShadowResolution);
        result.uniform.sunShadowParameters[0] = lighting.sunShadowDarkness;
        result.uniform.sunShadowParameters[1] = lighting.sunShadowSoftness;
        result.uniform.sunShadowParameters[2] = texel;
        result.uniform.sunShadowParameters[3] = sun.box.size * texel;
    }
    for (const mu::FrameExtension* extension : extensions)
    {
        extension->AdjustSceneLighting(frame, result.uniform);
    }
    return result;
}

mu::DynamicLightsUniform FinalizeDynamicLights(mu::DynamicLightsUniform lights, const mu::FrameDescription& frame,
                                               std::span<mu::FrameExtension* const> extensions)
{
    for (const mu::FrameExtension* extension : extensions)
    {
        extension->AdjustDynamicLights(frame, lights);
    }
    mu::FillDynamicLightGrid(lights);
    return lights;
}

} // namespace Render::Lighting
