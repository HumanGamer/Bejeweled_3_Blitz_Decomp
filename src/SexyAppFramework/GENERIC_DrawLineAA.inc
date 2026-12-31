{
	PIXEL_TYPE* aDestPixels = &aBits[aY0*STRIDE + aX0];
	float aFracX = fabs((float)(theStartX - aX0));
	float aFracY = fabs((float)(theStartY - aY0));
	uint anErrAcc = 0x10000 - (uint)((1.0 - aFracY) * (1.0 - aFracX) * 65536.0);
	if (dx >= dy) // mostly horizontal
	{ 
		//uint anErrAdj = (((uint)dy << 16) / (uint)dx);
		uint anErrAdj = (uint)(dyd / dxd * 0x10000);

		uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
		uchar aWeight2 = (aWeight ^ 0xFF);

		int a = CALC_WEIGHT_A(aWeight);
		int oma = 256 - a;
		PIXEL_TYPE dest = *aDestPixels;
		BLEND_PIXEL(aDestPixels);
		while (--dx)
		{
			anErrAcc += anErrAdj;
			if (anErrAcc >= 0x10000)
			{
				anErrAcc &= 0xFFFF;
				aDestPixels += STRIDE;
				aY0++;
			}
			aDestPixels += aXinc;

			uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
			uchar aWeight2 = (aWeight ^ 0xFF);

			dest = *aDestPixels;
			a = CALC_WEIGHT_A(aWeight);
			oma = 256 - a;

			BLEND_PIXEL(aDestPixels);
			if (aY0 < mHeight-1)
			{
				dest = *(aDestPixels+STRIDE);
				a = CALC_WEIGHT_A(aWeight2);
				oma = 256 - a;
				BLEND_PIXEL(aDestPixels+STRIDE);
			}
		}
	}
	else // mostly vertical
	{
		//uint anErrAdj = (uint)(((uint)dx << 16) / (uint)dy);
		uint anErrAdj = (uint)(dxd / dyd * 0x10000);

		uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
		uchar aWeight2 = (aWeight ^ 0xFF);

		int a = CALC_WEIGHT_A(aWeight);
		int oma = 256 - a;
		PIXEL_TYPE dest = *aDestPixels;
		BLEND_PIXEL(aDestPixels);
		while (--dy)
		{
			anErrAcc += anErrAdj;
			if (anErrAcc >= 0x10000)
			{
				anErrAcc &= 0xFFFF;
				aDestPixels += aXinc;
				aX0 += aXinc;
			}
			aDestPixels += STRIDE;

			uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
			uchar aWeight2 = (aWeight ^ 0xFF);

			dest = *aDestPixels;
			int a = CALC_WEIGHT_A(aWeight);
			int oma = 256 - a;

			BLEND_PIXEL(aDestPixels);
			if (aX0 < STRIDE-1)
			{
				a = CALC_WEIGHT_A(aWeight2);
				oma = 256 - a;
				dest = *(aDestPixels+aXinc);
				BLEND_PIXEL(aDestPixels+aXinc);
			}
		}
	}
	aDestPixels = &aBits[aY1*STRIDE + aX1];
	uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
	uchar aWeight2 = (aWeight ^ 0xFF);

	int a = CALC_WEIGHT_A(aWeight);
	int oma = 256 - a;
	PIXEL_TYPE dest = *aDestPixels;
	BLEND_PIXEL(aDestPixels);
}