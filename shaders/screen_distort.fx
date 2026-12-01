// effects\screen_distort.fx  (EFFECT_SCREEN_DISTORT)
sampler2D Tex0;   // scene
sampler2D Tex1;   // distortion map, 128 = no offset

float4 main(float2 uv0 : TEXCOORD0, float2 uv1 : TEXCOORD1) : COLOR
{
    float4 d   = tex2D(Tex1, uv1);
    float2 off = float2(uv0.x + (0.50196 /* 128.0 / 255.0 */ - d.r) * 0.1, uv0.y + (0.50196 /* 128.0 / 255.0 */ - d.g) * 0.15);
    return lerp(tex2D(Tex0, uv0), tex2D(Tex0, off), saturate(d.b * 4));
}

technique Default
{
    pass P0
    {
        PixelShader = compile ps_2_0 main();
    }
}
