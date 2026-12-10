#pragma once

#include "Common.h"

typedef std::vector<float> FloatVector;

namespace Sexy
{
    class BSpline
    {
    public:
        FloatVector mXPoints;
        FloatVector mYPoints;
        FloatVector mArcLengths;
        FloatVector mXCoef;
        FloatVector mYCoef;

    protected:
        void CalcArcLengths();
        void CalculateSplinePrv(std::vector<float>& thePoints, std::vector<float>& theCoef);

    public:
        BSpline();
        ~BSpline();

        void AddPoint(float theX, float theY);
        void CalculateSpline(bool unknownFoldedBool = false); // TODO: Figure out bool
        float GetXPoint(float f);
        float GetYPoint(float f);

        float GetPoint(float t, FloatVector& theCoef);
    };
}

class EquationSystem
{
public:
    FloatVector eqs;
    FloatVector sol;
    int mRowSize;
    int mCurRow;

public:
    EquationSystem(int theNumVars);

    void SetCoefficient(int theRow, int theCol, float theValue);
    void SetConstantTerm(int theRow, float theValue);
    void Solve();
};
