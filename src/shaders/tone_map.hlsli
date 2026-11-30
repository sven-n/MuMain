// tone_map.hlsli — how the composite turns the scene's light and its bloom into display colour,
// before grading and dither: the HDR scene rolled off above toneMapKnee, then the bloom
// screen-blended on top. toneMapParameters (mu::ToneMapParameters, set by frame extensions) are
// unused here. Included by post_composite.frag.hlsl, after the uniforms and textures this reads.
#ifndef MU_TONE_MAP_HLSLI
#define MU_TONE_MAP_HLSLI

// Unchanged up to the knee, then an exponential shoulder towards 1, so stacked light rolls off
// instead of clipping. The same curve as skinned_lit.frag's highlight knee.
float ToneMapChannel(float value)
{
    const float range = 1.0 - toneMapKnee;
    return value > toneMapKnee ? toneMapKnee + range * (1.0 - exp(-(value - toneMapKnee) / range)) : value;
}

float3 SceneToDisplay(float3 color, float2 uv)
{
    if (toneMapKnee < 1.0)
    {
        // Blending over light above 1 (inverse colour) can leave negative values: black.
        color = max(color, 0.0);
        color = float3(ToneMapChannel(color.r), ToneMapChannel(color.g), ToneMapChannel(color.b));
    }
    if (bloomScale > 0.0)
    {
        // Screen blend: a dark pixel gains about the glow's light, a bright one little, so glows
        // light their surroundings without washing bright surfaces out to white.
        const float3 glow = saturate(bloom.Sample(bloomSampler, uv).rgb * bloomScale);
        color = 1.0 - (1.0 - color) * (1.0 - glow);
    }
    return color;
}
#endif
