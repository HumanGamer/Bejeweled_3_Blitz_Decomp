#pragma once

#include "Board.h"

namespace Sexy
{
    class BlitzBoard : public Board
    {
    public:
        int mMinutes;
        // TODO: Implement
        int mCoinDelay;
        int mPostCoinCounter;
        // TODO: Implement
        int mSlotsCoinNum;
        // TODO: Implement
        bool mReadyForStatsDisplay;
        // TODO: Implement

        enum
        {
            BLITZFLAG_FB_MULTIPLIERS = 0x1,
            BLITZFLAG_LAST_HURRAH = 0x2,
            BLITZFLAG_FLAME_BONUS = 0x4,
            BLITZFLAG_GEM_SPEEDUP = 0x8,
            BLITZFLAG_LASER_GEMS = 0x10,
        };

    public:
        BlitzBoard(int theMinutes);
        ~BlitzBoard() override;

        void SetupBackground(bool loadNext) override;

        // TODO: Implement

        void Draw(Graphics *g) override;
        void DrawAll(ModalFlags *theFlags, Graphics *g) override;
    };
}
