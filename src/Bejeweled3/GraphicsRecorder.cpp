#include "GraphicsRecorder.h"

#include "Graphics.h"
#include "SexyMatrix.h"

using namespace Sexy;

GraphicsRecorder* Sexy::gGR = nullptr;

GraphicsRecorder::GraphicsRecorder()
{
    mIgnoreDraws = false;
    mRecordDraws = false;
    mTimestamp = 0;
}

GraphicsRecorder::~GraphicsRecorder() = default;

void GraphicsRecorder::DrawImageF(Graphics *g, Image *theImage, float theX, float theY)
{
    if (!gGR->mIgnoreDraws)
        g->DrawImageF(theImage, theX, theY);

    if (mRecordDraws && !theImage->mFilePath.empty())
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::DrawImage(Graphics *g, Image *theImage, int theX, int theY)
{
    if (!gGR->mIgnoreDraws)
        g->DrawImage(theImage, theX, theY);

    if (mRecordDraws && !theImage->mFilePath.empty())
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::DrawImage(Graphics* g, Image* theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight)
{
    if (!gGR->mIgnoreDraws || theImage->mFilePath.empty())
        g->DrawImage(theImage, theX, theY, theStretchedWidth, theStretchedHeight);

    if (mRecordDraws && !theImage->mFilePath.empty())
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::DrawImage(Graphics* g, Image* theImage, int theX, int theY, const Rect& theSrcRect)
{
    if (!gGR->mIgnoreDraws)
        g->DrawImage(theImage, theX, theY, theSrcRect);

    if (mRecordDraws && !theImage->mFilePath.empty())
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::DrawImage(Graphics* g, Image* theImage, const Rect& theDestRect, const Rect& theSrcRect)
{
    if (!gGR->mIgnoreDraws)
        g->DrawImage(theImage, theDestRect, theSrcRect);

    if (mRecordDraws && !theImage->mFilePath.empty())
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::DrawImageCel(Graphics *g, Image *theImageStrip, int theX, int theY, int theCel)
{
    if (!gGR->mIgnoreDraws)
        g->DrawImageCel(theImageStrip, theX, theY, theCel);

    if (mRecordDraws && !theImageStrip->mFilePath.empty())
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::DrawImageCel(Graphics *g, Image *theImageStrip, const Rect &theDestRect, int theCel)
{
    if (!gGR->mIgnoreDraws)
        g->DrawImageCel(theImageStrip, theDestRect, theCel);

    if (mRecordDraws && !theImageStrip->mFilePath.empty())
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::DrawImageRotated(Graphics *g, Image *theImage, int theX, int theY, double theRot, int theRotCenterX, int theRotCenterY, const Rect *theSrcRect)
{
    if (!gGR->mIgnoreDraws)
        g->DrawImageRotated(theImage, theX, theY, theRot, theRotCenterX, theRotCenterY, theSrcRect);

    if (mRecordDraws && !theImage->mFilePath.empty())
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::DrawImageTransformHelper(Graphics *g, Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y, bool useFloat)
{
    if (theTransform.mComplex)
    {
        if (!mIgnoreDraws)
            g->DrawImageMatrix(theImage, theTransform.GetMatrix(), theSrcRect, x, y);
        return;
    }

    // Translate into appropriate graphics call
    float w2 = theSrcRect.mWidth / 2.0f;
    float h2 = theSrcRect.mHeight / 2.0f;

    if (theTransform.mHaveRot)
    {
        float rx = w2 - theTransform.mTransX1;
        float ry = h2 - theTransform.mTransY1;

        x = x + theTransform.mTransX2 - rx + 0.5f;
        y = y + theTransform.mTransY2 - ry + 0.5f;

        if (useFloat)
            g->DrawImageRotatedF(theImage, x, y, theTransform.mRot, rx, ry, &theSrcRect);
        else
            DrawImageRotated(g, theImage, (int)x, (int)y, theTransform.mRot, (int)rx, (int)ry, &theSrcRect);
    }
    else if (theTransform.mHaveScale)
    {
        bool mirror = false;
        if (theTransform.mScaleX == -1.0f)
        {
            if (theTransform.mScaleY == 1.0f)
            {
                x = x + theTransform.mTransX1 + theTransform.mTransX2 - w2 + 0.5f;
                y = y + theTransform.mTransY1 + theTransform.mTransY2 - h2 + 0.5f;
                g->DrawImageMirror(theImage, (int)x, (int)y, theSrcRect);
                return;
            }
            mirror = true;
        }

        float sw = w2 * theTransform.mScaleX;
        float sh = h2 * theTransform.mScaleY;

        x = x + theTransform.mTransX2 - sw;
        y = y + theTransform.mTransY2 - sh;

        Rect aDestRect((int)x, (int)y, (int)(sw * 2.0f), (int)(sh * 2.0f));
        if (mirror)
            g->DrawImageMirror(theImage, aDestRect, theSrcRect, mirror);
        else
            DrawImage(g, theImage, aDestRect, theSrcRect);
    }
    else
    {
        x = x + theTransform.mTransX1 + theTransform.mTransX2 - w2 + 0.5f;
        y = y + theTransform.mTransY1 + theTransform.mTransY2 - h2 + 0.5f;

        if (useFloat)
            g->DrawImageF(theImage, x, y, theSrcRect);
        else
            DrawImage(g, theImage, (int)x, (int)y, theSrcRect);
    }
}

void GraphicsRecorder::DrawImageTransform(Graphics *g, Image *theImage, const Transform &theTransform, float theX, float theY)
{
    Rect theSrcRect;
    theSrcRect.mX = 0;
    theSrcRect.mY = 0;
    theSrcRect.mWidth = theImage->GetWidth();
    theSrcRect.mHeight = theImage->GetHeight();
    DrawImageTransformHelper(g, theImage, theTransform, theSrcRect, theX, theY, false);
}

void GraphicsRecorder::DrawImageTransform(Graphics *g, Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float theX, float theY)
{
    DrawImageTransformHelper(g, theImage, theTransform, theSrcRect, theX, theY, false);
}

void GraphicsRecorder::DrawImageTransformF(Graphics *g, Image *theImage, const Transform &theTransform, float theX, float theY)
{
    Rect theSrcRect;
    theSrcRect.mX = 0;
    theSrcRect.mY = 0;
    theSrcRect.mWidth = theImage->GetWidth();
    theSrcRect.mHeight = theImage->GetHeight();
    DrawImageTransformHelper(g, theImage, theTransform, theSrcRect, theX, theY, true);
}

void GraphicsRecorder::DrawImageTransformF(Graphics *g, Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float theX, float theY)
{
    DrawImageTransformHelper(g, theImage, theTransform, theSrcRect, theX, theY, true);
}

void GraphicsRecorder::SetScale(Graphics *g, float theScaleX, float theScaleY, float theOrigX, float theOrigY)
{
    if (!mIgnoreDraws)
        g->SetScale(theScaleX, theScaleY, theOrigX, theOrigY);

    if (mRecordDraws)
    {
        // TODO: Implement
    }
}

void GraphicsRecorder::ExecuteOperations(Graphics *g, int theTimestamp)
{
    // TODO: Implement
}

void GraphicsRecorder::ClearOperationsTo(int theTimestampTo)
{
    // TODO: Implement
}

void GraphicsRecorder::ClearOperationsFrom(int theTimestampFrom)
{
    // TODO: Implement
}

int GraphicsRecorder::GetFirstOperationTimestamp()
{
    if (mGraphicsOperations.empty())
        return -1;

    return mGraphicsOperations.front().mTimestamp;
}

int GraphicsRecorder::GetLastOperationTimestamp()
{
    if (mGraphicsOperations.empty())
        return -1;

    return mGraphicsOperations.back().mTimestamp;
}
