#pragma once

#include <Common.h>
#include <CurvedVal.h>

namespace Sexy
{
    class MemoryImage;
    class Board;

    class Piece
    {
    public:
        Board* mBoard;
        int mId;
        int mCol;
        int mRow;
        float mX;
        float mY;
        int mCreatedTick;
        float mFallVelocity;
        CurvedVal mScale;
        CurvedVal mAlpha;
        CurvedVal mSelectorAlpha;
        float mRotPct;
        bool mIsElectrocuting;
        float mElectrocutePercent;
        bool mDestructing;
        bool mIsExploding;
        bool mCanMatch;
        bool mTallied;
        bool mCanDestroy;
        bool mIsBulging;
        int mImmunityCount;
        int mMoveCreditId;
        int mLastMoveCreditId;
        int mMatchId;
        CurvedVal mDestPct;
        int mDestCol;
        int mDestRow;
        int mChangedTick;
        int mSwapTick;
        int mLastActiveTick;
        int mLastColor;
        int mColor;
        int mDestColor;
        int mFlags;
        int mExplodeDelay;
        bool mSelected;
        int mCounter;
        int mCounterDelay;
        int mTimer;
        int mTimerThreshold;
        float mShakeOfsX;
        float mShakeOfsY;
        float mShakeTime;
        float mShakeScale;
        float mShakeAngle;
        float mSpinFrame;
        float mSpinSpeed;
        float mDestSpinSpeed;
        float mSpinSpeedHoldTime;
        CurvedVal mHintAlpha;
        CurvedVal mHintArrowPos;
        CurvedVal mHintFlashScale;
        CurvedVal mHintFlashAlpha;
        CurvedVal mHintScale;
        MemoryImage* mOverlay;
        MemoryImage* mOverlayGlow;
        CurvedVal mOverlayCurve;
        CurvedVal mOverlayBulge;
        CurvedVal mAnimCurve;
        float mFlyVX;
        float mFlyVY;
        bool mIsFlying;

    public:
        Piece(Board* theBoard);
        Piece(Board* theBoard, int theId);

        void Init(int theId);
        void Update();

        void StampOverlay();

        // TODO: Implement
    };
}
