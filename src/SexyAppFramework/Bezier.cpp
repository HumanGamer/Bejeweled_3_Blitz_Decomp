#include "Bezier.h"

#include <cmath>

using namespace Sexy;

Bezier::Bezier(const Bezier& theBezier)
{
    mTimes = nullptr;
    mLengths = nullptr;
    mControls = nullptr;
    mPositions = nullptr;
    mCurveDetail = -1;

    *this = theBezier;
}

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

Bezier::~Bezier()
{
    Clean();
}

float Bezier::SubdivideLength(const DPoint& theP0, const DPoint& theP1, const DPoint& theP2, const DPoint& theP3)
{
    auto aDistance = [](const DPoint& theFrom, const DPoint& theTo)
    {
        float aDeltaX = static_cast<float>(theTo.mX - theFrom.mX);
        float aDeltaY = static_cast<float>(theTo.mY - theFrom.mY);
        return std::sqrt(aDeltaX * aDeltaX + aDeltaY * aDeltaY);
    };

    float aChordLength = aDistance(theP0, theP3);
    float aPolygonLength = aDistance(theP0, theP1) + aDistance(theP1, theP2) + aDistance(theP2, theP3);
    float aDiff = aChordLength - aPolygonLength;

    if (aDiff * aDiff < 0.001f)
        return (aChordLength + aPolygonLength) * 0.5f;

    DPoint aP01 = (theP0 + theP1) * 0.5;
    DPoint aP12 = (theP1 + theP2) * 0.5;
    DPoint aP23 = (theP2 + theP3) * 0.5;
    DPoint aP012 = (aP01 + aP12) * 0.5;
    DPoint aP123 = (aP12 + aP23) * 0.5;
    DPoint aMid = (aP012 + aP123) * 0.5;

    return SubdivideLength(theP0, aP01, aP012, aMid) + SubdivideLength(aMid, aP123, aP23, theP3);
}

float Bezier::SegmentArcLength(int theSegment, float theStart, float theEnd)
{
    if (theStart >= theEnd)
        return 0.0f;

    if (theStart < 0.0f)
        theStart = 0.0f;
    if (theEnd > 1.0f)
        theEnd = 1.0f;

    DPoint aP0 = mPositions[theSegment];
    DPoint aP1 = mControls[2 * theSegment];
    DPoint aP2 = mControls[2 * theSegment + 1];
    DPoint aP3 = mPositions[theSegment + 1];

    // De Casteljau split at theEnd, keeping the first part.
    float anInvEnd = 1.0f - theEnd;
    DPoint aQ0 = aP0 * anInvEnd + aP1 * theEnd;
    DPoint aQ1 = aP1 * anInvEnd + aP2 * theEnd;
    DPoint aQ2 = aP2 * anInvEnd + aP3 * theEnd;
    DPoint aR0 = aQ0 * anInvEnd + aQ1 * theEnd;
    DPoint aR1 = aQ1 * anInvEnd + aQ2 * theEnd;
    DPoint anEndPoint = aR0 * anInvEnd + aR1 * theEnd;

    // Split again at theStart, keeping the second part. theStart is not
    // rescaled by theEnd.
    float anInvStart = 1.0f - theStart;
    DPoint aA0 = aP0 * anInvStart + aQ0 * theStart;
    DPoint aA1 = aQ0 * anInvStart + aR0 * theStart;
    DPoint aA2 = aR0 * anInvStart + anEndPoint * theStart;
    DPoint aB0 = aA0 * anInvStart + aA1 * theStart;
    DPoint aB1 = aA1 * anInvStart + aA2 * theStart;
    DPoint aStartPoint = aB0 * anInvStart + aB1 * theStart;

    return SubdivideLength(aStartPoint, aB1, aA2, anEndPoint);
}

Bezier& Bezier::operator=(const Bezier& theBezier)
{
    if (this != &theBezier)
    {
        Clean();

        mCount = theBezier.mCount;
        mTotalLength = theBezier.mTotalLength;

        if (mCount > 0)
        {
            mTimes = new float[mCount];
            mPositions = new DPoint[mCount];
            mControls = new DPoint[2 * mCount - 2];
            mLengths = new float[mCount - 1];

            for (int i = 0; i < 2 * mCount - 2; i++)
            {
                if (i < mCount)
                {
                    mTimes[i] = theBezier.mTimes[i];
                    mPositions[i] = theBezier.mPositions[i];
                }

                if (i < mCount - 1)
                    mLengths[i] = theBezier.mLengths[i];

                mControls[i] = theBezier.mControls[i];
            }
        }
    }

    return *this;
}

bool Bezier::Init(const DPoint* thePoints, const DPoint* theControls, const float* theTimes, int theCount)
{
    if (mCount != 0)
        return false;

    if (theCount < 2 || thePoints == nullptr || theTimes == nullptr || theControls == nullptr)
        return false;

    mPositions = new DPoint[theCount];
    mControls = new DPoint[2 * (theCount - 1)];
    mTimes = new float[theCount];
    mCount = theCount;

    for (int i = 0; i < theCount; i++)
    {
        mPositions[i] = thePoints[i];
        mTimes[i] = theTimes[i];
    }

    for (int i = 0; i < 2 * theCount - 2; i++)
        mControls[i] = theControls[i];

    mLengths = new float[theCount - 1];
    mTotalLength = 0.0f;

    for (int i = 0; i < theCount - 1; i++)
    {
        mLengths[i] = SegmentArcLength(i, 0.0f, 1.0f);
        mTotalLength += mLengths[i];
    }

    return true;
}

DPoint Bezier::Evaluate(float theTime)
{
    if (mCount < 2)
        return DPoint(0.0, 0.0);

    if (mTimes[0] >= theTime)
        return mPositions[0];

    if (mTimes[mCount - 1] <= theTime)
        return mPositions[mCount - 1];

    int aSegment;
    for (aSegment = 0; aSegment < mCount - 1; aSegment++)
    {
        if (mTimes[aSegment + 1] > theTime)
            break;
    }

    float aStartTime = mTimes[aSegment];
    float u = (theTime - aStartTime) / (mTimes[aSegment + 1] - aStartTime);

    DPoint aP0 = mPositions[aSegment];
    DPoint aP1 = mControls[2 * aSegment];
    DPoint aP2 = mControls[2 * aSegment + 1];
    DPoint aP3 = mPositions[aSegment + 1];

    DPoint aCubic = aP3 - aP2 * 3.0 + aP1 * 3.0 - aP0;
    DPoint aQuadratic = aP2 * 3.0 - aP1 * 6.0 + aP0 * 3.0;
    DPoint aLinear = aP1 * 3.0 - aP0 * 3.0;

    return ((aCubic * u + aQuadratic) * u + aLinear) * u + aP0;
}

DPoint Bezier::Velocity(float theTime, bool unknownFoldedBool)
{
    if (mCount < 2 || mTimes[0] >= theTime || mTimes[mCount - 1] <= theTime)
        return DPoint(0.0, 0.0);

    int aSegment;
    for (aSegment = 0; aSegment < mCount - 1; aSegment++)
    {
        if (mTimes[aSegment + 1] > theTime)
            break;
    }

    float aStartTime = mTimes[aSegment];
    float u = (theTime - aStartTime) / (mTimes[aSegment + 1] - aStartTime);

    DPoint aP0 = mPositions[aSegment];
    DPoint aP1 = mControls[2 * aSegment];
    DPoint aP2 = mControls[2 * aSegment + 1];
    DPoint aP3 = mPositions[aSegment + 1];

    DPoint aCubic = aP3 - aP2 * 3.0 + aP1 * 3.0 - aP0;
    DPoint aQuadratic = aP2 * 3.0 - aP1 * 6.0 + aP0 * 3.0;
    DPoint aLinear = aP1 * 3.0 - aP0 * 3.0;

    // Derivative with respect to the segment parameter u, not to time.
    return (aCubic * 3.0 * u + aQuadratic * 2.0) * u + aLinear;
}

void Bezier::Clean()
{
    delete[] mTimes;
    delete[] mLengths;
    delete[] mControls;
    delete[] mPositions;

    mTotalLength = 0.0f;
    mCount = 0;
}
