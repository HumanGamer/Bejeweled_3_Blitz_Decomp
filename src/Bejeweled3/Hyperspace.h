#pragma once

#include <Common.h>
#include <Widget.h>

#include "CurvedVal.h"

namespace Sexy
{
    class CrystalBall;
    class Board;

    class Hyperspace : public Widget
    {
    public:
        Board* mBoard;
        CrystalBall* mFromBall;
        CrystalBall* mToBall;
        CurvedVal mFromCenterPct;
        CurvedVal mToCenterPct;

    public:
        Hyperspace(Board* theBoard);
        ~Hyperspace() override;

        void Update() override;
        void Draw(Graphics *g) override;
    };
}
