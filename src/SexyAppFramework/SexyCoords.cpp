#include "SexyCoords.h"

using namespace Sexy;

#define SEXYMATH_EPSILON 0.001f

void SexyAxes3::RotateRadZ(float inRot)
{
    float sinRot = sinf(inRot);
    float cosRot = cosf(inRot);

    *this = Leave(SexyAxes3(SexyVector3( cosRot, sinRot, 0.0f),
                            SexyVector3(-sinRot, cosRot, 0.0f),
                            SexyVector3(0.0f, 0.0f, 1.0f)));
}

SexyAxes3 SexyAxes3::Leave(const SexyAxes3& inAxes)
{
    return SexyAxes3(vX.Leave(inAxes), vY.Leave(inAxes), vZ.Leave(inAxes));
}

bool SexyCoords3::LookAt(const SexyVector3 &inTargetPos, const SexyVector3 &inUpVector)
{
    SexyVector3 aZ = t - inTargetPos;
    if (SexyVector3(0, 0, 0).ApproxEquals(aZ, SEXYMATH_EPSILON))
        return false;

    aZ = aZ.Normalize();
    if (fabsf(inUpVector.Dot(aZ)) > 0.999f)
        return false;

    r.vZ = aZ;
    r.vX = inUpVector.Cross(r.vZ).Normalize();
    r.vY = r.vZ.Cross(r.vX).Normalize();
    return true;
}

SexyCoords3 SexyCoords3::Leave(const SexyCoords3& inCoords)
{
    return SexyCoords3(t.Leave(inCoords), r.Leave(inCoords.r), s * inCoords.s);
}
