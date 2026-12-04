// post_composite.frag.hlsl — the processed 3D scene: the scene image darkened by its ambient
// occlusion, with its bloom, turned into graded display colour (color_grading.hlsli: the tone map of
// tone_map.hlsli, then the grading table) and dithered.
// Draws into the frame's destination before the UI.
// CompositeUniforms mirrors mu::SdlGpuCompositeUniform.
Texture2D scene : register(t0, space2);
SamplerState sceneSampler : register(s0, space2);   // point: one scene texel per pixel
Texture2D bloom : register(t1, space2);
SamplerState bloomSampler : register(s1, space2);   // linear: the bloom is half resolution
Texture2D grading : register(t2, space2);
SamplerState gradingSampler : register(s2, space2); // linear: interpolates between table entries
Texture2D ambientOcclusion : register(t3, space2);
SamplerState ambientOcclusionSampler : register(s3, space2); // linear: half resolution
Texture2D bloomSource : register(t4, space2);
SamplerState bloomSourceSampler : register(s4, space2); // point
cbuffer CompositeUniforms : register(b0, space3)
{
    float2 inverseTargetSize;
    float bloomScale;     // 0: no bloom
    float gradingStrength; // 0: no table bound; else the look's grading strength
    float toneMapKnee;     // channels above it roll off towards 1; 1: none
    float ditherAmount;    // 0: no dither
    float ambientOcclusionStrength; // 0: no ambient occlusion
    float ambientOcclusionEffects;  // 1: the bloom source holds this frame's additive light
    float4 toneMapParameters;       // mu::ToneMapParameters from frame extensions; zeros without one
    float4 styleParameters;         // the player's style (PlayerStyle.h); w 0: none
};
struct FSInput
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
};

// Defined after main so the compiled shader declares its textures in binding order (scene,
// bloom, grading): spirv-cross numbers Metal textures in that order.
float AmbientOcclusion(float2 uv);
float3 SceneToGradedDisplay(float3 color, float3 glow);
float3 PlayerStyle(float3 display);

// Interleaved gradient noise in [0, 1): an ordered dither pattern without a texture.
float DitherNoise(float2 pixel)
{
    return frac(52.9829189 * frac(dot(pixel, float2(0.06711056, 0.00583715))));
}

float4 main(FSInput input) : SV_Target
{
    const float2 uv = input.pos.xy * inverseTargetSize;
    float4 color = scene.Sample(sceneSampler, uv);
    if (ambientOcclusionStrength > 0.0)
        color.rgb *= AmbientOcclusion(uv);
    float3 glow = 0.0;
    if (bloomScale > 0.0)
        glow = bloom.Sample(bloomSampler, uv).rgb * bloomScale;
    color.rgb = SceneToGradedDisplay(color.rgb, glow);
    if (styleParameters.w > 0.0)
        color.rgb = PlayerStyle(color.rgb);
    if (ditherAmount > 0.0)
        color.rgb += (DitherNoise(input.pos.xy) - 0.5) * ditherAmount;
    return color;
}

// The share of the scene's light its ambient occlusion leaves. Additive light (effects, glows) is
// light, not surface: where the bloom source holds it, the occlusion fades out.
float AmbientOcclusion(float2 uv)
{
    float visibility = ambientOcclusion.Sample(ambientOcclusionSampler, uv).r;
    if (ambientOcclusionEffects > 0.0)
    {
        const float effectLight = dot(bloomSource.Sample(bloomSourceSampler, uv).rgb, float3(0.2126, 0.7152, 0.0722));
        visibility = lerp(visibility, 1.0, saturate(effectLight * 4.0));
    }
    return max(1.0 - (1.0 - visibility) * ambientOcclusionStrength, 0.0);
}

// Warmth as a white balance that keeps luminance, contrast around mid grey, then brightness as a display gamma.
float3 PlayerStyle(float3 display)
{
    const float3 balance = float3(1.0 + styleParameters.y, 1.0, 1.0 - styleParameters.y);
    display *= balance / dot(balance, float3(0.2126, 0.7152, 0.0722));
    display = saturate((display - 0.5) * styleParameters.z + 0.5);
    return pow(display, styleParameters.x);
}

#include "tone_map.hlsli"
#include "color_grading.hlsli"
