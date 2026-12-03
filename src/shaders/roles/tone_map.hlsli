// tone_map.hlsli — how HDR light turns into display colour, before grading and dither: the light
// rolled off above toneMapKnee, then `glow` (the composite's scaled bloom, 0 without) screen-blended
// on top. toneMapParameters (mu::ToneMapParameters, set by frame extensions) are unused here.
// Included after the uniforms this reads by post_composite.frag.hlsl and ui_model_resolve.frag.hlsl.
#ifndef MU_TONE_MAP_HLSLI
#define MU_TONE_MAP_HLSLI

// Unchanged up to the knee, then an exponential shoulder towards 1, so stacked light rolls off
// instead of clipping. The same curve as skinned_lit.frag's highlight knee.
float ToneMapChannel(float value)
{
    const float range = 1.0 - toneMapKnee;
    return value > toneMapKnee ? toneMapKnee + range * (1.0 - exp(-(value - toneMapKnee) / range)) : value;
}

float3 SceneToDisplay(float3 color, float3 glow)
{
    if (toneMapKnee < 1.0)
    {
        // Blending over light above 1 (inverse colour) can leave negative values: black.
        color = max(color, 0.0);
        color = float3(ToneMapChannel(color.r), ToneMapChannel(color.g), ToneMapChannel(color.b));
    }
    if (any(glow > 0.0))
    {
        // Screen blend: a dark pixel gains about the glow's light, a bright one little, so glows
        // light their surroundings without washing bright surfaces out to white.
        color = 1.0 - (1.0 - color) * (1.0 - saturate(glow));
    }
    return color;
}
#endif
