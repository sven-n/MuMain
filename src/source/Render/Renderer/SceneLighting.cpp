#include "Render/Renderer/SceneLighting.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace mu
{
namespace
{
// Fog ranges at or below this length count as "no fog", as in the Classic shaders.
constexpr float kMinimumFogRange = 0.001f;

void NormalizeInto(const float (&direction)[3], float (&destination)[4])
{
    const float length =
        std::sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
    if (length <= 0.0f)
    {
        destination[0] = destination[1] = destination[2] = 0.0f;
        return;
    }
    destination[0] = direction[0] / length;
    destination[1] = direction[1] / length;
    destination[2] = direction[2] / length;
}

// A point light that lights something: a finite place on the ground and a positive radius. A non-finite one would
// spoil the whole grid's box, not only itself.
bool LightsGround(const float* light)
{
    return std::isfinite(light[0]) && std::isfinite(light[1]) && std::isfinite(light[3]) && light[3] > 0.0f;
}

void CopyColor(const float (&color)[3], float (&destination)[4])
{
    destination[0] = color[0];
    destination[1] = color[1];
    destination[2] = color[2];
}
} // namespace

float EnhancedFogDensity(float start, float end)
{
    const float range = end - start;
    if (range <= kMinimumFogRange)
    {
        return 0.0f;
    }
    // 1 - exp(-(density * range)^2) = coverage  =>  density = sqrt(-ln(1 - coverage)) / range
    return std::sqrt(-std::log(1.0f - kEnhancedFogCoverageAtEnd)) / range;
}

float EnhancedFogAmount(float eyeDepth, float start, float density)
{
    const float scaledDistance = std::max(eyeDepth - start, 0.0f) * density;
    return std::clamp(1.0f - std::exp(-scaledDistance * scaledDistance), 0.0f, 1.0f);
}

float WrappedDiffuse(float normalDotLight, float wrap)
{
    return std::clamp(normalDotLight * (1.0f - wrap) + wrap, 0.0f, 1.0f);
}

SceneLightingUniform PackSceneLightingUniform(const SceneLighting& lighting, const SceneFog& fog)
{
    SceneLightingUniform uniform{};
    NormalizeInto(lighting.lightDirection, uniform.lightDirection);
    CopyColor(lighting.lightColor, uniform.lightColor);

    uniform.diffuseCurve[0] = lighting.diffuseScale;
    uniform.diffuseCurve[1] = lighting.ambient;
    uniform.diffuseCurve[2] = lighting.diffuseFloor;
    uniform.diffuseCurve[3] = lighting.highlightKnee;

    uniform.rimParameters[0] = lighting.rimStrength;
    uniform.rimParameters[1] = lighting.rimPower;

    uniform.specularParameters[0] = lighting.specularScale;
    uniform.specularParameters[1] = lighting.specularPower;

    CopyColor(fog.color, uniform.fogColor);
    uniform.fogColor[3] = fog.enabled ? 1.0f : 0.0f;
    uniform.fogParameters[0] = fog.start;
    uniform.fogParameters[1] = fog.end;
    uniform.fogParameters[2] = EnhancedFogDensity(fog.start, fog.end);

    uniform.cameraPosition[0] = lighting.cameraPosition[0];
    uniform.cameraPosition[1] = lighting.cameraPosition[1];
    uniform.cameraPosition[2] = lighting.cameraPosition[2];
    uniform.cloudParameters[0] = lighting.cloudStrength;
    uniform.cloudParameters[1] = 1.0f / std::max(lighting.cloudScale, 1.0f);
    uniform.cloudParameters[2] = lighting.cloudCover;
    uniform.cloudOffset[0] = lighting.cloudOffset[0];
    uniform.cloudOffset[1] = lighting.cloudOffset[1];
    // The clear sky's blue the shade turns towards.
    constexpr float SkyTint[3] = {0.72f, 0.84f, 1.0f};
    CopyColor(SkyTint, uniform.skyFill);
    uniform.skyFill[3] = lighting.skyFill;
    NormalizeInto(lighting.sunDirection, uniform.sunTowards);
    uniform.sunTowards[3] = lighting.rimSunFollow;
    CopyColor(lighting.sunColor, uniform.sunColor);
    return uniform;
}

void FillDynamicLightGrid(DynamicLightsUniform& lights)
{
    for (auto& cells : lights.gridCells)
    {
        std::fill(std::begin(cells), std::end(cells), 0u);
    }
    std::fill(std::begin(lights.grid), std::end(lights.grid), 0.0f);
    const std::size_t count = std::min<std::size_t>(lights.lightCount, kMaxDynamicLights);
    // A margin around each disc, so rounding at a cell's edge never leaves a light out.
    constexpr float Margin = 1.0f;
    float low[2] = {0.0f, 0.0f};
    float high[2] = {0.0f, 0.0f};
    bool any = false;
    for (std::size_t i = 0; i < count; ++i)
    {
        const float* light = lights.positionAndRadius[i];
        if (!LightsGround(light))
        {
            continue;
        }
        const float reach = light[3] + Margin;
        for (int axis = 0; axis < 2; ++axis)
        {
            low[axis] = any ? std::min(low[axis], light[axis] - reach) : light[axis] - reach;
            high[axis] = any ? std::max(high[axis], light[axis] + reach) : light[axis] + reach;
        }
        any = true;
    }
    if (!any)
    {
        return;
    }
    constexpr float Cells = static_cast<float>(kDynamicLightGridSize);
    const float cellSize[2] = {(high[0] - low[0]) / Cells, (high[1] - low[1]) / Cells};
    lights.grid[0] = low[0];
    lights.grid[1] = low[1];
    lights.grid[2] = 1.0f / cellSize[0];
    lights.grid[3] = 1.0f / cellSize[1];
    const auto cellOf = [&](float value, int axis)
    {
        return std::clamp(static_cast<int>(std::floor((value - low[axis]) / cellSize[axis])), 0,
                          static_cast<int>(kDynamicLightGridSize) - 1);
    };
    for (std::size_t i = 0; i < count; ++i)
    {
        const float* light = lights.positionAndRadius[i];
        if (!LightsGround(light))
        {
            continue;
        }
        const float reach = light[3] + Margin;
        for (int y = cellOf(light[1] - reach, 1); y <= cellOf(light[1] + reach, 1); ++y)
        {
            for (int x = cellOf(light[0] - reach, 0); x <= cellOf(light[0] + reach, 0); ++x)
            {
                // The disc overlaps the cell where the cell's nearest point to the light is within reach.
                const float nearX = std::clamp(light[0], low[0] + x * cellSize[0], low[0] + (x + 1) * cellSize[0]);
                const float nearY = std::clamp(light[1], low[1] + y * cellSize[1], low[1] + (y + 1) * cellSize[1]);
                const float dx = nearX - light[0];
                const float dy = nearY - light[1];
                if (dx * dx + dy * dy > reach * reach)
                {
                    continue;
                }
                const std::size_t index = static_cast<std::size_t>(y) * kDynamicLightGridSize + x;
                lights.gridCells[index / 4][index % 4] |= 1u << i;
            }
        }
    }
}

std::uint32_t DynamicLightsAt(const DynamicLightsUniform& lights, float x, float y)
{
    const float cellX = std::floor((x - lights.grid[0]) * lights.grid[2]);
    const float cellY = std::floor((y - lights.grid[1]) * lights.grid[3]);
    constexpr float Cells = static_cast<float>(kDynamicLightGridSize);
    if (cellX < 0.0f || cellY < 0.0f || cellX >= Cells || cellY >= Cells)
    {
        return 0u;
    }
    const std::size_t index = static_cast<std::size_t>(cellY) * kDynamicLightGridSize + static_cast<std::size_t>(cellX);
    return lights.gridCells[index / 4][index % 4];
}

} // namespace mu
