#include "Render/Lighting/FinalSceneLighting.h"
#include "Render/Renderer/FrameDescription.h"

#include <doctest.h>
#include <glm/gtc/matrix_transform.hpp>

#include <array>

namespace
{
glm::mat4 SceneViewProjection()
{
    const glm::vec3 hero(12800.0f, 12800.0f, 0.0f);
    const glm::mat4 projection = glm::perspectiveRH_ZO(glm::radians(35.0f), 16.0f / 9.0f, 20.0f, 5000.0f);
    const glm::mat4 view = glm::lookAtRH(hero + glm::vec3(0.0f, -900.0f, 1300.0f), hero, glm::vec3(0, 0, 1));
    return projection * view;
}

mu::SceneLighting Sunlit()
{
    mu::SceneLighting lighting;
    lighting.sunDirection[0] = 0.3f;
    lighting.sunDirection[1] = -0.4f;
    lighting.sunDirection[2] = 0.866f;
    lighting.sunShadowDarkness = 0.6f;
    lighting.sunShadowSoftness = 1.5f;
    lighting.groundLow = -400.0f;
    lighting.groundHigh = 400.0f;
    return lighting;
}

// Records the darkness it saw, then halves it.
class HalveShadows final : public mu::FrameExtension
{
public:
    void AdjustSceneLighting(const mu::FrameDescription& /*frame*/, mu::SceneLightingUniform& lighting) const override
    {
        seen = lighting.sunShadowParameters[0];
        lighting.sunShadowParameters[0] *= 0.5f;
    }
    mutable float seen = -1.0f;
};
} // namespace

TEST_CASE("without a sun shadow map this frame the uniform carries no shadow [render][scene_lighting]")
{
    const Render::Lighting::FinalSceneLighting lighting = Render::Lighting::FinalizeSceneLighting(
        Sunlit(), {}, true, SceneViewProjection(), 0u, mu::FrameDescription{}, {});
    CHECK(lighting.uniform.sunShadowParameters[0] == 0.0f);
    CHECK(lighting.uniform.lightingParameters[1] == 1.0f);
    CHECK(lighting.sunFromScene == glm::mat4(1.0f));
}

TEST_CASE("a frame drawing the sun shadow map gets its view and parameters [render][scene_lighting]")
{
    const Render::Lighting::FinalSceneLighting lighting = Render::Lighting::FinalizeSceneLighting(
        Sunlit(), {}, false, SceneViewProjection(), 2048u, mu::FrameDescription{}, {});
    CHECK(lighting.uniform.sunShadowParameters[0] == doctest::Approx(0.6f));
    CHECK(lighting.uniform.sunShadowParameters[1] == doctest::Approx(1.5f));
    CHECK(lighting.uniform.sunShadowParameters[2] == doctest::Approx(1.0f / 2048.0f));
    CHECK(lighting.uniform.sunShadowParameters[3] > 0.0f);
    CHECK(lighting.uniform.lightingParameters[1] == 0.0f);
    CHECK_FALSE(lighting.sunFromScene == glm::mat4(1.0f));
}

TEST_CASE("extensions see the finished uniform, sun shadow included, and run in order [render][scene_lighting]")
{
    HalveShadows first;
    HalveShadows second;
    const std::array<mu::FrameExtension*, 2> extensions{&first, &second};
    const Render::Lighting::FinalSceneLighting lighting = Render::Lighting::FinalizeSceneLighting(
        Sunlit(), {}, false, SceneViewProjection(), 1024u, mu::FrameDescription{}, extensions);
    CHECK(first.seen == doctest::Approx(0.6f));
    CHECK(second.seen == doctest::Approx(0.3f));
    CHECK(lighting.uniform.sunShadowParameters[0] == doctest::Approx(0.15f));
}
