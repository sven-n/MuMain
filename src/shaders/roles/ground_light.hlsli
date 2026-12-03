// ground_light.hlsli — the light the ground takes from its painted terrain light: the vertex colour as stored,
// dimmed by the sun's shadow (`sunShadow`), and a cloud taking away the direct sunlight where the sun reaches.
// Before the sky's shade and the point lights.
// Included by world_lit.frag.hlsl after scene_lighting.hlsli, whose uniforms and colour roles it reads, and after
// the terrain sunlight it samples.
#ifndef MU_GROUND_LIGHT_HLSLI
#define MU_GROUND_LIGHT_HLSLI

float3 GroundLight(float3 stored, float sunShadow, float sunVisible, float cloud, float2 worldPosition)
{
    const float3 painted = PaintedColor(stored);
    float3 ground = painted * sunShadow;
    if (cloud < 1.0 && lightingParameters.y > 0.0)
    {
        // Cell centres: the terrain's 256 cells of 100 world units (TERRAIN_SIZE, TERRAIN_SCALE).
        const float2 cellUv = (worldPosition / 100.0 + 0.5) / 256.0;
        // A branch that isn't uniform: Sample's implicit derivatives are undefined here, and WGSL rejects them.
        const float3 direct = terrainSunLight.SampleLevel(terrainSunSampler, cellUv, 0).rgb;
        // The parts add up as stored, so the covered sun is taken out there; PaintedColor of that is what it took
        // away, whatever colour space PaintedColor decodes to.
        const float3 covered = painted - PaintedColor(max(stored - direct * sunVisible * (1.0 - cloud), 0.0));
        ground = max(ground - covered, 0.0);
    }
    return ground;
}
#endif
