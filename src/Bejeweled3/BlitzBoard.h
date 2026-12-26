#pragma once

#include "Badge.h"
#include "Bej3App.h"
#include "Board.h"

namespace Sexy
{
    typedef std::vector<DeferredBadge> DeferredBadgeVector;

    class BlitzBoard : public Board
    {
    public:
        int mMinutes;
        int mDropCountdown;
        int mWantCounter;
        int mWantGemsCleared;
        int mDropGameTick;
        int mCountUnder;
        int mNumLastMoves;
        int mLastCoinDrop;
        bool mReadyForDrop;
        bool mDroppingMultiplier;
        int mPrevSpeedBonusPoints;
        int mPointsBreakdown[14];
        int mSpeedBonusBreakdown[14];
        int mCurBoostCounts[NUM_BOOSTS];
        IntVector mMultiplierTimes;
        IntVector mMultiplierColors;
        int mBoostsUsed;
        bool mFrozen;
        int mScrambleDelayTicks;
        int mPreHurrahPoints;
        bool mDidTimeUp;
        int mHurrahPieceCount;
        bool mPosted;
        bool mGotBestScore;
        int mTimeUpCount;
        int mCoinDelay;
        int mPostCoinCounter;
        bool mDidExtraTime;
        int mBestScore;
        CurvedVal mGameSpeed;
        CurvedVal mTimeUpAlpha;
        CurvedVal mTimeUpScale;
        CurvedVal mGo;
        CurvedVal mSlotsSpinPct;
        CurvedVal mSlotsAlpha;
        float mSlotsCoinNum;
        int mSlotsCoinsAwarded;
        EffectsManager* mCoinFXMgr;
        CurvedVal mStarMedalPct;
        int mStarMedalIdx;
        bool mReadyForStatsDisplay;
        bool mDidStatsDisplay;
        bool mDidHint;
        bool mMadeMistake;
        DeferredBadgeVector mDefferedBadgeVector;
        bool mDoRankUp;
        bool mDoBadgeAward;
        bool mIsFirstDrop;
        BadgeManager* mBadgeManager;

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

        void DisableUI(bool disabled) override;

        void DrawTopWidget(Graphics *g) override;
        void DrawBottomWidget(Graphics *g) override;

        void Draw(Graphics *g) override;
        void DrawAll(ModalFlags *theFlags, Graphics *g) override;
    };
}
