#pragma once

#include "Common.h"
#include "SexyVector.h"

namespace Sexy
{
    class SexyAxes3
    {
    public:
        SexyVector3 vX, vY, vZ;

    public:
        SexyAxes3() = default;
        SexyAxes3(const SexyVector3& vX, const SexyVector3& vY, const SexyVector3& vZ) : vX(vX), vY(vY), vZ(vZ) {}
        // TODO: Implement

        void RotateRadZ(float inRot);

        SexyAxes3 Leave(const SexyAxes3& inAxes);
    };

    class SexyCoords3
    {
    public:
        SexyVector3 t;
        SexyAxes3 r;
        SexyVector3 s;

    public:
        SexyCoords3() = default;
        SexyCoords3(const SexyVector3& inT, const SexyAxes3& inR, const SexyVector3& inS) : t(inT), r(inR), s(inS) {}
        // TODO: Implement

        bool LookAt(const SexyVector3 &inTargetPos, const SexyVector3 &inUpVector);

        SexyCoords3 Leave(const SexyCoords3& inCoords);
    };
}
