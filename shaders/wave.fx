// effects\wave.fx  (EFFECT_WAVE)
float4    Params;     // per-channel weights
sampler2D Tex0;

float4 main(float2 uv : TEXCOORD0) : COLOR
{
    float4 tex = tex2D(Tex0, uv);
    float4 w   = tex * Params;
    return float4(uv, 1, w.r + w.g + w.b + w.a);
}

technique Default
{
    pass P0
    {
        PixelShader = compile ps_2_0 main();
    }
}
