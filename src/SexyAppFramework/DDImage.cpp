#include "DDImage.h"

#include "Debug.h"
#include "DXSurface7.h"
#include "DXSurface8.h"
#include "DXSurface9.h"
#include "IDXSurface.h"
#include "SexyAppBase.h"

using namespace Sexy;

DDImage::DDImage()
{
    mDDInterface = gSexyAppBase->mDDInterface;

    Init();
}

DDImage::DDImage(DDInterface *ddInterface)
{
    mDDInterface = ddInterface;

    Init();
}

DDImage::~DDImage()
{
    if (mSurface != nullptr)
        mSurface->Release();

    mDDInterface->RemoveDDImage(this);

	DBG_ASSERTE(mLockCount == 0);
}

void DDImage::Init()
{
    mSurface = nullptr;
    mDDInterface->AddDDImage(this);

    mNoLock = false;
    mWantDDSurface = false;
    mDrawToBits = false;
    mSurfaceSet = false;

    mLockCount = 0;
}

bool DDImage::LockSurface()
{
	if (mDDInterface->mIs3D && (mImageFlags & ImageFlag_RenderTarget) != 0)
		return false;

	if (mLockCount == 0)
	{
		memset(&mLockedSurfaceDesc, 0, sizeof(mLockedSurfaceDesc));
		mLockedSurfaceDesc.dwSize = sizeof(mLockedSurfaceDesc);
		int aResult = S_FALSE;
		if(GetSurface())
			aResult = GetSurface()->Lock(&mLockedSurfaceDesc);

		if (aResult != DD_OK)
			return false;
	}

	mLockCount++;

	DBG_ASSERTE(mLockCount < 8);

	return true;
}

bool DDImage::UnlockSurface()
{
	if (mDDInterface->mIs3D && (mImageFlags & ImageFlag_RenderTarget) != 0)
		return false;

	--mLockCount;

	if (mLockCount == 0)
	{
		mSurface->Unlock(nullptr);
	}

	DBG_ASSERTE(mLockCount >= 0);

	return true;
}

void DDImage::SetSurface(LPDIRECTDRAWSURFACE theSurface)
{
    mSurfaceSet = true;

    if (mSurface != nullptr)
    {
        int version;
        if (mDDInterface->mIsD3D8Or9)
        {
            if (mDDInterface->mIsD3D9)
                version = 9;
            else
                version = 8;
        }
        else
        {
            version = 7;
        }

        if (mSurface->GetVersion() != version)
        {
            // TODO: This might actually just be mSurface->Release(); without the check and setting to nullptr
            if (mSurface != nullptr)
                mSurface->Release();
            mSurface = nullptr;
        }
    }

    if (theSurface != nullptr)
    {
        if (mSurface == nullptr)
        {
            if (mDDInterface->mIsD3D9)
                mSurface = CreateDXSurface9(mDDInterface);
            else if (mDDInterface->mIsD3D8)
                mSurface = CreateDXSurface8(mDDInterface);
            else
                mSurface = CreateDXSurface7(mDDInterface);
        }

        mSurface->SetSurface(theSurface);
        mSurface->GetDimensions(&mWidth, &mHeight);
        mNoLock = false;
    }
    else
    {
        // TODO: This might actually just be mSurface->Release(); without the check and setting to nullptr
        if (mSurface != nullptr)
            mSurface->Release();
        mSurface = nullptr;

        mHeight = 0;
        mWidth = 0;
        mNoLock = true;
    }
}

void DDImage::FillScanLinesWithCoverage(Span *theSpans, int theSpanCount, const Color &theColor, int theDrawMode, const BYTE *theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight)
{
	if (theSpanCount == 0)
        return;

    if (mNoLock)
        return;

    if (!LockSurface())
        return;

    uint aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
    uint aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
    uint aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

    if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
    {
        ushort src =
            (((theColor.mRed * aRMask) >> 8) & aRMask) |
            (((theColor.mGreen * aGMask) >> 8) & aGMask) |
            (((theColor.mBlue * aBMask) >> 8) & aBMask);
        ushort* theBits = (ushort*)mLockedSurfaceDesc.lpSurface;

        for (int i = 0; i < theSpanCount; ++i)
        {
            Span* aSpan = &theSpans[i];
            int x = aSpan->mX - theCoverX;
            int y = aSpan->mY - theCoverY;

            ushort* aDestPixels = &theBits[aSpan->mY * mWidth + aSpan->mX];
            const uchar* aCoverBits = &theCoverage[y * theCoverWidth + x];
            for (int w = 0; w < aSpan->mWidth; ++w)
            {
                int cover = *aCoverBits++;
                int a = ((cover + 1) * theColor.mAlpha) >> 8;
                int oma = 256 - a;
                ushort dest = *aDestPixels;

                *(aDestPixels++) =
                    ((((dest & aRMask) * oma + (src & aRMask) * a) >> 8) & aRMask) |
                    ((((dest & aGMask) * oma + (src & aGMask) * a) >> 8) & aGMask) |
                    ((((dest & aBMask) * oma + (src & aBMask) * a) >> 8) & aBMask);
            }
        }
    }
    else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
    {
        uint src =
            (((theColor.mRed * aRMask) >> 8) & aRMask) |
            (((theColor.mGreen * aGMask) >> 8) & aGMask) |
            (((theColor.mBlue * aBMask) >> 8) & aBMask);
        uint* theBits = (uint*)mLockedSurfaceDesc.lpSurface;

        for (int i = 0; i < theSpanCount; ++i)
        {
            Span* aSpan = &theSpans[i];
            int x = aSpan->mX - theCoverX;
            int y = aSpan->mY - theCoverY;

            uint* aDestPixels = &theBits[aSpan->mY * mWidth + aSpan->mX];
            const uchar* aCoverBits = &theCoverage[y * theCoverWidth + x];
            for (int w = 0; w < aSpan->mWidth; ++w)
            {
                int cover = *aCoverBits++;
                int a = ((cover + 1) * theColor.mAlpha) >> 8;
                int oma = 256 - a;
                uint dest = *aDestPixels;

                *(aDestPixels++) =
                    ((((dest & aRMask) * oma + (src & aRMask) * a) >> 8) & aRMask) |
                    ((((dest & aGMask) * oma + (src & aGMask) * a) >> 8) & aGMask) |
                    ((((dest & aBMask) * oma + (src & aBMask) * a) >> 8) & aBMask);
            }
        }
    }

    UnlockSurface();
    DeleteAllNonSurfaceData();
}

void DDImage::DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color &theColor, int theDrawMode, bool theAntiAlias)
{
	if (mDrawToBits || mHasAlpha || mHasTrans || mDDInterface->mIs3D)
	{
		MemoryImage::DrawLine(theStartX, theStartY, theEndX, theEndY, theColor, theDrawMode, theAntiAlias);
		return;
	}

	if (theStartY == theEndY)
	{
		int aStartX = min(theStartX, theEndX);
		int aEndX = max(theStartX, theEndX);

		FillRect(Rect(aStartX, theStartY, aEndX - aStartX + 1, theEndY - theStartY + 1), theColor, theDrawMode);
		return;
	}
	else if (theStartX == theEndX)
	{
		int aStartY = min(theStartY, theEndY);
		int aEndY = max(theStartY, theEndY);

		FillRect(Rect(theStartX, aStartY, theEndX - theStartX + 1, aEndY - aStartY + 1), theColor, theDrawMode);
		return;
	}

	CommitBits();

	if (theAntiAlias)
	{
		switch (theDrawMode)
		{
			case Graphics::DRAWMODE_NORMAL:
				NormalDrawLineAA(theStartX, theStartY, theEndX, theEndY, theColor);
				break;
			case Graphics::DRAWMODE_ADDITIVE:
				AdditiveDrawLineAA(theStartX, theStartY, theEndX, theEndY, theColor);
				break;
		}
	}
	else
	{
		switch (theDrawMode)
		{
			case Graphics::DRAWMODE_NORMAL:
				NormalDrawLine(theStartX, theStartY, theEndX, theEndY, theColor);
				break;
			case Graphics::DRAWMODE_ADDITIVE:
				AdditiveDrawLine(theStartX, theStartY, theEndX, theEndY, theColor);
				break;
		}
	}

	DeleteAllNonSurfaceData();
}

void DDImage::Blt(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode)
{
	theImage->mDrawn = true;

	//if (gDebug)
	//	mApp->CopyToClipboard("+DDImage::Blt");

	DBG_ASSERTE((theColor.mRed >= 0) && (theColor.mRed <= 255));
	DBG_ASSERTE((theColor.mGreen >= 0) && (theColor.mGreen <= 255));
	DBG_ASSERTE((theColor.mBlue >= 0) && (theColor.mBlue <= 255));
	DBG_ASSERTE((theColor.mAlpha >= 0) && (theColor.mAlpha <= 255));

	CommitBits();

	if (mDrawToBits || mHasAlpha || mHasTrans || (mDDInterface->mIs3D && this != mDDInterface->mNewCursorAreaImage && this != mDDInterface->mOldCursorAreaImage))
	{
		MemoryImage::Blt(theImage, theX, theY, theSrcRect, theColor, theDrawMode);
		return;
	}

	switch (theDrawMode)
	{
	case Graphics::DRAWMODE_NORMAL:
		NormalBlt(theImage, theX, theY, theSrcRect, theColor);
		break;
	case Graphics::DRAWMODE_ADDITIVE:
		AdditiveBlt(theImage, theX, theY, theSrcRect, theColor);
		break;
	}

	DeleteAllNonSurfaceData();
}

void DDImage::BltF(Image *theImage, float theX, float theY, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode)
{
	theImage->mDrawn = true;

	CommitBits();

	BltRotated(theImage, theX, theY, theSrcRect, theClipRect, theColor, theDrawMode, 0, 0, 0);
}

void DDImage::BltStretched(Image* theImage, const Rect& theDestRectOrig, const Rect& theSrcRectOrig, const Rect& theClipRect, const Color& theColor, int theDrawMode, bool fastStretch, bool mirror)
{
	theImage->mDrawn = true;

	DDImage* aSrcDDImage = dynamic_cast<DDImage*>(theImage);
	MemoryImage* aSrcMemoryImage = theImage->AsMemoryImage();

	CommitBits();

	Rect theDestRect;
	FRect theSrcRect;

	if (mirror)
	{
		if (!StretchBltMirrorClipHelper(theSrcRectOrig, theClipRect, theDestRectOrig, theSrcRect, theDestRect))
			return;

		theDestRect.mX += theDestRect.mWidth - 1;

		if (aSrcMemoryImage != NULL)
		{
			aSrcMemoryImage->CommitBits();

			// Ensure NativeAlphaData is calculated
			void* aNativeAlphaData = aSrcMemoryImage->GetNativeAlphaData(mDDInterface);

			#define _PLUSPLUS --
			if (theDrawMode == Graphics::DRAWMODE_NORMAL)
			{
				if (aSrcMemoryImage->mColorTable == NULL)
				{
					uint* aSrcBits = (uint*) aNativeAlphaData;

					#define SRC_TYPE uint
					#define READ_COLOR(ptr) (*(ptr))
					#include "DDI_FastStretch.inc"
					#undef SRC_TYPE
					#undef READ_COLOR
				}
				else
				{
					uint* aColorTable = (uint*) aNativeAlphaData;
					uchar* aSrcBits = aSrcMemoryImage->mColorIndices;

					#define SRC_TYPE uchar
					#define READ_COLOR(ptr) (aColorTable[*(ptr)])
					#include "DDI_FastStretch.inc"
					#undef SRC_TYPE
					#undef READ_COLOR
				}
			}
			else
			{
				if (aSrcMemoryImage->mColorTable == NULL)
				{
					uint* aSrcBits = (uint*) aNativeAlphaData;

					#define SRC_TYPE uint
					#define READ_COLOR(ptr) (*(ptr))
					#include "DDI_FastStretch_Additive.inc"
					#undef SRC_TYPE
					#undef READ_COLOR
				}
				else
				{
					uint* aColorTable = (uint*) aNativeAlphaData;
					uchar* aSrcBits = aSrcMemoryImage->mColorIndices;

					#define SRC_TYPE uchar
					#define READ_COLOR(ptr) (aColorTable[*(ptr)])
					#include "DDI_FastStretch_Additive.inc"
					#undef SRC_TYPE
					#undef READ_COLOR
				}
			}
			#undef _PLUSPLUS
		}
	}
	else
	{
		if (!StretchBltClipHelper(theSrcRectOrig, theClipRect, theDestRectOrig, theSrcRect, theDestRect))
			return;

		if (fastStretch)
		{
			if ((aSrcDDImage != NULL) && (theColor == Color::White) && (theDrawMode == Graphics::DRAWMODE_NORMAL) &&
				(!aSrcDDImage->mHasAlpha) && (!aSrcDDImage->mHasTrans) &&
				(mSurface != NULL) && (mSurface->HasSurface()))
			{
				DDBLTFX aBltFX;
				ZeroMemory(&aBltFX, sizeof(aBltFX));
				aBltFX.dwSize = sizeof(aBltFX);

				RECT aDestRect = {theDestRect.mX, theDestRect.mY, theDestRect.mX + theDestRect.mWidth, theDestRect.mY + theDestRect.mHeight};
				RECT aSrcRect = {(int)theSrcRect.mX, (int)theSrcRect.mY, (int)(theSrcRect.mX + theSrcRect.mWidth), (int)(theSrcRect.mY + theSrcRect.mHeight)};

				if (mLockCount > 0)
					mSurface->Unlock(NULL);

				mSurface->Blt(&aDestRect, aSrcDDImage->GetSurface(), &aSrcRect, DDBLT_WAIT, &aBltFX);

				if (mLockCount > 0)
				{
					if (mSurface->Lock(&mLockedSurfaceDesc) != DD_OK)
						return;
				}
			}
			else if (aSrcMemoryImage != NULL)
			{
				aSrcMemoryImage->CommitBits();

				// Ensure NativeAlphaData is calculated
				void* aNativeAlphaData = aSrcMemoryImage->GetNativeAlphaData(mDDInterface);

				#define _PLUSPLUS ++
				if (theDrawMode == Graphics::DRAWMODE_NORMAL)
				{
					if (aSrcMemoryImage->mColorTable == NULL)
					{
						uint* aSrcBits = (uint*) aNativeAlphaData;

						#define SRC_TYPE uint
						#define READ_COLOR(ptr) (*(ptr))
						#include "DDI_FastStretch.inc"
						#undef SRC_TYPE
						#undef READ_COLOR
					}
					else
					{
						uint* aColorTable = (uint*) aNativeAlphaData;
						uchar* aSrcBits = aSrcMemoryImage->mColorIndices;

						#define SRC_TYPE uchar
						#define READ_COLOR(ptr) (aColorTable[*(ptr)])
						#include "DDI_FastStretch.inc"
						#undef SRC_TYPE
						#undef READ_COLOR
					}
				}
				else
				{
					if (aSrcMemoryImage->mColorTable == NULL)
					{
						uint* aSrcBits = (uint*) aNativeAlphaData;

						#define SRC_TYPE uint
						#define READ_COLOR(ptr) (*(ptr))
						#include "DDI_FastStretch_Additive.inc"
						#undef SRC_TYPE
						#undef READ_COLOR
					}
					else
					{
						uint* aColorTable = (uint*) aNativeAlphaData;
						uchar* aSrcBits = aSrcMemoryImage->mColorIndices;

						#define SRC_TYPE uchar
						#define READ_COLOR(ptr) (aColorTable[*(ptr)])
						#include "DDI_FastStretch_Additive.inc"
						#undef SRC_TYPE
						#undef READ_COLOR
					}
				}
				#undef _PLUSPLUS
			}
		}
		else
		{
			if ((mDrawToBits) || (mHasAlpha) || (mHasTrans) || (mDDInterface->mIs3D))
			{
				MemoryImage::BltStretched(theImage, theDestRectOrig, theSrcRectOrig, theClipRect, theColor, theDrawMode, fastStretch, mirror);
				return;
			}

			// Stretch it to a temporary image
			MemoryImage aTempImage(mApp);
			Rect aTempRect(0, 0, theDestRect.mWidth, theDestRect.mHeight);

			aTempImage.Create(theDestRect.mWidth, theDestRect.mHeight);
			aTempImage.SlowStretchBlt(theImage, aTempRect, theSrcRect, theColor, 0);

			Blt(&aTempImage, theDestRect.mX, theDestRect.mY, aTempRect, theColor, theDrawMode);
		}

		DeleteAllNonSurfaceData();
	}

	DeleteAllNonSurfaceData();
}

void DDImage::BltRotated(Image* theImage, float theX, float theY, const Rect &theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY)
{
	theImage->mDrawn = true;

	CommitBits();

	if (mNoLock)
		return;

	if ((mDrawToBits) || (mHasAlpha) || (mHasTrans) || (mDDInterface->mIs3D))
	{
		MemoryImage::BltRotated(theImage, theX, theY, theSrcRect, theClipRect, theColor, theDrawMode, theRot, theRotCenterX, theRotCenterY);
		return;
	}

	FRect aDestRect;
	if (!BltRotatedClipHelper(theX, theY, theSrcRect, theClipRect, theRot, aDestRect, theRotCenterX, theRotCenterY))
		return;

	MemoryImage* aMemoryImage = theImage->AsMemoryImage();
	DDImage* aDDImage = dynamic_cast<DDImage*>(theImage);

	if (aMemoryImage != NULL)
	{
		aMemoryImage->CommitBits();

		if (theDrawMode == Graphics::DRAWMODE_NORMAL)
		{
			if (aMemoryImage->mColorTable == NULL)
			{
				ulong* aSrcBits = aMemoryImage->GetBits() + theSrcRect.mX + theSrcRect.mY*aMemoryImage->GetWidth();

				#define SRC_TYPE ulong
				#define READ_COLOR(ptr) (*(ptr))
				#include "DDI_BltRotated.inc"
				#undef SRC_TYPE
				#undef READ_COLOR
			}
			else
			{
				ulong* aColorTable = aMemoryImage->mColorTable;
				uchar* aSrcBits = aMemoryImage->mColorIndices + theSrcRect.mX + theSrcRect.mY*aMemoryImage->GetWidth();

				#define SRC_TYPE uchar
				#define READ_COLOR(ptr) (aColorTable[*(ptr)])
				#include "DDI_BltRotated.inc"
				#undef SRC_TYPE
				#undef READ_COLOR
			}
		}
		else
		{
			if (aMemoryImage->mColorTable == NULL)
			{
				ulong* aSrcBits = aMemoryImage->GetBits() + theSrcRect.mX + theSrcRect.mY*aMemoryImage->GetWidth();

				#define SRC_TYPE ulong
				#define READ_COLOR(ptr) (*(ptr))
				#include "DDI_BltRotated_Additive.inc"
				#undef SRC_TYPE
				#undef READ_COLOR
			}
			else
			{
				ulong* aColorTable = aMemoryImage->mColorTable;
				uchar* aSrcBits = aMemoryImage->mColorIndices + theSrcRect.mX + theSrcRect.mY*aMemoryImage->GetWidth();

				#define SRC_TYPE uchar
				#define READ_COLOR(ptr) (aColorTable[*(ptr)])
				#include "DDI_BltRotated_Additive.inc"
				#undef SRC_TYPE
				#undef READ_COLOR
			}
		}
	}

	DeleteAllNonSurfaceData();
}

void DDImage::BltMatrix(Image *theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect &theClipRect, const Color &theColor, int theDrawMode, const Rect &theSrcRect, bool blend)
{
	theImage->mDrawn = true;

	if (!LockSurface())
		return;

	int aPixelFormat;
	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
		aPixelFormat = 0x888;
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask == 0xf800 && mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask == 0x07e0 && mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask == 0x001f)
		aPixelFormat = 0x565;
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask == 0x7c00 && mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask == 0x03e0 && mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask == 0x001f)
		aPixelFormat = 0x555;
	else
		DBG_ASSERTE(FALSE);

	BltMatrixHelper(theImage,x,y,theMatrix,theClipRect,theColor,theDrawMode,theSrcRect,mLockedSurfaceDesc.lpSurface,mLockedSurfaceDesc.lPitch,aPixelFormat,blend);

	UnlockSurface();

	DeleteAllNonSurfaceData();
}

void DDImage::BltMirror(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode)
{
	DBG_ASSERTE((theColor.mRed >= 0) && (theColor.mRed <= 255));
	DBG_ASSERTE((theColor.mGreen >= 0) && (theColor.mGreen <= 255));
	DBG_ASSERTE((theColor.mBlue >= 0) && (theColor.mBlue <= 255));
	DBG_ASSERTE((theColor.mAlpha >= 0) && (theColor.mAlpha <= 255));

	CommitBits();

	switch (theDrawMode)
	{
		case Graphics::DRAWMODE_NORMAL:
			NormalBltMirror(theImage, theX, theY, theSrcRect, theColor);
			break;
		case Graphics::DRAWMODE_ADDITIVE:
			AdditiveBltMirror(theImage, theX, theY, theSrcRect, theColor);
			break;
	}

	DeleteAllNonSurfaceData();
}

void DDImage::BltTriangles(Image *theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles, const Color &theColor, int theDrawMode, float tx, float ty, bool blend, const Rect *theClipRect)
{
	theTexture->mDrawn = true;

	if (!LockSurface())
		return;

	int aPixelFormat;   // left uninitialized if no format below matches
	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
		aPixelFormat = 0x888;
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask == 0xf800 &&
		mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask == 0x07e0 &&
		mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask == 0x001f)
		aPixelFormat = 0x565;
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask == 0x7c00 &&
		mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask == 0x03e0 &&
		mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask == 0x001f)
		aPixelFormat = 0x555;

	BltTrianglesTexHelper(theTexture, theVertices, theNumTriangles, *theClipRect, theColor, theDrawMode,
		mLockedSurfaceDesc.lpSurface, mLockedSurfaceDesc.lPitch, aPixelFormat, tx, ty, blend);
	UnlockSurface();

	DeleteAllNonSurfaceData();
}

DDImage *DDImage::ReadFromCache(const std::string &aPath, const std::string &aVariant)
{
	// TODO: Implement
	return nullptr;
}

void DDImage::WriteToCache(const std::string &aPath, const std::string &aVariant)
{
	// TODO: Implement
}

IDXSurface *DDImage::GetSurface()
{
	//TODO: Log if generate surface fails

	if (mSurface != nullptr)
		mSurface->GenerateDDSurface(this);

	return mSurface;
}

void DDImage::BitsChanged()
{
	MemoryImage::BitsChanged();

	if (mSurface != nullptr)
		mSurface->Release();
	mSurface = nullptr;
}

void DDImage::CommitBits()
{
    if (mSurface == nullptr)
    {
        MemoryImage::CommitBits();
        return;
    }
}

ulong *DDImage::GetBits()
{
    if (mBits == nullptr)
    {
        if (mSurface == nullptr)
            return MemoryImage::GetBits();

        if (mNoLock)
            return nullptr;

        mBits = mSurface->GetBits(this);
    }

    return mBits;
}

void DDImage::FillRect(const Rect &theRect, const Color &theColor, int theDrawMode)
{
    CommitBits();
    if (mDrawToBits || mHasAlpha || mHasTrans || mDDInterface->mIs3D)
    {
        MemoryImage::FillRect(theRect, theColor, theDrawMode);
        return;
    }

    switch (theDrawMode)
    {
        case Graphics::DRAWMODE_NORMAL:
            NormalFillRect(theRect, theColor);
            break;
        case Graphics::DRAWMODE_ADDITIVE:
            AdditiveFillRect(theRect, theColor);
            break;
    }

    DeleteAllNonSurfaceData();
}

void DDImage::NormalFillRect(const Rect &theRect, const Color &theColor)
{
	if (mNoLock)
		return;

	if (!LockSurface())
		return;

	ulong aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	ulong aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	ulong aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

	ulong aRRoundAdd = aRMask;
	ulong aGRoundAdd = aGMask;
	ulong aBRoundAdd = aBMask;

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		if (theColor.mAlpha == 255)
		{
			ushort aColor =
				((((theColor.mRed * aRMask) + aRRoundAdd) >> 8) & aRMask) |
				((((theColor.mGreen * aGMask) + aGRoundAdd) >> 8) & aGMask) |
				((((theColor.mBlue * aBMask) + aBRoundAdd) >> 8) & aBMask);

			ushort* aDestPixelsRow = ((ushort*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/2) + theRect.mX;

			for (int y = 0; y < theRect.mHeight; y++)
			{
				ushort* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theRect.mWidth; x++)
					*(aDestPixels++) = aColor;

				aDestPixelsRow += mLockedSurfaceDesc.lPitch/2;
			}
		}
		else
		{
			ushort src =
				((((((theColor.mRed * theColor.mAlpha + 0x80) >> 8) * aRMask) + aRRoundAdd) >> 8) & aRMask) +
				((((((theColor.mGreen * theColor.mAlpha + 0x80) >> 8) * aGMask) + aGRoundAdd) >> 8) & aGMask) +
				((((((theColor.mBlue * theColor.mAlpha + 0x80) >> 8) * aBMask) + aBRoundAdd) >> 8) & aBMask);
			int oma = 256 - theColor.mAlpha;

			ushort* aDestPixelsRow = ((ushort*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/2) + theRect.mX;

			for (int y = 0; y < theRect.mHeight; y++)
			{
				ushort* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theRect.mWidth; x++)
				{
					ushort dest = *aDestPixels;

					*(aDestPixels++) = src +
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);
				}

				aDestPixelsRow += mLockedSurfaceDesc.lPitch/2;
			}
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		if (theColor.mAlpha == 255)
		{
			ulong aColor =
				((((theColor.mRed * aRMask)) >> 8) & aRMask) |
				((((theColor.mGreen * aGMask)) >> 8) & aGMask) |
				((((theColor.mBlue * aBMask)) >> 8) & aBMask);

			ulong* aDestPixelsRow = ((ulong*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/4) + theRect.mX;

			for (int y = 0; y < theRect.mHeight; y++)
			{
				ulong* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theRect.mWidth; x++)
					*(aDestPixels++) = aColor;

				aDestPixelsRow += mLockedSurfaceDesc.lPitch/4;
			}
		}
		else
		{
			ulong src =
				((((((theColor.mRed * theColor.mAlpha + 0x7F) >> 8) * aRMask) + aRRoundAdd) >> 8) & aRMask) +
				((((((theColor.mGreen * theColor.mAlpha + 0x7F) >> 8) * aGMask) + aGRoundAdd) >> 8) & aGMask) +
				((((((theColor.mBlue * theColor.mAlpha + 0x7F) >> 8) * aBMask) + aBRoundAdd) >> 8) & aBMask);
			int oma = 256 - theColor.mAlpha;

			ulong* aDestPixelsRow = ((ulong*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/4) + theRect.mX;

			for (int y = 0; y < theRect.mHeight; y++)
			{
				ulong* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theRect.mWidth; x++)
				{
					ulong dest = *aDestPixels;

					*(aDestPixels++) = src +
						(((((dest & aRMask) * oma)) >> 8) & aRMask) +
						(((((dest & aGMask) * oma)) >> 8) & aGMask) +
						(((((dest & aBMask) * oma)) >> 8) & aBMask);
				}

				aDestPixelsRow += mLockedSurfaceDesc.lPitch/4;
			}
		}
	}

	UnlockSurface();
}

void DDImage::AdditiveFillRect(const Rect &theRect, const Color &theColor)
{
	if (mNoLock)
		return;

	if (!LockSurface())
		return;

	ulong aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	ulong aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	ulong aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

	ulong aRRoundAdd = aRMask >> 1;
	ulong aGRoundAdd = aGMask >> 1;
	ulong aBRoundAdd = aBMask >> 1;

	int aRedShift = mDDInterface->mRedShift;
	int aGreenShift = mDDInterface->mGreenShift;
	int aBlueShift = mDDInterface->mBlueShift;

	int* aMaxRedTable = mDDInterface->mRedAddTable;
	int* aMaxGreenTable = mDDInterface->mGreenAddTable;
	int* aMaxBlueTable = mDDInterface->mBlueAddTable;

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		ushort rc = ((theColor.mRed * theColor.mAlpha) / 255) >> (8-mDDInterface->mRedBits);
		ushort gc = ((theColor.mGreen * theColor.mAlpha) / 255) >> (8-mDDInterface->mGreenBits);
		ushort bc = ((theColor.mBlue * theColor.mAlpha) / 255) >> (8-mDDInterface->mBlueBits);

		ushort* aDestPixelsRow = ((ushort*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/2) + theRect.mX;

		for (int y = 0; y < theRect.mHeight; y++)
		{
			ushort* aDestPixels = aDestPixelsRow;

			for (int x = 0; x < theRect.mWidth; x++)
			{
				ushort dest = *aDestPixels;

				int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*(aDestPixels++) =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);
			}

			aDestPixelsRow += mLockedSurfaceDesc.lPitch/2;
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		ulong rc = ((theColor.mRed * theColor.mAlpha) / 255) >> (8-mDDInterface->mRedBits);
		ulong gc = ((theColor.mGreen * theColor.mAlpha) / 255) >> (8-mDDInterface->mGreenBits);
		ulong bc = ((theColor.mBlue * theColor.mAlpha) / 255) >> (8-mDDInterface->mBlueBits);

		ulong* aDestPixelsRow = ((ulong*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/4) + theRect.mX;

		for (int y = 0; y < theRect.mHeight; y++)
		{
			ulong* aDestPixels = aDestPixelsRow;

			for (int x = 0; x < theRect.mWidth; x++)
			{
				ulong dest = *aDestPixels;

				int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*(aDestPixels++) =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);
			}

			aDestPixelsRow += mLockedSurfaceDesc.lPitch/4;
		}
	}

	UnlockSurface();
}

void DDImage::NormalBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor)
{
	theImage->mDrawn = true;

	MemoryImage* aMemoryImage = theImage->AsMemoryImage();
	DDImage* aDDImage = dynamic_cast<DDImage*>(theImage);

	if (aMemoryImage != nullptr)
	{
		aMemoryImage->CommitBits();

		RECT aDestRect = {theX, theY, theX + theSrcRect.mWidth, theY + theSrcRect.mHeight};
		RECT aSrcRect = {theSrcRect.mX, theSrcRect.mY, theSrcRect.mX + theSrcRect.mWidth, theSrcRect.mY + theSrcRect.mHeight};

		//TODO:
		if ((aMemoryImage->mIsVolatile) && ((aDDImage == nullptr) || (aDDImage->mSurface == nullptr)) &&
			(!mNoLock) && (theColor == Color::White))
		{
			if (aMemoryImage->mColorTable == nullptr)
			{
				ulong* aSrcBits = aMemoryImage->GetBits();

				#define SRC_TYPE ulong
				#define NEXT_SRC_COLOR (*(aSrcPixels++))
				#include "DDI_NormalBlt_Volatile.inc"
				#undef	SRC_TYPE
				#undef NEXT_SRC_COLOR
			}
			else
			{
				ulong* aColorTable = aMemoryImage->mColorTable;
				uchar* aSrcBits = aMemoryImage->mColorIndices;

				#define SRC_TYPE uchar
				#define NEXT_SRC_COLOR (aColorTable[*(aSrcPixels++)])

				#include "DDI_NormalBlt_Volatile.inc"

				#undef SRC_TYPE
				#undef NEXT_SRC_COLOR
			}
		}
		else if ((aMemoryImage->mHasAlpha) || (theColor != Color::White))
		{
			if (mNoLock)
				return;

 			if (!LockSurface())
				return;

			// Ensure NativeAlphaData is calculated
			void *aNativeData = aMemoryImage->GetNativeAlphaData(mDDInterface);

			// Ensure RunLength data is calculated
			uchar* aSrcRLAlphaData = aMemoryImage->GetRLAlphaData();

			#define _PLUSPLUS ++
			#define _PLUSEQUALS +=
			if (aMemoryImage->mColorTable == NULL)
			{
				ulong* aSrcPixelsRow = ((ulong*) aNativeData) + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
				ulong* aSrcPixels;

				#define NEXT_SRC_COLOR (*(aSrcPixels++))
				#define PEEK_SRC_COLOR (*aSrcPixels)

				#include "DDI_AlphaBlt.inc"

				#undef NEXT_SRC_COLOR
				#undef PEEK_SRC_COLOR
			}
			else
			{
				ulong* aNativeColorTable = (ulong*) aNativeData;

				uchar* aSrcPixelsRow = aMemoryImage->mColorIndices + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
				uchar* aSrcPixels;

				#define NEXT_SRC_COLOR (aNativeColorTable[*(aSrcPixels++)])
				#define PEEK_SRC_COLOR (aNativeColorTable[*aSrcPixels])

				#include "DDI_AlphaBlt.inc"

				#undef NEXT_SRC_COLOR
				#undef PEEK_SRC_COLOR
			}

			#undef _PLUSPLUS
			#undef _PLUSEQUALS
			UnlockSurface();
		}
		else if ((aDDImage == nullptr) || (aDDImage->mSurface == nullptr))
		{
			if (mNoLock)
				return;

			//TODO: Have some sort of cool thing here

			if (!LockSurface())
				return;

			void* aNativeAlphaData = aMemoryImage->GetNativeAlphaData(mDDInterface);

			if (aMemoryImage->mColorTable == NULL)
			{
				ulong* aSrcPixelsRow = ((ulong*) aNativeAlphaData) + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
				ulong* aSrcPixels;

				#define NEXT_SRC_COLOR (*(aSrcPixels++))
				#define PEEK_SRC_COLOR (*aSrcPixels)

				#include "DDI_FastBlt_NoAlpha.inc"

				#undef NEXT_SRC_COLOR
				#undef PEEK_SRC_COLOR
			}
			else
			{
				ulong* aNativeAlphaColorTable = (ulong*) aNativeAlphaData;

				uchar* aSrcPixelsRow = aMemoryImage->mColorIndices + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
				uchar* aSrcPixels;

				#define NEXT_SRC_COLOR (aNativeAlphaColorTable[*(aSrcPixels++)])
				#define PEEK_SRC_COLOR (aNativeAlphaColorTable[*aSrcPixels])

				#include "DDI_FastBlt_NoAlpha.inc"

				#undef NEXT_SRC_COLOR
				#undef PEEK_SRC_COLOR
			}
		}
		else
		{
			if (mLockCount > 0)
				mSurface->Unlock(nullptr);

			DDBLTFX aBltFX;
			ZeroMemory(&aBltFX, sizeof(aBltFX));
			aBltFX.dwSize = sizeof(aBltFX);

			DWORD aFlags = DDBLT_WAIT;

			if (aDDImage->mHasTrans)
				aFlags |= DDBLT_KEYSRC;

			HRESULT aResult = GetSurface()->Blt(&aDestRect, aDDImage->GetSurface(), &aSrcRect, aFlags, &aBltFX);

			if (mLockCount > 0)
			{
				if (mSurface->Lock(&mLockedSurfaceDesc) != DD_OK)
					return;
			}
		}
	}
}

void DDImage::AdditiveBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor)
{
	theImage->mDrawn = true;

	if (mNoLock)
		return;

	MemoryImage* aMemoryImage = dynamic_cast<MemoryImage*>(theImage);
	DDImage* aDDImage = dynamic_cast<DDImage*>(theImage);

	if (aMemoryImage != NULL)
	{
		if (!LockSurface())
			return;

		// Ensure NativeAlphaData is calculated
		void* aNativeAlphaData = aMemoryImage->GetNativeAlphaData(mDDInterface);

#define _PLUSPLUS ++
#define _PLUSEQUALS +=
		if (aMemoryImage->mColorTable == NULL)
		{
			ulong* aSrcPixelsRow = ((ulong*) aNativeAlphaData) + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
			ulong* aSrcPixels;

#define NEXT_SRC_COLOR (*(aSrcPixels++))
#define PEEK_SRC_COLOR (*aSrcPixels)

#include "DDI_Additive.inc"

#undef NEXT_SRC_COLOR
#undef PEEK_SRC_COLOR
		}
		else
		{
			ulong* aNativeAlphaColorTable = (ulong*) aNativeAlphaData;

			uchar* aSrcPixelsRow = aMemoryImage->mColorIndices + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
			uchar* aSrcPixels;

#define NEXT_SRC_COLOR (aNativeAlphaColorTable[*(aSrcPixels++)])
#define PEEK_SRC_COLOR (aNativeAlphaColorTable[*aSrcPixels])

#include "DDI_Additive.inc"

#undef NEXT_SRC_COLOR
#undef PEEK_SRC_COLOR
		}
#undef _PLUSPLUS
#undef _PLUSEQUALS

		UnlockSurface();
	}
}

void DDImage::NormalDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	if (mNoLock)
		return;


	if (!LockSurface())
		return;

	uint aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	uint aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	uint aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;
	uint color = (((theColor.mRed * aRMask) >> 8) & aRMask) |
					(((theColor.mGreen * aGMask) >> 8) & aGMask) |
					(((theColor.mBlue * aBMask) >> 8) & aBMask);

	int aX0 = (int)theStartX, aX1 = (int)theEndX;
	int aY0 = (int)theStartY, aY1 = (int)theEndY;
	int aXinc = 1;
	if (aY0 > aY1)
	{
		int aTempX = aX0, aTempY = aY0;
		aX0 = aX1; aY0 = aY1;
		aX1 = aTempX; aY1 = aTempY;
		double aTempXd = theStartX, aTempYd = theStartY;
		theStartX = theEndX; theStartY = theEndY;
		theEndX = aTempXd; theEndY = aTempYd;
	}

	int dx = aX1 - aX0;
	int dy = aY1 - aY0;
	double dxd = theEndX - theStartX;
	double dyd = theEndY - theStartY;
	if (dx < 0)
	{
		dx = -dx;
		aXinc = -1;
		dxd = -dxd;
	}

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		uint* aBits = (uint*)mLockedSurfaceDesc.lpSurface;
		if (theColor.mAlpha != 255)
		{
			#define PIXEL_TYPE			uint
			#define CALC_WEIGHT_A(w)	(((w) * (theColor.mAlpha+1)) >> 8)
			#define BLEND_PIXEL(p) \
				if (a != 0) \
				{ \
							*(p) = \
									((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) | \
									((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00); \
				}
			const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(PIXEL_TYPE);

			#include "GENERIC_DrawLineAA.inc"

			#undef PIXEL_TYPE
			#undef CALC_WEIGHT_A
			#undef BLEND_PIXEL
		}
		else
		{
			#define PIXEL_TYPE			uint
			#define CALC_WEIGHT_A(w)	(w)
			#define BLEND_PIXEL(p) \
				if (a != 0) \
				{ \
							*(p) = \
									((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) | \
									((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00); \
				}
			const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(PIXEL_TYPE);

			#include "GENERIC_DrawLineAA.inc"

			#undef PIXEL_TYPE
			#undef CALC_WEIGHT_A
			#undef BLEND_PIXEL
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		ushort* aBits = (ushort*)mLockedSurfaceDesc.lpSurface;
		if (aGMask == 0x3E0) // 5-5-5
		{
			#define PIXEL_TYPE			ushort
			#define BLEND_PIXEL(p) \
				if (a != 0) \
				{ \
					a >>= 3; \
					oma >>= 3; \
					uint _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F; \
					uint _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F; \
					*(p) = (_src | (_src>>16)) + (_dest | (_dest>>16)); \
				}
			const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(PIXEL_TYPE);
			if (theColor.mAlpha != 255)
			{
				#define CALC_WEIGHT_A(w)	(((w) * (theColor.mAlpha+1)) >> 8)
				#include "GENERIC_DrawLineAA.inc"
				#undef CALC_WEIGHT_A
			}
			else
			{
				#define CALC_WEIGHT_A(w)	(w)
				#include "GENERIC_DrawLineAA.inc"
				#undef CALC_WEIGHT_A
			}
			#undef PIXEL_TYPE
			#undef BLEND_PIXEL
		}
		else if (aGMask == 0x7E0) // 5-6-5
		{
			#define PIXEL_TYPE			ushort
			#define BLEND_PIXEL(p) \
				if (a != 0) \
				{ \
					a >>= 3; \
					oma >>= 3; \
					uint _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F; \
					uint _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F; \
					*(p) = (_src | (_src>>16)) + (_dest | (_dest>>16)); \
				}
			const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(PIXEL_TYPE);
			if (theColor.mAlpha != 255)
			{
				#define CALC_WEIGHT_A(w)	(((w) * (theColor.mAlpha+1)) >> 8)
				#include "GENERIC_DrawLineAA.inc"
				#undef CALC_WEIGHT_A
			}
			else
			{
				#define CALC_WEIGHT_A(w)	(w)
				#include "GENERIC_DrawLineAA.inc"
				#undef CALC_WEIGHT_A
			}
			#undef PIXEL_TYPE
			#undef BLEND_PIXEL
		}
		else
		{
			if (theColor.mAlpha != 255)
			{
				#define PIXEL_TYPE			ushort
				#define CALC_WEIGHT_A(w)	(((w) * (theColor.mAlpha+1)) >> 8)
				#define BLEND_PIXEL(p) \
					if (a != 0) \
					{ \
								*(p) = \
										((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) | \
										((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) | \
										((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask); \
					}
				const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(PIXEL_TYPE);

				#include "GENERIC_DrawLineAA.inc"

				#undef PIXEL_TYPE
				#undef CALC_WEIGHT_A
				#undef BLEND_PIXEL
			}
			else
			{
				#define PIXEL_TYPE			ushort
				#define CALC_WEIGHT_A(w)	(w)
				#define BLEND_PIXEL(p) \
					if (a != 0) \
					{ \
								*(p) = \
										((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) | \
										((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) | \
										((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask); \
					}
				const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(PIXEL_TYPE);

				#include "GENERIC_DrawLineAA.inc"

				#undef PIXEL_TYPE
				#undef CALC_WEIGHT_A
				#undef BLEND_PIXEL
			}
		}
	}

	UnlockSurface();
}

void DDImage::AdditiveDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	// TODO: Missing in original binary
}

void DDImage::NormalDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	if (mNoLock)
		return;

	double aMinX = min(theStartX, theEndX);
	double aMinY = min(theStartY, theEndY);
	double aMaxX = max(theStartX, theEndX);
	double aMaxY = max(theStartY, theEndY);


	if (!LockSurface())
		return;

	uint aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	uint aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	uint aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

	uint aRRoundAdd = aRMask >> 1;
	uint aGRoundAdd = aGMask >> 1;
	uint aBRoundAdd = aBMask >> 1;

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		if (theColor.mAlpha == 255)
		{
			ushort aColor = (ushort)
				(((((theColor.mRed * aRMask) + aRRoundAdd) >> 8) & aRMask) |
				((((theColor.mGreen * aGMask) + aGRoundAdd) >> 8) & aGMask) |
				((((theColor.mBlue * aBMask) + aBRoundAdd) >> 8) & aBMask));

			double dv = theEndY - theStartY;
			double dh = theEndX - theStartX;
			int minG, maxG, G, DeltaG1, DeltaG2;
			double swap;
			int inc = 1;
			int aCurX;
			int aCurY;
			int aRowWidth = mLockedSurfaceDesc.lPitch/2;
			int aRowAdd = aRowWidth;

			if (fabs(dv) < fabs(dh))
			{
				// Mostly horizontal
				if (dh < 0)
				{
					dh = -dh;
					dv = -dv;
					swap = theEndY;
					theEndY = theStartY;
					theStartY = swap;
					swap = theEndX;
					theEndX = theStartX;
					theStartX = swap;
				}
				if (dv < 0)
				{
					dv = -dv;
					inc = -1;
					aRowAdd = -aRowAdd;
				}

				ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				*aDestPixels = aColor;
				aDestPixels++;

				aCurY = (int) theStartY;
				aCurX = (int) theStartX + 1;

				G = 2 * dv - dh;
				DeltaG1 = 2 * (dv - dh);
				DeltaG2 = 2 * dv;

				G += DeltaG2 * (theStartY - (int) theStartY);

				while (aCurX <= theEndX)
				{
					if (G > 0)
					{
						G += DeltaG1;
						aCurY += inc;
						aDestPixels += aRowAdd;

						if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
							break;
					}
					else
						G += DeltaG2;

					*aDestPixels = aColor;

					aCurX++;
					aDestPixels++;
				}
			}
			else
			{
				// Mostly vertical
				if ( dv < 0 )
				{
					dh = -dh;
					dv = -dv;
					swap = theEndY;
					theEndY = theStartY;
					theStartY = swap;
					swap = theEndX;
					theEndX = theStartX;
					theStartX = swap;
				}

				if (dh < 0)
				{
					dh = -dh;
					inc = -1;
				}

				ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * mLockedSurfaceDesc.lPitch/2) + (int) theStartX;
				*aDestPixels = aColor;
				aDestPixels += aRowAdd;

				aCurX = theStartX;
				aCurY = theStartY + 1;

				G = 2 * dh - dv;
				minG = maxG = G;
				DeltaG1 = 2 * ( dh - dv );
				DeltaG2 = 2 * dh;

				G += DeltaG2 * (theStartX - (int) theStartX);

				while (aCurY <= theEndY)
				{
					if ( G > 0 )
					{
						G += DeltaG1;
						aCurX += inc;
						aDestPixels += inc;

						if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
							break;
					}
					else
						G += DeltaG2;

					*aDestPixels = aColor;

					aCurY++;
					aDestPixels += aRowAdd;
				}
			}
		}
		else
		{
			ushort src =
				((((((theColor.mRed * theColor.mAlpha + 0x80) >> 8) * aRMask) + aRRoundAdd) >> 8) & aRMask) +
				((((((theColor.mGreen * theColor.mAlpha + 0x80) >> 8) * aGMask) + aGRoundAdd) >> 8) & aGMask) +
				((((((theColor.mBlue * theColor.mAlpha + 0x80) >> 8) * aBMask) + aBRoundAdd) >> 8) & aBMask);
			int oma = 256 - theColor.mAlpha;

			double dv = theEndY - theStartY;
			double dh = theEndX - theStartX;
			int minG, maxG, G, DeltaG1, DeltaG2;
			double swap;
			int inc = 1;
			int aCurX;
			int aCurY;
			int aRowWidth = mLockedSurfaceDesc.lPitch/2;
			int aRowAdd = aRowWidth;

			if (fabs(dv) < fabs(dh))
			{
				// Mostly horizontal
				if (dh < 0)
				{
					dh = -dh;
					dv = -dv;
					swap = theEndY;
					theEndY = theStartY;
					theStartY = swap;
					swap = theEndX;
					theEndX = theStartX;
					theStartX = swap;
				}
				if (dv < 0)
				{
					dv = -dv;
					inc = -1;
					aRowAdd = -aRowAdd;
				}

				ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				ushort dest = *aDestPixels;
				*(aDestPixels++) = src +
					(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
					(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
					(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);

				aCurY = theStartY;
				aCurX = theStartX + 1;

				G = 2 * dv - dh;
				DeltaG1 = 2 * (dv - dh);
				DeltaG2 = 2 * dv;

				G += DeltaG2 * (theStartY - (int) theStartY);

				while (aCurX <= theEndX)
				{
					if (G > 0)
					{
						G += DeltaG1;
						aCurY += inc;
						aDestPixels += aRowAdd;

						if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
							break;
					}
					else
						G += DeltaG2;

					dest = *aDestPixels;
					*(aDestPixels++) = src +
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);

					aCurX++;
				}
			}
			else
			{
				// Mostly vertical
				if ( dv < 0 )
				{
					dh = -dh;
					dv = -dv;
					swap = theEndY;
					theEndY = theStartY;
					theStartY = swap;
					swap = theEndX;
					theEndX = theStartX;
					theStartX = swap;
				}

				if (dh < 0)
				{
					dh = -dh;
					inc = -1;
				}

				ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * mLockedSurfaceDesc.lPitch/2) + (int) theStartX;
				ushort dest = *aDestPixels;
				*aDestPixels = src +
					(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
					(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
					(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);
				aDestPixels += aRowAdd;

				aCurX = theStartX;
				aCurY = theStartY + 1;

				G = 2 * dh - dv;
				minG = maxG = G;
				DeltaG1 = 2 * ( dh - dv );
				DeltaG2 = 2 * dh;

				G += DeltaG2 * (theStartX - (int) theStartX);

				while (aCurY <= theEndY)
				{
					if ( G > 0 )
					{
						G += DeltaG1;
						aCurX += inc;
						aDestPixels += inc;

						if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
							break;
					}
					else
						G += DeltaG2;

					dest = *aDestPixels;
					*aDestPixels = src +
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);

					aCurY++;
					aDestPixels += aRowAdd;
				}
			}
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		if (theColor.mAlpha == 255)
		{
			uint aColor =
				((((theColor.mRed * aRMask) + aRRoundAdd) >> 8) & aRMask) |
				((((theColor.mGreen * aGMask) + aGRoundAdd) >> 8) & aGMask) |
				((((theColor.mBlue * aBMask) + aBRoundAdd) >> 8) & aBMask);

			double dv = theEndY - theStartY;
			double dh = theEndX - theStartX;
			int minG, maxG, G, DeltaG1, DeltaG2;
			double swap;
			int inc = 1;
			int aCurX;
			int aCurY;
			int aRowWidth = mLockedSurfaceDesc.lPitch/4;
			int aRowAdd = aRowWidth;;

			if (fabs(dv) < fabs(dh))
			{
				// Mostly horizontal
				if (dh < 0)
				{
					dh = -dh;
					dv = -dv;
					swap = theEndY;
					theEndY = theStartY;
					theStartY = swap;
					swap = theEndX;
					theEndX = theStartX;
					theStartX = swap;
				}
				if (dv < 0)
				{
					dv = -dv;
					inc = -1;
					aRowAdd = -aRowAdd;
				}

				uint* aDestPixels = ((uint*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				*aDestPixels = aColor;
				aDestPixels++;

				aCurY = theStartY;
				aCurX = theStartX + 1;

				G = 2 * dv - dh;
				DeltaG1 = 2 * (dv - dh);
				DeltaG2 = 2 * dv;

				G += DeltaG2 * (theStartY - (int) theStartY);

				while (aCurX <= theEndX)
				{
					if (G > 0)
					{
						G += DeltaG1;
						aCurY += inc;
						aDestPixels += aRowAdd;

						if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
							break;
					}
					else
						G += DeltaG2;

					*aDestPixels = aColor;

					aCurX++;
					aDestPixels++;
				}
			}
			else
			{
				// Mostly vertical
				if ( dv < 0 )
				{
					dh = -dh;
					dv = -dv;
					swap = theEndY;
					theEndY = theStartY;
					theStartY = swap;
					swap = theEndX;
					theEndX = theStartX;
					theStartX = swap;
				}

				if (dh < 0)
				{
					dh = -dh;
					inc = -1;
				}

				uint* aDestPixels = ((uint*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				*aDestPixels = aColor;
				aDestPixels += aRowAdd;

				aCurX = theStartX;
				aCurY = theStartY + 1;

				G = 2 * dh - dv;
				minG = maxG = G;
				DeltaG1 = 2 * ( dh - dv );
				DeltaG2 = 2 * dh;

				G += DeltaG2 * (theStartX - (int) theStartX);

				while (aCurY <= theEndY)
				{
					if ( G > 0 )
					{
						G += DeltaG1;
						aCurX += inc;
						aDestPixels += inc;

						if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
							break;
					}
					else
						G += DeltaG2;

					*aDestPixels = aColor;

					aCurY++;
					aDestPixels += aRowAdd;
				}
			}
		}
		else
		{
			uint src =
				((((((theColor.mRed * theColor.mAlpha + 0x80) >> 8) * aRMask) + aRRoundAdd) >> 8) & aRMask) +
				((((((theColor.mGreen * theColor.mAlpha + 0x80) >> 8) * aGMask) + aGRoundAdd) >> 8) & aGMask) +
				((((((theColor.mBlue * theColor.mAlpha + 0x80) >> 8) * aBMask) + aBRoundAdd) >> 8) & aBMask);
			int oma = 256 - theColor.mAlpha;

			double dv = theEndY - theStartY;
			double dh = theEndX - theStartX;
			int minG, maxG, G, DeltaG1, DeltaG2;
			double swap;
			int inc = 1;
			int aCurX;
			int aCurY;
			int aRowWidth = mLockedSurfaceDesc.lPitch/4;
			int aRowAdd = aRowWidth;

			if (fabs(dv) < fabs(dh))
			{
				// Mostly horizontal
				if (dh < 0)
				{
					dh = -dh;
					dv = -dv;
					swap = theEndY;
					theEndY = theStartY;
					theStartY = swap;
					swap = theEndX;
					theEndX = theStartX;
					theStartX = swap;
				}
				if (dv < 0)
				{
					dv = -dv;
					inc = -1;
					aRowAdd = -aRowAdd;
				}

				uint* aDestPixels = ((uint*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				uint dest = *aDestPixels;
				*(aDestPixels++) = src +
					(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
					(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
					(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);

				aCurY = theStartY;
				aCurX = theStartX + 1;

				G = 2 * dv - dh;
				DeltaG1 = 2 * (dv - dh);
				DeltaG2 = 2 * dv;

				G += DeltaG2 * (theStartX - (int) theStartX);

				while (aCurX <= theEndX)
				{
					if (G > 0)
					{
						G += DeltaG1;
						aCurY += inc;
						aDestPixels += aRowAdd;

						if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
							break;
					}
					else
						G += DeltaG2;

					dest = *aDestPixels;
					*(aDestPixels++) = src +
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);

					aCurX++;
				}
			}
			else
			{
				// Mostly vertical
				if ( dv < 0 )
				{
					dh = -dh;
					dv = -dv;
					swap = theEndY;
					theEndY = theStartY;
					theStartY = swap;
					swap = theEndX;
					theEndX = theStartX;
					theStartX = swap;
				}

				if (dh < 0)
				{
					dh = -dh;
					inc = -1;
				}

				uint* aDestPixels = ((uint*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				uint dest = *aDestPixels;
				*aDestPixels = src +
					(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
					(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
					(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);
				aDestPixels += aRowAdd;

				aCurX = theStartX;
				aCurY = theStartY + 1;

				G = 2 * dh - dv;
				minG = maxG = G;
				DeltaG1 = 2 * ( dh - dv );
				DeltaG2 = 2 * dh;

				G += DeltaG2 * (theStartX - (int) theStartX);

				while (aCurY <= theEndY)
				{
					if ( G > 0 )
					{
						G += DeltaG1;
						aCurX += inc;
						aDestPixels += inc;

						if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
							break;
					}
					else
						G += DeltaG2;

					dest = *aDestPixels;
					*aDestPixels = src +
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);

					aCurY++;
					aDestPixels += aRowAdd;
				}
			}
		}
	}

	UnlockSurface();
}

void DDImage::AdditiveDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	if (mNoLock)
		return;

	double aMinX = min(theStartX, theEndX);
	double aMinY = min(theStartY, theEndY);
	double aMaxX = max(theStartX, theEndX);
	double aMaxY = max(theStartY, theEndY);


	if (!LockSurface())
		return;

	uint aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	uint aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	uint aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

	uint aRRoundAdd = aRMask >> 1;
	uint aGRoundAdd = aGMask >> 1;
	uint aBRoundAdd = aBMask >> 1;

	int aRedShift = mDDInterface->mRedShift;
	int aGreenShift = mDDInterface->mGreenShift;
	int aBlueShift = mDDInterface->mBlueShift;

	int* aMaxRedTable = mDDInterface->mRedAddTable;
	int* aMaxGreenTable = mDDInterface->mGreenAddTable;
	int* aMaxBlueTable = mDDInterface->mBlueAddTable;

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		ushort rc = ((theColor.mRed * theColor.mAlpha) / 255) >> (8-mDDInterface->mRedBits);
		ushort gc = ((theColor.mGreen * theColor.mAlpha) / 255) >> (8-mDDInterface->mGreenBits);
		ushort bc = ((theColor.mBlue * theColor.mAlpha) / 255) >> (8-mDDInterface->mBlueBits);

		double dv = theEndY - theStartY;
		double dh = theEndX - theStartX;
		int minG, maxG, G, DeltaG1, DeltaG2;
		double swap;
		int inc = 1;
		int aCurX;
		int aCurY;
		int aRowWidth = mLockedSurfaceDesc.lPitch/2;
		int aRowAdd = aRowWidth;

		if (fabs(dv) < fabs(dh))
		{
			// Mostly horizontal
			if (dh < 0)
			{
				dh = -dh;
				dv = -dv;
				swap = theEndY;
				theEndY = theStartY;
				theStartY = swap;
				swap = theEndX;
				theEndX = theStartX;
				theStartX = swap;
			}
			if (dv < 0)
			{
				dv = -dv;
				inc = -1;
				aRowAdd = -aRowAdd;
			}

			ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
			ushort dest = *aDestPixels;

			int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
			int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
			int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

			*(aDestPixels++) =
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aCurY = theStartY;
			aCurX = theStartX + 1;

			G = 2 * dv - dh;
			DeltaG1 = 2 * (dv - dh);
			DeltaG2 = 2 * dv;

			G += DeltaG2 * (theStartY - (int) theStartY);

			while (aCurX <= theEndX)
			{
				if (G > 0)
				{
					G += DeltaG1;
					aCurY += inc;
					aDestPixels += aRowAdd;

					if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
						break;
				}
				else
					G += DeltaG2;

				dest = *aDestPixels;

				r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*(aDestPixels++) =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);

				aCurX++;
			}
		}
		else
		{
			// Mostly vertical
			if ( dv < 0 )
			{
				dh = -dh;
				dv = -dv;
				swap = theEndY;
				theEndY = theStartY;
				theStartY = swap;
				swap = theEndX;
				theEndX = theStartX;
				theStartX = swap;
			}

			if (dh < 0)
			{
				dh = -dh;
				inc = -1;
			}

			ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * mLockedSurfaceDesc.lPitch/2) + (int) theStartX;

			ushort dest = *aDestPixels;

			int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
			int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
			int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

			*aDestPixels =
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aDestPixels += aRowAdd;

			aCurX = theStartX;
			aCurY = theStartY + 1;

			G = 2 * dh - dv;
			minG = maxG = G;
			DeltaG1 = 2 * ( dh - dv );
			DeltaG2 = 2 * dh;

			G += DeltaG2 * (theStartX - (int) theStartX);

			while (aCurY <= theEndY)
			{
				if ( G > 0 )
				{
					G += DeltaG1;
					aCurX += inc;
					aDestPixels += inc;

					if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
						break;
				}
				else
					G += DeltaG2;

				dest = *aDestPixels;

				r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*aDestPixels =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);

				aCurY++;
				aDestPixels += aRowAdd;
			}
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		uint rc = ((theColor.mRed * theColor.mAlpha) / 255) >> (8-mDDInterface->mRedBits);
		uint gc = ((theColor.mGreen * theColor.mAlpha) / 255) >> (8-mDDInterface->mGreenBits);
		uint bc = ((theColor.mBlue * theColor.mAlpha) / 255) >> (8-mDDInterface->mBlueBits);

		double dv = theEndY - theStartY;
		double dh = theEndX - theStartX;
		int minG, maxG, G, DeltaG1, DeltaG2;
		double swap;
		int inc = 1;
		int aCurX;
		int aCurY;
		int aRowWidth = mLockedSurfaceDesc.lPitch/4;
		int aRowAdd = aRowWidth;

		if (fabs(dv) < fabs(dh))
		{
			// Mostly horizontal
			if (dh < 0)
			{
				dh = -dh;
				dv = -dv;
				swap = theEndY;
				theEndY = theStartY;
				theStartY = swap;
				swap = theEndX;
				theEndX = theStartX;
				theStartX = swap;
			}

			if (dv < 0)
			{
				dv = -dv;
				inc = -1;
				aRowAdd = -aRowAdd;
			}

			uint* aDestPixels = ((uint*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
			uint dest = *aDestPixels;

			int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
			int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
			int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

			*(aDestPixels++) =
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aCurY = theStartY;
			aCurX = theStartX + 1;

			G = 2 * dv - dh;
			DeltaG1 = 2 * (dv - dh);
			DeltaG2 = 2 * dv;

			while (aCurX <= theEndX)
			{
				if (G > 0)
				{
					G += DeltaG1;
					aCurY += inc;
					aDestPixels += aRowAdd;

					if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
						break;
				}
				else
					G += DeltaG2;

				dest = *aDestPixels;

				r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*(aDestPixels++) =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);

				aCurX++;
			}
		}
		else
		{
			// Mostly vertical
			if ( dv < 0 )
			{
				dh = -dh;
				dv = -dv;
				swap = theEndY;
				theEndY = theStartY;
				theStartY = swap;
				swap = theEndX;
				theEndX = theStartX;
				theStartX = swap;
			}

			if (dh < 0)
			{
				dh = -dh;
				inc = -1;
			}

			uint* aDestPixels = ((uint*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * mLockedSurfaceDesc.lPitch/4) + (int) theStartX;

			uint dest = *aDestPixels;

			int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
			int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
			int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

			*aDestPixels =
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aDestPixels += aRowAdd;

			aCurX = theStartX;
			aCurY = theStartY + 1;

			G = 2 * dh - dv;
			minG = maxG = G;
			DeltaG1 = 2 * ( dh - dv );
			DeltaG2 = 2 * dh;
			while (aCurY <= theEndY)
			{
				if ( G > 0 )
				{
					G += DeltaG1;
					aCurX += inc;
					aDestPixels += inc;

					if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
						break;
				}
				else
					G += DeltaG2;

				dest = *aDestPixels;

				r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*aDestPixels =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);

				aCurY++;
				aDestPixels += aRowAdd;
			}
		}
	}

	UnlockSurface();
}

void DDImage::NormalBltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRectOrig, const Color& theColor)
{
    // TODO: Copied from PopCapFramework v1.34, verify against original binary

	theImage->mDrawn = true;

	Rect theSrcRect = theSrcRectOrig;
	//	theSrcRect.mX = (theSrcRect.mX+theSrcRect.mWidth)*-1 + theImage->mWidth;
	theX += theSrcRect.mWidth-1;

	MemoryImage* aMemoryImage = dynamic_cast<MemoryImage*>(theImage);
	DDImage* aDDImage = dynamic_cast<DDImage*>(theImage);

	if (aMemoryImage != NULL)
	{
		aMemoryImage->CommitBits();

		if (mNoLock)
			return;

		if (!LockSurface())
			return;

		// Ensure NativeAlphaData is calculated
		void *aNativeData = aMemoryImage->GetNativeAlphaData(mDDInterface);

		// Ensure RunLength data is calculated
		uchar* aSrcRLAlphaData = aMemoryImage->GetRLAlphaData();

#define _PLUSPLUS --
#define _PLUSEQUALS -=
		if (aMemoryImage->mColorTable == NULL)
		{
			ulong* aSrcPixelsRow = ((ulong*) aNativeData) + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
			ulong* aSrcPixels;

#define NEXT_SRC_COLOR (*(aSrcPixels++))
#define PEEK_SRC_COLOR (*aSrcPixels)

#include "DDI_AlphaBlt.inc"

#undef NEXT_SRC_COLOR
#undef PEEK_SRC_COLOR
		}
		else
		{
			ulong* aNativeColorTable = (ulong*) aNativeData;

			uchar* aSrcPixelsRow = aMemoryImage->mColorIndices + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
			uchar* aSrcPixels;

#define NEXT_SRC_COLOR (aNativeColorTable[*(aSrcPixels++)])
#define PEEK_SRC_COLOR (aNativeColorTable[*aSrcPixels])

#include "DDI_AlphaBlt.inc"

#undef NEXT_SRC_COLOR
#undef PEEK_SRC_COLOR
		}

#undef _PLUSPLUS
#undef _PLUSEQUALS
		UnlockSurface();
	}
}

void DDImage::AdditiveBltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRectOrig, const Color& theColor)
{
    // TODO: Copied from PopCapFramework v1.34, verify against original binary

	theImage->mDrawn = true;

	if (mNoLock)
		return;

	Rect theSrcRect = theSrcRectOrig;
	//	theSrcRect.mX = (theSrcRect.mX+theSrcRect.mWidth)*-1 + theImage->mWidth;
	theX += theSrcRect.mWidth-1;

	MemoryImage* aMemoryImage = dynamic_cast<MemoryImage*>(theImage);
	DDImage* aDDImage = dynamic_cast<DDImage*>(theImage);

	if (aMemoryImage != NULL)
	{
		if (!LockSurface())
			return;

		// Ensure NativeAlphaData is calculated
		void* aNativeAlphaData = aMemoryImage->GetNativeAlphaData(mDDInterface);

#define _PLUSPLUS --
#define _PLUSEQUALS -=
		if (aMemoryImage->mColorTable == NULL)
		{
			ulong* aSrcPixelsRow = ((ulong*) aNativeAlphaData) + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
			ulong* aSrcPixels;

#define NEXT_SRC_COLOR (*(aSrcPixels++))
#define PEEK_SRC_COLOR (*aSrcPixels)

#include "DDI_Additive.inc"

#undef NEXT_SRC_COLOR
#undef PEEK_SRC_COLOR
		}
		else
		{
			ulong* aNativeAlphaColorTable = (ulong*) aNativeAlphaData;

			uchar* aSrcPixelsRow = aMemoryImage->mColorIndices + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;
			uchar* aSrcPixels;

#define NEXT_SRC_COLOR (aNativeAlphaColorTable[*(aSrcPixels++)])
#define PEEK_SRC_COLOR (aNativeAlphaColorTable[*aSrcPixels])

#include "DDI_Additive.inc"

#undef NEXT_SRC_COLOR
#undef PEEK_SRC_COLOR
		}
#undef _PLUSPLUS
#undef _PLUSEQUALS

		UnlockSurface();
	}
}

void DDImage::DeleteAllNonSurfaceData()
{
    delete[] mBits;
    mBits = nullptr;

    delete[] mNativeAlphaData;
    mNativeAlphaData = nullptr;

    delete[] mRLAdditiveData;
    mRLAdditiveData = nullptr;

    delete[] mRLAlphaData;
    mRLAlphaData = nullptr;

    delete[] mColorTable;
    mColorTable = nullptr;

    delete[] mColorIndices;
    mColorIndices = nullptr;
}
