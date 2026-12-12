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
        // TODO: Implement

        void RotateRadZ(float inRot);

        SexyAxes3 Leave(const SexyAxes3& theAxes);
    };

    class SexyCoords3
    {
    public:
        SexyVector3 t;
        SexyAxes3 r;
        SexyVector3 s;

    public:
        // TODO: Implement

        SexyCoords3 Leave(const SexyCoords3& theCoords);
    };
}
