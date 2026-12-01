// effects\gem_light.fx  (EFFECT_GEM_LIGHT)
float4    LightPosition;  // xy = position, z = height
float4    LightParams;    // x = intensity, y = distance scale, z = falloff
sampler2D Tex0;           // normal map, alpha = mask

float4 main(float4 color : COLOR0, float2 uv : TEXCOORD0) : COLOR
{
    float4 tex   = tex2D(Tex0, uv);
    float3 delta = float3(LightPosition.xy - uv, LightPosition.z);
    float  dist  = length(delta);
    float3 L     = normalize(delta);
    float3 N     = tex.rgb * float3(2, -2, 1) + float3(-1, 1, 0);
    float  i     = saturate(dot(N, L) / (dist * LightParams.y) - dist * LightParams.z) * tex.a;
    return float4(i * LightParams.xxx, tex.a) * color;
}

technique Default
{
    pass P0
    {
        PixelShader = compile ps_2_0 main();
    }
}
