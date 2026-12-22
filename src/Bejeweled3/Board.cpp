#include "Board.h"

#include "Bej3App.h"
#include "Debug.h"
#include "Effects.h"
#include "FacebookWidget.h"
#include "Hyperspace.h"
#include "PIEffect.h"
#include "Points.h"
#include "PostGameWidget.h"
#include "Profile.h"
#include "Resources.h"
#include "SoundInstance.h"
#include "WidgetManager.h"

using namespace Sexy;

Board::Board()
{
    for (int aRow = 0; aRow < BOARD_WIDTH; aRow++)
    {
        for (int aCol = 0; aCol < BOARD_HEIGHT; aCol++)
            mBoard[aRow][aCol] = nullptr;
    }
    mNextPieceId = 1;

    int aSeed = Rand();
    OutputDebugStrF("Seed: %d\r\n", aSeed);
    mRand.SRand(aSeed);

    memset(mGameStats, 0, sizeof(mGameStats));
    mUpdateAcc = 0.0f;
    mFullLaser = 1;
    mHasAlpha = true;
    mGameOverCount = 0;
    mLevelCompleteCount = 0;
    mComplementNum = -1;
    mLastComplement = -1;
    mLastHitSoundTick = 0;
    mClip = false;
    mMouseDown = false;
    mMouseDownX = 0;
    mMouseDownY = 0;
    mMouseUpPiece = nullptr;
    mSidebarText = _S("");
    mBoardHidePct = 0.0f;
    mShowLevelPoints = false;
    mVisPausePct = 0.0f;
    mFavorComboGems = false;
    mWantNewCoin = false;
    mCoinCatcherPctPct = 0.0;
    mCoinsEarned = 0;
    mUserPaused = false;
    mInUReplay = false;
    mUReplayLastTick = 0;
    mUReplayGameFlags = 3;
    mRewindSound = nullptr;
    mRecordTimestamp = 0;
    mPlaybackTimestamp = 0;
    mHasReplayData = false;
    mWatchedCurReplay = false;
    mReplayIgnoredMoves = 0;
    mInReplay = false;
    mIsOneMoveReplay = false;
    mIsWholeGameReplay = false;
    mRewinding = false;
    mTimeExpired = false;
    mHadReplayError = false;
    mLastWarningTick = 0;
    mShowMoveCredit = false;
    mDoThirtySecondVoice = true;
    mSunFired = false;
    mLastSunTick = 0;
    mCoinCatcherAppearing = false;
    mCoinCatcherPct.SetCurve("b+0,1,0,1,####         ~~###");
    mPendingCoinAnimations = 0;

    mPointsManager = new PointsManager();
    mPointsManager->Resize(0, 0, gApp->mWidth, gApp->mHeight);
    AddWidget(mPointsManager);

    mBackground = nullptr;
    mBackgroundIdx = 0;
    mTimeSlider = nullptr;

    mPreFXManager = new EffectsManager(this);
    mPreFXManager->Resize(0, 0, gApp->mWidth, gApp->mHeight);

    mPostFXManager = new EffectsManager(this);
    mPostFXManager->Resize(0, 0, gApp->mWidth, gApp->mHeight);
    AddWidget(mPostFXManager);

    mPostGameWidget = nullptr;
    mTutorialFlags = gApp->mProfile->mTutorialFlags;
    mWidgetFlagsMod.mAddFlags |= WIDGETFLAGS_MARK_DIRTY;
    mWholeGameReplay.mTutorialFlags = mTutorialFlags;
    mWholeGameReplay.mReplayTicks = 0;
    mAlpha.SetConstant(1.0);
    mScale.SetConstant(1.0);
    mKilling = false;

    mSpeedBonusImage = new MemoryImage();
    mSpeedBonusImage->Create(S(360), S(90));
    mSpeedBonusImage->SetVolatile(true);
    mSpeedBonusImage->SetImageMode(true, true);

    mSpeedFireImage = new MemoryImage();
    mSpeedFireImage->Create(S(360), S(90));
    mSpeedFireImage->SetVolatile(true);
    mSpeedFireImage->SetImageMode(true, true);

    mSpeedFirePIEffect = PIEFFECT_SPEEDTEXT_FLAME->Duplicate();
    mSpeedFireBarPIEffect[0] = nullptr;
    mSpeedFireBarPIEffect[1] = nullptr;
    ConfigureBarEmitter();

    mHyperspace = nullptr;
    mWantLevelup = false;
    mFlameSound = nullptr;
    mSliderSetTicks = -1;
    mRestartPrevImage = nullptr;
    mStartDelay = 0;
    mWantHelpDialog = false;
    mIsFacebookGame = gApp->mFacebookWidget->mLoggedIn;
    mCursorSelectPos.mX = -1;
    mCursorSelectPos.mY = -1;
    mUReplayVersion = 0;
}

Board::~Board()
{
    RemoveAllWidgets(true, false);

    if (mPostGameWidget != nullptr)
    {
        if (mPostGameWidget->mParent != nullptr)
            mPostGameWidget->mParent->RemoveWidget(mPostGameWidget);
        gApp->SafeDeleteWidget(mPostGameWidget);
        mPostGameWidget = nullptr;
    }

    if (mPreFXManager != nullptr)
    {
        if (mPreFXManager->mParent != nullptr)
            mPreFXManager->mParent->RemoveWidget(mPreFXManager);
        gApp->SafeDeleteWidget(mPreFXManager);
        mPreFXManager = nullptr;
    }

    // The app owns these three backgrounds, so don't delete them here
    if (mBackground != gApp->mBlitzBackground &&
        mBackground != gApp->mBlitzBackgroundLo &&
        mBackground != gApp->mBlitzBackgroundReplay &&
        mBackground != nullptr)
    {
        if (mBackground->mParent != nullptr)
            mBackground->mParent->RemoveWidget(mBackground);
        gApp->SafeDeleteWidget(mBackground);
        mBackground = nullptr;
    }

    if (mHyperspace != nullptr)
    {
        if (mHyperspace->mParent != nullptr)
            mHyperspace->mParent->RemoveWidget(mHyperspace);
        gApp->SafeDeleteWidget(mHyperspace);
        mHyperspace = nullptr;
    }

    if (mRewindSound != nullptr)
    {
        mRewindSound->Release();
        mRewindSound = nullptr;
    }

    delete mSpeedBonusImage;
    delete mSpeedFireImage;
    delete mSpeedFirePIEffect;
    delete mSpeedFireBarPIEffect[0];
    delete mSpeedFireBarPIEffect[1];

    if (mFlameSound != nullptr)
        mFlameSound->Release();
}

bool Board::LoadGame()
{
    // TODO: Implement
    return false;
}

void Board::ConfigureBarEmitter()
{
    // TODO: Implement
}

void Board::Init()
{
    // TODO: Implement
}

bool Board::WantsHideOnPause()
{
    return false;
}

void Board::NewGame()
{
    SetupBackground(false);
    if (!LoadGame())
    {
        NewCombo();
        FillInBlanks(false);
    }
}

void Board::NewCombo()
{
    // TODO: Implement
}

void Board::SetupBackground(bool loadNext)
{
    // TODO: Implement
}

int Board::GetTicksLeft()
{
    // TODO: Implement
    return 0;
}

void Board::FillInBlanks(bool allowCascades)
{
    // TODO: Implement
}
