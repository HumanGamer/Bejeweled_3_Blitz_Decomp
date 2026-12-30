#include "Image.h"

using namespace Sexy;

Image::Image()
{
    mWidth = 0;
    mHeight = 0;

    mNumRows = 1;
    mNumCols = 1;

    mAnimInfo = nullptr;
    mDrawn = false;
}

Image::Image(const Image &theImage) :
    mWidth(theImage.mWidth),
    mHeight(theImage.mHeight),
    mNumRows(theImage.mNumRows),
    mNumCols(theImage.mNumCols)
{
    mDrawn = false;

    // TODO: Implement
}

Image::~Image()
{
    // TODO: Implement
}

int Image::GetWidth()
{
    return mWidth;
}

int Image::GetHeight()
{
    return mHeight;
}

int Image::GetCelWidth()
{
	return mWidth / mNumCols;
}

int Image::GetCelHeight()
{
	return mHeight / mNumRows;
}

int Image::GetCelCount()
{
    return mNumRows * mNumCols;
}

Rect Image::GetCelRect(int theCel)
{
    int h = GetCelHeight();
    int w = GetCelWidth();
    int x = (theCel % mNumCols) * w;
    int y = (theCel / mNumCols) * h;

    return Rect(x, y, w, h);
}

Rect Image::GetCelRect(int theCol, int theRow)
{
    int h = GetCelHeight();
    int w = GetCelWidth();
    int x = theCol * w;
    int y = theRow * h;

    return Rect(x, y, w, h);
}

void Image::AddImageFlags(ImageFlags theFlags)
{
    mImageFlags |= theFlags;
}

AnimInfo::AnimInfo()
{
    mAnimType = AnimType_None;
    mFrameDelay = 1;
    mNumCels = 1;
}

void AnimInfo::SetPerFrameDelay(int theFrame, int theTime)
{
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    if ((int)mPerFrameDelay.size()<=theFrame)
        mPerFrameDelay.resize(theFrame+1);

    mPerFrameDelay[theFrame] = theTime;
}

void AnimInfo::Compute(int theNumCels, int theBeginFrameTime, int theEndFrameTime)
{
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    int i;

    mNumCels = theNumCels;
    if (mNumCels<=0)
        mNumCels = 1;

    if (mFrameDelay<=0)
        mFrameDelay = 1;

    if (mAnimType==AnimType_PingPong && mNumCels>1)
    {
        mFrameMap.resize(theNumCels*2-2);
        int index = 0;
        for (i=0; i<theNumCels; i++)
            mFrameMap[index++] = i;
        for (i=theNumCels-2; i>=1; i--)
            mFrameMap[index++] = i;
    }

    if (!mFrameMap.empty())
        mNumCels = (int)mFrameMap.size();

    if (theBeginFrameTime>0)
        SetPerFrameDelay(0,theBeginFrameTime);

    if (theEndFrameTime>0)
        SetPerFrameDelay(mNumCels-1,theEndFrameTime);

    if (!mPerFrameDelay.empty())
    {
        mTotalAnimTime = 0;
        mPerFrameDelay.resize(mNumCels);

        for (i=0; i<mNumCels; i++)
        {
            if (mPerFrameDelay[i]<=0)
                mPerFrameDelay[i] = mFrameDelay;

            mTotalAnimTime += mPerFrameDelay[i];
        }
    }
    else
        mTotalAnimTime = mFrameDelay*mNumCels;

    if (!mFrameMap.empty())
        mFrameMap.resize(mNumCels);
}

int AnimInfo::GetPerFrameCel(int theTime)
{
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    for (int i=0; i<mNumCels; i++)
    {
        theTime -= mPerFrameDelay[i];
        if (theTime<0)
            return i;
    }

    return mNumCels-1;
}

int AnimInfo::GetCel(int theTime)
{
    // TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    if (mAnimType==AnimType_Once && theTime>=mTotalAnimTime)
    {
        if (!mFrameMap.empty())
            return mFrameMap[mFrameMap.size()-1];
        else
            return mNumCels-1;
    }

    theTime = theTime%mTotalAnimTime;

    int aFrame;
    if (!mPerFrameDelay.empty())
        aFrame = GetPerFrameCel(theTime);
    else
        aFrame = (theTime/mFrameDelay)%mNumCels;

    if (mFrameMap.empty())
        return aFrame;
    else
        return mFrameMap[aFrame];
}
