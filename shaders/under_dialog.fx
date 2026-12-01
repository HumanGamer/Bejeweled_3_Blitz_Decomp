// effects\under_dialog.fx  (EFFECT_UNDER_DIALOG)
float4    Params;     // yzw = tap offsets (x unused)
sampler2D Tex0;

float4 main(float2 uv : TEXCOORD0) : COLOR
{
    float4 a = tex2D(Tex0, uv + Params.yz);
    float4 b = tex2D(Tex0, uv + Params.zy);
    float4 c = tex2D(Tex0, uv + Params.wy);
    float4 d = tex2D(Tex0, uv + Params.zw);
    return lerp(lerp(a, b, 0.5), lerp(c, d, 0.5), 0.5);
}

technique Default
{
    pass P0
    {
        PixelShader = compile ps_2_0 main();
    }
}
