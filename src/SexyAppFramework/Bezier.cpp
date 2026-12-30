#include "Bezier.h"

using namespace Sexy;

Bezier::Bezier()
{
    mTotalLength = 0.0f;
    mTimes = nullptr;
    mLengths = nullptr;
    mCount = 0;
    mControls = nullptr;
    mPositions = nullptr;
    mCurveDetail = -1;
}

bool Bezier::Init(const DPoint *thePoints, const DPoint *theControls, const float *theTimes, int theCurveDetail)
{
    // TODO: Implement
    return false;
}

DPoint Bezier::Evaluate(float theTime)
{
    // TODO: Implement
    return {};
}
