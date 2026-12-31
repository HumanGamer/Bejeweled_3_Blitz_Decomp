#pragma once

#include "Common.h"
#include "Point.h"

namespace Sexy
{
    class Buffer;

    // Piecewise cubic Bezier path keyed by time. A path of mCount points has
    // mCount - 1 segments, each with two control points.
    class Bezier
    {
    public:
        float* mTimes;          // mCount entries
        float* mLengths;        // mCount - 1 entries
        float mTotalLength;
        int mCount;
        DPoint* mControls;      // 2 * mCount - 2 entries
        DPoint* mPositions;     // mCount entries
        int mCurveDetail;       // only ever set to -1

    protected:
        float SubdivideLength(const DPoint& theP0, const DPoint& theP1, const DPoint& theP2, const DPoint& theP3);
        float SegmentArcLength(int theSegment, float theStart, float theEnd);

    public:
        Bezier(const Bezier& theBezier);
        Bezier();
        ~Bezier();

        Bezier& operator=(const Bezier& theBezier);

        bool Init(const DPoint* thePoints, const DPoint* theControls, const float* theTimes, int theCount);

        bool IsInitialized() { return mCount > 0; }

        DPoint Evaluate(float theTime);
        DPoint Velocity(float theTime, bool unknownFoldedBool); // TODO: Figure out folded bool

        void Clean();

        // TODO: Inlined functions?
        /*bool Init(const DPoint* thePoints, const float* theTimes, int theCount);
        void Serialize(Buffer* theBuffer);
        void Deserialize(Buffer* theBuffer);
        DPoint Acceleration(float theTime);
        float ArcLength(float theStart, float theEnd);*/
        float GetTotalLength() { return mTotalLength; }
        int GetNumPoints() { return mCount; }
    };
}
