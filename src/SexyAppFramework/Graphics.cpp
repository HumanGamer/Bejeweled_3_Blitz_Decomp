#include "Graphics.h"

#include "Color.h"
#include "Debug.h"
#include "Font.h"
#include "Image.h"
#include "MemoryImage.h"
#include "SexyAppBase.h"
#include "SexyMatrix.h"

using namespace Sexy;

Image GraphicsState::mStaticImage;

//////////////////////////////////////////////////////////////////////////

void GraphicsState::CopyStateFrom(const GraphicsState* theState)
{
    mDestImage = theState->mDestImage;
    mTransX = theState->mTransX;
    mTransY = theState->mTransY;
    mClipRect = theState->mClipRect;
    mFont = theState->mFont;
    mPushedColorVector = theState->mPushedColorVector;
    mColor = theState->mColor;
    mFinalColor = theState->mFinalColor;
    mDrawMode = theState->mDrawMode;
    mColorizeImages = theState->mColorizeImages;
    mFastStretch = theState->mFastStretch;
    mWriteColoredString = theState->mWriteColoredString;
    mLinearBlend = theState->mLinearBlend;
    mScaleX = theState->mScaleX;
    mScaleY = theState->mScaleY;
    mScaleOrigX = theState->mScaleOrigX;
    mScaleOrigY = theState->mScaleOrigY;
    mIs3D = theState->mIs3D;
}

//////////////////////////////////////////////////////////////////////////

Graphics::Graphics(const Graphics &theGraphics)
{
    CopyStateFrom(&theGraphics);
    InitRenderInfo(&theGraphics);
}

Graphics::Graphics(Image *theDestImage)
{
    mTransX = 0;
    mTransY = 0;
    mScaleX = 1;
    mScaleY = 1;
    mScaleOrigX = 0;
    mScaleOrigY = 0;
    mFont = nullptr;
    mDestImage = theDestImage;
    mDrawMode = DRAWMODE_NORMAL;
    mColorizeImages = false;
    mFastStretch = false;
    mWriteColoredString = true;
    mLinearBlend = false;

    if (theDestImage == nullptr)
        mDestImage = &mStaticImage;

    mClipRect = Rect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight());

    InitRenderInfo(nullptr);
}

Graphics::~Graphics()
{
    mRenderDevice->DeleteContext(mRenderContext);
    mStateStack.clear();
}

void Graphics::PushState()
{
    mStateStack.push_back(GraphicsState());
    mStateStack.back().CopyStateFrom(this);

    SetAsCurrentContext();
    mRenderDevice->PushState();
}

void Graphics::PopState()
{
    DBG_ASSERTE(mStateStack.size() > 0);
    if (mStateStack.size() > 0)
    {
        CopyStateFrom(&mStateStack.back());
        mStateStack.pop_back();
    }

    SetAsCurrentContext();
    mRenderDevice->PopState();
}

void Graphics::InitRenderInfo(const Graphics *theGraphics)
{
    static NullRenderDevice nullRenderDevice;

    mRenderContext = {}; // TODO: Not in original but can't seem to find where this is set to 0/null?
    mGraphics3D = nullptr;
    mIs3D = false;

    RenderDevice3D* renderDevice3D = gSexyAppBase->mDDInterface->mRenderDevice3D;
    if (renderDevice3D != nullptr)
    {
        HRenderContext c;
        if (theGraphics != nullptr)
        {
            c = renderDevice3D->CreateContext(mDestImage, theGraphics->mRenderContext);
        }
        else
        {
            HRenderContext emptyContext{};
            c = renderDevice3D->CreateContext(mDestImage, emptyContext);
        }

        if (c.mHandleDword != 0)
        {
            mRenderDevice = renderDevice3D;
            mRenderContext = c;
            mGraphics3D = new Graphics3D(this, renderDevice3D, mRenderContext);
            mIs3D = true;
        }
    }

    if (mRenderContext.mHandleDword == 0)
    {
        MemoryImage* mem;
        if (mDestImage != nullptr && (mem = mDestImage->AsMemoryImage()) != nullptr)
            mRenderDevice = mem;
        else
            mRenderDevice = &nullRenderDevice;

        HRenderContext emptyContext{};
        mRenderContext = mRenderDevice->CreateContext(mDestImage, emptyContext);

        if (mGraphics3D != nullptr)
        {
            delete mGraphics3D;
            mGraphics3D = nullptr;
        }

        mIs3D = false;
    }
}

void Graphics::CalcFinalColor()
{
    if (mPushedColorVector.empty())
    {
        mFinalColor = mColor;
        return;
    }

    Color aColor = mPushedColorVector.back();

    int alpha = aColor.mAlpha * mColor.mAlpha / 255;
    if (alpha > 255)
        alpha = 255;

    int blue = aColor.mBlue * mColor.mBlue / 255;
    if (blue > 255)
        blue = 255;

    int green = aColor.mGreen * mColor.mGreen / 255;
    if (green > 255)
        green = 255;

    int red = aColor.mRed * mColor.mRed / 255;
    if (red > 255)
        red = 255;

    mFinalColor = Color(red, green, blue, alpha);
}

void Graphics::SetAsCurrentContext()
{
    mRenderDevice->SetCurrentContext(mRenderContext);
}

Color Graphics::GetImageColor()
{
    if (mPushedColorVector.empty())
    {
        if (mColorizeImages)
            return mColor;
        else
            return Color::White;
    }
    else
    {
        if (mColorizeImages)
            return mFinalColor;
        else
            return mPushedColorVector.back();
    }
}

void Graphics::DrawImageTransformHelper(Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y, bool useFloat)
{
    if (theTransform.mComplex || (Get3D() && useFloat))
    {
        DrawImageMatrix(theImage, theTransform.GetMatrix(), theSrcRect, x, y);
        return;
    }

    // Translate into the appropriate graphics call
    float w2 = theSrcRect.mWidth / 2.0f;
    float h2 = theSrcRect.mHeight / 2.0f;

    if (theTransform.mHaveRot)
    {
        float rx = w2 - theTransform.mTransX1;
        float ry = h2 - theTransform.mTransY1;

        x = x + theTransform.mTransX2 - rx + 0.5f;
        y = y + theTransform.mTransY2 - ry + 0.5f;

        if (useFloat)
            DrawImageRotatedF(theImage, x, y, theTransform.mRot, rx, ry, &theSrcRect);
        else
            DrawImageRotated(theImage, (int)x, (int)y, theTransform.mRot, (int)rx, (int)ry, &theSrcRect);
    }
    else if (theTransform.mHaveScale)
    {
        bool mirror = false;
        if (theTransform.mScaleX == -1)
        {
            if (theTransform.mScaleY == 1)
            {
                x = x + theTransform.mTransX1 + theTransform.mTransX2 - w2 + 0.5f;
                y = y + theTransform.mTransY1 + theTransform.mTransY2 - h2 + 0.5f;
                DrawImageMirror(theImage, (int)x, (int)y, theSrcRect);
                return;
            }
            mirror = true;
        }

        float sw = w2 * theTransform.mScaleX;
        float sh = h2 * theTransform.mScaleY;

        x = x + theTransform.mTransX2 - sw;
        y = y + theTransform.mTransY2 - sh;

        Rect aDestRect((int)x, (int)y, (int)(sw * 2), (int)(sh * 2));
        DrawImageMirror(theImage, aDestRect, theSrcRect, mirror);
    }
    else
    {
        x = x + theTransform.mTransX1 + theTransform.mTransX2 - w2 + 0.5f;
        y = y + theTransform.mTransY1 + theTransform.mTransY2 - h2 + 0.5f;

        if (useFloat)
            DrawImageF(theImage, x, y, theSrcRect);
        else
            DrawImage(theImage, (int)x, (int)y, theSrcRect);
    }
}

void Graphics::SetFont(Font *theFont)
{
    mFont = theFont;
}

Font *Graphics::GetFont()
{
    return mFont;
}

void Graphics::SetColor(const Color &theColor)
{
	mColor = theColor;

    CalcFinalColor();
}

const Color &Graphics::GetColor()
{
    return mColor;
}

void Graphics::SetDrawMode(int theDrawMode)
{
    mDrawMode = theDrawMode;
}

int Graphics::GetDrawMode()
{
    return mDrawMode;
}

void Graphics::SetColorizeImages(bool colorizeImages)
{
	mColorizeImages = colorizeImages;
}

bool Graphics::GetColorizeImages()
{
	return mColorizeImages;
}

void Graphics::SetFastStretch(bool fastStretch)
{
    mFastStretch = fastStretch;
}

bool Graphics::GetFastStretch()
{
    return mFastStretch;
}

void Graphics::SetLinearBlend(bool linear)
{
    mLinearBlend = linear;
}

bool Graphics::GetLinearBlend()
{
    return mLinearBlend;
}

void Graphics::FillRect(int theX, int theY, int theWidth, int theHeight)
{
    const Color& aColor = (!mPushedColorVector.empty()) ? mFinalColor : mColor;
    if (aColor.mAlpha == 0)
        return;

    SetAsCurrentContext();

    Rect aDestRect(theX + mTransX, theY + mTransY, theWidth, theHeight);
    mRenderDevice->FillRect(mClipRect.Intersection(aDestRect), aColor, mDrawMode);
}

void Graphics::FillRect(const Rect &theRect)
{
    FillRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::DrawString(const SexyString &theString, int theX, int theY)
{
    if (mFont == nullptr)
        return;

    const Color& aColor = (!mPushedColorVector.empty()) ? mFinalColor : mColor;

    mFont->DrawString(this, theX, theY, theString, aColor, mClipRect);
}

void Graphics::DrawImage(Image *theImage, int theX, int theY)
{
    if (mScaleX!=1 || mScaleY!=1)
    {
        DrawImage(theImage,theX,theY,Rect(0,0,theImage->mWidth,theImage->mHeight));
        return;
    }

    theX += mTransX;
    theY += mTransY;

    Rect aDestRect = Rect(theX, theY, theImage->GetWidth(), theImage->GetHeight()).Intersection(mClipRect);
    Rect aSrcRect(aDestRect.mX - theX, aDestRect.mY - theY, aDestRect.mWidth, aDestRect.mHeight);

    if (aSrcRect.mWidth > 0 && aSrcRect.mHeight > 0)
    {
        SetAsCurrentContext();
        Color imageColor = GetImageColor();
        mRenderDevice->Blt(theImage, aDestRect.mX, aDestRect.mY, aSrcRect, imageColor, mDrawMode);
    }
}

void Graphics::DrawImage(Image* theImage, int theX, int theY, const Rect& theSrcRect)
{
    DBG_ASSERTE(theSrcRect.mX + theSrcRect.mWidth <= theImage->GetWidth());
    DBG_ASSERTE(theSrcRect.mY + theSrcRect.mHeight <= theImage->GetHeight());

    if ((theSrcRect.mX + theSrcRect.mWidth > theImage->GetWidth()) ||
        (theSrcRect.mY + theSrcRect.mHeight > theImage->GetHeight()))
        return;

    theX += mTransX;
    theY += mTransY;

    if (mScaleX != 1 || mScaleY != 1)
    {
        Rect aDestRect(mScaleOrigX+floor((theX-mScaleOrigX)*mScaleX),mScaleOrigY+floor((theY-mScaleOrigY)*mScaleY),ceil(theSrcRect.mWidth*mScaleX),ceil(theSrcRect.mHeight*mScaleY));
        Color imageColor = GetImageColor();
        mRenderDevice->BltStretched(theImage, aDestRect, theSrcRect, mClipRect, imageColor, mDrawMode, mFastStretch, false);
        return;
    }

    Rect aDestRect = Rect(theX, theY, theSrcRect.mWidth, theSrcRect.mHeight).Intersection(mClipRect);
    Rect aSrcRect(theSrcRect.mX + aDestRect.mX - theX, theSrcRect.mY + aDestRect.mY - theY, aDestRect.mWidth, aDestRect.mHeight);

    if (aSrcRect.mWidth > 0 && aSrcRect.mHeight > 0)
    {
        SetAsCurrentContext();
        Color imageColor = GetImageColor();
        mRenderDevice->Blt(theImage, aDestRect.mX, aDestRect.mY, aSrcRect, imageColor, mDrawMode);
    }
}

void Graphics::DrawImage(Image* theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight)
{
    Rect aDestRect = Rect(theX + mTransX, theY + mTransY, theStretchedWidth, theStretchedHeight);
    Rect aSrcRect = Rect(0, 0, theImage->mWidth, theImage->mHeight);

    SetAsCurrentContext();
    Color imageColor = GetImageColor();
    mRenderDevice->BltStretched(theImage, aDestRect, aSrcRect, mClipRect, imageColor, mDrawMode, mFastStretch, false);
}

void Graphics::DrawImage(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect)
{
    Rect aDestRect((int)(theDestRect.mX + mTransX), (int)(theDestRect.mY + mTransY), theDestRect.mWidth, theDestRect.mHeight);

    if ((mScaleX != 1.0f) || (mScaleY != 1.0f))
    {
        float aHeight = ceilf(aDestRect.mHeight * mScaleY);
        float aWidth = ceilf(aDestRect.mWidth * mScaleX);
        aDestRect.mX = (int)(floorf((aDestRect.mX - mScaleOrigX) * mScaleX) + mScaleOrigX);
        aDestRect.mY = (int)(floorf((aDestRect.mY - mScaleOrigY) * mScaleY) + mScaleOrigY);
        aDestRect.mWidth = (int)aWidth;
        aDestRect.mHeight = (int)aHeight;
    }

    SetAsCurrentContext();
    mRenderDevice->BltStretched(theImage, aDestRect, theSrcRect, mClipRect, GetImageColor(), mDrawMode, mFastStretch, false);
}

void Graphics::DrawImageF(Image* theImage, float theX, float theY)
{
    theX += mTransX;
    theY += mTransY;

    Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);

    SetAsCurrentContext();
    Color imageColor = GetImageColor();
    mRenderDevice->BltF(theImage, theX, theY, aSrcRect, mClipRect, imageColor, mDrawMode);
}

void Graphics::DrawImageF(Image* theImage, float theX, float theY, const Rect& theSrcRect)
{
    DBG_ASSERTE(theSrcRect.mX + theSrcRect.mWidth <= theImage->GetWidth());
    DBG_ASSERTE(theSrcRect.mY + theSrcRect.mHeight <= theImage->GetHeight());

    theX += mTransX;
    theY += mTransY;

    SetAsCurrentContext();
    Color imageColor = GetImageColor();
    mRenderDevice->BltF(theImage, theX, theY, theSrcRect, mClipRect, imageColor, mDrawMode);
}

void Graphics::DrawImageMirror(Image* theImage, int theX, int theY, bool mirror)
{
    DrawImageMirror(theImage,theX,theY,Rect(0,0,theImage->mWidth,theImage->mHeight),mirror);
}

void Graphics::DrawImageMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, bool mirror)
{
    theX += mTransX;
    theY += mTransY;

    if ((theSrcRect.mX + theSrcRect.mWidth > theImage->GetWidth()) ||
        (theSrcRect.mY + theSrcRect.mHeight > theImage->GetHeight()))
        return;

    Rect aDestRect = Rect(theX, theY, theSrcRect.mWidth, theSrcRect.mHeight).Intersection(mClipRect);

    int aTotalClip = theSrcRect.mWidth - aDestRect.mWidth;
    int aLeftClip = aDestRect.mX - theX;
    int aRightClip = aTotalClip - aLeftClip;

    Rect aSrcRect(theSrcRect.mX + aRightClip,
                  theSrcRect.mY + aDestRect.mY - theY,
                  aDestRect.mWidth,
                  aDestRect.mHeight);

    if ((aSrcRect.mWidth > 0) && (aSrcRect.mHeight > 0))
    {
        SetAsCurrentContext();
        mRenderDevice->BltMirror(theImage, aDestRect.mX, aDestRect.mY, aSrcRect, GetImageColor(), mDrawMode);
    }
}

void Graphics::DrawImageMirror(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, bool mirror)
{
    if (!mirror)
    {
        DrawImage(theImage, theDestRect, theSrcRect);
        return;
    }

    Rect aDestRect((int)(theDestRect.mX + mTransX), (int)(theDestRect.mY + mTransY), theDestRect.mWidth, theDestRect.mHeight);

    SetAsCurrentContext();
    mRenderDevice->BltStretched(theImage, aDestRect, theSrcRect, mClipRect, GetImageColor(), mDrawMode, mFastStretch, true);
}

void Graphics::DrawImageRotated(Image* theImage, int theX, int theY, double theRot, const Rect *theSrcRect)
{
    if (theSrcRect == nullptr)
    {
        int aRotCenterX = theImage->GetWidth() / 2;
        int aRotCenterY = theImage->GetHeight() / 2;

        DrawImageRotatedF(theImage, theX, theY, theRot, aRotCenterX, aRotCenterY, theSrcRect);
    }
    else
    {
        int aRotCenterX = theSrcRect->mWidth / 2;
        int aRotCenterY = theSrcRect->mHeight / 2;

        DrawImageRotatedF(theImage, theX, theY, theRot, aRotCenterX, aRotCenterY, theSrcRect);
    }
}

void Graphics::DrawImageRotatedF(Image* theImage, float theX, float theY, double theRot, const Rect *theSrcRect)
{
    if (theSrcRect == nullptr)
    {
        float aRotCenterX = theImage->GetWidth() / 2.0f;
        float aRotCenterY = theImage->GetHeight() / 2.0f;

        DrawImageRotatedF(theImage, theX, theY, theRot, aRotCenterX, aRotCenterY, theSrcRect);
    }
    else
    {
        float aRotCenterX = theSrcRect->mWidth / 2.0f;
        float aRotCenterY = theSrcRect->mHeight / 2.0f;

        DrawImageRotatedF(theImage, theX, theY, theRot, aRotCenterX, aRotCenterY, theSrcRect);
    }
}

void Graphics::DrawImageRotated(Image* theImage, int theX, int theY, double theRot, int theRotCenterX, int theRotCenterY, const Rect *theSrcRect)
{
    DrawImageRotatedF(theImage,theX,theY,theRot,theRotCenterX,theRotCenterY,theSrcRect);
}

void Graphics::DrawImageRotatedF(Image* theImage, float theX, float theY, double theRot, float theRotCenterX, float theRotCenterY, const Rect* theSrcRect)
{
    theX += mTransX;
    theY += mTransY;

    SetAsCurrentContext();

    if (theSrcRect == nullptr)
    {
        int aWidth = theImage->GetWidth();
        int aHeight = theImage->GetHeight();
        mRenderDevice->BltRotated(theImage, theX, theY, Rect(0, 0, aWidth, aHeight), mClipRect, GetImageColor(), mDrawMode, theRot, theRotCenterX, theRotCenterY);
    }
    else
    {
        mRenderDevice->BltRotated(theImage, theX, theY, *theSrcRect, mClipRect, GetImageColor(), mDrawMode, theRot, theRotCenterX, theRotCenterY);
    }
}

void Graphics::DrawImageMatrix(Image* theImage, const SexyMatrix3& theMatrix, float x, float y)
{
    Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
    DrawImageMatrix(theImage, theMatrix, aSrcRect, x, y);
}

void Graphics::DrawImageMatrix(Image* theImage, const SexyMatrix3& theMatrix, const Rect& theSrcRect, float x, float y)
{
    SetAsCurrentContext();
    mRenderDevice->BltMatrix(theImage, x + mTransX, y + mTransY, theMatrix, mClipRect, GetImageColor(), mDrawMode, theSrcRect, mLinearBlend);
}

void Graphics::DrawImageTransform(Image* theImage, const Transform &theTransform, float x, float y)
{
    DrawImageTransformHelper(theImage,theTransform,Rect(0,0,theImage->mWidth,theImage->mHeight),x,y,false);
}

void Graphics::DrawImageTransform(Image* theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y)
{
    DrawImageTransformHelper(theImage,theTransform,theSrcRect,x,y,false);
}

void Graphics::DrawImageTransformF(Image *theImage, const Transform &theTransform, float theX, float theY)
{
    Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
    DrawImageTransformHelper(theImage, theTransform, aSrcRect, theX, theY, true);
}

void Graphics::DrawImageTransformF(Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y)
{
    DrawImageTransformHelper(theImage, theTransform, theSrcRect, x, y, true);
}

void Graphics::DrawImageCel(Image* theImageStrip, int theX, int theY, int theCel)
{
    DrawImageCel(theImageStrip, theX, theY, theCel % theImageStrip->mNumCols, theCel / theImageStrip->mNumCols);
}

void Graphics::DrawImageCel(Image* theImageStrip, const Rect& theDestRect, int theCel)
{
    DrawImageCel(theImageStrip, theDestRect, theCel % theImageStrip->mNumCols, theCel / theImageStrip->mNumCols);
}

void Graphics::DrawImageCel(Image* theImageStrip, int theX, int theY, int theCelCol, int theCelRow)
{
    if (theCelRow<0 || theCelCol<0 || theCelRow >= theImageStrip->mNumRows || theCelCol >= theImageStrip->mNumCols)
        return;

    int aCelWidth = theImageStrip->mWidth / theImageStrip->mNumCols;
    int aCelHeight = theImageStrip->mHeight / theImageStrip->mNumRows;
    Rect aSrcRect(aCelWidth*theCelCol, aCelHeight*theCelRow, aCelWidth, aCelHeight);

    DrawImage(theImageStrip,theX,theY,aSrcRect);
}

void Graphics::DrawImageCel(Image* theImageStrip, const Rect& theDestRect, int theCelCol, int theCelRow)
{
    if (theCelRow<0 || theCelCol<0 || theCelRow >= theImageStrip->mNumRows || theCelCol >= theImageStrip->mNumCols)
        return;

    int aCelWidth = theImageStrip->mWidth / theImageStrip->mNumCols;
    int aCelHeight = theImageStrip->mHeight / theImageStrip->mNumRows;
    Rect aSrcRect(aCelWidth*theCelCol, aCelHeight*theCelRow, aCelWidth, aCelHeight);

    DrawImage(theImageStrip,theDestRect,aSrcRect);
}


void Graphics::ClearClipRect()
{
    mClipRect = Rect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight());
}

void Graphics::SetClipRect(int theX, int theY, int theWidth, int theHeight)
{
    mClipRect =
        Rect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight()).Intersection(
            Rect(theX + mTransX, theY + mTransY, theWidth, theHeight));
}

void Graphics::SetClipRect(const Rect& theRect)
{
    SetClipRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::ClipRect(int theX, int theY, int theWidth, int theHeight)
{
    mClipRect = mClipRect.Intersection(Rect(theX + mTransX, theY + mTransY, theWidth, theHeight));
}

void Graphics::ClipRect(const Rect& theRect)
{
    ClipRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::Translate(int theTransX, int theTransY)
{
    mTransX += theTransX;
    mTransY += theTransY;
}

void Graphics::TranslateF(float theTransX, float theTransY)
{
    mTransX += theTransX;
    mTransY += theTransY;
}

void Graphics::SetScale(float theScaleX, float theScaleY, float theOrigX, float theOrigY)
{
    mScaleX = theScaleX;
    mScaleY = theScaleY;
    mScaleOrigX = theOrigX + mTransX;
    mScaleOrigY = theOrigY + mTransY;
}

int Graphics::WriteString(const SexyString &theString, int theX, int theY, int theWidth, int theJustification, bool drawString, int theOffset, int theLength, int theOldColor)
{
	if (theOldColor==-1)
	{
	    const Color& aColor = (!mPushedColorVector.empty()) ? mFinalColor : mColor;
	    theOldColor = aColor.ToInt();
	}
    
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

	if (drawString)
	{
		switch (theJustification)
		{
		case 0:
			theX += (theWidth - WriteString(theString, theX, theY, theWidth, -1, false, theOffset, theLength, theOldColor))/2;
			break;
		case 1:
			theX += theWidth - WriteString(theString, theX, theY, theWidth, -1, false, theOffset, theLength, theOldColor);
			break;
		}
	}

	if(theLength<0 || theOffset+theLength>(int)theString.length())
		theLength = (int)theString.length();
	else
		theLength = theOffset + theLength;


	SexyString aString;
	int aXOffset = 0;

	for (int i = theOffset; i < theLength; i++)
	{
		if ((theString[i] == '^') && mWriteColoredString)
		{
			if (i+1<theLength && theString[i+1] == '^') // literal '^'
			{
				aString += _S('^');
				i++;
			}
			else if (i>theLength-8) // badly formatted color specification
				break;
			else // change color instruction
			{
				DWORD aColor = 0;
				if (theString[i+1]==_S('o'))
				{
					if (sexystrncmp(theString.c_str()+i+1, _S("oldclr"), 6) == 0)
						aColor = theOldColor;
				}
				else
				{
					for (int aDigitNum = 0; aDigitNum < 6; aDigitNum++)
					{
						SexyChar aChar = theString[i+aDigitNum+1];
						int aVal = 0;

						if ((aChar >= _S('0')) && (aChar <= _S('9')))
							aVal = aChar - _S('0');
						else if ((aChar >= _S('A')) && (aChar <= _S('F')))
							aVal = (aChar - _S('A')) + 10;
						else if ((aChar >= _S('a')) && (aChar <= _S('f')))
							aVal = (aChar - _S('a')) + 10;

						aColor += (aVal << ((5 - aDigitNum) * 4));
					}
				}

				if (drawString)
				{
					DrawString(aString, theX + aXOffset, theY);
					SetColor(Color((aColor >> 16) & 0xFF, (aColor >> 8) & 0xFF, (aColor) & 0xFF, GetColor().mAlpha));
				}

				i += 7;

				aXOffset += GetFont()->StringWidth(aString);

				aString = _S("");
			}
		}
		else
			aString += theString[i];
	}

	if (drawString)
	{
		DrawString(aString, theX + aXOffset, theY);
	}

	aXOffset += GetFont()->StringWidth(aString);

	return aXOffset;
}

void Graphics::PushColorMult()
{
    mPushedColorVector.push_back(mFinalColor);
    CalcFinalColor();
}

void Graphics::PopColorMult()
{
    if (!mPushedColorVector.empty())
        mPushedColorVector.pop_back();
    CalcFinalColor();
}

Graphics3D *Graphics::Get3D()
{
    return mGraphics3D;
}

Graphics3D::Camera::Camera()
    : mZNear(1.0f)
    , mZFar(10000.0f) {}

bool Graphics3D::Camera::LookAt(const SexyVector3& inViewPos, const SexyVector3& inTargetPos, const SexyVector3& inUpVector)
{
    SexyCoords3 c(mCoords);
    c.t = inViewPos;

    if (!c.LookAt(inTargetPos, inUpVector))
        return false;

    mCoords = c;
    return true;
}

Graphics3D::PerspectiveCamera::PerspectiveCamera()
    : mProjT(0.0f) {}

void Graphics3D::PerspectiveCamera::Init(float inFovDegrees, float inAspectRatio, float inZNear, float inZFar)
{
    float aAngleY = inFovDegrees * 0.5f;
    aAngleY = aAngleY * SEXY_PI / 180.0f;
    aAngleY /= inAspectRatio;

    float aCos = cosf(aAngleY);
    float aSin = sinf(aAngleY);
    float aCot = aCos / aSin;

    mProjS.y = aCot;
    mProjS.x = aCot / inAspectRatio;

    float aQ = inZFar / (inZFar - inZNear);
    mProjS.z = aQ;
    mProjT = -aQ * inZNear;

    mZNear = inZNear;
    mZFar = inZFar;
}

void Graphics3D::PerspectiveCamera::GetProjectionMatrix(SexyMatrix4* outM)
{
    if (outM == nullptr)
        return;

    memset(outM, 0, sizeof(SexyMatrix4));
    outM->m[0][0] = mProjS.x;
    outM->m[1][1] = mProjS.y;
    outM->m[2][2] = mProjS.z;
    outM->m[2][3] = 1.0f;
    outM->m[3][2] = mProjT;
}

SexyVector3 Graphics3D::PerspectiveCamera::EyeToScreen(const SexyVector3& inEyePos)
{
    SexyVector3 aResult;

    float negZ = -inEyePos.z;
    aResult.z = (mProjS.z * negZ + mProjT) / mZFar;

    float aX = mProjS.x * inEyePos.x / negZ;
    aResult.x = aX * 0.5f + 0.5f;

    float aY = mProjS.y * inEyePos.y / negZ;
    aResult.y = aY * -0.5f + 0.5f;

    return aResult;
}

Graphics3D::Graphics3D(Graphics *theGraphics, RenderDevice3D *theRenderDevice, const HRenderContext &theContext)
{
    mGraphics = theGraphics;
    mRenderDevice = theRenderDevice;
    mRenderContext = theContext;
}


void Graphics3D::ClearMask()
{
    // TODO: Implement
}

void Graphics3D::SetBackfaceCulling(bool cullClockwise, bool cullCounterClockwise)
{
    // TODO: Implement
}

void Graphics3D::SetDepthState(ECompareFunc theCompareFunc, bool zEnable)
{
    // TODO: Implement
}

void Graphics3D::Set3DTransformState(const SexyCoords3& theCoords, const Camera& theCamera)
{
    // TODO: Implement
}

void Graphics3D::SetTextureLinearFilter(int index, bool linear)
{
    // TODO: Implement
}

void Graphics3D::SetBlend(EBlendMode blendMode1, EBlendMode blendMode2)
{
    // TODO: Implement
}

void Graphics3D::Render3DObject(D3DObject* theObject, const SexyMatrix4& theMatrix, const Color& theColor, bool useLighting)
{
    // TODO: Implement
}


void Graphics3D::PushTransform(const SexyMatrix3 &transform, bool constantFolded)
{
    // TODO: Implement
}

void Graphics3D::PopTransform()
{
    // TODO: Implement
}

bool Graphics3D::SetTexture(int id, Image *theImage)
{
    // TODO: Implement
    return false;
}

void Graphics3D::DrawPrimitiveEx(ulong unk1, EPrimitiveType type, const SexyVertex *vertices, int unk2, const Color &color, int unk3, float unk4, float unk5, bool constantFolded)
{
    // TODO: Implement
}
