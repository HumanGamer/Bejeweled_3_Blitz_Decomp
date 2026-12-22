#include "Board.h"

#include "Bej3App.h"
#include "CrystalBall.h"
#include "Debug.h"
#include "Effects.h"
#include "FacebookWidget.h"
#include "Hyperspace.h"
#include "MainMenu.h"
#include "Piece.h"
#include "PIEffect.h"
#include "Points.h"
#include "PostGameWidget.h"
#include "Profile.h"
#include "Resources.h"
#include "SoundInstance.h"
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
            if (aPiece != nullptr && (aPiece->mFlags & theFlag) != 0)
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
                aPiece->mScale.mRamp == 6 ||
                IsPieceSwapping(aPiece, false, true) ||
                !aPiece->mCanMatch ||
                aPiece->mExplodeDelay != 0 ||
                aPiece->mDestPct.GetOutVal() != 0.0 ||
                (aPiece->mFlags & 0x40800) != 0)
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
                if ((aPiece->mFlags & 2) != 0 && mBoard[aSwapRow][aSwapCol] != nullptr)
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
    // TODO: Figure out enums
    if ((thePieceFlags & 0x4) != 0 )
        return 2;
    if ((thePieceFlags & 0x2) != 0 )
        return 3;
    if ((thePieceFlags & 0x20) != 0 )
        return 4;
    if ((thePieceFlags & 0x8000) != 0 )
        return 5;
    if ((thePieceFlags & 0x10000) != 0 )
        return 8;
    if ((thePieceFlags & 0x20000) != 0 )
        return 7;
    return (thePieceFlags & 0x40000) != 0 ? 6 : 0;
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

int Board::GetTimeLimit()
{
    return 0;
}

bool Board::WantsHideOnPause()
{
    return false;
}

float Board::GetGravityFactor()
{
    return (float)((mSpeedModeFactor.GetOutVal() - 1.0) * 0.65 + 1.0);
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

int Board::GetLevelPoints()
{
    return 750 * mLevel + 2500;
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

                if ((aPiece->mFlags & 0x10) == 0)
                    aPiece->mCanMatch = true;

                if (aPiece->mY < aMinY)
                    aMinY = (int)aPiece->mY;

                if (!hasHole)
                    continue;

                if (IsPieceSwapping(aPiece, false, false) ||
                    aPiece->mDestPct.IsDoingCurve() ||
                    aPiece->mScale.mRamp == CurvedVal::RAMP_CURVEDATA)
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
            aNewPieceVector[i]->mFlags = 0;
            aNewPieceVector[i]->mColor = -1;
            aNewPieceVector[i]->mCanDestroy = true;
            aNewPieceVector[i]->mCanMatch = true;
            aNewPieceVector[i]->mCounter = 0;
        }

        if (wantSpecial)
            DropSpecialPiece(aNewPieceVector);

        int aCoords[4];
        if (WantHyperMixers() &&
            NumPiecesWithFlag(2) == 0 &&
            FindMove(aCoords, 0, true, true, true) &&
            aCoords[1] < 3 && aCoords[3] < 3)
        {
            Piece* aPiece;
            do
            {
                aPiece = aNewPieceVector[Rand((int)aNewPieceVector.size())];
            } while (aPiece->mFlags != 0);

            aPiece->mFlags |= 2;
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

        if (aPiece->mFlags & 0x20)
            StartMultiplierGemEffect(aPiece);
        else if (aPiece->mFlags & 0x4)
            StartLaserGemEffect(aPiece);
        else if ((aPiece->mFlags & 0x400) == 0)
        {
            if (aPiece->mFlags & 0x2)
                StartHypercubeEffect(aPiece);
            else if (aPiece->mFlags & 0x30000)
                StartBoostGemEffect(aPiece);
        }
    }
}

void Board::BlanksFilled() {}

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
