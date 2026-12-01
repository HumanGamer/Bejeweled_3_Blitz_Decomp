// effects\gem_sun.fx  (EFFECT_GEM_SUN)
float4    Params;     // xy = point on band, zw = band normal
float4    SunVector;  // xyz = light direction
sampler2D Tex0;       // normal map

float4 main(float2 uv : TEXCOORD0) : COLOR
{
    float4 tex  = tex2D(Tex0, uv);
    float2 d    = uv - Params.xy;
    float  band = saturate(1 - abs(d.x * Params.z + d.y * Params.w) * 100);
    float3 N    = (tex.rgb - float3(0.5, 0.5, 0)) * float3(2, -2, 1);
    return float4(band * dot(N, SunVector.xyz).xxx, tex.a);
}

technique Default
{
    pass P0
    {
        PixelShader = compile ps_2_0 main();
    }
}
