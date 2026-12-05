#include "SexyMath.h"

using namespace Sexy;

SexyMathHermite::SexyMathHermite()
{
    mIsBuilt = false;
}

SexyMathHermite::SexyMathHermite(const SexyMathHermite &theOther) :
    mPoints(theOther.mPoints),
    mPieces(theOther.mPieces),
    mIsBuilt(theOther.mIsBuilt) {}

SexyMathHermite::~SexyMathHermite() = default;

float SexyMathHermite::EvaluatePiece(float x, SPoint* points, SPiece* piece)
{
    float x0   = x - points[0].mX;
    float x1   = x - points[1].mX;
    float x00  = x0 * x0;
    float x001 = x00 * x1;

    float* c = piece->mCoeffs;
    return c[0] + c[1] * x0 + c[2] * x00 + c[3] * x001;
}

void SexyMathHermite::CreatePiece(SPoint* inPoints, SPiece* outPiece)
{
    float x[4];
    float aTable[4][4];
    float* F[4] = { aTable[0], aTable[1], aTable[2], aTable[3] };

    // Each X appears twice
    x[0] = inPoints[0].mX;
    x[1] = inPoints[0].mX;
    x[2] = inPoints[1].mX;
    x[3] = inPoints[1].mX;

    // Column 0: values; for a repeated X, column 1 is the slope
    F[0][0] = inPoints[0].mFx;
    F[1][0] = inPoints[0].mFx;
    F[1][1] = inPoints[0].mFxPrime;
    F[2][0] = inPoints[1].mFx;
    F[3][0] = inPoints[1].mFx;
    F[3][1] = inPoints[1].mFxPrime;

    F[2][1] = (F[2][0] - F[1][0]) / (x[2] - x[1]);

    for (unsigned int i = 2; i < 4; i++)
    {
        for (unsigned int j = 2; j <= i; j++)
            F[i][j] = (F[i][j-1] - F[i-1][j-1]) / (x[i] - x[i-j]);
    }

    outPiece->mCoeffs[0] = F[0][0];
    outPiece->mCoeffs[1] = F[1][1];
    outPiece->mCoeffs[2] = F[2][2];
    outPiece->mCoeffs[3] = F[3][3];
}

bool SexyMathHermite::BuildCurve()
{
    mPieces.clear();

    if (mPoints.size() < 2)
        return false;

    unsigned int aNumCurves = mPoints.size() - 1;
    mPieces.reserve(aNumCurves);
    mPieces.resize(aNumCurves);

    for (unsigned int i = 0; i < aNumCurves; i++)
        CreatePiece(&mPoints[i], &mPieces[i]);

    return true;
}

float SexyMathHermite::Evaluate(float x)
{
    if (!mIsBuilt)
    {
        if (!BuildCurve())
            return 0.0f;
        mIsBuilt = true;
    }

    for (unsigned int i = 0; i < mPieces.size(); i++)
    {
        if (x < mPoints[i+1].mX)
            return EvaluatePiece(x, &mPoints[i], &mPieces[i]);
    }

    return mPoints[mPoints.size() - 1].mFx;
}
