#include "Piece.h"

#include "Board.h"

using namespace Sexy;

Piece::Piece(Board *theBoard)
{
    mBoard = theBoard;
    Init(mBoard->mNextPieceId++);
}

Piece::Piece(Board *theBoard, int theId)
{
    mBoard = theBoard;
    Init(theId);
}

void Piece::Init(int theId)
{
    mElectrocutePercent = 0.0f;
    mX = 0.0f;
    mY = 0.0f;
    mFallVelocity = 0.0f;
    mColor = -1;
    mDestColor = -1;
    mLastColor = -1;
    mSwapTick = -1;
    mMoveCreditId = -1;
    mLastMoveCreditId = -1;
    mMatchId = -1;
    mCreatedTick = 0;
    mFlags = 0;
    mExplodeDelay = 0;
    mLastActiveTick = 0;
    mChangedTick = 0;
    mIsElectrocuting = false;
    mDestructing = false;
    mIsExploding = false;
    mCanMatch = true;
    mTallied = false;
    mCanDestroy = true;
    mIsBulging = false;
    mImmunityCount = 0;
    mCol = 0;
    mRow = 0;
    mDestCol = 0;
    mDestRow = 0;
    mAlpha.SetConstant(1.0);
    mRotPct = 0.0f;
    mSelected = false;
    mScale.SetConstant(1.0);
    mShakeOfsX = 0.0f;
    mCounter = 0;
    mShakeOfsY = 0.0f;
    mCounterDelay = 0;
    mShakeScale = 0.0f;
    mTimer = 0;
    mShakeAngle = 0.0f;
    mTimerThreshold = 100;
    mShakeTime = 0.0f;
    mOverlayGlow = nullptr;
    mSpinFrame = 0.0f;
    mOverlay = nullptr;
    mSpinSpeed = 0.0f;
    mIsFlying = false;
    mDestSpinSpeed = 0.0f;
    mSpinSpeedHoldTime = 0.0f;
    mFlyVX = 0.0f;
    mFlyVY = 0.0f;
    mHintScale.SetConstant(1.0);

    mId = theId;
    mBoard->mPieceMap.insert(PieceMap::value_type(theId, this));
}

bool Piece::IsShrinking()
{
    // TODO: Implement
    return false;
}

bool Piece::IsButton()
{
    return (mFlags & 0x30000) != 0;
}

float Piece::CX()
{
    // TODO: Implement
    return 0.0f;
}

float Piece::CY()
{
    // TODO: Implement
    return 0.0f;
}

int Piece::GetRow()
{
    // TODO: Implement
    return 0;
}

int Piece::GetCol()
{
    // TODO: Implement
    return 0;
}

void Piece::SetFlag(int theFlag, bool enabled)
{
    // TODO: Implement
}

void Piece::ClearFlag(int theFlag)
{
    // TODO: Implement
}

void Piece::ClearFlags()
{
    // TODO: Implement
}

float Piece::GetAngleRadius(float theAngle)
{
    // TODO: Implement
    return 0.0f;
}

void Piece::Update()
{
    // TODO: Implement
}

bool Piece::IsFlagSet(int theFlag)
{
    // TODO: Implement
    return false;
}

void Piece::StampOverlay()
{
    // TODO: Implement
}
