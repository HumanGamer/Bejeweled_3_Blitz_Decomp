// effects\frame_interp.fx  (EFFECT_FRAME_INTERP)
float4    Params;   // xy = UV offset, z = blend amount
sampler2D Tex0;

float4 main(float2 uv : TEXCOORD0) : COLOR
{
    return lerp(tex2D(Tex0, uv), tex2D(Tex0, uv + Params.xy), Params.z);
}

technique Default
{
    pass P0
    {
        PixelShader = compile ps_2_0 main();
    }
}
