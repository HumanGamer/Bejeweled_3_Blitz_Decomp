// Additive pixel for 0888 (32-bit screen) textured triangles. Included through SWTri_Loop.cpp.
// Blend recovered from the exe (e.g. 0x5FA560, 0x5FB340): saturating add, destination alpha kept.
// The file itself and its local names are mine.

	#if defined(TEXTURED)
	{
		#include "SWTri_GetTexel.cpp"

		if (alpha > 0x08)
		{
			#include "SWTri_TexelARGB.cpp"

			#if !defined(LINEAR_BLEND)
				unsigned int src = ((((tex & 0xff00ff) * alpha) >> 8) & 0xff00ff)
					| ((((tex & 0x00ff00) * alpha) >> 8) & 0x00ff00);
			#else
				unsigned int src = tex;	// already premultiplied
			#endif

			unsigned int p = *pix;
			uchar* aMaxTable = gSexyAppBase->mAdd8BitMaxTable;
			*pix = (p & 0xff000000)
				| (aMaxTable[((p & 0xff0000) + (src & 0xff0000)) >> 16] << 16)
				| (aMaxTable[((p & 0x00ff00) + (src & 0x00ff00)) >> 8] << 8)
				| aMaxTable[(p & 0x0000ff) + (src & 0x0000ff)];
		}
	}
	#endif
