#include "Board.h"

#include "Bej3App.h"
#include "CrystalBall.h"
#include "Debug.h"
#include "Effects.h"
#include "FacebookWidget.h"
#include "GraphicsRecorder.h"
#include "HelpDialog.h"
#include "Hyperspace.h"
#include "LightningZap.h"
#include "MainMenu.h"
#include "Piece.h"
#include "PIEffect.h"
#include "Points.h"
#include "PostGameWidget.h"
#include "Profile.h"
#include "RenderEffect.h"
#include "Resources.h"
#include "Slider.h"
#include "SoundInstance.h"
#include "SoundManager.h"
#include "Utils.h"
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

bool Board::IsPieceSwapping(Piece* piece, bool includeIgnored, bool onlyCheckForwardSwaps)
{
    // TODO: Implement
    return false;
}

int Board::NumPiecesWithFlag(int theFlag)
{
    int aCount = 0;

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && aPiece->IsFlagSet(theFlag))
                aCount++;
        }
    }

    return aCount;
}

bool Board::FindMove(int *theCoords, int theMoveNum, bool horz, bool vert, bool reverse, Piece *theIncludePiece)
{
    int aSwapArray[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

    int aStartRow = reverse ? 7 : 0;
    int anEndRow = reverse ? -1 : 8;
    int aRowStep = reverse ? -1 : 1;
    int aMoveNum = 0;

    for (int aRow = aStartRow; aRow != anEndRow; aRow += aRowStep)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr ||
                aPiece->IsShrinking() ||
                IsPieceSwapping(aPiece, false, true) ||
                !aPiece->mCanMatch ||
                aPiece->mExplodeDelay != 0 ||
                aPiece->mDestPct.GetOutVal() != 0.0 ||
                aPiece->IsFlagSet(Piece::PIECEFLAG_DOOM) ||
                aPiece->IsFlagSet(Piece::PIECEFLAG_MYSTERY))
                continue;

            for (int i = 0; i < 4; i++)
            {
                int aSwapCol = aCol + aSwapArray[i][0];
                int aSwapRow = aRow + aSwapArray[i][1];
                if (aSwapCol < 0 || aSwapCol >= 8 || aSwapRow < 0 || aSwapRow >= 8)
                    continue;

                bool hasIncludePiece = theIncludePiece == nullptr;
                bool isMove = false;

                // A hypercube can swap with any neighbour
                if (aPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE) && mBoard[aSwapRow][aSwapCol] != nullptr)
                {
                    if (theIncludePiece != nullptr && aPiece->mColor == theIncludePiece->mColor)
                        hasIncludePiece = true;
                    isMove = true;
                }

                Piece* aSwapPiece = mBoard[aSwapRow][aSwapCol];
                if (aSwapPiece != nullptr && aSwapPiece->mColor != -1 &&
                    WillPieceBeStill(aSwapPiece))
                {
                    // Swap, look for a line of three through this cell, swap back
                    mBoard[aRow][aCol] = aSwapPiece;
                    mBoard[aSwapRow][aSwapCol] = aPiece;
                    hasIncludePiece |= theIncludePiece == aSwapPiece;

                    int aColor = aSwapPiece->mColor;

                    int aLeftCol = aCol;
                    while (aLeftCol > 0)
                    {
                        Piece* aCheckPiece = mBoard[aRow][aLeftCol - 1];
                        if (aCheckPiece == nullptr || aCheckPiece->mColor != aColor ||
                            !WillPieceBeStill(aCheckPiece))
                            break;
                        hasIncludePiece |= theIncludePiece == aCheckPiece;
                        aLeftCol--;
                    }

                    int aRightCol = aCol;
                    while (aRightCol < 7)
                    {
                        Piece* aCheckPiece = mBoard[aRow][aRightCol + 1];
                        if (aCheckPiece == nullptr || aCheckPiece->mColor != aColor ||
                            !WillPieceBeStill(aCheckPiece))
                            break;
                        hasIncludePiece |= theIncludePiece == aCheckPiece;
                        aRightCol++;
                    }

                    int aTopRow = aRow;
                    while (aTopRow > 0)
                    {
                        Piece* aCheckPiece = mBoard[aTopRow - 1][aCol];
                        if (aCheckPiece == nullptr || aCheckPiece->mColor != aColor ||
                            !WillPieceBeStill(aCheckPiece))
                            break;
                        hasIncludePiece |= theIncludePiece == aCheckPiece;
                        aTopRow--;
                    }

                    int aBottomRow = aRow;
                    while (aBottomRow < 7)
                    {
                        Piece* aCheckPiece = mBoard[aBottomRow + 1][aCol];
                        if (aCheckPiece == nullptr || aCheckPiece->mColor != aColor ||
                            !WillPieceBeStill(aCheckPiece))
                            break;
                        hasIncludePiece |= theIncludePiece == aCheckPiece;
                        aBottomRow++;
                    }

                    mBoard[aRow][aCol] = aPiece;
                    mBoard[aSwapRow][aSwapCol] = aSwapPiece;

                    if (aRightCol - aLeftCol >= 2 || aBottomRow - aTopRow >= 2)
                        isMove = true;
                }

                if (isMove && hasIncludePiece)
                {
                    if (aMoveNum == theMoveNum)
                    {
                        if (theCoords != nullptr)
                        {
                            theCoords[0] = aCol;
                            theCoords[1] = aRow;
                            theCoords[2] = aSwapCol;
                            theCoords[3] = aSwapRow;
                        }
                        return true;
                    }
                    aMoveNum++;
                }
            }
        }
    }

    return false;
}

bool Board::WillPieceBeStill(Piece *thePiece)
{
    // TODO: Implement
    return false;
}

void Board::StartHypercubeEffect(Piece *thePiece)
{
    // TODO: Implement
}

void Board::StartMultiplierGemEffect(Piece *thePiece)
{
    // TODO: Implement
}

void Board::StartLaserGemEffect(Piece *thePiece)
{
    // TODO: Implement
}

void Board::StartBoostGemEffect(Piece *thePiece)
{
    // TODO: Implement
}

bool Board::HasSet(Piece *theCheckPiece)
{
    // TODO: Implement
    return false;
}

void Board::EncodePieceRef(Piece *thePiece)
{
    // TODO: Implement
}

uchar Board::EncodePieceFlags(int thePieceFlags)
{
    // Tests a whole flag word rather than a Piece, so it builds the masks itself
    if ((thePieceFlags & (1 << Piece::PIECEFLAG_LASER)) != 0 )
        return 2;
    if ((thePieceFlags & (1 << Piece::PIECEFLAG_HYPERCUBE)) != 0 )
        return 3;
    if ((thePieceFlags & (1 << Piece::PIECEFLAG_POINT_MULTIPLIER)) != 0 )
        return 4;
    if ((thePieceFlags & (1 << Piece::PIECEFLAG_COIN)) != 0 )
        return 5;
    if ((thePieceFlags & (1 << Piece::PIECEFLAG_DETONATOR)) != 0 )
        return 8;
    if ((thePieceFlags & (1 << Piece::PIECEFLAG_SCRAMBLE)) != 0 )
        return 7;
    return (thePieceFlags & (1 << Piece::PIECEFLAG_MYSTERY)) != 0 ? 6 : 0;
}

Piece *Board::GetSelectedPiece()
{
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && aPiece->mSelected)
                return aPiece;
        }
    }

    return nullptr;
}

bool Board::CanBakeShadow(Piece *thePiece)
{
    return !IsPieceSwapping(thePiece, false, false) &&
           thePiece->mRotPct == 0.0f &&
           !thePiece->IsFlagSet(Piece::PIECEFLAG_FLAME) &&
           !thePiece->IsFlagSet(Piece::PIECEFLAG_LASER) &&
           !thePiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER) &&
           !thePiece->IsButton();
}

void Board::DrawHypercube(Graphics *g, Piece *thePiece)
{
    // TODO: Implement
}

void Board::DrawDoomGem(Graphics *g, Piece *thePiece)
{
    // TODO: Implement
}

void Board::DrawGemEffectsLighting(Graphics *g, Piece *thePiece)
{
    // TODO: Implement
}

void Board::DrawGemLightningLighting(Graphics *g, Piece *thePiece)
{
    // TODO: Implement
}

void Board::DrawGemSun(Graphics *g, Piece *thePiece)
{
    // TODO: Implement
}

bool Board::SaveGame()
{
    // TODO: Implement
    return false;
}

bool Board::SaveGame(Buffer &buffer)
{
    // TODO: Implement
    return false;
}

void Board::DoUpdate()
{
    if (mInUReplay)
    {
        DoUReplayUpdate();
        return;
    }

    mPreFXManager->Update();
    UpdateTooltip();

    // Flame loop sound, whose volume follows the speed bonus
    if (mFlameSound == nullptr)
    {
        mFlameSound = gSexyApp->mSoundManager->GetSoundInstance(SOUND_FLAMELOOP);
        if (mFlameSound != nullptr)
        {
            mFlameSound->SetVolume(0.0);
            mFlameSound->Play(true, false);
        }
    }
    if (mFlameSound != nullptr)
    {
        double aVolume = max(1.0 - (1.0 - mSpeedBonusNum) * 2.5, 0.0);
        mFlameSound->SetVolume(mAlpha.GetOutVal() * aVolume * GetPieceAlpha());
    }

    // Hide the board while paused
    if ((mUserPaused || !gApp->mHasFocus || gApp->GetDialog(DIALOG_OPTIONS) != nullptr || gApp->GetDialog(DIALOG_RESET) != nullptr)
        && WantsHideOnPause() && !mInReplay && mGameOverCount == 0)
    {
        mBoardHidePct = min(mBoardHidePct + 0.035f, 1.0f);
        if (gApp->mDialogList.size() == 0 && mStartDelay == 0)
            mVisPausePct = min(mVisPausePct + 0.035f, 1.0f);

        if (mBoardHidePct >= 0.75f)
            return;
    }
    else if (mScale.GetOutVal() == 1.0)
    {
        mBoardHidePct = max(mBoardHidePct - 0.075f, 0.0f);
        mVisPausePct = max(mVisPausePct - 0.075f, 0.0f);
    }

    if (gApp->GetDialog(DIALOG_HELP) != nullptr)
        return;

    if (mGameOverCount == 0)
        mSlideUIPct.IncInVal();

    if (mStartDelay > 0)
    {
        if (mWantHelpDialog && mStartDelay == 150)
            gApp->AddDialog(new HelpDialog(true));

        if (--mStartDelay == 0)
            DisableUI(false);
        return;
    }

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr)
                aPiece->Update();
        }
    }

    // A dialog is up: only carry on for replays and dialogs 8 and 9
    if (gApp->mDialogMap.size() != 0 && !mInReplay
        && gApp->GetDialog(DIALOG_FACEBOOK_REPLAY) == nullptr && gApp->GetDialog(DIALOG_FACEBOOK_SCORES) == nullptr)
        return;

    if (!IsGameSuspended())
    {
        PIEFFECT_LEVELBAR->Update();
        if (mSpeedBonusNum > 0.0)
            mSpeedFirePIEffect->Update();

        if (!mRewinding)
        {
            for (int i = 0; i < 2; i++)
            {
                if (mSpeedFireBarPIEffect[i] != nullptr)
                {
                    mSpeedFireBarPIEffect[i]->Update();
                    if (!mSpeedFireBarPIEffect[i]->IsActive())
                    {
                        delete mSpeedFireBarPIEffect[i];
                        mSpeedFireBarPIEffect[i] = nullptr;
                    }
                }
            }
        }
    }

    UpdateReplay();
    if (mRewinding)
        return;

    if (mMouseDown)
        MouseDrag(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY);

    // Play back queued moves
    for (int i = 0; i < (int)mQueuedMoveVector.size(); i++)
    {
        QueuedMove* aMove = &mQueuedMoveVector[i];
        if (aMove->mUpdateCnt > mUpdateCnt)
            continue;

        if (aMove->mUpdateCnt == mUpdateCnt)
        {
            Piece* aPiece = GetPieceById(aMove->mSelectedId);
            if (aPiece != nullptr)
                TrySwap(aPiece, aMove->mSwappedRow, aMove->mSwappedCol,
                        aMove->mForceSwap, aMove->mPlayerSwapped);
            else
                mHadReplayError = true;
        }

        int aMinUpdateCnt = mUpdateCnt - 1;
        if (!mMoveDataVector.empty())
            aMinUpdateCnt = mMoveDataVector.front().mUpdateCnt;

        if (aMove->mUpdateCnt < aMinUpdateCnt)
        {
            mQueuedMoveVector.erase(mQueuedMoveVector.begin() + i);
            i--;
        }
    }

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr)
            {
                aPiece->mDestPct.IncInVal();
                aPiece->mAlpha.IncInVal();
                aPiece->mHintAlpha.IncInVal();
                aPiece->mHintArrowPos.IncInVal();
                aPiece->mHintFlashScale.IncInVal();
                aPiece->mHintFlashAlpha.IncInVal();
            }
        }
    }

    if (mCoinCatcherAppearing)
        mCoinCatcherPctPct = min(mCoinCatcherPctPct + 0.028, 4.0);
    else if (!mTimeExpired || mPointMultiplier == 0)
        mCoinCatcherPctPct = max(mCoinCatcherPctPct - 0.028, 0.0);
    mCoinCatcherPct.SetInVal(min(mCoinCatcherPctPct, 1.0));

    if (UpdateBulging())
    {
        for (int aRow = 0; aRow < 8; aRow++)
        {
            for (int aCol = 0; aCol < 8; aCol++)
            {
                Piece* aPiece = mBoard[aRow][aCol];
                if (aPiece != nullptr)
                {
                    aPiece->mSelectorAlpha.IncInVal();
                    if (aPiece->mRotPct != 0.0f || aPiece->mSelected)
                    {
                        aPiece->mRotPct += 0.02f;
                        if (aPiece->mRotPct >= 1.0f)
                            aPiece->mRotPct = 0.0f;
                    }
                }
            }
        }
        return;
    }

    UpdatePoints();
    Widget::Update();
    UpdateGame();

    if (mInReplay)
    {
        // Check that the replay is still in sync
        if (!mStateInfoVector.empty() && mStateInfoVector.front().mUpdateCnt == mUpdateCnt)
        {
            StateInfo& aStateInfo = mStateInfoVector.front();
            if (aStateInfo.mPoints != mPoints
                || aStateInfo.mMoneyDisp != gApp->GetCoinCount()
                || aStateInfo.mNextPieceId != mNextPieceId
                || aStateInfo.mIdleTicks != mIdleTicks)
                mHadReplayError = true;

            mStateInfoVector.erase(mStateInfoVector.begin());
        }
    }
    else if (mUpdateCnt % 100 == 0 && WantsWholeGameReplay())
    {
        StateInfo aStateInfo;
        aStateInfo.mUpdateCnt = mUpdateCnt;
        aStateInfo.mPoints = mPoints;
        aStateInfo.mMoneyDisp = gApp->GetCoinCount();
        aStateInfo.mNextPieceId = mNextPieceId;
        aStateInfo.mIdleTicks = mIdleTicks;
        mWholeGameReplay.mStateInfoVector.push_back(aStateInfo);
    }

    if (mIsWholeGameReplay && gApp->GetDialog(DIALOG_TUTORIAL) != nullptr)
    {
        gApp->KillDialog(19);
        mDeferredTutorialVector.erase(mDeferredTutorialVector.begin());
        mTutorialPieceIrisPct.SetConstant(0.0);
    }
}

bool Board::UpdateBulging()
{
    // TODO: Implement
    return false;
}

void Board::DoUReplayUpdate()
{
    // TODO: Implement
}

void Board::UpdateReplay()
{
    // TODO: Implement
}

Piece *Board::GetPieceById(int theId)
{
    // TODO: Implement
    return nullptr;
}

void Board::UpdatePoints()
{
    // TODO: Implement
}

void Board::SmallExplodeAt(Piece *thePiece, float theCenterX, float theCenterY, bool process, bool fromFlame)
{
    // TODO: Implement
}

int Board::GetColX(int theCol)
{
    return theCol * 128 + 524;
}

int Board::GetRowY(int theRow)
{
    return theRow * 128 + 75;
}

int Board::GetBoardCenterX()
{
    // TODO: Inferred, may be incorrect
    return 524 + 4 * 128; // 1036
}

int Board::GetBoardCenterY()
{
    // TODO: Inferred, may be incorrect
    return 75 + 4 * 128; // 587
}

void Board::ResolveMysteryGem()
{
    // TODO: Implement
}

void Board::FlipHeldSwaps()
{
    // TODO: Implement
}

int Board::FindSets(bool fromUpdateSwapping, Piece *thePiece1, Piece *thePiece2)
{
    // TODO: Implement
    return 0;
}

void Board::UpdateMoveData()
{
    // TODO: Implement
}

void Board::UpdateSwapping()
{
    // TODO: Implement
}

bool Board::IsBoardStill()
{
    // TODO: Implement
    return false;
}

void Board::ExplodeAt(int theX, int theY)
{
    // TODO: Implement
}

void Board::EncodeLightningStorm(LightningStorm *theLightningStorm)
{
    // TODO: Implement
}

void Board::AddToStat(int theStatNum, int theNumber, int theMoveCreditId, bool addToProfile)
{
    // TODO: Implement
}

bool Board::TriggerSpecial(Piece *theSrc, Piece *thePiece)
{
    // TODO: Implement
    return false;
}

void Board::CheckForTutorialDialogs()
{
    // TODO: Implement
}

void Board::UpdateLightning()
{
    // TODO: Implement
}

void Board::UpdateSpeedBonus()
{
    // TODO: Implement
}

void Board::UpdateCountPopups()
{
    // TODO: Implement
}

void Board::UpdateComplements()
{
    // TODO: Implement
}

void Board::UpdateBar()
{
    // TODO: Implement
}

void Board::EncodeSpeedBonus()
{
    // TODO: Implement
}

void Board::RemoveFromPieceMap(int theId)
{
    // TODO: Implement
}

bool Board::WriteUReplayCmd(int theCmd)
{
    // TODO: Implement
    return false;
}

void Board::Init()
{
    mSpeedNeedle = 50.0f;
    mSpeedBonusAlpha = 0.0f;
    mGameTicks = 0;
    mIdleTicks = 0;
    mSettlingDelay = 0;
    mLastMatchTick = -1000;
    mLastMatchTime = 1000;
    mMatchTallyCount = 0;
    mLastMatchTally = 0;
    mSpeedBonusPoints = 0;
    mSpeedModeFactor.SetConstant(1.0);
    mSpeedBonusNum = 0.0;
    mSpeedBonusCount = 0;
    mSpeedBonusCountHighest = 0;
    mSpeedBonusFlameModePct = 0.0f;
    mSpeedBonusLastCount = 0;
    mSpeedMedCount = 0;
    mSpeedHighCount = 0;
    mSpeedBonusPointsScale.SetConstant(1.0);
    mLevelBarPct = 0.0f;
    mCurMoveCreditId = 0;
    mComboCountDisp = 0.0f;
    mCurMatchId = 0;
    mGemFallDelay = 0;
    mPointMultiplier = 1;
    mPoints = 0;
    mDispPoints = 0;
    mLevelPointsTotal = 0;
    mLevel = 0;
    mScrambleUsesLeft = 2;
    mComboCount = 0;
    mLastComboCount = 0;
    mComboLen = 3;

    for (int i = 0; i < mComboLen; i++)
        mComboColors[i] = 0;

    mComboSelectorAngle = 22.0f;
    mLastPlayerSwapColor = -1;
    mMoneyDisp = gApp->GetCoinCount();
    mMoneyDispGoal = 0;
    mComboBonusSlowdownPct = 0.0f;
    mBoardDarken = 0.0f;
    mGemCountValueDisp = 0;
    mCascadeCountValueDisp = 0;
    mGemCountValueCheck = 0;
    mCascadeCountValueCheck = 0;
    mHintCooldownTicks = 0;
    mWantHintTicks = 0;
    mPointMultPosPct.SetConstant(1.0);

    for (int i = 0; i < 8; i++)
    {
        mBumpVelocities[i] = 0.0f;
        mNextColumnCredit[i] = -1;
    }
}

std::string Board::GetSavedGameName()
{
    return "";
}

bool Board::AllowNoMoreMoves()
{
    return mLevel != 0;
}

bool Board::AllowSpeedBonus()
{
    return true;
}

bool Board::ForceSwaps()
{
    return false;
}

bool Board::CanPlay()
{
    // TODO: Implement
    return false;
}

bool Board::IsGameSuspended()
{
    // TODO: Implement
    return false;
}

bool Board::CanPiecesFall()
{
    if (mInUReplay)
        return (mUReplayGameFlags & 1) != 0;

    if (!IsGameSuspended())
        return true;

    // Pieces can still fall while a tutorial is waiting to be shown
    return !mDeferredTutorialVector.empty() && mGemFallDelay == 0;
}

int Board::GetTimeLimit()
{
    return 0;
}

int Board::GetHintTime()
{
    return 15;
}

bool Board::WantsHideOnPause()
{
    return false;
}

bool Board::WantsWholeGameReplay()
{
    return true;
}

float Board::GetGravityFactor()
{
    return (float)((mSpeedModeFactor.GetOutVal() - 1.0) * 0.65 + 1.0);
}

float Board::GetGameSpeed()
{
    return 1.0f;
}

float Board::GetModePointMultiplier()
{
    return 1.0f;
}

SexyString Board::GetTopWidgetButtonText()
{
    return _S("");
}

bool Board::WantColorCombos()
{
    return false;
}

int Board::WantExpandedTopWidget()
{
    return 0;
}

bool Board::WantHyperMixers()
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

void Board::TallyPiece(Piece *thePiece)
{
    // TODO: Implement
}

void Board::NewCombo()
{
    if (!WantColorCombos())
        return;

    mComboCountDisp = 0.0f;
    mComboCount = 0;
    mLastComboCount = 0;

    bool isValid;
    do
    {
        isValid = true;
        int aColorCount[7] = { 0 };

        for (int i = 0; i < mComboLen; i++)
        {
            int aColor = mRand.Next() % 7;
            mComboColors[i] = aColor;

            if (++aColorCount[aColor] >= 3)
                isValid = false;
        }
    } while (!isValid);
}

Points *Board::AddPoints(int theX, int theY, int thePoints, Color theColor, uint theId, bool addtotube, bool usePointMultiplier, int theMoveCreditId)
{
    // TODO: Implement
    return nullptr;
}

int Board::GetLevelPoints()
{
    return 750 * mLevel + 2500;
}

void Board::GameOver(bool visible)
{
    // TODO: Implement
}

void Board::SetupBackground(bool loadNext)
{
    const char* gBackgroundNames[16] =
    {
        "blimp_cloud_city",
        "crystal_mountain_peak.pam",
        "desert_pyramids_sunset.pam",
        "dragons.pam",
        "fairy_cave_village",
        "green_forest",
        "horse_forest_tree.pam",
        "jungle_ruins_path.pam",
        "lake_castle_sunset",
        "lion_tower_cascade.pam",
        "misty_mountain_ruins",
        "misty_valley_night",
        "pointy_ice_path.pam",
        "shroom_castle_bridge.pam",
        "snowy_cliffs_castle.pam",
        "water6.pam"
    };

    if (mBackground != nullptr)
    {
        if (mBackground->mParent != nullptr)
            mBackground->mParent->RemoveWidget(mBackground);
        gApp->SafeDeleteWidget(mBackground);
        mBackground = nullptr;
    }

    SexyString aPath;

    if (loadNext)
        mBackgroundIdx = (mBackgroundIdx + 1) % 16;
    else
        mBackgroundIdx = mRand.Next() % 16;

    aPath = ToSexyString(gBackgroundNames[mBackgroundIdx]);

    if (aPath.find(_S(".pam")) != SexyString::npos)
        aPath = _S("images\\1200\\backgrounds\\") + GetFileName(aPath, true) + _S("\\") + aPath;
    else
        aPath = StrFormat(_S("images\\%d\\backgrounds\\"), gApp->mArtRes) + aPath;

    // Overrides replace the whole path; mTestBkg wins if both are set
    if (!gApp->mForceBkg.empty())
        aPath = StringToSexyString(gApp->mForceBkg);

    if (!gApp->mTestBkg.empty())
        aPath = StringToSexyString(gApp->mTestBkg);

    if (mWidgetManager == nullptr)
        return;

    mBackground = new Background(aPath, false, true);
    mBackground->mZOrder = -1;
    mBackground->Resize(S(-160), 0, S(1920), S(1200));
    gApp->mWidgetManager->AddWidget(mBackground);
}

float Board::GetAlpha()
{
    return mAlpha.GetOutVal();
}

float Board::GetPieceAlpha()
{
    return (float)(GetAlpha() * (1.0 - mBoardHidePct));
}

void Board::DeletePiece(Piece *thePiece)
{
    // TODO: Implement
}

bool Board::IsGameIdle()
{
    // TODO: Implement
    return false;
}

void Board::ExamineBoard() {}

bool Board::WantSpecialPiece(std::vector<Piece *> &thePieceVector)
{
    return false;
}

void Board::DropSpecialPiece(std::vector<Piece *> &thePieceVector) {}

bool Board::PiecesDropped(std::vector<Piece *> &thePieceVector)
{
    return true;
}

int Board::GetTicksLeft()
{
    if (mInUReplay)
        return mUReplayTicksLeft;

    int timeLimit = GetTimeLimit();
    if (timeLimit == 0)
        return -1;

    int ticks = mGameTicks - 250;
    int num = 100 * timeLimit;
    if (num - (ticks < 0 ? 0 : ticks) >= 0)
        return num - (ticks < 0 ? 0 : ticks);
    else
        return 0;
}

bool Board::TrySwap(Piece *theSelected, int theSwappedRow, int theSwappedCol, bool forceSwap, bool playerSwapped)
{
    // TODO: Implement
    return false;
}

bool Board::HasIllegalSet()
{
    // TODO: Implement
    return false;
}

void Board::ShowHint(bool fromButton)
{
    // TODO: Implement
}

void Board::FillInBlanks(bool allowCascades)
{
    // Wait until nothing is about to explode
    for (int aRow = 7; aRow >= 0; aRow--)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && aPiece->mExplodeDelay > 0)
                return;
        }
    }

    std::vector<Piece*> aNewPieceVector;
    bool aDidMove;

    do
    {
        aDidMove = false;

        for (int aCol = 0; aCol < 8; aCol++)
        {
            int aX = 524 + aCol * 128;
            double aFallVelocity = mBumpVelocities[aCol];
            int aMoveCreditId = mNextColumnCredit[aCol];
            int aMinY = 0;
            int aFallStart = 0;
            int aNumFalling = 0;
            bool hasHole = false;

            for (int aRow = 7; aRow >= 0; aRow--)
            {
                Piece* aPiece = mBoard[aRow][aCol];
                if (aPiece == nullptr)
                {
                    if (hasHole)
                    {
                        mBoard[aRow + 1][aCol] = nullptr;
                        aNumFalling++;
                    }
                    else
                    {
                        aFallStart = aRow;
                        hasHole = true;
                        aNumFalling = 0;
                    }
                    continue;
                }

                if (!aPiece->IsFlagSet(Piece::PIECEFLAG_DRAGONSTONE))
                    aPiece->mCanMatch = true;

                if (aPiece->mY < aMinY)
                    aMinY = (int)aPiece->mY;

                if (!hasHole)
                    continue;

                if (IsPieceSwapping(aPiece, false, false) ||
                    aPiece->mDestPct.IsDoingCurve() ||
                    aPiece->IsShrinking())
                {
                    // This piece can't fall, so the falling run ends here
                    if (aNumFalling > 0 && WriteUReplayCmd(5))
                    {
                        mUReplayBuffer.WriteByte(aCol);
                        mUReplayBuffer.WriteByte(aFallStart);
                        mUReplayBuffer.WriteByte(aNumFalling);
                    }
                    mBoard[aRow + 1][aCol] = nullptr;
                    hasHole = false;
                    aNumFalling = 0;
                }
                else
                {
                    aDidMove = true;
                    if (aPiece->mFallVelocity == 0.0f)
                    {
                        aPiece->mFallVelocity = mBumpVelocities[aCol] + 1.0 + aPiece->mFallVelocity;
                        aPiece->mLastActiveTick = mUpdateCnt;
                    }
                    aNumFalling++;
                    aFallVelocity = aPiece->mFallVelocity;
                    aPiece->mRow++;
                    mBoard[aRow][aCol] = nullptr;
                    mBoard[aRow + 1][aCol] = aPiece;
                    aMoveCreditId = aPiece->mMoveCreditId;
                }
            }

            if (aNumFalling > 0 && WriteUReplayCmd(5))
            {
                mUReplayBuffer.WriteByte(aCol);
                mUReplayBuffer.WriteByte(aFallStart);
                mUReplayBuffer.WriteByte(aNumFalling);
            }

            if (hasHole)
            {
                aDidMove = true;

                Piece* aPiece = new Piece(this);
                aPiece->mFallVelocity = aFallVelocity - 0.55f;
                aPiece->mCreatedTick = mUpdateCnt;
                aPiece->mLastActiveTick = mUpdateCnt;
                aPiece->mMoveCreditId = aMoveCreditId;
                aPiece->mCol = aCol;
                aPiece->mRow = 0;
                aPiece->mX = aX;
                aPiece->mY = (float)(aMinY - 128) - (float)(mRand.Next() % 15) - 10.0f;
                aPiece->mY = min(aPiece->mY, -128.0f);

                aNewPieceVector.push_back(aPiece);
                mBoard[0][aCol] = aPiece;

                int aStackY = 0;
                for (int aRow = 7; aRow >= 0; aRow--)
                {
                    Piece* aCheckPiece = mBoard[aRow][aCol];
                    if (aCheckPiece != nullptr)
                    {
                        float aY = aCheckPiece->mY;
                        if (aCheckPiece->mY < 0.0f)
                        {
                            aStackY -= 256;
                            aY = aStackY;
                        }

                        int aTargetY = aCheckPiece->mRow * 128 + 75;
                        double aDist = (aTargetY - aY) * 2.0;
                        int aDelay = (int)sqrt(aDist / (GetGravityFactor() * 0.265));
                        mSettlingDelay = max(mSettlingDelay, aDelay);
                    }
                }
            }

            mNextColumnCredit[aCol] = -1;
        }
    } while (aDidMove);

    if (aNewPieceVector.empty())
        return;

    bool hasMove = AllowNoMoreMoves();
    bool wantSpecial = WantSpecialPiece(aNewPieceVector);

    // Every colour twice, then extra weight for favoured colours
    std::vector<int> aGemList;
    for (int i = 0; i < 7; i++)
    {
        aGemList.push_back(i);
        aGemList.push_back(i);
    }
    if (mFavorComboGems)
    {
        for (int i = 0; i < mComboLen; i++)
            aGemList.push_back(mComboColors[i]);
    }
    for (int i = 0; i < (int)mFavorGemColors.size(); i++)
        aGemList.push_back(mFavorGemColors[i]);

    // Reroll the new pieces until the resulting board is acceptable
    for (int aTryCount = 0; ; aTryCount++)
    {
        for (int i = 0; i < (int)aNewPieceVector.size(); i++)
        {
            aNewPieceVector[i]->ClearFlags();
            aNewPieceVector[i]->mColor = -1;
            aNewPieceVector[i]->mCanDestroy = true;
            aNewPieceVector[i]->mCanMatch = true;
            aNewPieceVector[i]->mCounter = 0;
        }

        if (wantSpecial)
            DropSpecialPiece(aNewPieceVector);

        int aCoords[4];
        if (WantHyperMixers() &&
            NumPiecesWithFlag(Piece::PIECEFLAG_HYPERCUBE) == 0 &&
            FindMove(aCoords, 0, true, true, true) &&
            aCoords[1] < 3 && aCoords[3] < 3)
        {
            Piece* aPiece;
            do
            {
                aPiece = aNewPieceVector[Rand((int)aNewPieceVector.size())];
            } while (aPiece->mFlags != 0);

            aPiece->SetFlag(Piece::PIECEFLAG_HYPERCUBE, true);
            aPiece->mColor = -1;
            StartHypercubeEffect(aPiece);
        }

        for (int i = 0; i < (int)aNewPieceVector.size(); i++)
        {
            Piece* aPiece = aNewPieceVector[i];
            if (aPiece->mFlags == 0)
                aPiece->mColor = aGemList[mRand.Next((ulong)aGemList.size())];

            if (aTryCount >= 150 && i == 0)
                hasMove = true;
        }

        hasMove |= FindMove(nullptr, 0);
        if (!allowCascades)
            hasMove &= !HasSet(nullptr);
        hasMove &= !HasIllegalSet();
        if (hasMove)
            hasMove &= PiecesDropped(aNewPieceVector);

        if (hasMove)
            break;
    }

    if (wantSpecial)
        gApp->PlaySample(SOUND_MULTIPLIER_APPEARS, 0, 1.0, 0.0);

    BlanksFilled();

    for (int i = 0; i < (int)aNewPieceVector.size(); i++)
    {
        Piece* aPiece = aNewPieceVector[i];

        if (WriteUReplayCmd(0))
        {
            EncodePieceRef(aPiece);
            mUReplayBuffer.WriteByte(EncodePieceFlags(aPiece->mFlags));
            mUReplayBuffer.WriteByte(aPiece->mColor);
            mUReplayBuffer.WriteShort((aPiece->mY - 75.0) / 128.0 * 256.0);

            if (aPiece->mFallVelocity < 0.0f && WriteUReplayCmd(12))
            {
                EncodePieceRef(aPiece);
                mUReplayBuffer.WriteShort(aPiece->mFallVelocity / 128.0 * 256.0 * 100.0);
            }
        }

        if (aPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
            StartMultiplierGemEffect(aPiece);
        else if (aPiece->IsFlagSet(Piece::PIECEFLAG_LASER))
            StartLaserGemEffect(aPiece);
        else if (!aPiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
        {
            if (aPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE))
                StartHypercubeEffect(aPiece);
            else if (aPiece->IsButton())
                StartBoostGemEffect(aPiece);
        }
    }
}

void Board::BlanksFilled() {}

void Board::UpdateFalling()
{
    // TODO: Implement
}

void Board::UpdateTooltip()
{
    // TODO: Implement
}

void Board::UpdateGame()
{
    mGameOverAlpha.IncInVal();
    mGameOverScale.IncInVal();
    mSunPosition.IncInVal();
    mAlpha.IncInVal();
    mScale.IncInVal();
    mPrevPointMultAlpha.IncInVal();
    mPointMultPosPct.IncInVal();
    mPointMultTextMorph.IncInVal();
    mSpeedBonusDisp.IncInVal();
    mSpeedBonusPointsGlow.IncInVal();
    mSpeedBonusPointsScale.IncInVal();
    mTutorialPieceIrisPct.IncInVal();
    mGemCountCurve.IncInVal();
    mGemCountAlpha.IncInVal();
    mGemScalarAlpha.IncInVal();
    mCascadeCountCurve.IncInVal();
    mCascadeCountAlpha.IncInVal();
    mGemScalarAlpha.IncInVal();     // Twice in the binary
    mBoostShowPct.IncInVal();
    mTimerInflate.IncInVal();

    if (mKilling)
        return;

    if (mPointMultPosPct.CheckUpdatesFromEndThreshold(1))
        mPointMultTextMorph.SetCurve("b+0,1,0.02,1,####         ~~###");

    if (mBoostShowPct.CheckInThreshold(0.5))
        ResolveMysteryGem();

    if (mGameTicks == 150)
    {
        for (int aRow = 0; aRow < 8; aRow++)
        {
            for (int aCol = 0; aCol < 8; aCol++)
            {
                Piece* aPiece = mBoard[aRow][aCol];
                if (aPiece != nullptr && aPiece->IsButton())  // Boost buttons
                {
                    ParticleEffect* anEffect = new ParticleEffect(PIEFFECT_BOOST_GEM_APPEAR);
                    anEffect->mDoDrawTransform = true;
                    anEffect->mPieceIdRel = aPiece->mId;
                    mPostFXManager->AddEffect(anEffect);
                }
            }
        }
    }

    if (!IsGameSuspended())
    {
        mGameTicks++;
        if (mGameTicks % 100 == 0)
        {
            mGameStats[0]++;
            if (!mIsWholeGameReplay && !mInReplay)
                gApp->mProfile->mStats[Profile::STAT_SECONDS_PLAYED]++;
        }
    }

    FlipHeldSwaps();
    FindSets(false, nullptr, nullptr);
    FlipHeldSwaps();

    if (mLightningStorms.empty())
        FillInBlanks(true);

    UpdateMoveData();
    UpdateSwapping();
    UpdateFalling();

    // Play queued point multiplier sounds, 40 updates apart
    mPointMultSoundDelay = max(mPointMultSoundDelay - 1, 0);
    if (mPointMultSoundDelay == 0 && !mPointMultSoundQueue.empty())
    {
        gApp->PlaySample(mPointMultSoundQueue.front(), 0, 1.0, 0.0);
        mPointMultSoundQueue.erase(mPointMultSoundQueue.begin());
        mPointMultSoundDelay = 40;
    }

    if (!CanPlay())
    {
        Piece* aPiece = GetSelectedPiece();
        if (aPiece != nullptr)
        {
            aPiece->mSelected = false;
            aPiece->mSelectorAlpha.SetConstant(0.0);
        }
    }

    for (int i = 0; i < 8; i++)
        mBumpVelocities[i] = min(mBumpVelocities[i] + 0.275f, 0.0f);

    // Piece timers
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr)
                continue;

            if (aPiece->mImmunityCount != 0)
                aPiece->mImmunityCount--;

            // A counter gem ran out
            if ((aPiece->IsFlagSet(Piece::PIECEFLAG_BOMB) || aPiece->IsFlagSet(Piece::PIECEFLAG_REALTIME_BOMB) || aPiece->IsFlagSet(Piece::PIECEFLAG_DOOM))
                && aPiece->mCounter == 0)
            {
                if (IsBoardStill())
                    GameOver(true);
            }

            if (aPiece->mSpinSpeed != 0.0f)
            {
                aPiece->mSpinFrame += aPiece->mSpinSpeed;
                if (aPiece->mSpinFrame < 0.0f)
                    aPiece->mSpinFrame += 20.0f;

                if (aPiece->IsFlagSet(Piece::PIECEFLAG_COUNTER))
                {
                    if (aPiece->mSpinFrame >= 20.0f)
                    {
                        aPiece->mSpinFrame = 0.0f;
                        aPiece->mSpinSpeed = 0.0f;
                    }
                    if (aPiece->mSpinSpeed != 0.0f
                        && aPiece->mSpinFrame >= 5.0f && aPiece->mSpinFrame <= 10.0f)
                    {
                        aPiece->mCounter--;
                        aPiece->StampOverlay();
                        aPiece->mSpinFrame = 16.0f;
                    }
                }
            }

            if (aPiece->IsFlagSet(Piece::PIECEFLAG_REALTIME_BOMB) && mGameOverCount == 0 && mLevelCompleteCount == 0)
            {
                aPiece->mTimer = (aPiece->mTimer + 1) % aPiece->mTimerThreshold;
                if (aPiece->mTimer == 0 && aPiece->mCounter > 0)
                {
                    if (aPiece->IsFlagSet(Piece::PIECEFLAG_COUNTER))
                    {
                        aPiece->mSpinFrame = 1.0f;
                        aPiece->mSpinSpeed = 0.33f;
                    }
                    else if (aPiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
                    {
                        aPiece->mCounter--;
                    }
                }
            }
        }
    }

    ExamineBoard();

    // Delayed explosions
    bool doBoom = false;
    bool doElectroBoom = false;
    bool didMultiplierBoom = false;
    int anExplodeCount = 0;
    int anExplodeAccumX = 0;

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr || aPiece->mExplodeDelay <= 0)
                continue;
            if (--aPiece->mExplodeDelay != 0)
                continue;

            if (aPiece->IsFlagSet(Piece::PIECEFLAG_INFERNO_SWAP))
            {
                // Explode around the gem, but keep the gem itself immune
                int anImmunityCount = aPiece->mImmunityCount;
                aPiece->mImmunityCount = 1;
                anExplodeAccumX += aPiece->mX + 64.0f;
                anExplodeCount++;
                ExplodeAt((int)(aPiece->mX + 64.0f), (int)(aPiece->mY + 64.0f));
                aPiece->ClearFlag(Piece::PIECEFLAG_INFERNO_SWAP);
                doBoom = true;
                aPiece->mImmunityCount = anImmunityCount;
            }
            else if (aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME) && aPiece->IsFlagSet(Piece::PIECEFLAG_LASER))
            {
                LightningStorm* aStorm =
                    new LightningStorm(this, aPiece, LightningStorm::STORM_BOTH);
                mLightningStorms.push_back(aStorm);
                EncodeLightningStorm(aStorm);
            }
            else if (aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME)
                     || (aPiece->IsFlagSet(Piece::PIECEFLAG_LASER) && aPiece->mImmunityCount > 0))
            {
                anExplodeCount++;
                anExplodeAccumX += aPiece->mX + 64.0f;
                AddToStat(3, 1, aPiece->mMoveCreditId, true);
                AddPoints((int)(aPiece->mX + 64.0f), (int)(aPiece->mY + 64.0f), 20,
                          Color::White, aPiece->mMatchId, true, true, aPiece->mMoveCreditId);
                ExplodeAt((int)(aPiece->mX + 64.0f), (int)(aPiece->mY + 64.0f));
                doBoom = true;
            }
            else
            {
                if ((aPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE) || aPiece->IsFlagSet(Piece::PIECEFLAG_LASER)
                     || aPiece->IsFlagSet(Piece::PIECEFLAG_COIN) || aPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
                    && TriggerSpecial(aPiece, nullptr))
                {
                    continue;
                }

                if (aPiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
                {
                    TallyPiece(aPiece);
                    DeletePiece(aPiece);
                    continue;
                }

                if (aPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
                {
                    if (!didMultiplierBoom)
                    {
                        gApp->PlaySample(SOUND_MULTIPLIER_HURRAHED, 0, 1.0, 0.0);
                        didMultiplierBoom = true;
                    }
                }
                else
                {
                    doElectroBoom = true;
                }

                if (aPiece->IsButton())
                {
                    AddPoints((int)(aPiece->mX + 64.0f), (int)(aPiece->mY + 64.0f), 300,
                              Color::White, aPiece->mMatchId, true, true, aPiece->mMoveCreditId);
                }

                SmallExplodeAt(aPiece, aPiece->mX + 64.0f, aPiece->mY + 64.0f);
            }
        }
    }

    if (doBoom)
    {
        if (anExplodeCount > 0)
        {
            gApp->PlaySample(SOUND_PREBLAST, 0, 1.0, 0.0);

            // -1.0 to 1.0 from the board centre (x = 1036)
            float aPan = (anExplodeAccumX / anExplodeCount - GetBoardCenterX()) / 1024.0f * 2.0f;
            gApp->PlaySample(SOUND_GEM_SHATTERS, (int)(aPan * 800.0), 1.0, 0.0);
        }
        gApp->PlaySample(SOUND_BOMB_EXPLODE, 0, 1.0, 0.0);
    }
    else if (doElectroBoom)
    {
        gApp->PlaySample(SOUND_SMALL_EXPLODE, 0, 1.0, 0.0);
    }

    // Scale animations, and removal of pieces that have shrunk away
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr || aPiece->mScale.IncInVal())
                continue;

            if (aPiece->mScale.GetOutVal() > 1.0)
                aPiece->mScale.SetCurve("b+0,1.2,0.05,1,~###         ~#Blc");
            else if (aPiece->mScale.GetOutVal() == 1.0)
                aPiece->mScale.SetConstant(1.0);
            else if (aPiece->mScale.GetOutVal() == 0.0 && !aPiece->mDestPct.IsDoingCurve())
                DeletePiece(aPiece);
        }
    }

    // Selection rotation
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr)
                continue;

            aPiece->mSelectorAlpha.IncInVal();
            if (aPiece->mRotPct != 0.0f || aPiece->mSelected)
            {
                aPiece->mRotPct += 0.02f;
                if (aPiece->mRotPct >= 1.0f)
                    aPiece->mRotPct = 0.0f;
            }
        }
    }

    // Piece movement: swaps, or free flight
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr)
                continue;

            if (aPiece->mDestPct.GetOutVal() != 0.0)
            {
                aPiece->mX = GetColX(aPiece->mCol) * (1.0 - aPiece->mDestPct.GetOutVal())
                           + GetColX(aPiece->mDestCol) * aPiece->mDestPct.GetOutVal();
                aPiece->mY = GetRowY(aPiece->mRow) * (1.0 - aPiece->mDestPct.GetOutVal())
                           + GetRowY(aPiece->mDestRow) * aPiece->mDestPct.GetOutVal();
            }
            else
            {
                aPiece->mX += aPiece->mFlyVX;
                aPiece->mY += aPiece->mFlyVY;
            }
        }
    }

    if (mLightningStorms.empty())
        FillInBlanks(true);

    if (IsBoardStill())
    {
        CheckForTutorialDialogs();

        if (mGameOverCount == 0 && !ForceSwaps() && !FindMove())
        {
            GameOver(true);
        }
    }

    UpdateLightning();

    if (IsGameIdle())
        mIdleTicks++;

    // Step the displayed combo count by 0.04 towards its target
    if (mComboFlashPct.IsInitialized() && !mComboFlashPct.HasBeenTriggered())
        mComboCountDisp = min(mComboCountDisp + 0.04f, (float)mComboLen);
    else if ((float)mComboCount > mComboCountDisp)
        mComboCountDisp = min(mComboCountDisp + 0.04f, (float)mComboCount);
    else
        mComboCountDisp = max(mComboCountDisp - 0.04f, (float)mComboCount);

    if (mComboFlashPct.IsInitialized() && !mComboFlashPct.IncInVal())
        NewCombo();

    UpdateSpeedBonus();
    UpdateCountPopups();
    UpdateComplements();
    UpdateBar();

    // Automatic hint
    if (IsBoardStill() && mBoardHidePct == 0.0f)
    {
        if (++mWantHintTicks == 100 * GetHintTime())
            ShowHint(false);
    }

    if (mGameOverCount > 0 && mDeferredTutorialVector.empty())
    {
        if (++mGameOverCount >= 400 && gApp->mDialogList.size() == 0)
            GameOverExit();
    }

    mPostFXManager->mAlpha = GetPieceAlpha();
    mPreFXManager->mAlpha = GetPieceAlpha();

    // Random sun flare
    if (IsBoardStill())
    {
        float aSunRate = max(mGameStats[6] / (mGameTicks / 100.0), 0.1f);
        // Each roll is 0 to 1. Written out: no free function for this is in the symbols
        if (((Rand() % 1000000) / 1000000.0f < 0.01f && mLastSunTick == 0 && mUpdateCnt >= 50)
            || ((Rand() % 1000000) / 1000000.0f < aSunRate * 0.003f && !mSunFired)
            || (Rand() % 1000000) / 1000000.0f < aSunRate * 0.0006f)
        {
            mSunPosition.SetCurve("b+-200,1500,0.006667,1,#0zN         ~~W7v");
            mSunFired = true;
            mLastSunTick = mUpdateCnt;
        }
    }
    else
    {
        mSunFired = false;
    }

    if (mComboFlashPct.GetOutVal() == 0.0)
    {
        int aSpacing = (int)(44.0 - mComboLen * 5.5);
        float aWantAngle = (float)(aSpacing * (mComboLen - 1) / 2 - aSpacing * mComboCount);
        mComboSelectorAngle += (aWantAngle - mComboSelectorAngle) / 20.0;
    }

    // Start the level up transition
    if (mWantLevelup && IsBoardStill())
    {
        if (mHyperspace != nullptr)
        {
            if (mHyperspace->mParent != nullptr)
                mHyperspace->mParent->RemoveWidget(mHyperspace);
            gApp->SafeDeleteWidget(mHyperspace);
            mHyperspace = nullptr;
        }

        mAlpha.SetCurve("b+0,1,0.0025,1,~###f~###  >####   >####   `~Qf9");
        mScale.SetCurve("b+1,3,0.0025,1,#### @####    /PU7*0~###h|igE   8####H#P##");

        gApp->mForceBkg.erase(gApp->mForceBkg.begin(), gApp->mForceBkg.end());

        mHyperspace = new Hyperspace(this);
        mHyperspace->mFromBall->mImage = mBackground->GetBackgroundImage();
        SetupBackground(false);
        mHyperspace->Resize(S(-160), 0, S(1920), S(1200));
        mWidgetManager->AddWidget(mHyperspace);
        mWidgetManager->PutBehind(mHyperspace, this);
        mBackground->mVisible = false;
        mWantLevelup = false;
    }

    // Darken the board while lightning storms are active
    if (mPointMultDarkenPct.GetOutVal() > 0.0 && !mTimeExpired)
    {
        if (!mLightningStorms.empty())
            mBoardDarken = max(mBoardDarken, (float)mPointMultDarkenPct.GetOutVal());
        else
            mBoardDarken = mPointMultDarkenPct.GetOutVal();
    }

    if (mHintCooldownTicks > 0)
    {
        mHintCooldownTicks--;
        mHintButton->mMouseVisible = false;
    }
    else
    {
        mHintButton->mMouseVisible = true;
    }

    // Wind down flame mode
    if (mLightningStorms.empty() && mSpeedBonusFlameModePct > 0.0f)
    {
        mSpeedBonusFlameModePct = max(mSpeedBonusFlameModePct - 0.00125, 0.0);
        if (mSpeedBonusFlameModePct == 0.0f)
        {
            mSpeedBonusNum = 0.0;
            EncodeSpeedBonus();
        }
    }

    if (mPendingCoinAnimations == 0 && mGameOverCount == 0 && !mInReplay)
        mMoneyDispGoal = gApp->GetCoinCount();

    int aGameFlags = 0;
    if (CanPiecesFall())
        aGameFlags = 1;
    if (!IsGameSuspended())
        aGameFlags |= 2;

    if (aGameFlags != mUReplayGameFlags)
    {
        if (WriteUReplayCmd(6))
            mUReplayBuffer.WriteByte(aGameFlags);
        mUReplayGameFlags = aGameFlags;
    }

    if (mSettlingDelay > 0)
        mSettlingDelay--;
}

void Board::GameOverExit()
{
    // TODO: Implement
}

void Board::DrawPieceShadow(Graphics* g, Piece* thePiece)
{
    // TODO: Implement
}

static int gFrameLightCount = 0;

void Board::DrawPiece(Graphics* g, Piece* thePiece, float theScale)
{
    // TODO: Figure out flags enum

    Graphics3D* g3D = g->Get3D();

    float aScale = thePiece->mScale.GetOutVal();
    if (thePiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
        aScale += mBoostShowPct.GetOutVal() * S(0.25f);
    aScale *= theScale;

    int anOfsX = (int)(thePiece->mShakeOfsX + thePiece->mX);
    int anOfsY = (int)(thePiece->mShakeOfsY + thePiece->mY);

    g->PushState();
    if (aScale != 1.0f)
        g->SetScale(aScale, aScale, S(thePiece->mX + 64.0f), S(thePiece->mY + 64.0f));

    if (mShowMoveCredit && thePiece->mMoveCreditId != -1)
    {
        g->SetColor(Color::White);
        g->SetFont(FONT_HUMANST19);
        g->DrawString(StrFormat(_S("%d"), thePiece->mMoveCreditId),
                      (int)(thePiece->mX + S(10)), (int)(thePiece->mY + S(20)));
    }

    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255,
                      (int)(thePiece->mAlpha.GetOutVal() * 255.0 * GetPieceAlpha())));

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE))
    {
        DrawHypercube(g, thePiece);
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_DRAGONSTONE))
    {
        if (CanBakeShadow(thePiece))
            g->DrawImage(IMAGE_DRAGONSTONE_SHADOW, (int)S(thePiece->mX), (int)S(thePiece->mY));
        g->DrawImage(IMAGE_DRAGONSTONE, (int)S(thePiece->mX), (int)S(thePiece->mY));
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_BOMB) || thePiece->IsFlagSet(Piece::PIECEFLAG_REALTIME_BOMB))
    {
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_DOOM))
    {
        DrawDoomGem(g, thePiece);
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_SCROLL))
    {
        g->DrawImage(IMAGE_SCROLL, (int)S(thePiece->mX), (int)S(thePiece->mY));
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_FRAGMENT))
    {
        g->DrawImage(IMAGE_SCROLL_FRAGMENT, (int)S(thePiece->mX), (int)S(thePiece->mY));
    }
    else if (thePiece->IsButton())
    {
        // Boost button gems
        int aX = (int)(S(thePiece->mX + 64.0f) - IMAGE_BOOST_BUTTON_FACE->GetCelWidth() / 2);
        int aY = (int)(S(thePiece->mY + 64.0f) - IMAGE_BOOST_BUTTON_FACE->GetCelHeight() / 2);
        g->DrawImage(IMAGE_BOOST_BUTTON_FACE, aX, aY);

        if (!mTimeExpired && !mInReplay)
        {
            TRect<int> aRect((int)thePiece->mX, (int)thePiece->mY, 128, 128);
            float aMouseScale = S(1.0f);
            if (aRect.Contains((int)(mWidgetManager->mLastMouseX / aMouseScale),
                               (int)(mWidgetManager->mLastMouseY / aMouseScale)))
                g->DrawImage(IMAGE_BOOST_BUTTON_GLOW, aX, aY);
        }

        if (thePiece->IsFlagSet(Piece::PIECEFLAG_SCRAMBLE))
        {
            g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
            int anArrowX = (int)(S(thePiece->mX + 64.0f) - IMAGE_SCRAMBLE_ARROWS->GetCelWidth() / 2);
            int anArrowY = (int)(S(thePiece->mY + 64.0f) - IMAGE_SCRAMBLE_ARROWS->GetCelHeight() / 2);
            g->DrawImageCel(IMAGE_SCRAMBLE_ARROWS, anArrowX, anArrowY, (mUpdateCnt / 4) % 40);
            g->SetDrawMode(Graphics::DRAWMODE_NORMAL);

            if (mScrambleUsesLeft > 1)
            {
                g->SetFont(FONT_SCORE);
                g->SetColor(Color::White);
                g->mColor.mAlpha = (int)(GetPieceAlpha() * 255.0);

                SexyString aString = StrFormat(_S("x%i"), mScrambleUsesLeft);
                float anOfs = S(32);
                g->WriteString(aString,
                               (int)(S(thePiece->mX + 64.0f) + anOfs),
                               (int)(S(thePiece->mY + 64.0f) + anOfs));
            }
        }
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
    {
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_CAT))
    {
        g->DrawImage(IMAGE_SNACKERS, (int)S(thePiece->mX), (int)S(thePiece->mY));
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_MOUSE))
    {
        g->DrawImage(IMAGE_MOUSE, (int)S(thePiece->mX), (int)S(thePiece->mY));
    }
    else
    {
        // Ordinary gem
        if (CanBakeShadow(thePiece))
        {
            if (g3D == nullptr)
            {
                // No 3D: use a pre-scaled gem
                float aShrunkScale = aScale;
                if (aScale > 1.0f)
                    aShrunkScale = (aScale - 1.0) * 2.0 + 1.0;

                int aFrame = (int)((2.0 - aShrunkScale) * 16.0 * 0.5 - 1.0);
                aFrame = min(max(aFrame, 0), 14);
                Image* aGemImage = gApp->mShrunkenGems[thePiece->mColor][aFrame];

                g->PushState();
                g->SetScale(1.0f, 1.0f, 0.0f, 0.0f);
                int aSize = S(128);
                gGR->DrawImage(g, aGemImage,
                               S(anOfsX) - (aGemImage->mWidth - aSize) / 2,
                               S(anOfsY) - (aGemImage->mHeight - aSize) / 2);
                g->PopState();
            }
            else
            {
                gGR->DrawImage(g, gApp->mShrunkenGems[thePiece->mColor][7],
                               S(anOfsX), S(anOfsY));
            }
        }
        else
        {
            static Color aLaserColors[7] =
            {
                Color(255, 255, 255), Color(192, 192, 192), Color(32, 192, 32),
                Color(224, 192, 32),  Color(255, 255, 255), Color(255, 160, 32),
                Color(255, 255, 255)
            };

            if (thePiece->IsFlagSet(Piece::PIECEFLAG_LASER))
            {
                g->SetColor(aLaserColors[thePiece->mColor]);
                g->mColor.mAlpha = (int)(thePiece->mAlpha.GetOutVal() * 255.0 * GetPieceAlpha());
            }

            // Direct resource table lookup (IMAGE_GEMS_RED_ID is the red gem's slot)
            Image* anImage = *(Image**)gResources[IMAGE_GEMS_RED_ID + thePiece->mColor];

            float aFramePos = anImage->GetCelCount() * thePiece->mRotPct;
            int aFrame = (int)aFramePos;
            TRect<int> aRect1 = anImage->GetCelRect(aFrame);
            TRect<int> aRect2 = anImage->GetCelRect((aFrame + 1) % anImage->GetCelCount());

            float aParams[4];
            aParams[0] = (aRect2.mX - aRect1.mX) / (float)anImage->mWidth;
            aParams[1] = (aRect2.mY - aRect1.mY) / (float)anImage->mHeight;
            aParams[2] = aFramePos - aFrame;
            aParams[3] = 0.0f;

            if (g3D != nullptr && aParams[2] != 0.0f && GetPieceAlpha() == 1.0f)
            {
                // Blend between two frames with a shader
                RenderEffect* anEffect = g3D->GetEffect(EFFECT_FRAME_INTERP);
                anEffect->SetParameter("Params", aParams, 4);

                for (RenderEffectAutoState aState(g, anEffect, 1); !aState.IsDone(); ++aState)
                    gGR->DrawImageCel(g, anImage, S(anOfsX), S(anOfsY), aFrame);
            }
            else
            {
                gGR->DrawImageCel(g, anImage, S(anOfsX), S(anOfsY), aFrame);
            }
        }

        // Multiplier gem overlay
        if ((thePiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER)) && !thePiece->IsShrinking())
        {
            // Images OLD_2 to OLD_9
            Image* aMultImage = *(Image**)gResources[IMAGE_MULTIPLIER_OLD_2_ID + min(mPointMultiplier - 1, 7)];

            int aYOfs = 0;
            if (thePiece->mColor == 6)
                aYOfs = -10;
            else if (thePiece->mColor == 4)
                aYOfs = 12;

            Color oColors[7] =
            {
                Color(128, 0, 0),  Color(96, 96, 96), Color(0, 128, 0), Color(128, 80, 0),
                Color(128, 0, 96), Color(160, 64, 0), Color(0, 64, 160)
            };

            g->PushState();
            g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
            int aGlow = (int)(GetPieceAlpha() * 160.0);
            g->SetColor(Color(aGlow, aGlow, aGlow));
            int aY = anOfsY + aYOfs;
            g->DrawImageCel(aMultImage, S(anOfsX), S(aY), 0);

            g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
            g->SetColor(oColors[thePiece->mColor]);
            g->mColor.mAlpha = (int)(GetPieceAlpha() * 255.0);
            g->DrawImageCel(aMultImage, S(anOfsX), S(aY), 1);
            g->PopState();

            if (g3D != nullptr && !mInReplay)
            {
                g3D->ClearMask();
                g3D->SetMasking(Graphics3D::MASKMODE_WRITE_MASKANDCOLOR, 0, 0.25f, 0.5f);

                g->SetColor(gAllGemColors[thePiece->mColor + 1] * GetPieceAlpha());
                g->DrawImageCel(aMultImage, S(anOfsX), S(aY), 3);

                g->SetColor(Color(255, 255, 255,
                                  (int)(thePiece->mAlpha.GetOutVal() * 255.0 * GetPieceAlpha())));
                g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
                g->DrawImageCel(aMultImage, S(anOfsX), S(aY), 2);

                g3D->SetMasking(Graphics3D::MASKMODE_TEST_INSIDE, 0, 0.25f, 0.5f);
                int aStreakY = (int)((thePiece->mAnimCurve.GetOutVal() + anOfsY + aYOfs)
                                     * gApp->mArtRes / 1200.0);
                g->DrawImageCel(IMAGE_MULTIPLIER_OLD_STREAK, S(anOfsX), aStreakY, thePiece->mColor);
                g3D->SetMasking(Graphics3D::MASKMODE_NONE, 0, 0.25f, 0.5f);
            }

            g->SetColor(gAllGemColors[thePiece->mColor + 1] * GetPieceAlpha());
            g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
            gGR->DrawImageCel(g, aMultImage, S(anOfsX), S(aY), 1);

            g->SetColor(Color(255, 255, 255,
                              (int)(thePiece->mAlpha.GetOutVal() * 255.0 * GetPieceAlpha())));
            g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
            gGR->DrawImageCel(g, aMultImage, S(anOfsX), S(aY), 0);
            g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
        }

        DrawGemEffectsLighting(g, thePiece);
        DrawGemLightningLighting(g, thePiece);
        DrawGemSun(g, thePiece);
        g->SetColorizeImages(false);
    }

    // Coin gem
    if ((thePiece->IsFlagSet(Piece::PIECEFLAG_COIN)) &&
        thePiece->mAlpha.GetOutVal() == 1.0 &&
        thePiece->mScale.GetOutVal() == 1.0)
    {
        gApp->SetCoinImages();
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
        int aFrame = (int)(gApp->mCoinImage->GetCelCount() * thePiece->mRotPct);

        g->PushState();
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, (int)(GetPieceAlpha() * 255.0)));

        if (!thePiece->mSelected && aFrame == 0)
        {
            int aShadowOfs = S(9);
            g->DrawImage(IMAGE_COIN_SHADOW,
                         (int)(S(anOfsX) - aShadowOfs + gApp->mCoinImage->GetCelWidth() * 0.25),
                         (int)(S(anOfsY) - aShadowOfs + gApp->mCoinImage->GetCelHeight() * 0.25),
                         (int)(IMAGE_COIN_SHADOW->GetCelWidth() * 0.5),
                         (int)(IMAGE_COIN_SHADOW->GetCelHeight() * 0.5));
        }

        int aCoinOfs = S(8);
        TRect<int> aDest(
            (int)(S(anOfsX) - aCoinOfs + gApp->mCoinImage->GetCelWidth() * 0.25),
            (int)(S(anOfsY) - aCoinOfs + gApp->mCoinImage->GetCelHeight() * 0.25),
            (int)(gApp->mCoinImage->GetCelWidth() * 0.5),
            (int)(gApp->mCoinImage->GetCelHeight() * 0.5));
        g->DrawImageCel(gApp->mCoinImage, aDest, aFrame);
        g->PopState();
    }

    // Mystery gem
    if (thePiece->IsFlagSet(Piece::PIECEFLAG_MYSTERY))
    {
        g->PushState();
        g->SetColorizeImages(true);
        g->SetColor(Color::FAlpha(
            (float)((mBoostShowPct.GetOutVal() * 0.25 + 0.75) * GetPieceAlpha())));

        float aPulse = mBoostShowPct.GetOutVal() * S(0.25f) + 1.0;
        Utils::PushScale(g, aPulse, aPulse,
                         S(thePiece->mX + 64.0f), S(thePiece->mY + 64.0f));
        g->DrawImage(IMAGE_GREENQUESTION, S(anOfsX) + S(34), S(anOfsY) + S(17));
        Utils::PopScale(g);
        g->PopState();
    }

    // Selection box
    if (thePiece->mSelectorAlpha.GetOutVal() != 0.0)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255,
                          (int)(thePiece->mSelectorAlpha.GetOutVal() * 255.0 * GetPieceAlpha())));
        gGR->DrawImage(g, IMAGE_SELECTOR, (int)S(thePiece->mX), (int)S(thePiece->mY));
    }

    g->PopState();
}

void Board::DrawPieces(Graphics *g, bool thePostFX)
{
    int aHypercubeColors = 0;

    if (thePostFX)
    {
        // Note which colours are being hit by hypercube storms
        for (int i = 0; i < (int)mLightningStorms.size(); i++)
        {
            if (mLightningStorms[i]->mStormType == LightningStorm::STORM_HYPERCUBE)
                aHypercubeColors |= 1 << (mLightningStorms[i]->mColor + 1);
        }
    }
    else
    {
        // Shadows, only for pieces that are moving or special
        for (int aRow = 0; aRow < 8; aRow++)
        {
            for (int aCol = 0; aCol < 8; aCol++)
            {
                Piece* aPiece = mBoard[aRow][aCol];
                if (aPiece != nullptr && !aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME) &&
                    (IsPieceSwapping(aPiece, false, false) ||
                     aPiece->mRotPct != 0.0f ||
                     aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME) ||
                     aPiece->IsFlagSet(Piece::PIECEFLAG_LASER) ||
                     aPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER) ||
                     aPiece->IsButton()))
                {
                    DrawPieceShadow(g, aPiece);
                }
            }
        }

        g->PushState();
        mPreFXManager->Draw(g);
        g->PopState();

        aHypercubeColors = -1;
    }

    // Pieces that aren't swapping
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr || IsPieceSwapping(aPiece, false, false))
                continue;

            if (!thePostFX ||
                ((aPiece->mElectrocutePercent > 0.0f ||
                  (aHypercubeColors & (1 << (aPiece->mColor + 1))) != 0) &&
                 !aPiece->IsButton()))
            {
                DrawPiece(g, aPiece, 1.0f);
            }
        }
    }

    // Swapping pairs, drawn back to front
    for (int i = 0; i < (int)mSwapDataVector.size(); i++)
    {
        SwapData* aSwapData = &mSwapDataVector[i];
        float aScale = aSwapData->mGemScale.GetOutVal();

        if (aSwapData->mPiece2 != nullptr && aSwapData->mSwapPct.GetOutVal() <= SEXY_PI)
            DrawPiece(g, aSwapData->mPiece2, 1.0f - aScale);

        DrawPiece(g, aSwapData->mPiece1, 1.0f + aScale);

        if (aSwapData->mPiece2 != nullptr && aSwapData->mSwapPct.GetOutVal() > SEXY_PI)
            DrawPiece(g, aSwapData->mPiece2, 1.0f - aScale);
    }

    // Keyboard cursor
    if (mCursorSelectPos.mX != -1 && GetSelectedPiece() == nullptr)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, (int)(GetPieceAlpha() * 255.0)));
        gGR->DrawImage(g, IMAGE_SELECTOR,
                       S(524 + mCursorSelectPos.mX * 128),
                       S(75 + mCursorSelectPos.mY * 128));
    }
}

void Board::DrawFrame(Graphics *g)
{
    g->SetColorizeImages(true);
    g->SetColor(Color::FAlpha(GetAlpha()));

    g->DrawImage(IMAGE_INGAMEUI_TOP_FRAME,
                 S(ImgXOfs(IMAGE_INGAMEUI_TOP_FRAME_ID) - 160),
                 S(ImgYOfs(IMAGE_INGAMEUI_TOP_FRAME_ID)));
    g->DrawImage(IMAGE_INGAMEUI_BOTTOM_FRAME,
                 S(ImgXOfs(IMAGE_INGAMEUI_BOTTOM_FRAME_ID) - 160),
                 S(ImgYOfs(IMAGE_INGAMEUI_BOTTOM_FRAME_ID)));

    // Pulsing glow during the last 10 seconds
    int aTicksLeft = GetTicksLeft();
    if (aTicksLeft < 1000)
    {
        g->PushState();
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);

        float aMult = (1000 - aTicksLeft) / 1000.0;
        if (aTicksLeft == 0)
        {
            if (mInUReplay)
                aMult = 0.0f;
            else
                aMult = max(100 * GetTimeLimit() - mGameTicks + 450, 0) / 200.0 * aMult;
        }

        float anAngle = mUpdateCnt * 0.15f;
        float aSin = sin(anAngle);
        int aColor = (int)((aSin * 127.0 + 127.0) * aMult * GetPieceAlpha());
        g->SetColor(Color(aColor, aColor, aColor));

        g->DrawImage(IMAGE_INGAMEUI_TOP_FRAME_GLOW,
                     S(ImgXOfs(IMAGE_INGAMEUI_TOP_FRAME_GLOW_ID) - 160),
                     S(ImgYOfs(IMAGE_INGAMEUI_TOP_FRAME_GLOW_ID)));
        g->DrawImage(IMAGE_INGAMEUI_BOTTOM_FRAME_GLOW,
                     S(ImgXOfs(IMAGE_INGAMEUI_BOTTOM_FRAME_GLOW_ID) - 160),
                     S(ImgYOfs(IMAGE_INGAMEUI_BOTTOM_FRAME_GLOW_ID)));
        g->PopState();
    }
}

void Board::DrawBar(Graphics *g)
{
    // TODO: Implement
}

void Board::DrawGameElements(Graphics *g)
{
    gFrameLightCount = 0;
    g->SetColorizeImages(true);

    Color aMainColor(255, 255, 255, (int)(GetAlpha() * 255.0));
    g->SetColor(aMainColor);

    Utils::SetFontLayerColor((ImageFont*)FONT_SPEED_SCORE, "OUTLINE", Color::White);
    Utils::SetFontLayerColor((ImageFont*)FONT_SPEED_SCORE, "GLOW",
                             Color(255, 255, 255, (int)(mSpeedBonusPointsGlow.GetOutVal() * 255.0)));

    if (AllowSpeedBonus() && mSpeedBonusDisp.GetOutVal() != 0.0)
    {
        Utils::SetFontLayerColor((ImageFont*)FONT_SPEED_TEXT, "OUTLINE", Color::White);

        // Render the flame texture
        Graphics aFireG(mSpeedFireImage);
        aFireG.SetColor(Color(0xE09040));
        aFireG.FillRect(0, 0, mSpeedFireImage->mWidth, mSpeedFireImage->mHeight);
        aFireG.Translate(S(180), S(100));
        mSpeedFirePIEffect->Draw(&aFireG);

        // Render the speed bonus text
        mSpeedBonusImage->Clear();
        Graphics aSpeedG(mSpeedBonusImage);
        aSpeedG.SetColor(Color::White);
        aSpeedG.SetFont(FONT_SPEED_TEXT);

        int aChain = mSpeedBonusCount != 0 ? mSpeedBonusCount : mSpeedBonusLastCount;
        aSpeedG.WriteString(StrFormat(_S("%d MATCH CHAIN"), aChain), S(180), S(100));

        if (mSpeedBonusCount > 0)
        {
            aSpeedG.SetColor(Color::White);
            aSpeedG.SetFont(FONT_SPEED_SCORE);

            int aPoints = min((mSpeedBonusCount + 1) * 20, 200);
            aSpeedG.WriteString(
                StrFormat(_S("SPEED +%d"), (int)(GetModePointMultiplier() * aPoints)),
                mSpeedBonusImage->GetWidth() / 2, S(50));
        }

        // Fill the text with the flame texture, from the left
        if (mSpeedBonusNum > 0.0)
        {
            uint* aFireBits = (uint*)mSpeedFireImage->GetBits();
            uint* aBits = (uint*)mSpeedBonusImage->GetBits();

            int aFlameX = (int)((mSpeedBonusNum * 1.8 - 0.95) * mSpeedBonusImage->mWidth);
            if (mSpeedBonusNum == 1.0)
                aFlameX = (int)(mSpeedBonusImage->mWidth * 1.1f);

            for (int aY = 0; aY < mSpeedBonusImage->mHeight; aY++)
            {
                for (int aX = 0; aX < mSpeedBonusImage->mWidth; aX++)
                {
                    uint aFire = *aFireBits++;
                    uint aColor = *aBits;
                    int aBlue = aColor & 0xFF;

                    if (aX < aFlameX)
                    {
                        aColor = (aColor & 0xFF000000) |
                                 (((((aFire & 0xFF0000) * aBlue) & 0xFF0000FF) |
                                   (((aFire & 0x00FF00) * aBlue) & 0x00FF0000) |
                                   (((aFire & 0x0000FF) * aBlue) & 0x0000FF00)) >> 8);
                    }

                    *aBits++ = aColor;
                }
            }

            mSpeedBonusImage->BitsChanged();
        }

        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, (int)(mSpeedBonusDisp.GetOutVal() * 255.0)));
    }

    g->SetColor(aMainColor);

    g->PushState();
    g->Translate((int)(S(1260) * mSlideUIPct.GetOutVal()), 0);
    DrawBar(g);
    DrawFrame(g);
    if (mSpeedFireBarPIEffect[0] != nullptr)
        mSpeedFireBarPIEffect[0]->Draw(g);
    DrawPieces(g, false);
    if (mSpeedFireBarPIEffect[1] != nullptr)
        mSpeedFireBarPIEffect[1]->Draw(g);
    g->PopState();

    // Hint arrows
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr || aPiece->mHintAlpha.GetOutVal() == 0.0)
                continue;

            g->SetColor(Color(255, 255, 255,
                              (int)(aPiece->mHintAlpha.GetOutVal() * GetPieceAlpha() * 255.0)));

            Transform aTrans;
            aTrans.Translate(0.0f, S(aPiece->mHintArrowPos.GetOutVal()));

            TPoint<int> aOfs[4] = { TPoint<int>(1, 0), TPoint<int>(0, 0),
                                    TPoint<int>(0, 0), TPoint<int>(0, 1) };

            for (int i = 0; i < 4; i++)
            {
                g->DrawImageTransformF(IMAGE_HINTARROW, aTrans,
                    S(aPiece->mX + 64.0f + aOfs[i].mX),
                    S(aPiece->mY + 64.0f + aOfs[i].mY));
                aTrans.RotateDeg(90.0f);
            }
        }
    }

    g->SetColor(aMainColor);

    // Timeline for whole-game replays on non-3D hardware
    if (mIsWholeGameReplay && !gApp->Is3DAccelerated())
    {
        g->SetColor(Color::White);
        g->PushState();
        g->Translate(mTimeSlider->mX, mTimeSlider->mY);
        mTimeSlider->Draw(g);

        g->SetFont(FONT_DIALOG_HEADER);
        Utils::SetFontLayerColor((ImageFont*)FONT_DIALOG_HEADER, "OUTLINE", Color(64, 0, 32));
        Utils::SetFontLayerColor((ImageFont*)FONT_DIALOG_HEADER, "GLOW", Color(224, 64, 160));

        int aThumbX = (int)((mTimeSlider->mWidth - mTimeSlider->mThumbImage->GetCelWidth())
                            * mTimeSlider->mVal
                            + mTimeSlider->mThumbImage->GetCelWidth() / 2);
        int aSecs = (GetTicksLeft() + 99) / 100;

        g->WriteString(StrFormat(_S("%d:%02d"), aSecs / 60, aSecs % 60),
                       aThumbX, mTimeSlider->mHeight / 2 + S(17));
        g->PopState();
    }
}

void Board::DrawSpeedBonus(Graphics *g)
{
    Transform aTransform;
    aTransform.Translate(0.0f, S(-30));
    aTransform.Scale(mSpeedBonusPointsScale.GetOutVal(), mSpeedBonusPointsScale.GetOutVal());
    aTransform.Translate(0.0f, S(30));

    g->DrawImageTransform(mSpeedBonusImage, aTransform, S(238), S(60));
}

void Board::DrawTopWidget(Graphics *g)
{
    int isExpanded = WantExpandedTopWidget();
    DrawSpeedBonus(g);

    if (isExpanded)
    {
        g->DrawImageCel(IMAGE_INGAMEUI_TOP_WIDGET,
                        S(ImgXOfs(IMAGE_INGAMEUI_TOP_WIDGET_ID) - 160),
                        S(ImgYOfs(IMAGE_INGAMEUI_TOP_WIDGET_ID)),
                        1);

        SexyString aText = GetTopWidgetButtonText();
        if (aText != _S(""))
        {
            g->SetFont(FONT_SCORE);
            g->SetColor(Color::White);
            Utils::SetFontLayerColor((ImageFont*)FONT_SCORE, "GLOW", Color(0x9F000000));
            g->WriteString(aText, S(240), S(262));
        }
    }
    else
    {
        g->DrawImageCel(IMAGE_INGAMEUI_TOP_WIDGET,
                        S(ImgXOfs(IMAGE_INGAMEUI_TOP_WIDGET_ID) - 160),
                        S(ImgYOfs(IMAGE_INGAMEUI_TOP_WIDGET_ID)),
                        0);

        g->SetFont(FONT_LEVEL);
        Utils::SetFontLayerColor((ImageFont*)FONT_LEVEL, "GLOW", Color(160, 16, 128));
        g->WriteString(CommaSeperate(mLevel + 1), S(240), S(250));
    }

    g->SetFont(FONT_SCORE);
    Utils::SetFontLayerColor((ImageFont*)FONT_SCORE, "GLOW", Color(0x9F000000));

    SexyString aScore = CommaSeperate(mDispPoints);
    if (mShowLevelPoints)
        aScore += _S("/") + CommaSeperate(GetLevelPoints());

    g->WriteString(aScore, S(240), S(202));
}

void Board::DrawSideUI(Graphics *g)
{
    DrawTopWidget(g);
    DrawBottomWidget(g);
}

void Board::DrawBottomWidget(Graphics *g) {}

void Board::DrawTimer(Graphics *g)
{
    // TODO: Implement
}

void Board::DisableUI(bool disabled)
{
    mHintButton->SetDisabled(disabled);
    mMenuButton->SetDisabled(disabled);
}

void Board::Draw(Graphics *g)
{
    DeferOverlay(1);

    if (mSlideUIPct.GetOutVal() >= 1.0 && mGameOverCount > 0)
        return;

    g->SetColorizeImages(true);

    if (mBkgGlowPct.GetOutVal() != 0.0)
    {
        g->PushState();
        g->SetColor(Color(255, 255, 255, (int)(mBkgGlowPct.GetOutVal() * 255.0)));
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->DrawImage(gApp->mMainMenu->mPlayCrystalBall->mImage, S(-160), 0);
        g->PopState();
    }

    g->PushState();
    g->Translate((int)(S(1260) * mSlideUIPct.GetOutVal()), 0);

    float anAng = mSpeedBonusFlameModePct * 60.0;

    // First checker colour, blended towards the blaze colour
    Color aC1Normal(6, 6, 6, (int)(GetAlpha() * 160.0));
    anAng = sin(anAng);
    Color aC1Blaze(180,
                   (int)(anAng * 14.0 + 100.0),
                   (int)(anAng * 8.0 + 48.0),
                   (int)(GetAlpha() * 200.0));
    Color aColor1 = Utils::ColorLerp(aC1Normal, aC1Blaze,
                                     min(mSpeedBonusFlameModePct * 5.0, 1.0));

    // Second checker colour
    Color aC2Normal(24, 24, 24, (int)(GetAlpha() * 160.0));
    Color aC2Blaze(160,
                   (int)(anAng * 12.0 + 90.0),
                   (int)(anAng * 7.0 + 40.0),
                   (int)(GetAlpha() * 200.0));
    Color aColor2 = Utils::ColorLerp(aC2Normal, aC2Blaze,
                                     min(mSpeedBonusFlameModePct * 5.0, 1.0));

    int aColXs[9];
    for (int i = 0; i < 9; i++)
        aColXs[i] = S(524 + i * 128);

    for (int aRow = 0; aRow < 8; aRow++)
    {
        int aY = S(75 + aRow * 128);
        int aHeight = S(75 + (aRow + 1) * 128) - aY;

        for (int aCol = 0; aCol < 8; aCol++)
        {
            g->SetColor((aRow + aCol) % 2 == 0 ? aColor1 : aColor2);
            g->FillRect(aColXs[aCol], aY, aColXs[aCol + 1] - aColXs[aCol], aHeight);
        }
    }

    g->PopState();
    g->SetColor(Color::White);

    if (mCoinCatcherPct.IsInitialized() && mCoinCatcherPct.GetOutVal() > 0.0)
    {
        float aScale = mCoinCatcherPct.GetOutVal() * 0.5 + 0.5;

        g->PushState();
        g->Translate((int)(S(-700) * mSlideUIPct.GetOutVal()), 0);

        int aSlotX = S(ImgXOfs(IMAGE_INGAMEUI_COIN_SLOT_ID) - 160);
        int aSlotY = S(ImgYOfs(IMAGE_INGAMEUI_COIN_SLOT_ID));
        int aCenterX = aSlotX + IMAGE_INGAMEUI_COIN_SLOT->GetCelWidth() / 2;

        g->SetScale(aScale, aScale, aCenterX, aSlotY + S(400));

        g->DrawImage(IMAGE_INGAMEUI_COIN_SLOT,
                     S(ImgXOfs(IMAGE_INGAMEUI_COIN_SLOT_ID) - 160),
                     S(ImgYOfs(IMAGE_INGAMEUI_COIN_SLOT_ID)));
        g->DrawImage(IMAGE_INGAMEUI_COIN_CATCHER,
                     S(ImgXOfs(IMAGE_INGAMEUI_COIN_CATCHER_ID) - 160),
                     S(ImgYOfs(IMAGE_INGAMEUI_COIN_CATCHER_ID)));

        gApp->DrawMoney(g, max(mMoneyDisp, 0), aCenterX, aSlotY + S(100), true, false);

        g->PopState();
    }

    if (!mIsWholeGameReplay)
        DrawSideUI(g);
}

void Board::DrawAll(ModalFlags* theFlags, Graphics* g)
{
    if (mAlpha.GetOutVal() == 0.0)
        return;

    bool isScaled = mScale.GetOutVal() != 1.0;
    Graphics3D* g3D = g->Get3D();

    if (g3D != nullptr && isScaled)
    {
        // Scale the whole board about its centre
        SexyTransform2D aTransform;
        aTransform.Translate(-(mWidth / 2), -(mHeight / 2));
        aTransform.Scale(mScale.GetOutVal(), mScale.GetOutVal());
        aTransform.Translate(mWidth / 2, mHeight / 2);
        g3D->PushTransform(aTransform);
    }

    WidgetContainer::DrawAll(theFlags, g);

    if (isScaled)
        mWidgetManager->FlushDeferredOverlayWidgets(10);

    if (g3D != nullptr && isScaled)
        g3D->PopTransform();
}

void Board::Update()
{
    if (mRestartPrevImage != nullptr)
    {
        // Restart transition: rain streaks over the board
        if (!mRestartPct.IncInVal())
            mRestartPrevImage = nullptr;

        for (int i = 0; i < 8; i++)
        {
            Effect* anEffect = new Effect(0);

            // Two random values are drawn here and then overwritten
            GetRandFloat();
            GetRandFloat();

            anEffect->mImage = IMAGE_VERTICAL_STREAK;
            anEffect->mScale = GetRandFloat() * 0.2f + 1.0;
            anEffect->mDX = 0.0f;
            anEffect->mDY = 6.0f;
            anEffect->mX = GetRandFloat() * 1920.0 - 160.0;
            anEffect->mY = mRestartPct.GetOutVal() * 1200.0;
            anEffect->mIsAdditive = true;
            anEffect->mAlpha = 1.0f;
            anEffect->mDAlpha = -0.03f;
            anEffect->mGravity = 0.0f;
            mPostFXManager->AddEffect(anEffect);
        }
    }
    else
    {
        if (mUpdateCnt == 0 && !mInReplay && WantsWholeGameReplay())
            SaveGame(mWholeGameReplay.mSaveBuffer);

        static float aSpeed = 1.0f;
        float aWantSpeed = 1.0f;
        float anInertia = 0.95f;

        if (mRewinding)
        {
            aSpeed = 1.0f;
        }
        else if (mInReplay && !mIsWholeGameReplay)
        {
            int aReplayTicks = mUpdateCnt - mPlaybackTimestamp;
            if (aReplayTicks < 10)
                aWantSpeed = aSpeed = 0.3f;
            else
                aWantSpeed = 0.85f;

            if (mIsOneMoveReplay && aReplayTicks < 3)
                aWantSpeed = aSpeed = 0.03f;

            anInertia = 0.98f;

            if (mSwapDataVector.size() > 0)
                aWantSpeed = 0.4f;
        }

        aSpeed = anInertia * aSpeed + (1.0 - anInertia) * aWantSpeed;
        if (fabs(aSpeed - aWantSpeed) < 0.01)
            aSpeed = aWantSpeed;

        aSpeed *= GetGameSpeed();

        // Run as many logic ticks as have accumulated
        mUpdateAcc += aSpeed;
        int aNumUpdates = (int)mUpdateAcc;
        mUpdateAcc -= aNumUpdates;
        for (int i = 0; i < aNumUpdates; i++)
            DoUpdate();

        mPreFXManager->mAlpha = mAlpha.GetOutVal();
        mPostFXManager->mAlpha = mAlpha.GetOutVal();
    }
}
