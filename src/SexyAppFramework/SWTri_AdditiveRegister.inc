// Include at the end of SWTri_AddAllDrawTriFuncs(). Bit 7 of the index selects additive.
// The exe's 8888 additive code is the same as normal blending. Its 565/555 additive routines
// are not reconstructed here, so those formats also fall back to normal blending.
for (int i = 0; i < 128; i++)
	gDrawTriFunc[128 + i] = gDrawTriFunc[i];

gDrawTriFunc[176] = DrawTriangle_0888_TEX1_TALPHA0_MOD0_GLOB0_BLEND0_ADDITIVE;
gDrawTriFunc[177] = DrawTriangle_0888_TEX1_TALPHA0_MOD0_GLOB0_BLEND1_ADDITIVE;
gDrawTriFunc[178] = DrawTriangle_0888_TEX1_TALPHA0_MOD0_GLOB1_BLEND0_ADDITIVE;
gDrawTriFunc[179] = DrawTriangle_0888_TEX1_TALPHA0_MOD0_GLOB1_BLEND1_ADDITIVE;
gDrawTriFunc[180] = DrawTriangle_0888_TEX1_TALPHA0_MOD1_GLOB0_BLEND0_ADDITIVE;
gDrawTriFunc[181] = DrawTriangle_0888_TEX1_TALPHA0_MOD1_GLOB0_BLEND1_ADDITIVE;
gDrawTriFunc[182] = DrawTriangle_0888_TEX1_TALPHA0_MOD1_GLOB1_BLEND0_ADDITIVE;
gDrawTriFunc[183] = DrawTriangle_0888_TEX1_TALPHA0_MOD1_GLOB1_BLEND1_ADDITIVE;
gDrawTriFunc[184] = DrawTriangle_0888_TEX1_TALPHA1_MOD0_GLOB0_BLEND0_ADDITIVE;
gDrawTriFunc[185] = DrawTriangle_0888_TEX1_TALPHA1_MOD0_GLOB0_BLEND1_ADDITIVE;
gDrawTriFunc[186] = DrawTriangle_0888_TEX1_TALPHA1_MOD0_GLOB1_BLEND0_ADDITIVE;
gDrawTriFunc[187] = DrawTriangle_0888_TEX1_TALPHA1_MOD0_GLOB1_BLEND1_ADDITIVE;
gDrawTriFunc[188] = DrawTriangle_0888_TEX1_TALPHA1_MOD1_GLOB0_BLEND0_ADDITIVE;
gDrawTriFunc[189] = DrawTriangle_0888_TEX1_TALPHA1_MOD1_GLOB0_BLEND1_ADDITIVE;
gDrawTriFunc[190] = DrawTriangle_0888_TEX1_TALPHA1_MOD1_GLOB1_BLEND0_ADDITIVE;
gDrawTriFunc[191] = DrawTriangle_0888_TEX1_TALPHA1_MOD1_GLOB1_BLEND1_ADDITIVE;
