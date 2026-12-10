#include "BSpline.h"

using namespace Sexy;

BSpline::BSpline() = default;
BSpline::~BSpline() = default;

void BSpline::CalcArcLengths()
{
    mArcLengths.clear();

    int aNumPoints = (int)mXPoints.size();
    for (int i = 0; i < aNumPoints - 1; i++)
    {
        float x1 = mXPoints[i];
        float y1 = mYPoints[i];
        float x2 = mXPoints[i + 1];
        float y2 = mYPoints[i + 1];

        float aDist = sqrtf((y2 - y1) * (y2 - y1) + (x2 - x1) * (x2 - x1));
        mArcLengths.push_back(aDist);
    }
}
void BSpline::CalculateSplinePrv(std::vector<float>& thePoints, std::vector<float>& theCoef)
{
    if (thePoints.size() < 2)
        return;

    int aNumCurves = (int)thePoints.size() - 1;
    EquationSystem aSystem(aNumCurves * 4);

    // Start slope is zero: c0 = 0
    aSystem.SetCoefficient(aSystem.mCurRow, 2, 1);
    aSystem.mCurRow++;

    for (int i = 0; i < aNumCurves; i++)
    {
        int c = i * 4;

        // Segment starts at the point: d = p[i]
        aSystem.SetCoefficient(aSystem.mCurRow, c + 3, 1);
        aSystem.SetConstantTerm(aSystem.mCurRow, thePoints[i]);
        aSystem.mCurRow++;

        // Segment ends at the next point: a + b + c = p[i+1] - p[i]
        aSystem.SetCoefficient(aSystem.mCurRow, c + 0, 1);
        aSystem.SetCoefficient(aSystem.mCurRow, c + 1, 1);
        aSystem.SetCoefficient(aSystem.mCurRow, c + 2, 1);
        aSystem.SetConstantTerm(aSystem.mCurRow, thePoints[i + 1] - thePoints[i]);
        aSystem.mCurRow++;

        // First derivative is continuous: 3a + 2b + c - c_next = 0
        // (on the last segment, 3a + 2b + c = 0, so the end slope is zero)
        aSystem.SetCoefficient(aSystem.mCurRow, c + 0, 3);
        aSystem.SetCoefficient(aSystem.mCurRow, c + 1, 2);
        aSystem.SetCoefficient(aSystem.mCurRow, c + 2, 1);
        if (i < aNumCurves - 1)
            aSystem.SetCoefficient(aSystem.mCurRow, c + 6, -1);
        aSystem.mCurRow++;

        // Second derivative is continuous: 6a + 2b - 2b_next = 0
        if (i < aNumCurves - 1)
        {
            aSystem.SetCoefficient(aSystem.mCurRow, c + 0, 6);
            aSystem.SetCoefficient(aSystem.mCurRow, c + 1, 2);
            aSystem.SetCoefficient(aSystem.mCurRow, c + 5, -2);
            aSystem.mCurRow++;
        }
    }

    aSystem.Solve();
    theCoef = aSystem.sol;
}

void BSpline::AddPoint(float theX, float theY)
{
    mXPoints.push_back(theX);
    mYPoints.push_back(theY);
}

void BSpline::CalculateSpline(bool unknownFoldedBool) // TODO: Figure out bool
{
    CalcArcLengths();
    CalculateSplinePrv(mXPoints, mXCoef);
    CalculateSplinePrv(mYPoints, mYCoef);
    CalcArcLengths();
}

float BSpline::GetXPoint(float f)
{
    return GetPoint(f, mXCoef);
}

float BSpline::GetYPoint(float f)
{
    return GetPoint(f, mYCoef);
}

float BSpline::GetPoint(float t, std::vector<float>& theCoef)
{
    int i = (int)floorf(t);
    if (i < 0)
    {
        i = 0;
        t = 0;
    }
    else if (i >= (int)mXPoints.size() - 1)
    {
        i = (int)mXPoints.size() - 2;
        t = (float)(i + 1);
    }

    float s  = t - i;
    float s2 = s * s;
    float s3 = s2 * s;

    return theCoef[i*4] * s3 + theCoef[i*4+1] * s2 + theCoef[i*4+2] * s + theCoef[i*4+3];
}

/////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////

EquationSystem::EquationSystem(int theNumVars)
{
    mRowSize = theNumVars + 1;
    mCurRow = 0;
    eqs.resize(theNumVars * mRowSize, 0);
    sol.resize(theNumVars, 0);
}

void EquationSystem::SetCoefficient(int theRow, int theCol, float theValue)
{
    eqs[theRow * mRowSize + theCol] = theValue;
}

void EquationSystem::SetConstantTerm(int theRow, float theValue)
{
    eqs[(theRow + 1) * mRowSize - 1] = theValue;
}

void EquationSystem::Solve()
{
    int n = mRowSize - 1;

    // Forward elimination
    for (int i = 0; i < n; i++)
    {
        // Partial pivoting: find the row with the largest |value| in column i
        int aMax = i;
        for (int j = i + 1; j < n; j++)
        {
            if (fabsf(eqs[j * mRowSize + i]) > fabsf(eqs[aMax * mRowSize + i]))
                aMax = j;
        }

        // Swap the whole row, including the constant term
        for (int k = 0; k <= n; k++)
            std::swap(eqs[i * mRowSize + k], eqs[aMax * mRowSize + k]);

        // Eliminate column i from the rows below
        for (int j = i + 1; j < n; j++)
        {
            float aFactor = eqs[j * mRowSize + i] / eqs[i * mRowSize + i];
            if (aFactor != 0)
            {
                for (int k = n; k >= i; k--)
                    eqs[j * mRowSize + k] -= eqs[i * mRowSize + k] * aFactor;
            }
        }
    }

    // Back substitution
    for (int j = n - 1; j >= 0; j--)
    {
        float t = 0;
        for (int k = j + 1; k < n; k++)
            t += eqs[j * mRowSize + k] * sol[k];
        sol[j] = (eqs[j * mRowSize + n] - t) / eqs[j * mRowSize + j];
    }
}
