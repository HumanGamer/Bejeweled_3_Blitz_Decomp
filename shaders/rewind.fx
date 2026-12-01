// effects\rewind.fx  (EFFECT_REWIND)
sampler2D Tex0;

float4 main(float2 uv : TEXCOORD0) : COLOR
{
    float4 n    = tex2D(Tex0, float2(0, uv.y));
    float4 c    = tex2D(Tex0, float2(uv.x + n.x * 0.02, uv.y));
    float  gray = c.r * 0.3 + c.g * 0.59 + c.b * 0.11;
    float  t    = n.x + 0.4;
    return float4(c.r * (1 - t) + gray * t + n.y, c.g * (1 - t) + gray * t + n.y, c.b * (1 - t) + gray * t + n.y, 1);
}

technique Default
{
    pass P0
    {
        PixelShader = compile ps_2_0 main();
    }
}
