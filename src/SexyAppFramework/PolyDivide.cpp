#include "PolyDivide.h"

using namespace Sexy;

// sign of the (doubled) shoelace area
bool IsClockwise(const DPoint* thePoints, int theNumPoints)
{
    const DPoint* aLast = &thePoints[theNumPoints - 1];
    float anArea = (float)(aLast->mX * thePoints[0].mY - aLast->mY * thePoints[0].mX);

    for (int i = 0; i < theNumPoints - 1; i++)
        anArea += (float)(thePoints[i].mX * thePoints[i + 1].mY - thePoints[i].mY * thePoints[i + 1].mX);

    return anArea < 0.0f;
}

// cross(p1 - p0, p2 - p0) < 0
bool IsClockwiseTurn(const DPoint* thePoints, int i0, int i1, int i2)
{
    float x0 = (float)thePoints[i0].mX, y0 = (float)thePoints[i0].mY;
    float x1 = (float)thePoints[i1].mX, y1 = (float)thePoints[i1].mY;
    float x2 = (float)thePoints[i2].mX, y2 = (float)thePoints[i2].mY;

    float aCross = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
    return aCross < 0.0f;
}

float DistanceSquared(float x1, float y1, float x2, float y2)
{
    float dx = x1 - x2;
    float dy = y1 - y2;
    return dx * dx + dy * dy;
}

// true if no other remaining vertex lies inside triangle (u, v, w)
bool IsEar(const DPoint* thePoints, bool isClockwise, int u, int v, int w,
    const int* theVerts, int theNumVerts)
{
    for (int i = 0; i < theNumVerts; i++)
    {
        int p = theVerts[i];
        if (p == u || p == v || p == w)
            continue;

        if (IsClockwiseTurn(thePoints, v, u, p) != isClockwise
            && IsClockwiseTurn(thePoints, u, w, p) != isClockwise
            && IsClockwiseTurn(thePoints, w, v, p) != isClockwise)
        {
            return false;
        }
    }

    return true;
}

bool Sexy::DividePoly(DPoint* const thePoints, int theNumPoints, DPoint (* const theTris)[3], int theMaxTris, int* theNumTris)
{
    if (theNumPoints > 100)
        return false;

    *theNumTris = 0;
    bool isClockwise = IsClockwise(thePoints, theNumPoints);

    int aVerts[100];
    for (int i = 0; i < theNumPoints; i++)
        aVerts[i] = i;

    int aCount = theNumPoints;
    while (aCount > 3)
    {
        float aBestDist = 1.0e30f;
        int aBestIdx = 0;

        for (int i = 0; i < aCount; i++)
        {
            int aPrev = (i == 0) ? aCount - 1 : i - 1;
            int aNext = (i == aCount - 1) ? 0 : i + 1;
            int u = aVerts[aPrev], v = aVerts[i], w = aVerts[aNext];

            if (IsClockwiseTurn(thePoints, u, v, w) == isClockwise
                && IsEar(thePoints, isClockwise, u, v, w, aVerts, aCount))
            {
                float aDist = DistanceSquared((float)thePoints[u].mX, (float)thePoints[u].mY,
                    (float)thePoints[w].mX, (float)thePoints[w].mY);
                if (aDist < aBestDist)
                {
                    aBestDist = aDist;
                    aBestIdx = i;
                }
            }
        }

        // TODO: Never true: 1.0e30f does not equal the double 1.0e30
        if (aBestDist == 1.0e30)
            return false;

        int aPrev = (aBestIdx == 0) ? aCount - 1 : aBestIdx - 1;
        int aNext = (aBestIdx == aCount - 1) ? 0 : aBestIdx + 1;

        if (*theNumTris >= theMaxTris)
            return false;

        theTris[*theNumTris][0] = thePoints[aVerts[aPrev]];
        theTris[*theNumTris][1] = thePoints[aVerts[aBestIdx]];
        theTris[*theNumTris][2] = thePoints[aVerts[aNext]];
        (*theNumTris)++;

        aCount--;
        for (int i = aBestIdx; i < aCount; i++)
            aVerts[i] = aVerts[i + 1];
    }

    if (*theNumTris >= theMaxTris)
        return false;

    theTris[*theNumTris][0] = thePoints[aVerts[0]];
    theTris[*theNumTris][1] = thePoints[aVerts[1]];
    theTris[*theNumTris][2] = thePoints[aVerts[2]];
    (*theNumTris)++;

    return true;
}
