// color_roles.hlsli — where the Enhanced lit shaders read and combine colours, by role: a texture's
// colour, a vertex colour or light painted into the data, the summed light before it lights the
// texture, and the colour a draw writes. Here each one is used as stored, the light clamped to 1;
// a look that lights in another colour space (linear light) replaces only these functions.
// Included by scene_lighting.hlsli, after the uniforms these may read.
#ifndef MU_COLOR_ROLES_HLSLI
#define MU_COLOR_ROLES_HLSLI

float3 TexelColor(float3 texel)
{
    return texel;
}

// Vertex colours, the object light and the terrain light: painted, interpolated as stored.
float3 PaintedColor(float3 color)
{
    return color;
}

// True when the summed light keeps values above 1 for a later tone map instead of being clamped.
bool KeepsLightAboveOne()
{
    return false;
}

// The colour a draw writes, before fog.
float3 DrawColor(float3 color)
{
    return color;
}

// What the Enhanced fog fades a draw towards: the fog's colour.
float3 DrawFogColor()
{
    return sceneFogColor.rgb;
}
#endif
