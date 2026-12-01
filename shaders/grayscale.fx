// effects\grayscale.fx  (EFFECT_GRAYSCALE)
float4    Params;     // x = desaturation amount
sampler2D Tex0;

float4 main(float2 uv : TEXCOORD0) : COLOR
{
    float4 tex  = tex2D(Tex0, uv);
    float  gray = tex.r * 0.27 + tex.g * 0.531 + tex.b * 0.099;
    return lerp(tex, float4(gray, gray, gray, 1), Params.x);
}

technique Default
{
    pass P0
    {
        PixelShader = compile ps_2_0 main();
    }
}
