// SceneLighting.h: frame-wide lighting state shared by every Enhanced-lit draw.
//
// The scene sets it once per frame through IMuRenderer::SetSceneLighting(). The light direction
// and colour of a single object (the terrain light sampled at its feet) stay per draw, exactly as
// in Classic lighting; this block holds what is the same for every draw of the frame.
#pragma once

#include <cstddef>
#include <cstdint>

namespace mu
{

// Classic model diffuse curve: max(dot(n, L) * scale + ambient, floor).
inline constexpr float kClassicDiffuseScale = 0.8f;
inline constexpr float kClassicAmbient = 0.4f;
inline constexpr float kClassicDiffuseFloor = 0.2f;

inline constexpr float kDefaultRimStrength = 0.35f;
inline constexpr float kDefaultRimPower = 3.0f;
inline constexpr float kDefaultSpecularScale = 1.0f;
inline constexpr float kDefaultSpecularPower = 32.0f;

// Share of the fog colour an Enhanced-fogged pixel has at the Classic fog end distance.
inline constexpr float kEnhancedFogCoverageAtEnd = 0.99f;

struct SceneLighting
{
    // World-space direction towards the scene's main light (Classic's default model light).
    // Models keep their per-object direction; this is the frame's reference for world-space
    // consumers.
    float lightDirection[3]{0.0f, 1.0f, 0.0f};
    // Multiplies the specular highlight, on top of the per-object light colour.
    float lightColor[3]{1.0f, 1.0f, 1.0f};
    float diffuseScale = kClassicDiffuseScale;
    float ambient = kClassicAmbient;
    float diffuseFloor = kClassicDiffuseFloor;
    // Diffuse-lit colours above this roll off towards 1 instead of being cut off there (the
    // light mood's highlight shoulder); 1 is the Classic cut-off.
    float highlightKnee = 1.0f;
    float rimStrength = kDefaultRimStrength;
    float rimPower = kDefaultRimPower;
    // Multiplies every item model's declared specular strength; 0 turns highlights off.
    float specularScale = kDefaultSpecularScale;
    float specularPower = kDefaultSpecularPower;
    // World-space camera position.
    float cameraPosition[3]{};
    // Enhanced sun shadows: the direction towards the sun, how much a shadow darkens (0: no shadow
    // map), how many texels its edges blur over, the map's size in texels, and the heights between
    // which the camera's view meets the ground.
    float sunDirection[3]{0.0f, 0.0f, 1.0f};
    float sunShadowDarkness = 0.0f;
    float sunShadowSoftness = 1.0f;
    std::uint32_t sunShadowResolution = 2048;
    float groundLow = 0.0f;
    float groundHigh = 0.0f;
    // Enhanced cloud shadows: how much a cloud dims the sun's light (0: none), the pattern's size in
    // world units, the share of sky covered and the pattern's offset (drift and the sun's slant).
    float cloudStrength = 0.0f;
    float cloudScale = 3000.0f;
    float cloudCover = 0.45f;
    float cloudOffset[2]{};
    // How far the shade takes the sky's blue (0: not at all), and how far the rim light follows the sun.
    float skyFill = 0.0f;
    float rimSunFollow = 0.0f;
    // The sun's colour.
    float sunColor[3]{1.0f, 1.0f, 1.0f};
};

// The frame's fog as configured through IMuRenderer::SetFog() when the scene lighting was set.
struct SceneFog
{
    bool enabled = false;
    float start = 0.0f;
    float end = 0.0f;
    float color[3]{};
};

// HLSL cbuffer layout of the scene lighting block (cbuffer SceneLighting, register(b1, space3) in
// skinned_lit.frag.hlsl and basic_textured_fog.frag.hlsl). Every member fills one 16-byte register.
struct SceneLightingUniform
{
    float lightDirection[4];     // xyz normalised, w unused
    float lightColor[4];         // rgb, w unused
    float diffuseCurve[4];       // scale, ambient, floor, highlight knee
    float rimParameters[4];      // strength, power, unused, unused
    float specularParameters[4]; // scale, power, unused, unused
    float fogColor[4];           // rgb, w = 1 when the scene has fog
    float fogParameters[4];      // start, end, Enhanced density, unused
    float cameraPosition[4];     // xyz world space, w unused
    float sunViewProjection[16]; // column-major, world to the sun shadow map's clip space
    float sunShadowParameters[4]; // darkness (0: no shadow map), softness in texels, 1 / map size, texel size
    float lightingParameters[4];  // terrain sunlight grid bound in y; x, z, w are frame extensions' lanes
    float cloudParameters[4];     // strength (0: no clouds), 1 / pattern size, sky cover, unused
    float cloudOffset[4];         // xy: drift plus the sun's slant through the clouds, zw unused
    float skyFill[4];             // rgb: the sky's tint of the shade, w: how far shade takes it
    float sunTowards[4];          // xyz: towards the sun, unit length; w: how far the rim follows it
    float sunColor[4];            // rgb: the sun's colour, w unused
};

inline constexpr std::size_t kSceneLightingRegisterSize = 16;
static_assert(offsetof(SceneLightingUniform, lightDirection) == 0 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, lightColor) == 1 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, diffuseCurve) == 2 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, rimParameters) == 3 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, specularParameters) == 4 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, fogColor) == 5 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, fogParameters) == 6 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, cameraPosition) == 7 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, sunViewProjection) == 8 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, sunShadowParameters) == 12 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, lightingParameters) == 13 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, cloudParameters) == 14 * kSceneLightingRegisterSize);
static_assert(offsetof(SceneLightingUniform, sunColor) == 18 * kSceneLightingRegisterSize);
static_assert(sizeof(SceneLightingUniform) == 19 * kSceneLightingRegisterSize);

[[nodiscard]] SceneLightingUniform PackSceneLightingUniform(const SceneLighting& lighting, const SceneFog& fog);

// Point lights on models light a face with saturate(dot(n, l) * (1 - wrap) + wrap): 0 is Lambert,
// 0.5 (the built-in value) half-Lambert. Up to 0.5 a face turned away from the light gets nothing.
inline constexpr float kDefaultDynamicWrap = 0.5f;
// How much a character's shadow darkens the world-lit ground's own light (the built-in value).
inline constexpr float kDefaultGroundShadowOpacity = 0.6f;
// Where characters' shadows fall, in degrees counter-clockwise from world +x: towards -x, as in Classic.
inline constexpr float kClassicGroundShadowAngle = 180.0f;
// CPU mirror of the wrapped diffuse in skinned_lit.frag.hlsl's DynamicLighting(); the shader is the
// implementation.
[[nodiscard]] float WrappedDiffuse(float normalDotLight, float wrap);

// Most point lights an Enhanced-lit draw applies per frame.
inline constexpr std::size_t kMaxDynamicLights = 32;
// Cells per side of the point lights' grid (DynamicLightsUniform::gridCells).
inline constexpr std::size_t kDynamicLightGridSize = 16;

// HLSL cbuffer layout of the frame's point lights (cbuffer DynamicLights, register(b2, space3) in
// skinned_lit.frag.hlsl). Each light adds colour * (radius - d) / radius * wrapped diffuse, d being
// the horizontal distance, like the terrain light it comes from.
struct DynamicLightsUniform
{
    std::uint32_t lightCount = 0;     // lights used
    float wrap = kDefaultDynamicWrap; // see WrappedDiffuse()
    // The first lights, which the ground's vertex colour leaves out (ScopedWorldLitGeometry).
    std::uint32_t worldLightCount = 0;
    // How much a ground shadow darkens the ground's own light, 0 to 1 (ScopedGroundShadow).
    float groundShadowOpacity = 0.f;
    float positionAndRadius[kMaxDynamicLights][4]; // xyz world position, w radius in world units
    float color[kMaxDynamicLights][4];             // rgb, w 1 when it casts character shadows
    // A grid over the ground the lights reach, so a pixel loops only over the lights that can reach it
    // (FillDynamicLightGrid): xy its corner in world units, zw cells per world unit.
    float grid[4];
    // Per cell, bit i set when light i may reach it; cell y * kDynamicLightGridSize + x is at [index / 4][index % 4].
    std::uint32_t gridCells[kDynamicLightGridSize * kDynamicLightGridSize / 4][4];
};

static_assert(offsetof(DynamicLightsUniform, lightCount) == 0);
static_assert(offsetof(DynamicLightsUniform, wrap) == sizeof(std::uint32_t));
static_assert(offsetof(DynamicLightsUniform, positionAndRadius) == 1 * kSceneLightingRegisterSize);
static_assert(offsetof(DynamicLightsUniform, color) == (1 + kMaxDynamicLights) * kSceneLightingRegisterSize);
static_assert(offsetof(DynamicLightsUniform, grid) == (1 + 2 * kMaxDynamicLights) * kSceneLightingRegisterSize);
static_assert(sizeof(DynamicLightsUniform) ==
              (2 + 2 * kMaxDynamicLights + kDynamicLightGridSize * kDynamicLightGridSize / 4) *
                  kSceneLightingRegisterSize);

// Fills `lights`' grid from its lights: over the box their reach covers, each cell gets the lights whose disc
// (radius around the light, measured horizontally, as their falloff is) overlaps it. Outside the box none reach.
void FillDynamicLightGrid(DynamicLightsUniform& lights);
// CPU mirror of dynamic_lighting.hlsli's DynamicLightsAt(): the lights the grid lets reach (x, y).
[[nodiscard]] std::uint32_t DynamicLightsAt(const DynamicLightsUniform& lights, float x, float y);

// Enhanced fog: amount = 1 - exp(-(density * max(depth - start, 0))^2). The density makes the
// amount reach kEnhancedFogCoverageAtEnd at the fog end, so Enhanced fog is clear before the
// Classic fog start and covers objects at the Classic fog end. 0 when the fog range is empty.
[[nodiscard]] float EnhancedFogDensity(float start, float end);
// CPU mirror of the shaders' EnhancedFogAmount(); the shaders are the implementation.
[[nodiscard]] float EnhancedFogAmount(float eyeDepth, float start, float density);

} // namespace mu
