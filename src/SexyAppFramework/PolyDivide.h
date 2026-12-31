#pragma once

#include "Point.h"

namespace Sexy
{
    extern bool DividePoly(DPoint* thePoints, int theNumPoints, DPoint (* theTris)[3], int theMaxTris, int* theNumTris);
}
