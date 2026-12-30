#pragma once

#include "Common.h"
#include "Point.h"

namespace Sexy
{
    class Bezier
    {
    public:
        float* mTimes;
        float* mLengths;
        float mTotalLength;
        int mCount;
        DPoint* mControls;
        DPoint* mPositions;
        int mCurveDetail;

    public:
        Bezier();

        bool Init(const DPoint* thePoints, const DPoint* theControls, const float* theTimes, int theCurveDetail);

        // TODO: Implement

        DPoint Evaluate(float theTime);
    };
}
