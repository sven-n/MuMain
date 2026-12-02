// ui_model_resolve.frag.hlsl — the models drawn for the UI, from their HDR atlas into display colour:
// tone mapped as the composite maps the scene (tone_map.hlsli), without bloom or grading. Alpha is
// their coverage and the colour stays premultiplied by it, as the UI draws the cells.
// UiModelUniforms mirrors mu::SdlGpuUiModelResolveUniform.
Texture2D atlas : register(t0, space2);
SamplerState atlasSampler : register(s0, space2); // point: one atlas texel per pixel
cbuffer UiModelUniforms : register(b0, space3)
{
    float toneMapKnee;              // channels above it roll off towards 1
    float padding0; // scalars: WGSL aligns a vec3 in a uniform buffer to 16 bytes
    float padding1;
    float padding2;
    float4 toneMapParameters;       // mu::ToneMapParameters from frame extensions; zeros without one
};
struct FSInput
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
};

float3 SceneToDisplay(float3 color, float3 glow);

float4 main(FSInput input) : SV_Target
{
    const float4 color = atlas.Sample(atlasSampler, input.uv);
    return float4(SceneToDisplay(color.rgb, 0.0), saturate(color.a));
}

#include "tone_map.hlsli"
