// surface_shading.hlsli — how skinned_lit.frag's surface turns the light it receives into colour: the
// texture lit by the diffuse light, the rim added, and a Blinn-Phong highlight from the model light where
// the material asks for one. A look with another light model (GGX) replaces only ShadeSurface.
// Included by skinned_lit.frag.hlsl after scene_lighting.hlsli, whose uniforms it may read.
#ifndef MU_SURFACE_SHADING_HLSLI
#define MU_SURFACE_SHADING_HLSLI

// What skinned_lit.frag has worked out for one pixel.
struct Surface
{
    float3 albedo;         // TexelColor of the texture
    float3 objectLight;    // PaintedColor of the vertex colour: the light the model takes from the map
    float3 diffuse;        // the summed diffuse light: MU's curve, sky shade and point lights, clamped as the look asks
    float3 rim;            // the rim light, added after the texture
    float3 normal;         // unit, draw space
    float3 view;           // unit, towards the camera, draw space
    float3 light;          // the model light vector as passed: not unit length in Classic
    float lightDot;        // dot(the shading normal, light), as the diffuse curve reads it
    float sunLight;        // 1 where the sun reaches, less in its shadow and under clouds
    // Unused by this Blinn-Phong surface; there for a replacement that lights per light (point lights, GGX).
    float3 worldPosition;  // world space, for the point lights
    float3 worldNormal;    // unit, world space
    bool inWorld;          // false for a model drawn for the UI: no point lights, no sun shadow
    float4 material;       // mu::SurfaceMaterial: x the specular strength; y to w lanes frame extensions own
};

// Whether ShadeSurface reads Surface::diffuse. A surface that lights per light itself returns false, and
// skinned_lit.frag then skips summing the point lights into it.
bool SurfaceReadsDiffuse()
{
    return true;
}

float3 ShadeSurface(Surface surface)
{
    const float specularStrength = surface.material.x * specularParameters.x;
    float3 specular = float3(0.0, 0.0, 0.0);
    if (specularStrength > 0.0 && surface.lightDot > 0.0)
    {
        const float3 halfVector = SafeNormalize(SafeNormalize(surface.light) + surface.view);
        const float highlight = pow(saturate(dot(surface.normal, halfVector)), specularParameters.y);
        specular = specularStrength * highlight * surface.sunLight * sceneLightColor.rgb * surface.objectLight;
    }
    // Rim and specular are light added on top of the surface, so dark textures still get an
    // outline; both are bounded by the object light.
    return surface.albedo * surface.diffuse + surface.rim + specular;
}
#endif
