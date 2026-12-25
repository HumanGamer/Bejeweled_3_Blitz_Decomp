#pragma once

#include <Common.h>
#include <Widget.h>

#include "ColorCycle.h"

namespace Sexy
{
    class ImageFont;
    class MemoryImage;
    class Font;
    class Bej3App;
    class Points;

    typedef std::vector<Points*> PointsList;

    class Points
    {
    public:
        float mX;
        float mY;
        float mDY;
        bool mLimitY;
        int mState;
        int mScalePoints;
        int mCorrectedPoints;
        int mWidth;
        int mHeight;
        Bej3App* mApp;
        float mTimer;
        SexyString mString;
        ImageFont* mFont;
        int mHue;
        MemoryImage* mImage[5];
        int mLayerCount;
        int mDelay;
        float mScale;
        float mDestScale;
        float mScaleAdd;
        float mScaleDampening;
        float mScaleDifMult;
        ColorCycle mColorCycle[5];
        bool mColorCycling;
        int mUpdateCnt;
        Color mColor;
        float mWobbleSin;
        float mWobbleScale;
        bool mDoBounce;
        float mAlpha;
        uint mId;
        int mMoveCreditId;
        uint mValue;
        bool mDrawn;
        bool mDeleteMe;

    public:
        Points(Bej3App* theApp, Font* theFont, const std::string& theString, int theX, int theY, float theLife, int theJustification, Color theColor, int theAnim);
        // TODO: Implement
    };

    class PointsManager : public Widget
    {
    public:
        PointsList mPointsList;

    public:
        PointsManager();
        // TODO: Implement
    };
}
