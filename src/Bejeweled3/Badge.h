#pragma once

#include <Common.h>

namespace Sexy
{
    class BlitzBoard;
    class Board;

    struct DeferredBadge
    {
        int mAwardType;
        int mBadgeIdx;
    };

    class Badge
    {
    public:
        int mIdx;
        int mLevel;
        int mPrevLevel;
        BlitzBoard* mBoard;

    public:
        // TODO: Implement
    };

    class BadgeManager
    {
    public:
        Badge* mBadge;
        Badge* mBadgeClass[12];
        Board* mBoard;

    public:
        BadgeManager(Board* theBoard);
        // TODO: Implement
    };
}
