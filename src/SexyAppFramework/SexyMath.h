#pragma once

#include "Common.h"

const float SEXYMATH_EPSILON = 0.001f;

namespace Sexy
{
    class SexyMathHermite
    {
    public:
        struct SPoint
        {
            float mX;
            float mFx;
            float mFxPrime;
        };

        struct SPiece
        {
            float mCoeffs[4];
        };

    public:
        std::vector<SPoint> mPoints;
        std::vector<SPiece> mPieces;
        bool mIsBuilt;

    protected:
        float EvaluatePiece(float x, SPoint* point, SPiece* piece);
        void CreatePiece(SPoint* inPoints, SPiece* outPiece);
        bool BuildCurve();

    public:
        SexyMathHermite();
        SexyMathHermite(const SexyMathHermite& theOther);
        ~SexyMathHermite();

        float Evaluate(float x);

        void Rebuild() { mIsBuilt = false; }
    };
}
