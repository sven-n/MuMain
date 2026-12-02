// ui_model_coverage.frag.hlsl — full coverage (alpha 1) for the UI model atlas wherever a model wrote
// depth. Draws with blending off leave their texture's alpha, which is not coverage; the pipeline
// writes alpha only and passes the depth test only where something was drawn.
struct FSInput
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
};

float4 main(FSInput input) : SV_Target
{
    return float4(0.0, 0.0, 0.0, 1.0);
}
