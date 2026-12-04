// color_grading.hlsli — how the composite turns the scene (after its ambient occlusion) and its bloom
// `glow` into graded display colour: tone_map.hlsli's SceneToDisplay, then the grading table blended
// in at gradingStrength. A look that grades elsewhere (before the tone map, or baked into the table
// with it) replaces only SceneToGradedDisplay. The table is the map's, blended at the look's strength, or
// the one a frame extension supplies (mu::GradingTable), at strength 1; gradingStrength is 0 when none is bound.
// Included by post_composite.frag.hlsl after tone_map.hlsli and the uniforms and textures it reads.
#ifndef MU_COLOR_GRADING_HLSLI
#define MU_COLOR_GRADING_HLSLI

// The lookup table is a 32x32x32 colour cube stored as 32 slices of 32x32 side by side
// (1024x32): red runs along x inside a slice, green along y, blue picks the slice.
static const float kGradingSize = 32.0;

float3 Grade(float3 color)
{
    const float lastEntry = kGradingSize - 1.0;
    const float blue = color.b * lastEntry;
    const float lowerSlice = floor(blue);
    const float upperSlice = min(lowerSlice + 1.0, lastEntry);
    const float sliceBlend = blue - lowerSlice;

    // Texel centres of the red/green entry inside one slice.
    const float x = (color.r * lastEntry + 0.5) / (kGradingSize * kGradingSize);
    const float y = (color.g * lastEntry + 0.5) / kGradingSize;
    const float sliceWidth = 1.0 / kGradingSize;
    const float3 lower = grading.Sample(gradingSampler, float2(x + lowerSlice * sliceWidth, y)).rgb;
    const float3 upper = grading.Sample(gradingSampler, float2(x + upperSlice * sliceWidth, y)).rgb;
    return lerp(lower, upper, sliceBlend);
}

float3 SceneToGradedDisplay(float3 color, float3 glow)
{
    float3 display = SceneToDisplay(color, glow);
    if (gradingStrength > 0.0)
    {
        // Render::PostProcessing::BlendGrading mirrors this blend.
        display = lerp(display, Grade(display), gradingStrength);
    }
    return display;
}
#endif
