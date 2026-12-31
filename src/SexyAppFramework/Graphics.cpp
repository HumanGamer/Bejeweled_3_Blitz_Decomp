#include "Graphics.h"

#include "Color.h"
#include "Debug.h"
#include "Font.h"
#include "Image.h"
#include "MemoryImage.h"
#include "RenderDevice.h"
#include "SexyAppBase.h"
#include "SexyMatrix.h"

using namespace Sexy;

Image GraphicsState::mStaticImage;
const Point* Graphics::mPFPoints;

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

Graphics::Graphics(const Graphics &theGraphics) : mRenderContext(0)
{
    CopyStateFrom(&theGraphics);
    InitRenderInfo(&theGraphics);
}

Graphics::Graphics(Image *theDestImage) : mRenderContext(0)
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

int Graphics::PFCompareInd(const void* u, const void* v)
{
	return mPFPoints[*((int*) u)].mY <= mPFPoints[*((int*) v)].mY ? -1 : 1;
}

int Graphics::PFCompareActive(const void* u, const void* v)
{
	return ((Edge*) u)->mX <= ((Edge*) v)->mX ? -1 : 1;
}

void Graphics::PFDelete(int i) // remove edge i from active list
{
	int j;

	for (j=0; j<mPFNumActiveEdges && mPFActiveEdgeList[j].i!=i; j++);
	if (j>=mPFNumActiveEdges) return;	/* edge not in active list; happens at aMinY*/

	mPFNumActiveEdges--;
	memcpy(&mPFActiveEdgeList[j], &mPFActiveEdgeList[j+1], (mPFNumActiveEdges-j)*sizeof mPFActiveEdgeList[0]);
}

void Graphics::PFInsert(int i, int y) // append edge i to end of active list
{
	int j;
	double dx;
	const Point *p, *q;

	j = i<mPFNumVertices-1 ? i+1 : 0;
	if (mPFPoints[i].mY < mPFPoints[j].mY)
	{
		p = &mPFPoints[i];
		q = &mPFPoints[j];
	}
	else
	{
		p = &mPFPoints[j];
		q = &mPFPoints[i];
	}
	/* initialize x position at intersection of edge with scanline y */
	mPFActiveEdgeList[mPFNumActiveEdges].mDX = dx = (q->mX - p->mX)/(double) (q->mY - p->mY);
	mPFActiveEdgeList[mPFNumActiveEdges].mX = dx*(y+0.5 - p->mY - mTransY) + p->mX + mTransX;
	mPFActiveEdgeList[mPFNumActiveEdges].i = i;
	mPFActiveEdgeList[mPFNumActiveEdges].b = p->mY - 1.0/dx * p->mX;
	mPFNumActiveEdges++;
}

void Graphics::InitRenderInfo(const Graphics *theGraphics)
{
    static NullRenderDevice nullRenderDevice;

    mGraphics3D = nullptr;
    mIs3D = false;

    RenderDevice3D* renderDevice3D = gSexyAppBase->mDDInterface->mRenderDevice3D;
    if (renderDevice3D != nullptr)
    {
        HRenderContext c(0);
        if (theGraphics != nullptr)
        {
            c = renderDevice3D->CreateContext(mDestImage, theGraphics->mRenderContext);
        }
        else
        {
            HRenderContext emptyContext(0);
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

        HRenderContext emptyContext(0);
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

void Graphics::DrawRect(int theX, int theY, int theWidth, int theHeight)
{
    const Color& aColor = (!mPushedColorVector.empty()) ? mFinalColor : mColor;
    if (aColor.mAlpha == 0)
        return;

    Rect aDestRect = Rect(theX + mTransX, theY + mTransY, theWidth, theHeight);
    Rect aFullDestRect = Rect(theX + mTransX, theY + mTransY, theWidth + 1, theHeight + 1);
    Rect aFullClippedRect = aFullDestRect.Intersection(mClipRect);

    if (aFullDestRect == aFullClippedRect)
    {
        SetAsCurrentContext();
        mRenderDevice->DrawRect(aDestRect, aColor, mDrawMode);
    }
    else
    {
        FillRect(theX, theY, theWidth + 1, 1);
        FillRect(theX, theY + theHeight, theWidth + 1, 1);
        FillRect(theX, theY + 1, 1, theHeight - 1);
        FillRect(theX + theWidth, theY + 1, 1, theHeight - 1);

        /*if (aClippedRect.mX == aDestRect.mX)
            mDestImage->FillRect(Rect(aClippedRect.mX, aClippedRect.mY, 1, aClippedRect.mHeight), mColor, mDrawMode);
        if (aClippedRect.mY == aDestRect.mY)
            mDestImage->FillRect(Rect(aClippedRect.mX, aClippedRect.mY, aClippedRect.mWidth, 1), mColor, mDrawMode);
        if (aClippedRect.mX + aClippedRect.mWidth == aDestRect.mX + aDestRect.mWidth)
            mDestImage->FillRect(Rect(aClippedRect.mX + aClippedRect.mWidth, aClippedRect.mY, 1, aClippedRect.mHeight), mColor, mDrawMode);
        if (aClippedRect.mY + aClippedRect.mHeight == aDestRect.mY + aDestRect.mHeight)
            mDestImage->FillRect(Rect(aClippedRect.mX, aClippedRect.mY + aClippedRect.mHeight, aClippedRect.mWidth, 1), mColor, mDrawMode);*/
    }
}

void Graphics::DrawRect(const Rect &theRect)
{
	DrawRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::ClearRect(int theX, int theY, int theWidth, int theHeight)
{
    Rect aDestRect = Rect(theX + mTransX, theY + mTransY, theWidth, theHeight).Intersection(mClipRect);

    // TODO: This function is missing in the original binary, so implementation is inferred from other graphics functions but may be wrong.

    SetAsCurrentContext();
    mRenderDevice->ClearRect(aDestRect);
}

void Graphics::ClearRect(const Rect &theRect)
{
	ClearRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::DrawString(const SexyString &theString, int theX, int theY)
{
    if (mFont == nullptr)
        return;

    const Color& aColor = (!mPushedColorVector.empty()) ? mFinalColor : mColor;

    mFont->DrawString(this, theX, theY, theString, aColor, mClipRect);
}

bool Graphics::DrawLineClipHelper(double* theStartX, double* theStartY, double* theEndX, double* theEndY)
{
	double aStartX = *theStartX;
	double aStartY = *theStartY;
	double aEndX = *theEndX;
	double aEndY = *theEndY;

	// Clip X
	if (aStartX > aEndX)
	{
		std::swap(aStartX,aEndX);
		std::swap(aStartY,aEndY);
	}

	if (aStartX < mClipRect.mX)
	{
		if (aEndX < mClipRect.mX)
			return false;

		double aSlope = (aEndY - aStartY) / (aEndX - aStartX);
		aStartY += (mClipRect.mX - aStartX ) * aSlope;
		aStartX = mClipRect.mX;
	}

	if (aEndX >= mClipRect.mX + mClipRect.mWidth)
	{
		if (aStartX >= mClipRect.mX + mClipRect.mWidth)
			return false;

		double aSlope = (aEndY - aStartY) / (aEndX - aStartX);
		aEndY += (mClipRect.mX + mClipRect.mWidth - 1 - aEndX) * aSlope;
		aEndX = mClipRect.mX + mClipRect.mWidth - 1;
	}

	// Clip Y
	if (aStartY > aEndY)
	{
		std::swap(aStartX,aEndX);
		std::swap(aStartY,aEndY);
	}


	if (aStartY < mClipRect.mY)
	{
		if (aEndY < mClipRect.mY)
			return false;

		double aSlope = (aEndX - aStartX) / (aEndY - aStartY);
		aStartX += (mClipRect.mY - aStartY ) * aSlope;

		aStartY = mClipRect.mY;
	}

	if (aEndY >= mClipRect.mY + mClipRect.mHeight)
	{
		if (aStartY >= mClipRect.mY + mClipRect.mHeight)
			return false;

		double aSlope = (aEndX - aStartX) / (aEndY - aStartY);
		aEndX += (mClipRect.mY + mClipRect.mHeight - 1 - aEndY) * aSlope;
		aEndY = mClipRect.mY + mClipRect.mHeight - 1;
	}

	*theStartX = aStartX;
	*theStartY = aStartY;
	*theEndX = aEndX;
	*theEndY = aEndY;

	return true;
}

void Graphics::DrawLine(int theStartX, int theStartY, int theEndX, int theEndY)
{
	double aStartX = theStartX + mTransX;
	double aStartY = theStartY + mTransY;
	double aEndX = theEndX + mTransX;
	double aEndY = theEndY + mTransY;

	if (!DrawLineClipHelper(&aStartX, &aStartY, &aEndX, &aEndY))
		return;

	SetAsCurrentContext();
	mRenderDevice->DrawLine(aStartX, aStartY, aEndX, aEndY, GetFinalColor(), mDrawMode, false);
}

void Graphics::PolyFill(const Point *theVertexList, int theNumVertices, bool convex)
{
	SetAsCurrentContext();

	if (convex && mRenderDevice->CanFillPoly())
	{
		mRenderDevice->FillPoly(theVertexList, theNumVertices, &mClipRect, GetFinalColor(), mDrawMode, mTransX, mTransY);
		return;
	}

	RenderDevice::Span aSpans[MAX_TEMP_SPANS];
	int aSpanPos = 0;

    int k, y0, y1, y, i, j, xl, xr;
    int *ind;		/* list of vertex indices, sorted by mPFPoints[ind[j]].y */

	int aMinX = mClipRect.mX;
	int aMaxX = mClipRect.mX + mClipRect.mWidth - 1;
	int aMinY = mClipRect.mY;
	int aMaxY = mClipRect.mY + mClipRect.mHeight - 1;

    mPFNumVertices = theNumVertices;
    mPFPoints = theVertexList;

	if (mPFNumVertices<=0) return;

    ind = new int[mPFNumVertices];
    mPFActiveEdgeList = new Edge[mPFNumVertices];

    /* create y-sorted array of indices ind[k] into vertex list */
    for (k=0; k<mPFNumVertices; k++)
		ind[k] = k;
    qsort(ind, mPFNumVertices, sizeof ind[0], PFCompareInd);	/* sort ind by mPFPoints[ind[k]].y */

    mPFNumActiveEdges = 0;				/* start with empty active list */
    k = 0;				/* ind[k] is next vertex to process */
    y0 = (int) max(aMinY, ceil(mPFPoints[ind[0]].mY-0.5 + mTransY));		/* ymin of polygon */
    y1 = (int) min(aMaxY, floor(mPFPoints[ind[mPFNumVertices-1]].mY-0.5 + mTransY));	/* ymax of polygon */

    for (y=y0; y<=y1; y++)
	{
		// step through scanlines
		// scanline y is at y+.5 in continuous coordinates

		// check vertices between previous scanline and current one, if any
		for (; (k < mPFNumVertices) && (mPFPoints[ind[k]].mY + mTransY <= y + 0.5); k++)
		{
			// to simplify, if mPFPoints.mY=y+.5, pretend it's above
			// invariant: y-.5 < mPFPoints[i].mY <= y+.5
			i = ind[k];
			// insert or delete edges before and after vertex i (i-1 to i,
			// and i to i+1) from active list if they cross scanline y

			j = i>0 ? i-1 : mPFNumVertices-1;	// vertex previous to i
			if (mPFPoints[j].mY + mTransY <= y-0.5)	// old edge, remove from active list
				PFDelete(j);
			else if (mPFPoints[j].mY + mTransY > y+0.5)	// new edge, add to active list
				PFInsert(j, y);

			j = i<mPFNumVertices-1 ? i+1 : 0;	// vertex next after i
			if (mPFPoints[j].mY + mTransY <= y-0.5)	// old edge, remove from active list
				PFDelete(i);
			else if (mPFPoints[j].mY + mTransY > y+0.5)	// new edge, add to active list
				PFInsert(i, y);
		}

		// sort active edge list by active[j].mX
		qsort(mPFActiveEdgeList, mPFNumActiveEdges, sizeof mPFActiveEdgeList[0], PFCompareActive);

		// draw horizontal segments for scanline y
		for (j = 0; j < mPFNumActiveEdges; j += 2)
		{	// draw horizontal segments
			// span 'tween j & j+1 is inside, span tween j+1 & j+2 is outside
			xl = (int) ceil(mPFActiveEdgeList[j].mX-0.5);		// left end of span
			if (xl<aMinX)
				xl = aMinX;
			xr = (int) floor(mPFActiveEdgeList[j+1].mX-0.5);	// right end of span
			if (xr>aMaxX)
				xr = aMaxX;

			if ((xl <= xr) && (aSpanPos < MAX_TEMP_SPANS))
			{
				RenderDevice::Span* aSpan = &aSpans[aSpanPos++];
				aSpan->mY = y;
				aSpan->mX = xl;
				aSpan->mWidth = xr - xl + 1;
			}

			mPFActiveEdgeList[j].mX += mPFActiveEdgeList[j].mDX;	// increment edge coords
			mPFActiveEdgeList[j+1].mX += mPFActiveEdgeList[j+1].mDX;
		}
	}

	mRenderDevice->FillScanLines(aSpans, aSpanPos, GetFinalColor(), mDrawMode);

	delete ind;
	delete mPFActiveEdgeList;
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

void Graphics::DrawTriangleTex(Image *theTexture, const SexyVertex2D &v1, const SexyVertex2D &v2, const SexyVertex2D &v3)
{
	SexyVertex2D v[1][3] = {{v1,v2,v3}};
	SetAsCurrentContext();
	mRenderDevice->BltTriangles(theTexture, v, 1, GetImageColor(), mDrawMode, mTransX, mTransY, mLinearBlend, &mClipRect);
}

void Graphics::DrawTrianglesTex(Image *theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles)
{
	SetAsCurrentContext();
	mRenderDevice->BltTriangles(theTexture, theVertices, theNumTriangles, GetImageColor(), mDrawMode, mTransX, mTransY, mLinearBlend, &mClipRect);
}

void Graphics::DrawTrianglesTex(Image *theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles, const Color &theColor, int theDrawMode, float theTransX, float theTransY, bool blend, const Rect *theClipRect)
{
	SetAsCurrentContext();
	mRenderDevice->BltTriangles(theTexture, theVertices, theNumTriangles, theColor, theDrawMode, theTransX, theTransY, blend, theClipRect);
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

int Graphics::StringWidth(const SexyString &theString)
{
    return mFont->StringWidth(theString);
}

void Graphics::DrawImageBox(const Rect &theDest, Image *theComponentImage)
{
    DrawImageBox(Rect(0,0,theComponentImage->mWidth,theComponentImage->mHeight),theDest,theComponentImage);
}

void Graphics::DrawImageBox(const Rect &theSrc, const Rect &theDest, Image *theComponentImage)
{
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against original binary

    if (theSrc.mWidth<=0 || theSrc.mHeight<=0)
		return;

	int cw = theSrc.mWidth/3;
	int ch = theSrc.mHeight/3;
	int cx = theSrc.mX;
	int cy = theSrc.mY;
	int cmw = theSrc.mWidth - cw*2;
	int cmh = theSrc.mHeight - ch*2;

	// Draw 4 corners
	DrawImage(theComponentImage, theDest.mX, theDest.mY, Rect(cx,cy, cw, ch));
	DrawImage(theComponentImage, theDest.mX + theDest.mWidth-cw, theDest.mY, Rect(cx + cw + cmw, cy, cw, ch));
	DrawImage(theComponentImage, theDest.mX, theDest.mY + theDest.mHeight-ch, Rect(cx, cy + ch + cmh, cw, ch));
	DrawImage(theComponentImage, theDest.mX + theDest.mWidth-cw, theDest.mY + theDest.mHeight-ch, Rect(cx + cw + cmw, cy + ch + cmh, cw, ch));

	// Draw top and bottom
	Graphics aVertClip(*this);
	aVertClip.ClipRect(theDest.mX + cw, theDest.mY, theDest.mWidth-cw*2, theDest.mHeight);
	int aCol, aRow;
	for (aCol = 0; aCol < (theDest.mWidth-cw*2+cmw-1)/cmw; aCol++)
	{
		aVertClip.DrawImage(theComponentImage, theDest.mX + cw + aCol*cmw, theDest.mY, Rect(cx + cw, cy, cmw, ch));
		aVertClip.DrawImage(theComponentImage, theDest.mX + cw + aCol*cmw, theDest.mY + theDest.mHeight-ch, Rect(cx + cw, cy + ch + cmh, cmw, ch));
	}

	// Draw sides
	Graphics aHorzClip(*this);
	aHorzClip.ClipRect(theDest.mX, theDest.mY + ch, theDest.mWidth, theDest.mHeight-ch*2);
	for (aRow = 0; aRow < (theDest.mHeight-ch*2+cmh-1)/cmh; aRow++)
	{
		aHorzClip.DrawImage(theComponentImage, theDest.mX, theDest.mY + ch + aRow*cmh, Rect(cx, cy + ch, cw, cmh));
		aHorzClip.DrawImage(theComponentImage, theDest.mX + theDest.mWidth-cw, theDest.mY + ch + aRow*cmh, Rect(cx + cw + cmw, cy + ch, cw, cmh));
	}

	// Draw middle
	Graphics aMidClip(*this);
	aMidClip.ClipRect(theDest.mX + cw, theDest.mY + ch, theDest.mWidth-cw*2, theDest.mHeight-ch*2);
	for (aCol = 0; aCol < (theDest.mWidth-cw*2+cmw-1)/cmw; aCol++)
		for (aRow = 0; aRow < (theDest.mHeight-ch*2+cmh-1)/cmh; aRow++)
			aMidClip.DrawImage(theComponentImage, theDest.mX + cw + aCol*cmw, theDest.mY + ch + aRow*cmh, Rect(cx + cw, cy + ch, cmw, cmh));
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

static int WriteWordWrappedHelper(Graphics *g, const SexyString& theString, int theX, int theY, int theWidth, int theJustification, bool drawString, int theOffset, int theLength, int theOldColor, int theMaxChars)
{
    if (theOffset + theLength > theMaxChars)
    {
        theLength = theMaxChars - theOffset;
        if (theLength <= 0)
            return -1;
    }

    return g->WriteString(theString, theX, theY, theWidth, theJustification, drawString, theOffset, theLength, theOldColor);
}

int	Graphics::WriteWordWrapped(const Rect& theRect, const SexyString& theLine, int theLineSpacing, int theJustification, int *theMaxWidth, int theMaxChars, int *theLastWidth)
{
    Color anOrigColor = GetColor();
    int anOrigColorInt = anOrigColor.ToInt();
    if ((anOrigColorInt & 0xFF000000) == 0xFF000000)
        anOrigColorInt &= ~0xFF000000;

    int aMaxChars = theLine.length();              // what this build passes to the helper

    Font* aFont = GetFont();
    int aYOffset = aFont->GetAscent() - aFont->GetAscentPadding();

    if (theLineSpacing == -1)
        theLineSpacing = aFont->GetLineSpacing();

    SexyString aCurString;                         // constructed/destroyed, otherwise unused
    ulong      aCurPos       = 0;
    int        aLineStartPos = 0;
    int        aCurWidth     = 0;
    SexyChar   aCurChar      = 0;
    SexyChar   aPrevChar     = 0;
    int        aSpacePos     = -1;
    int        aMaxWidth     = 0;

    while (aCurPos < theLine.length())
    {
        aCurChar = theLine[aCurPos];

        if (aCurChar == _S('^'))
        {
            if (mWriteColoredString && aCurPos + 1 < theLine.length())
            {
                if (theLine[aCurPos + 1] != _S('^'))
                {
                    aCurPos += 8;                  // skip ^RRGGBB^ color code
                    continue;
                }
                aCurPos++;                         // "^^" -> literal '^'
            }
        }
        else if (aCurChar == _S(' '))
        {
            aSpacePos = aCurPos;
        }
        else if (aCurChar == _S('\n'))
        {
            aSpacePos = aCurPos;
            aCurWidth = theRect.mWidth + 1;        // force a wrap
            aCurPos++;
        }

        aCurWidth += aFont->CharWidthKern(aCurChar, aPrevChar);
        aPrevChar = aCurChar;

        if (aCurWidth <= theRect.mWidth)
        {
            aCurPos++;
            continue;
        }

        // need to wrap
        int aWrittenWidth;
        if (aSpacePos != -1)
        {
            int aPhysPos = (int)(theRect.mY + aYOffset + mTransY);
            if (aPhysPos >= mClipRect.mY &&
                aPhysPos <  mClipRect.mY + mClipRect.mHeight + theLineSpacing)
            {
                WriteWordWrappedHelper(this, theLine, theRect.mX, theRect.mY + aYOffset,
                                       theRect.mWidth, theJustification, true,
                                       aLineStartPos, aSpacePos - aLineStartPos,
                                       anOrigColorInt, aMaxChars);
            }

            aWrittenWidth = aCurWidth;
            if (aWrittenWidth < 0)
                break;

            aCurPos = aSpacePos + 1;
            if (aCurChar != _S('\n'))
            {
                while (aCurPos < theLine.length() && theLine[aCurPos] == _S(' '))
                    aCurPos++;                     // eat leading spaces on next line
            }
        }
        else
        {
            if ((int)aCurPos < aLineStartPos + 1)
                aCurPos++;                         // always emit at least one char

            aWrittenWidth = WriteWordWrappedHelper(this, theLine, theRect.mX, theRect.mY + aYOffset,
                                                   theRect.mWidth, theJustification, true,
                                                   aLineStartPos, aCurPos - aLineStartPos,
                                                   anOrigColorInt, aMaxChars);
            if (aWrittenWidth < 0)
                break;
        }

        if (aWrittenWidth > aMaxWidth)
            aMaxWidth = aWrittenWidth;

        aYOffset     += theLineSpacing;
        aLineStartPos = aCurPos;
        aSpacePos     = -1;
        aCurWidth     = 0;
        aPrevChar     = 0;
    }

    if (aLineStartPos < (int)theLine.length())
    {
        if (WriteWordWrappedHelper(this, theLine, theRect.mX, theRect.mY + aYOffset,
                                   theRect.mWidth, theJustification, true,
                                   aLineStartPos, theLine.length() - aLineStartPos,
                                   anOrigColorInt, aMaxChars) >= 0)
            aYOffset += theLineSpacing;
    }
    else if (aCurChar == _S('\n'))
    {
        aYOffset += theLineSpacing;
    }

    SetColor(anOrigColor);
    return aYOffset - theLineSpacing + aFont->GetDescent();
}

int Graphics::DrawStringColor(const SexyString &theLine, int theX, int theY, int theOldColor)
{
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    return WriteString(theLine, theX, theY, -1, -1,true,0,-1,theOldColor);
}

int Graphics::DrawStringWordWrapped(const SexyString &theLine, int theX, int theY, int theWrapWidth, int theLineSpacing, int theJustification, int *theMaxWidth)
{
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    int aYOffset = mFont->GetAscent() - mFont->GetAscentPadding();

    Rect aRect(theX,theY-aYOffset,theWrapWidth,0);
    return WriteWordWrapped(aRect, theLine, theLineSpacing, theJustification, theMaxWidth);
}

int Graphics::GetWordWrappedHeight(int theWidth, const SexyString &theLine, int theLineSpacing, int *theMaxWidth)
{
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    Graphics aTestG;
    aTestG.SetFont(mFont);
    int aHeight = aTestG.WriteWordWrapped(Rect(0, 0, theWidth, 0), theLine, theLineSpacing, -1, theMaxWidth);

    return aHeight;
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

Graphics3D::Graphics3D(Graphics *theGraphics, RenderDevice3D *theRenderDevice, const HRenderContext &theContext) : mRenderContext(theContext)
{
    mGraphics = theGraphics;
    mRenderDevice = theRenderDevice;
}

void Graphics3D::ClearColorBuffer(const Color &theColor)
{
    // TODO: Implement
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

void Graphics3D::SetMasking(EMaskMode maskMode, int n2, float f1, float f2)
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

void Graphics3D::PopTransform(SexyMatrix3 &transform)
{
    // TODO: Implement
}

bool Graphics3D::SetTexture(int id, Image *theImage)
{
    // TODO: Implement
    return false;
}

void Graphics3D::SetTextureWrap(int, bool)
{
    // TODO: Implement
}

void Graphics3D::DrawPrimitiveEx(ulong unk1, EPrimitiveType type, const SexyVertex *vertices, int unk2, const Color &color, int unk3, float unk4, float unk5, bool constantFolded)
{
    // TODO: Implement
}

RenderEffect *Graphics3D::GetEffect(RenderEffectDefinition *def)
{
    // TODO: Implement
    return nullptr;
}

bool Graphics3D::SupportsPixelShaders()
{
    // TODO: Implement
    return false;
}
