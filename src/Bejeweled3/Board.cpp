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
#include "../ImageLib/zlib/zlib.h"
#include <set>

#include "BoostWidget.h"
#include "CustomBassMusicInterface.h"
#include "HintDialog.h"
#include "OptionsDialog.h"
#include "Tooltip.h"
#include <DDImage.h>

#include "Checkbox.h"

using namespace Sexy;

// TODO: This fix was put here because the frame always flashes in Bejeweled Blitz if it's untimed, this fix is not in the original binary, but may be in Bejeweled 3
#define FIX_UNTIMED

// Explosion bookkeeping used by ExplodeAt and ExplodeAtHelper
static int gExplodeCount = 0;
static int gShardCount = 0;

// Voice lines and score thresholds for the complements
static const int gComplements[6] =
{
    SOUND_VOICE_GOOD_ID, SOUND_VOICE_EXCELLENT_ID, SOUND_VOICE_AWESOME_ID,
    SOUND_VOICE_SPECTACULAR_ID, SOUND_VOICE_EXTRAORDINARY_ID, SOUND_VOICE_UNBELIEVABLE_ID
};
static const int gComplementPoints[6] = { 3, 6, 12, 20, 30, 45 };
static int gFrameLightCount = 0;
static int gExplodePoints[64][2];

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

static void WriteFloat(Buffer& theBuffer, float theValue)
{
    theBuffer.WriteBytes((const uchar*)&theValue, sizeof(float));
}

static float ReadFloat(const Buffer& theBuffer)
{
    float aValue;
    theBuffer.ReadBytes((uchar*)&aValue, sizeof(float));
    return aValue;
}

static void WriteDouble(Buffer& theBuffer, double theValue)
{
    theBuffer.WriteBytes((const uchar*)&theValue, sizeof(double));
}

bool Board::LoadGame()
{
    std::string aSavedGameName = GetSavedGameName();
    if (aSavedGameName.empty())
        return false;

    Buffer aBuffer;
    std::string aPath = gApp->mProfile->GetProfileDir(gApp->mProfile->mProfileName) + "\\" + aSavedGameName;
    if (!gApp->ReadBufferFromFile(aPath, &aBuffer, false))
        return false;

    return LoadGame(aBuffer, true);
}

void Board::ConfigureBarEmitter()
{
    int aX = S(ImgXOfs(IMAGE_INGAMEUI_BOTTOM_FRAME_BACK_ID) - 160);
    int aY = S(ImgYOfs(IMAGE_INGAMEUI_BOTTOM_FRAME_BACK_ID));
    double aWidth = IMAGE_INGAMEUI_BOTTOM_FRAME_BACK->GetCelWidth();
    double aHeight = IMAGE_INGAMEUI_BOTTOM_FRAME_BACK->GetCelHeight();

    PIEFFECT_LEVELBAR->mEmitAfterTimeline = true;
    PIEFFECT_LEVELBAR->mDrawTransform.LoadIdentity();
    PIEFFECT_LEVELBAR->mDrawTransform.Translate((float)aX, (float)aY);

    // Stretch the first deflector over the bar
    PIDeflector& aDeflector = PIEFFECT_LEVELBAR->GetLayer(0)->mLayerDef->mDeflectorVector[0];
    aDeflector.mPoints[0].mValuePoint2DVector[0].mValue.mX = aWidth;
    aDeflector.mPoints[0].mValuePoint2DVector[0].mValue.mY = 0.0;
    aDeflector.mPoints[2].mValuePoint2DVector[0].mValue.mX = 0.0;
    aDeflector.mPoints[2].mValuePoint2DVector[0].mValue.mY = aHeight;
    aDeflector.mPoints[3].mValuePoint2DVector[0].mValue.mX = aWidth;
    aDeflector.mPoints[3].mValuePoint2DVector[0].mValue.mY = aHeight;
}

bool Board::IsPieceSwapping(Piece* piece, bool includeIgnored, bool onlyCheckForwardSwaps)
{
    // includeIgnored is constant-folded to false in the exe
    for (int i = 0; i < (int)mSwapDataVector.size(); i++)
    {
        const SwapData& aSwapData = mSwapDataVector[i];
        if (!includeIgnored && aSwapData.mIgnore)
            continue;

        if ((aSwapData.mForwardSwap && !aSwapData.mHoldingSwap) || !onlyCheckForwardSwaps)
        {
            if (aSwapData.mPiece1 == piece || aSwapData.mPiece2 == piece)
                return true;
        }
    }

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
    return thePiece->mScale.mRamp != CurvedVal::RAMP_CURVEDATA &&
           !IsPieceSwapping(thePiece, false, true) &&
           thePiece->mCanMatch &&
           thePiece->mExplodeDelay == 0 &&
           thePiece->mDestPct.GetOutVal() == 0.0 &&
           !thePiece->IsFlagSet(Piece::PIECEFLAG_MYSTERY);
}

void Board::StartHypercubeEffect(Piece *thePiece)
{
    ParticleEffect* anEffect = new ParticleEffect(PIEFFECT_HYPERCUBE);
    anEffect->mPieceIdRel = thePiece->mId;
    anEffect->mPIEffect->mEmitAfterTimeline = true;
    anEffect->mDoDrawTransform = true;
    anEffect->mDoubleSpeed = true;
    mPreFXManager->AddEffect(anEffect);
}

void Board::StartMultiplierGemEffect(Piece *thePiece)
{
    thePiece->mAnimCurve.SetCurve("b390,-90,0.005,1,~         ~#");
    thePiece->mAnimCurve.SetMode(1);

    ParticleEffect* anEffect = new ParticleEffect(PIEFFECT_MULTIPLIER);
    anEffect->mPieceIdRel = thePiece->mId;
    anEffect->mDoDrawTransform = true;
    anEffect->mDoubleSpeed = true;
    anEffect->mPIEffect->mEmitAfterTimeline = true;
    for (int i = 0; i < 7; i++)
        anEffect->mPIEffect->GetLayer(i + 1)->SetVisible(i == thePiece->mColor);
    mPostFXManager->AddEffect(anEffect);
}

void Board::StartLaserGemEffect(Piece *thePiece)
{
    ParticleEffect* anEffect = new ParticleEffect(PIEFFECT_STARGEM);
    anEffect->mPieceIdRel = thePiece->mId;
    anEffect->mPIEffect->mEmitAfterTimeline = true;
    anEffect->mDoDrawTransform = true;
    anEffect->mDoubleSpeed = true;
    for (int i = 0; i < 7; i++)
        anEffect->mPIEffect->GetLayer(i + 1)->SetVisible(i == thePiece->mColor);
    anEffect->mPIEffect->GetLayer("Top")->SetVisible(false);

    PIEmitterInstance *anEmitter = anEffect->mPIEffect->GetLayer(thePiece->mColor + 1)->GetEmitter("Stars");
    if (anEmitter != nullptr)
        anEmitter->SetVisible(false);
    mPreFXManager->AddEffect(anEffect);

    anEffect = new ParticleEffect(PIEFFECT_STARGEM);
    anEffect->mPieceIdRel = thePiece->mId;
    anEffect->mPIEffect->mEmitAfterTimeline = true;
    anEffect->mDoDrawTransform = true;
    for (int i = 0; i < 7; i++)
        anEffect->mPIEffect->GetLayer(i + 1)->SetVisible(i == thePiece->mColor);

    anEmitter = anEffect->mPIEffect->GetLayer(thePiece->mColor + 1)->GetEmitter("Glow");
    if (anEmitter != nullptr)
        anEmitter->SetVisible(false);
    mPostFXManager->AddEffect(anEffect);
}

void Board::StartBoostGemEffect(Piece *thePiece)
{
    ParticleEffect* anEffect = new ParticleEffect(PIEFFECT_BOOSTGEM);
    anEffect->mPieceIdRel = thePiece->mId;
    anEffect->mPIEffect->mEmitAfterTimeline = true;
    anEffect->mDoDrawTransform = true;
    anEffect->mDoubleSpeed = true;
    mPostFXManager->AddEffect(anEffect);

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_DETONATOR))
    {
        anEffect = new ParticleEffect(PIEFFECT_DETONATE);
        anEffect->mPieceIdRel = thePiece->mId;
        anEffect->mPIEffect->mEmitAfterTimeline = true;
        anEffect->mDoDrawTransform = true;
        anEffect->mDoubleSpeed = true;
        mPostFXManager->AddEffect(anEffect);
    }
}

bool Board::HasSet(Piece *theCheckPiece)
{
    // Rows, then columns. With theCheckPiece set, only a set containing it counts
    for (int aPass = 0; aPass < 2; aPass++)
    {
        for (int i = 0; i < 8; i++)
        {
            int aCount = 0;
            int aColor = -1;
            bool hasCheckPiece = false;

            for (int j = 0; j < 8; j++)
            {
                Piece* aPiece = aPass == 0 ? mBoard[i][j] : mBoard[j][i];
                if (aPiece == nullptr)
                    aColor = -1;
                else if (aPiece->mColor == -1 || aPiece->mColor != aColor)
                {
                    aCount = 1;
                    aColor = aPiece->mColor;
                    hasCheckPiece = theCheckPiece == nullptr || aPiece == theCheckPiece;
                }
                else
                {
                    if (aPiece == theCheckPiece)
                        hasCheckPiece = true;
                    if (++aCount >= 3 && hasCheckPiece)
                        return true;
                }
            }
        }
    }

    return false;
}

void Board::EncodePieceRef(Piece *thePiece)
{
    if (thePiece != nullptr)
        mUReplayBuffer.WriteByte(thePiece->mCol + 8 * thePiece->mRow);
    else
        mUReplayBuffer.WriteByte(0xFF);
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
    int aFrame = gApp->mUpdateCount / 5 % 60;

    g->SetColor(Color::White);
    g->mColor.mAlpha = (int)(GetPieceAlpha() * 255.0f);
    g->DrawImageCel(IMAGE_HYPERCUBE_FRAME, (int)S(thePiece->mX - 16.0f), (int)S(thePiece->mY - 16.0f), aFrame);
    g->SetDrawMode(1);
    g->DrawImageCel(IMAGE_HYPERCUBE_COLORGLOW, (int)S(thePiece->mX - 16.0f), (int)S(thePiece->mY - 16.0f), aFrame);
    g->SetDrawMode(0);
    g->SetColor(Color::White);
}

void Board::DrawDoomGem(Graphics *g, Piece *thePiece)
{
    g->DrawImage(IMAGE_DOOMGEM,
                 (int)S(thePiece->mX + 64.0f - IMAGE_DOOMGEM->GetWidth() / 2 + ImgXOfs(IMAGE_DOOMGEM_ID)),
                 (int)S(thePiece->mY + 64.0f - IMAGE_DOOMGEM->GetHeight() / 2 + ImgYOfs(IMAGE_DOOMGEM_ID)));
}

void Board::DrawGemEffectsLighting(Graphics *g, Piece *thePiece)
{
    // TODO: Implement
    // Light this gem with every light effect that reaches it, except its own
    /*std::pair<EffectsManager::EffectMap::iterator, EffectsManager::EffectMap::iterator> aRange =
        mPostFXManager->mEffectMap.equal_range(Effect::TYPE_LIGHT);

    for (EffectsManager::EffectMap::iterator anItr = aRange.first; anItr != aRange.second; ++anItr)
    {
        Effect* anEffect = anItr->second;
        float aDistX = thePiece->mX + 64.0f - anEffect->mX;
        float aDistY = thePiece->mY + 64.0f - anEffect->mY;
        if (anEffect->mPieceId != thePiece->mId
            && anEffect->mScale * anEffect->mScale >= aDistY * aDistY + aDistX * aDistX)
        {
            g->SetColor(anEffect->mColor);
            DrawGemLighting(g, thePiece, anEffect->mX, anEffect->mY, anEffect->mZ, anEffect->mAlpha,
                            anEffect->mValue[0], anEffect->mValue[1]);
        }
    }*/
}

void Board::DrawGemLightningLighting(Graphics *g, Piece *thePiece)
{
    // TODO: Implement
    /*Graphics3D* g3D = g->Get3D();
    if (g3D == nullptr || !g3D->SupportsPixelShaders() || GetPieceAlpha() < 1.0f)
        return;

    for (int i = 0; i < (int)mLightningStorms.size(); i++)
    {
        LightningStorm* aStorm = mLightningStorms[i];

        // Pass 0 lights from the rows above and below, pass 1 from the columns on either side
        for (int aPass = 0; aPass < 2; aPass++)
        {
            int aRowDelta = GetRowAt(aStorm->mCY) - thePiece->mRow;
            int aColDelta = GetColAt(aStorm->mCX) - thePiece->mCol;

            if (aPass == 0)
            {
                if (abs(aRowDelta) != 1 || (aStorm->mStormType != LightningStorm::STORM_HORZ
                                            && aStorm->mStormType != LightningStorm::STORM_BOTH))
                    continue;
            }
            else if (abs(aColDelta) != 1 || (aStorm->mStormType != LightningStorm::STORM_VERT
                                             && aStorm->mStormType != LightningStorm::STORM_BOTH))
                continue;

            if (aStorm->mLightingAlpha.GetOutVal() == 0.0)
                continue;

            gFrameLightCount++;
            int anOffset = -50 * (aPass == 0 ? aRowDelta : aColDelta);
            g->SetDrawMode(1);

            int aCel = (int)min(IMAGE_GEMS_RED->GetCelCount() * thePiece->mRotPct,
                                (float)(IMAGE_GEMS_RED->GetCelCount() - 1));
            RenderEffect* anEffect = g3D->GetEffect(EFFECT_GEM_SUN);
            Image* anImage = *(Image**)gResources[IMAGE_GEMSNORMAL_RED_ID + thePiece->mColor];
            Rect aCelRect = anImage->GetCelRect(aCel);

            float aLightAlpha = (float)aStorm->mLightingAlpha.GetOutVal();
            float aParams[4] =
            {
                (float)(aCelRect.mX - anOffset + 64) / anImage->mWidth,
                (float)(aCelRect.mY - anOffset + 64) / anImage->mHeight,
                aPass != 0 ? 0.15f : 0.0f,
                aPass != 0 ? 0.0f : 0.12f
            };
            float aSunVector[4] =
            {
                aPass != 0 ? aLightAlpha * (aColDelta * 0.8f) : 0.0f,
                aPass != 0 ? 0.0f : aLightAlpha * (aRowDelta * 0.8f),
                aLightAlpha * 0.3f,
                0.0f
            };
            anEffect->SetParameter("Params", aParams, 4);
            anEffect->SetParameter("SunVector", aSunVector, 4);
            g->SetColorizeImages(true);

            for (RenderEffectAutoState aState(g, anEffect, 1); !aState.IsDone(); ++aState)
                g->DrawImageCel(anImage, (int)S(thePiece->mX), (int)S(thePiece->mY), aCel);

            g->SetDrawMode(0);
        }
    }*/
}

void Board::DrawGemSun(Graphics *g, Piece *thePiece)
{
    Graphics3D* g3D = g->Get3D();
    if (GetPieceAlpha() < 1.0f || g3D == nullptr || !g3D->SupportsPixelShaders())
        return;

    if (!mSunPosition.IsInitialized() || mSunPosition.HasBeenTriggered())
        return;

    // The sun sweeps diagonally across the board
    int aDiagonal = (int)((thePiece->mX + 64.0f - 524.0f + (thePiece->mY + 64.0f - 75.0f)) * 0.707f);
    int aDist = (int)(aDiagonal - mSunPosition.GetOutVal());
    if (abs(aDist) > 160)
        return;

    gFrameLightCount++;
    g->SetDrawMode(1);

    int aCel = (int)min(IMAGE_GEMS_RED->GetCelCount() * thePiece->mRotPct,
                        (float)(IMAGE_GEMS_RED->GetCelCount() - 1));
    RenderEffect* anEffect = g3D->GetEffect(EFFECT_GEM_SUN);
    Image* anImage = *(Image**)gResources[IMAGE_GEMSNORMAL_RED_ID + thePiece->mColor];
    Rect aCelRect = anImage->GetCelRect(aCel);

    float aParams[4] =
    {
        (float)(aCelRect.mX - aDist + 64) / anImage->mWidth,
        (float)(aCelRect.mY - aDist + 64) / anImage->mHeight,
        0.025f,
        0.02f
    };
    anEffect->SetParameter("Params", aParams, 4);

    float anAngle = atan2f(20.0f, (float)aDist);
    float aSunVector[4] = { -cosf(anAngle) * 0.707f, -cosf(anAngle) * 0.707f, sinf(anAngle), 0.0f };
    anEffect->SetParameter("SunVector", aSunVector, 4);
    g->SetColorizeImages(true);

    for (RenderEffectAutoState aState(g, anEffect, 1); !aState.IsDone(); ++aState)
        g->DrawImageCel(anImage, (int)S(thePiece->mX), (int)S(thePiece->mY), aCel);

    g->SetDrawMode(0);
}

bool Board::SaveGame()
{
    std::string aSavedGameName = GetSavedGameName();
    if (aSavedGameName.empty())
        return false;

    Buffer aBuffer;
    SafeSaveGame(aBuffer);
    std::string aPath = gApp->mProfile->GetProfileDir(gApp->mProfile->mProfileName) + "\\" + aSavedGameName;
    return gApp->WriteBufferToFile(aPath, &aBuffer);
}

bool Board::SaveGame(Buffer &buffer)
{
    if (!mLightningStorms.empty() || mWantLevelup || mHyperspace != nullptr)
        return false;

    buffer.Clear();
    buffer.WriteLong(37803);    // Magic number
    buffer.WriteLong(11);       // Version
    buffer.WriteLong(1);
    buffer.WriteLong(mUpdateCnt);

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            buffer.WriteBoolean(aPiece != nullptr);
            if (aPiece == nullptr)
                continue;

            buffer.WriteLong(aPiece->mId);
            WriteFloat(buffer, aPiece->mX);
            WriteFloat(buffer, aPiece->mY);
            buffer.WriteLong(aPiece->mCreatedTick);
            WriteFloat(buffer, aPiece->mFallVelocity);
            WriteCurvedVal(buffer, aPiece->mScale);
            WriteCurvedVal(buffer, aPiece->mAlpha);
            WriteCurvedVal(buffer, aPiece->mSelectorAlpha);
            WriteFloat(buffer, aPiece->mRotPct);
            buffer.WriteBoolean(aPiece->mDestructing);
            buffer.WriteBoolean(aPiece->mIsExploding);
            buffer.WriteBoolean(aPiece->mCanMatch);
            buffer.WriteBoolean(aPiece->mTallied);
            buffer.WriteBoolean(aPiece->mCanDestroy);
            buffer.WriteBoolean(aPiece->mIsBulging);
            buffer.WriteShort(aPiece->mImmunityCount);
            buffer.WriteLong(aPiece->mMoveCreditId);
            buffer.WriteLong(aPiece->mLastMoveCreditId);
            buffer.WriteLong(aPiece->mMatchId);
            WriteCurvedVal(buffer, aPiece->mDestPct);
            buffer.WriteByte(aPiece->mDestCol);
            buffer.WriteByte(aPiece->mDestRow);
            buffer.WriteLong(aPiece->mChangedTick);
            buffer.WriteLong(aPiece->mSwapTick);
            buffer.WriteLong(aPiece->mLastActiveTick);
            buffer.WriteByte(aPiece->mLastColor);
            buffer.WriteByte(aPiece->mColor);
            buffer.WriteLong(aPiece->mFlags);
            buffer.WriteShort(aPiece->mExplodeDelay);
            buffer.WriteBoolean(aPiece->mSelected);
            buffer.WriteByte(aPiece->mCounter);
            buffer.WriteShort(aPiece->mCounterDelay);
            WriteFloat(buffer, aPiece->mShakeOfsX);
            WriteFloat(buffer, aPiece->mShakeOfsY);
            WriteFloat(buffer, aPiece->mShakeTime);
            WriteFloat(buffer, aPiece->mShakeScale);
            WriteFloat(buffer, aPiece->mShakeAngle);
            WriteFloat(buffer, aPiece->mSpinFrame);
            WriteFloat(buffer, aPiece->mSpinSpeed);
            WriteFloat(buffer, aPiece->mDestSpinSpeed);
            WriteFloat(buffer, aPiece->mSpinSpeedHoldTime);
        }
    }

    for (int i = 0; i < 8; i++)
        WriteFloat(buffer, mBumpVelocities[i]);
    for (int i = 0; i < 8; i++)
        buffer.WriteLong(mNextColumnCredit[i]);

    buffer.WriteString(mRand.Serialize());

    buffer.WriteShort((short)mSwapDataVector.size());
    for (int i = 0; i < (short)mSwapDataVector.size(); i++)
    {
        SwapData& aSwapData = mSwapDataVector[i];
        buffer.WriteLong(aSwapData.mPiece1 != nullptr ? aSwapData.mPiece1->mId : 0);
        buffer.WriteLong(aSwapData.mPiece2 != nullptr ? aSwapData.mPiece2->mId : 0);
        buffer.WriteByte(aSwapData.mSwapDir.mX);
        buffer.WriteByte(aSwapData.mSwapDir.mY);
        WriteCurvedVal(buffer, aSwapData.mSwapPct);
        WriteCurvedVal(buffer, aSwapData.mGemScale);
        buffer.WriteBoolean(aSwapData.mForwardSwap);
        buffer.WriteBoolean(aSwapData.mIgnore);
        buffer.WriteBoolean(aSwapData.mForceSwap);
    }

    buffer.WriteShort((short)mMoveDataVector.size());
    for (int i = 0; i < (short)mMoveDataVector.size(); i++)
    {
        const MoveData& aMoveData = mMoveDataVector[i];
        buffer.WriteLong(aMoveData.mUpdateCnt);
        buffer.WriteLong(aMoveData.mSelectedId);
        buffer.WriteByte(aMoveData.mSwappedRow);
        buffer.WriteByte(aMoveData.mSwappedCol);
        buffer.WriteLong(aMoveData.mMoveCreditId);
        for (int j = 0; j < NUM_GAME_STATS; j++)
            buffer.WriteLong(aMoveData.mStats[j]);
    }

    SaveQueuedMoves(buffer, mQueuedMoveVector);

    for (int i = 0; i < NUM_GAME_STATS; i++)
        buffer.WriteLong(mGameStats[i]);

    buffer.WriteLong(mPoints);
    buffer.WriteLong(mMoneyDisp);
    WriteFloat(buffer, mLevelBarPct);
    buffer.WriteLong(mLevelPointsTotal);
    buffer.WriteShort(mLevel);
    buffer.WriteShort(mPointMultiplier);
    buffer.WriteLong(mCurMoveCreditId);
    buffer.WriteLong(mCurMatchId);
    buffer.WriteLong(mGemFallDelay);
    buffer.WriteLong(mScrambleUsesLeft);
    buffer.WriteLong(mGameTicks);
    buffer.WriteLong(mIdleTicks);
    buffer.WriteLong(mLastMatchTick);
    buffer.WriteLong(mLastMatchTime);
    buffer.WriteLong(mMatchTallyCount);
    WriteCurvedVal(buffer, mSpeedModeFactor);
    buffer.WriteLong((int)mSpeedBonusAlpha);
    WriteFloat(buffer, mSpeedBonusAlpha);
    buffer.WriteUTF8String(mSpeedBonusText);
    WriteCurvedVal(buffer, mSpeedometerPopup);
    WriteCurvedVal(buffer, mSpeedometerGlow);
    WriteCurvedVal(buffer, mSpeedBonusDisp);
    WriteFloat(buffer, mSpeedNeedle);
    buffer.WriteLong(mSpeedBonusPoints);
    WriteFloat(buffer, (float)mSpeedBonusNum);
    buffer.WriteLong(mSpeedBonusCount);
    buffer.WriteLong(mSpeedBonusCountHighest);
    buffer.WriteLong(mSpeedBonusLastCount);
    for (int i = 0; i < 5; i++)
        buffer.WriteByte(mComboColors[i]);
    buffer.WriteByte(mComboCount);
    buffer.WriteByte(mComboLen);
    WriteFloat(buffer, mComboCountDisp);
    WriteCurvedVal(buffer, mComboFlashPct);
    buffer.WriteShort(mLastPlayerSwapColor);

    if (mUpdateCnt > 0)
        SaveReplayData(buffer, mWholeGameReplay);

    buffer.WriteLong(mNextPieceId);
    SaveGameExtra(buffer);
    return true;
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
    bool isBulging = false;

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && aPiece->mIsBulging)
            {
                isBulging = true;
                if (!aPiece->mScale.IncInVal())
                {
                    aPiece->mScale.SetConstant(1.0);
                    aPiece->mIsBulging = false;
                }
            }
        }
    }

    return isBulging;
}

void Board::DoUReplayUpdate()
{
    int aMatchSetCount = 0;
    int aMatchAccumX = 0;
    int aCascadeCount = 0;
    bool fromSwap = false;
    bool wasExploded = false;
    bool wasSmallExploded = false;
    int anExplodeAccumX = 0;
    int anExplodeCountX = 0;

    while (!mUReplayBuffer.AtEnd())
    {
        int aReadPos = mUReplayBuffer.mReadBitPos;

        // The top two bits of the command say how the time since the last one is stored
        uchar aCmd = mUReplayBuffer.ReadByte();
        int aTick = mUReplayLastTick;
        if (aCmd & 0x40)
            aTick += mUReplayBuffer.ReadShort();
        else if (aCmd & 0x80)
            aTick += mUReplayBuffer.ReadByte();
        aCmd &= 0x3F;

        if (mUpdateCnt < aTick)
        {
            mUReplayBuffer.mReadBitPos = aReadPos;
            break;
        }

        switch (aCmd)
        {
        case 0: // New piece
        {
            int aPos = mUReplayBuffer.ReadByte();
            Piece* aPiece = new Piece(this);
            uchar aType = mUReplayBuffer.ReadByte();
            aPiece->mFlags = aType == 1 ? 1 : DecodePieceFlags(aType);
            aPiece->mCol = aPos % 8;
            aPiece->mRow = aPos / 8;
            aPiece->mColor = mUReplayBuffer.ReadByte();
            aPiece->mX = (float)GetColX(aPiece->mCol);
            aPiece->mY = DecodeY(mUReplayBuffer.ReadShort());

            if (aPiece->mRow >= 8 || (uint)aPiece->mCol >= 8)
            {
                delete aPiece;
                break;
            }

            if (aPiece->IsFlagSet(Piece::PIECEFLAG_COIN))
            {
                gApp->PlaySample(SOUND_COIN_CREATED, 0, 0.1f, 0.0);
                aPiece->mCounter = 3;

                ParticleEffect* anEffect = new ParticleEffect(PIEFFECT_COINSPARKLE);
                anEffect->mPieceIdRel = aPiece->mId;
                anEffect->mDoubleSpeed = true;
                mPostFXManager->AddEffect(anEffect);
            }
            StartPieceEffect(aPiece);
            mBoard[aPiece->mRow][aPiece->mCol] = aPiece;
            break;
        }

        case 1: // Swap
        {
            int aSwapType = mUReplayBuffer.ReadByte();  // 0 start, 1 illegal, 2 and 3 finished
            Piece* aPiece1 = DecodePieceRef();
            Piece* aPiece2 = DecodePieceRef();

            if ((aSwapType == 2 || aSwapType == 1) && aPiece1 != nullptr && aPiece2 != nullptr)
            {
                std::swap(mBoard[aPiece1->mRow][aPiece1->mCol], mBoard[aPiece2->mRow][aPiece2->mCol]);
                std::swap(aPiece1->mCol, aPiece2->mCol);
                std::swap(aPiece1->mRow, aPiece2->mRow);
            }

            for (int i = 0; i < (int)mSwapDataVector.size(); i++)
            {
                SwapData& aSwapData = mSwapDataVector[i];
                if (aSwapData.mPiece1 != aPiece1 && aSwapData.mPiece2 != aPiece2)
                    continue;

                if (aSwapData.mPiece1 != nullptr)
                {
                    aSwapData.mPiece1->mX = (float)GetColX(aSwapData.mPiece1->mCol);
                    aSwapData.mPiece1->mY = (float)GetRowY(aSwapData.mPiece1->mRow);
                    aSwapData.mPiece1 = nullptr;
                }
                if (aSwapData.mPiece2 != nullptr)
                {
                    aSwapData.mPiece2->mX = (float)GetColX(aSwapData.mPiece2->mCol);
                    aSwapData.mPiece2->mY = (float)GetRowY(aSwapData.mPiece2->mRow);
                    aSwapData.mPiece2 = nullptr;
                }
                mSwapDataVector.erase(mSwapDataVector.begin() + i);
                i--;
            }

            if (aSwapType == 2 || aSwapType == 3 || aPiece1 == nullptr || aPiece2 == nullptr)
                break;

            gApp->PlaySample(aSwapType != 0 ? SOUND_BADMOVE : SOUND_START_ROTATE, 0, 1.0, 0.0);

            SwapData aSwapData;
            aSwapData.mPiece1 = aPiece1;
            aSwapData.mPiece2 = aPiece2;
            aSwapData.mSwapDir.mX = aPiece2->mCol - aPiece1->mCol;
            aSwapData.mSwapDir.mY = aPiece2->mRow - aPiece1->mRow;
            if (aSwapType != 0)
            {
                aSwapData.mSwapPct.SetCurve("b+-1,1,0.022222,1,#$)g B####    cObb3   z~LPQ");
                if (gIs3D)
                    aSwapData.mGemScale.SetCurve("b+-0.075,0.075,0.022222,1,P#FJ FP###    C~###    :PL=H");
                aSwapData.mForwardSwap = false;
            }
            else
            {
                aPiece1->mSelectorAlpha.SetCurve("b+0,1,0.066667,1,~###         ~#@yd");
                aSwapData.mSwapPct.SetCurve("b+-1,1,0.033333,1,~x:)    }Ppt+     $#LPQ");
                if (gIs3D)
                    aSwapData.mGemScale.SetCurve("b+-0.075,0.075,0.033333,1,P&X%     '~###    zPL=I");
                aSwapData.mSwapPct.mIncRate *= GetSwapSpeed();
                aSwapData.mGemScale.mIncRate *= GetSwapSpeed();
                aSwapData.mForwardSwap = true;
            }
            aSwapData.mIgnore = false;
            aSwapData.mForceSwap = false;
            mSwapDataVector.push_back(aSwapData);
            break;
        }

        case 2: // Match
        {
            std::vector<Piece*> aPieceVector;
            Piece* aSpecialPiece = nullptr;
            int aCommandAccumX = 0;

            uchar aBits = mUReplayBuffer.ReadByte();
            fromSwap = (aBits & 1) != 0;
            bool wasSwapped = (aBits & 2) != 0;
            if (!wasSwapped && mUReplayVersion >= 3)
                aCascadeCount = mUReplayBuffer.ReadByte();

            int aCount = mUReplayBuffer.ReadByte();
            for (int i = 0; i < aCount; i++)
            {
                uchar aRef = mUReplayBuffer.ReadByte();
                Piece* aPiece = aRef == 0xFF ? nullptr : mBoard[aRef >> 3][aRef & 7];
                aPiece->mX = (float)GetColX(aPiece->mCol);
                aPiece->mY = (float)GetRowY(aPiece->mRow);
                aCommandAccumX = (int)(aCommandAccumX + aPiece->mX);

                int aSpecialType = mUReplayBuffer.ReadByte();
                if (aPiece->IsFlagSet(Piece::PIECEFLAG_COIN))
                {
                    TallyCoin(aPiece);
                    aPiece->ClearFlag(Piece::PIECEFLAG_COIN);
                }
                aPieceVector.push_back(aPiece);

                if (aSpecialType != 0)
                {
                    if (aSpecialType == 1)
                        Flamify(aPiece);
                    else if (aSpecialType == 2)
                    {
                        if (!aPiece->IsFlagSet(Piece::PIECEFLAG_LASER))
                            Laserify(aPiece);
                    }
                    else if (aSpecialType == 3)
                        Hypercubeify(aPiece);
                    aSpecialPiece = aPiece;
                }
            }

            aMatchSetCount++;
            aMatchAccumX += aCommandAccumX / aCount;

            if (aBits & 4)
                break;

            if (aSpecialPiece != nullptr)
            {
                for (int i = 0; i < (int)aPieceVector.size(); i++)
                {
                    Piece* aPiece = aPieceVector[i];
                    if (aPiece == aSpecialPiece
                        || (aPiece->mFlags != 0 && !aPiece->IsFlagSet(Piece::PIECEFLAG_SKULL)))
                    {
                        continue;
                    }

                    aPiece->mScale.SetCurve("b+0,1,0.033333,1,~zL>         %]Bt(|#:M@");
                    aPiece->mScale.mIncRate *= GetMatchSpeed();
                    aPiece->mDestPct.SetCurve("b+0,1,0.033333,1,#.ht         ~~W[d");
                    aPiece->mDestPct.mIncRate *= GetMatchSpeed();
                    aPiece->mAlpha.SetCurve("b+0,1,0.033333,1,~r)6         H;?D,X#>3Z");
                    aPiece->mAlpha.mIncRate *= GetMatchSpeed();
                    aPiece->mDestCol = aSpecialPiece->mCol;
                    aPiece->mDestRow = aSpecialPiece->mRow;

                    if (aSpecialPiece->IsFlagSet(Piece::PIECEFLAG_FLAME))
                    {
                        int aDX = aSpecialPiece->mCol - aPiece->mCol;
                        int aDY = aSpecialPiece->mRow - aPiece->mRow;

                        PopAnimEffect* anEffect = new PopAnimEffect(POPANIM_FLAMEGEMCREATION);
                        anEffect->mPieceIdRel = aPiece->mId;
                        anEffect->mX = aPiece->mX + 64.0f;
                        anEffect->mY = aPiece->mY + 64.0f;
                        anEffect->mOverlay = true;
                        anEffect->mDoubleSpeed = true;

                        bool isFlipped;
                        if (aDX == 0)
                        {
                            anEffect->Play("smear vertical");
                            isFlipped = aDY < 0;
                        }
                        else
                        {
                            anEffect->Play("smear horizontal");
                            isFlipped = aDX < 0;
                        }
                        if (isFlipped)
                            anEffect->mAngle = SEXY_PI;
                        mPostFXManager->AddEffect(anEffect);
                    }
                }
            }
            else if ((aBits & 8) == 0)
            {
                for (int i = 0; i < (int)aPieceVector.size(); i++)
                {
                    Piece* aPiece = aPieceVector[i];
                    if (wasSwapped)
                        aPiece->mScale.SetCurve("b+1,1.2,0.333333,1,#+Ky         ~~###");
                    else
                    {
                        // Both branches use the same curve in the exe
                        if (WantBulgeCascades())
                            aPiece->mScale.SetCurve("b+1,1.22,0.033333,1,#+Kx      uw*7u   ,~###");
                        else
                            aPiece->mScale.SetCurve("b+1,1.22,0.033333,1,#+Kx      uw*7u   ,~###");
                    }
                    if (!gIs3D)
                        aPiece->mRotPct = 0.0f;
                    aPiece->mScale.mIncRate *= GetMatchSpeed();
                }
            }
            break;
        }

        case 3: // Points
        {
            int aX = (int)DecodeX(mUReplayBuffer.ReadShort());
            int aY = (int)DecodeY(mUReplayBuffer.ReadShort());
            int aPoints = mUReplayBuffer.ReadLong();
            Color aColor(mUReplayBuffer.ReadLong());
            int anId = mUReplayBuffer.ReadShort();
            bool usePointMultiplier = mUReplayBuffer.ReadBoolean();
            DoAddPoints(aX, aY, aPoints, aColor, anId, true, usePointMultiplier, -1);
            break;
        }

        case 4: // Delete piece
        {
            Piece* aPiece = DecodePieceRef();
            if (aPiece != nullptr)
                DeletePiece(aPiece);
            break;
        }

        case 5: // Drop part of a column
        {
            int aCol = mUReplayBuffer.ReadByte();
            int aRow = mUReplayBuffer.ReadByte();
            int aCount = mUReplayBuffer.ReadByte();
            for (int i = 0; i < aCount; i++)
            {
                Piece* aPiece = mBoard[aRow - i - 1][aCol];
                mBoard[aRow - i][aCol] = aPiece;
                if (aPiece != nullptr)
                    aPiece->mRow++;
            }
            mBoard[aRow - aCount][aCol] = nullptr;
            break;
        }

        case 6:
            mUReplayGameFlags = mUReplayBuffer.ReadByte();
            break;

        case 7:
            mUReplayTicksLeft = mUReplayBuffer.ReadShort();
            break;

        case 8: // Speed bonus
        {
            int aBonusCount = mUReplayBuffer.ReadByte();
            mSpeedBonusNum = mUReplayBuffer.ReadByte() / 255.0;
            if (aBonusCount == mSpeedBonusCount)
                break;

            if (aBonusCount <= 0)
            {
                mSpeedBonusLastCount = mSpeedBonusCount;
                mSpeedBonusDisp.SetCurve("b+0,1,0.003333,1,~###       +~###  @####X####");
                mSpeedBonusPointsScale.SetCurve("b+0,2,0.003333,1,P###  RF###  t`###    X####");
            }
            else
            {
                if (mSpeedBonusCount == 0)
                    mSpeedBonusDisp.SetCurve("b+0,1,0.05,1,####         ~~###");
                mSpeedBonusCountHighest = max(mSpeedBonusCountHighest, mSpeedBonusCount);
                mSpeedBonusPointsGlow.SetCurve("b+0,1,0.033333,1,#### ;I-7l        f####");
                mSpeedBonusPointsScale.SetCurve("b+1,2,0.033333,1,####  >4###       c####");
            }
            mSpeedBonusCount = aBonusCount;
            break;
        }

        case 9: // Blazing Speed
            mSpeedBonusDisp.SetCurve("b+0,1,0.05,1,####         ~~###");
            DoSpeedText(0);
            break;

        case 10: // Explosion
        {
            int aX = (int)DecodeX(mUReplayBuffer.ReadShort());
            float aY = DecodeY(mUReplayBuffer.ReadShort());
            anExplodeAccumX += aX;
            anExplodeCountX++;
            wasExploded = true;
            ExplodeAt(aX, (int)aY);
            break;
        }

        case 11: // Small explosion
        {
            wasSmallExploded = true;
            Piece* aPiece = DecodePieceRef();
            if (aPiece != nullptr)
                SmallExplodeAt(aPiece, aPiece->mX + 64.0f, aPiece->mY + 64.0f);
            break;
        }

        case 12: // Column bump
        {
            Piece* aPiece = DecodePieceRef();
            float aVelocity = (float)(mUReplayBuffer.ReadShort() / 25600.0 * 128.0);
            if (aPiece == nullptr)
                break;
            for (int aRow = 0; aRow <= aPiece->mRow; aRow++)
            {
                Piece* aBumped = GetPieceAtRowCol(aRow, aPiece->mCol);
                if (aBumped != nullptr)
                    aBumped->mFallVelocity = min(aBumped->mFallVelocity, aVelocity);
            }
            break;
        }

        case 13: // Point multiplier collected
        {
            Piece* aPiece = DecodePieceRef();
            if (aPiece != nullptr)
            {
                IncPointMult(aPiece);
                aPiece->ClearFlag(Piece::PIECEFLAG_POINT_MULTIPLIER);
                mPostFXManager->FreePieceEffect(aPiece->mId);
            }
            break;
        }

        case 14: // Star gem storm
        {
            Piece* aPiece = DecodePieceRef();
            if (aPiece != nullptr)
                mLightningStorms.push_back(new LightningStorm(this, aPiece, LightningStorm::STORM_BOTH));
            break;
        }

        case 15: // Hypercube storm
        {
            Piece* aPiece = DecodePieceRef();
            int aColor = mUReplayBuffer.ReadByte();
            if (aPiece != nullptr)
            {
                LightningStorm* aStorm = new LightningStorm(this, aPiece, LightningStorm::STORM_HYPERCUBE);
                aStorm->mColor = aColor;
                mLightningStorms.push_back(aStorm);
            }
            break;
        }

        case 16: // Hint
        {
            Piece* aPiece = DecodePieceRef();
            if (aPiece != nullptr)
            {
                aPiece->mHintScale.SetCurve("b+1,1.5,0.033333,1,#+Kx  >~###       c####");
                aPiece->mHintAlpha.SetCurve("b+0,1,0.006667,1,#### ;~###       O~### 9####");
                aPiece->mHintArrowPos.SetCurve("b+80,64,0.006667,1,####  &}### |####  #~### z####  &~###");
            }
            break;
        }

        case 17:
            DoGemCountPopup(mUReplayBuffer.ReadByte());
            break;

        case 18:
            DoCascadePopup(mUReplayBuffer.ReadByte());
            break;

        case 19: // Mystery gem
        {
            Piece* aPiece = DecodePieceRef();
            int aType = mUReplayBuffer.ReadByte();
            if (aPiece != nullptr)
            {
                aPiece->ClearFlag(Piece::PIECEFLAG_MYSTERY);
                if (aType == 1)
                    Flamify(aPiece);
                else if (aType == 2)
                    Laserify(aPiece);
                else if (aType == 3)
                    Hypercubeify(aPiece);
            }
            break;
        }

        case 20: // Collect every coin
            if (DecodePieceRef() != nullptr)
            {
                for (int aRow = 0; aRow < 8; aRow++)
                {
                    for (int aCol = 0; aCol < 8; aCol++)
                    {
                        Piece* aPiece = mBoard[aRow][aCol];
                        if (aPiece != nullptr && aPiece->IsFlagSet(Piece::PIECEFLAG_COIN))
                        {
                            TallyCoin(aPiece);
                            aPiece->ClearFlag(Piece::PIECEFLAG_COIN);
                        }
                    }
                }
            }
            break;

        case 21: // Scramble
        {
            DecodePieceRef();
            int aCount = mUReplayBuffer.ReadByte();
            std::vector<Piece*> aPieces;
            std::vector<Piece*> aSwapPieces;
            gApp->PlaySample(SOUND_SCRAMBLE, 0, 1.0, 0.0);

            for (int i = 0; i < aCount; i++)
            {
                uchar aRef = mUReplayBuffer.ReadByte();
                Piece* aPiece = aRef == 0xFF ? nullptr : mBoard[aRef >> 3][aRef & 7];
                aRef = mUReplayBuffer.ReadByte();
                Piece* aSwapPiece = aRef == 0xFF ? nullptr : mBoard[aRef >> 3][aRef & 7];
                if (aPiece != nullptr && aSwapPiece != nullptr)
                {
                    aPieces.push_back(aPiece);
                    aSwapPieces.push_back(aSwapPiece);
                    aPiece->mDestCol = aPiece->mCol;
                    aPiece->mDestRow = aPiece->mRow;
                    aPiece->mDestPct.SetCurve("b;0,1,0.02,1,~###         ~####");
                }
            }

            for (int i = 0; i < (int)aPieces.size(); i++)
            {
                Piece* aPiece = aPieces[i];
                Piece* aSwapPiece = aSwapPieces[i];
                std::swap(mBoard[aPiece->mRow][aPiece->mCol], mBoard[aSwapPiece->mRow][aSwapPiece->mCol]);
                std::swap(aPiece->mCol, aSwapPiece->mCol);
                std::swap(aPiece->mRow, aSwapPiece->mRow);
                std::swap(aPiece->mX, aSwapPiece->mX);
                std::swap(aPiece->mY, aSwapPiece->mY);
            }

            if (mScrambleUsesLeft > 1)
                mScrambleUsesLeft--;
            break;
        }
        }

        mUReplayLastTick = mUpdateCnt;
    }

    if ((mUReplayLastTick == 0 && mUReplayBuffer.AtEnd()) || mUpdateCnt == mUReplayTotalTicks)
        mInReplay = false;

    if (wasExploded)
    {
        if (anExplodeCountX > 0)
        {
            gApp->PlaySample(SOUND_PREBLAST, 0, 1.0, 0.0);
            int aPan = (int)((anExplodeAccumX / anExplodeCountX - 1036) / 512.0 * 800.0);
            gApp->PlaySample(SOUND_GEM_SHATTERS, aPan, 1.0, 0.0);
        }
        gApp->PlaySample(SOUND_BOMB_EXPLODE, 0, 1.0, 0.0);
    }
    else if (wasSmallExploded)
        gApp->PlaySample(SOUND_SMALL_EXPLODE, 0, 1.0, 0.0);

    Widget::Update();

    if (aMatchSetCount > 0)
    {
        int aPan = (int)((aMatchAccumX / aMatchSetCount - 972) / 512.0 * 800.0);
        if (aMatchSetCount > 1)
            gApp->PlaySample(SOUND_DOUBLESET, aPan, 1.0, 0.0);

        int aCombo = min(aCascadeCount + 1, 6);
        if (fromSwap && mSpeedBonusCount > 0)
        {
            const int aSpeedSounds[] =
            {
                SOUND_SPEEDMATCH1, SOUND_SPEEDMATCH2, SOUND_SPEEDMATCH3, SOUND_SPEEDMATCH4, SOUND_SPEEDMATCH5,
                SOUND_SPEEDMATCH6, SOUND_SPEEDMATCH7, SOUND_SPEEDMATCH8, SOUND_SPEEDMATCH9
            };
            int aSound = mSpeedBonusNum <= 0.01 ? aSpeedSounds[min(mSpeedBonusCount, 8)] : SOUND_FLAMESPEED1;
            gApp->PlaySample(aSound, aPan, 1.0, mSpeedBonusNum);
        }
        else
            gApp->PlaySample(SOUND_COMBO_1 + aCombo, aPan, 1.0, 0.0);
    }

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
    mGemScalarAlpha.IncInVal();     // Sic: twice, mCascadeScalarAlpha is skipped
    mBoostShowPct.IncInVal();
    mTimerInflate.IncInVal();

    if (mPointMultPosPct.CheckUpdatesFromEndThreshold(1))
        mPointMultTextMorph.SetCurve("b+0,1,0.02,1,####         ~~###");

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr)
                continue;

            if (!aPiece->mScale.IncInVal() && aPiece->mScale.GetOutVal() > 1.0)
                aPiece->mScale.SetCurve("b+0,1.2,0.05,1,~###         ~#Blc");
        }
    }

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            if (mBoard[aRow][aCol] != nullptr)
                mBoard[aRow][aCol]->mSelectorAlpha.IncInVal();
        }
    }

    // Pieces sliding towards mDestCol and mDestRow
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr || aPiece->mDestPct.GetOutVal() == 0.0)
                continue;

            double aPct = aPiece->mDestPct.GetOutVal();
            aPiece->mX = (float)(aPct * GetColX(aPiece->mDestCol) + (1.0 - aPct) * GetColX(aPiece->mCol));
            aPiece->mY = (float)(aPct * GetRowY(aPiece->mDestRow) + (1.0 - aPct) * GetRowY(aPiece->mRow));
        }
    }

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr)
                continue;

            aPiece->mDestPct.IncInVal();
            aPiece->mAlpha.IncInVal();
            aPiece->mHintAlpha.IncInVal();
            aPiece->mHintArrowPos.IncInVal();
            aPiece->mHintFlashScale.IncInVal();
            aPiece->mHintFlashAlpha.IncInVal();
        }
    }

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
        mFlameSound->SetVolume(GetPieceAlpha() * (aVolume * mAlpha.GetOutVal()));
    }

    mPreFXManager->Update();
    if (IsGameSuspended())
        return;

    PIEFFECT_LEVELBAR->Update();
    if (mSpeedBonusNum > 0.0)
        mSpeedFirePIEffect->Update();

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

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            if (mBoard[aRow][aCol] != nullptr)
                mBoard[aRow][aCol]->Update();
        }
    }

    UpdateBar();
    UpdateSwapping();
    UpdateFalling();
    UpdateLightning();
    UpdatePoints();

    if (mLightningStorms.empty() && mSpeedBonusFlameModePct > 0.0f)
        mSpeedBonusFlameModePct = max(mSpeedBonusFlameModePct - 0.00125f, 0.0f);
}

void Board::UpdateReplay()
{
    gGR->mIgnoreDraws = false;
    gGR->mRecordDraws = false;

    if (mRewinding)
    {
        mRewindRand.SRand(gApp->mUpdateCount / 3);

        // Step backwards through the recorded draws, faster the further there is to go
        int aRemaining = mPlaybackTimestamp - gGR->GetFirstOperationTimestamp();
        int aStep = min(aRemaining / 20, aRemaining / 100 + 2);
        mPlaybackTimestamp -= aStep;
        if (aStep <= 0)
            mPlaybackTimestamp--;

        if (gGR->GetLastOperationTimestamp() >= 0 && aRemaining > 0)
            gGR->mIgnoreDraws = true;
        else
        {
            if (mRewindSound != nullptr)
            {
                mRewindSound->Release();
                mRewindSound = nullptr;
            }
            mRewinding = false;
            mPlaybackTimestamp = mUpdateCnt;
            gGR->ClearOperationsFrom(0);
        }
        return;
    }

    if (mInReplay)
        mRewindRand.SRand(gApp->mUpdateCount / 7);

    int aRecordedTicks = mUpdateCnt - gGR->GetFirstOperationTimestamp();
    if (gGR->GetFirstOperationTimestamp() == -1)
        aRecordedTicks = 0;

    if (!IsBoardStill() && mReplayIgnoredMoves == 0 && (!mHasReplayData || aRecordedTicks < 500))
    {
        int aLastTimestamp = !gGR->mGraphicsOperations.empty() ? gGR->mGraphicsOperations.back().mTimestamp : -1;
        int aSinceLast = mUpdateCnt - aLastTimestamp;
        bool record = !(aSinceLast < 8 && (mSwapDataVector.empty() || aSinceLast < 4));

        gGR->mRecordDraws = record;
        gGR->mTimestamp = mUpdateCnt;
        gGR->ClearOperationsTo(mUpdateCnt - 500);
        if (!mMoveDataVector.empty())
            gGR->ClearOperationsTo(mMoveDataVector.back().mUpdateCnt - 1);
    }

    gGR->mIgnoreDraws = false;
    if (!mInReplay || !IsBoardStill() || !mQueuedMoveVector.empty())
        return;

    if (mIsWholeGameReplay)
    {
        if (mGameOverCount < 350)
            return;
    }
    else if (mReplayIgnoredMoves > 0 && !mIsOneMoveReplay)
    {
        // Fade out, restore the board from before the replay, then fade back in
        if (mReplayFadeout.GetOutVal() == 1.0)
        {
            LoadGame(mPreReplaySave, false);
            mReplayFadeout.SetCurve("b;0,1,0.01,1,~###         ~####");
        }
        else
        {
            if (mReplayFadeout.GetOutVal() == 0.0
                && (mReplayFadeout.GetInVal() == 0.0 || mReplayFadeout.GetInVal() == 1.0))
            {
                mReplayFadeout.SetCurve("b;0,1,0.01,1,####      C####   ^~###");
            }
            return;
        }
    }

    mInReplay = false;
    DisableUI(false);
}

Piece *Board::GetPieceById(int theId)
{
    PieceMap::iterator anItr = mPieceMap.find(theId);
    if (anItr == mPieceMap.end())
        return nullptr;

    return anItr->second;
}

void Board::UpdatePoints()
{
    if (mUpdateCnt % 4 != 0)
        return;

    // Roll the displayed numbers towards their targets
    if (mDispPoints < mPoints)
        mDispPoints = (int)((mPoints - mDispPoints) * 0.2 + 1.0 + mDispPoints);
    else if (mDispPoints > mPoints)
        mDispPoints = (int)((mPoints - mDispPoints) * 0.2 - 1.0 + mDispPoints);

    if (mMoneyDisp < mMoneyDispGoal)
    {
        mMoneyDisp = (int)((mMoneyDispGoal - mMoneyDisp) * 0.5 + 1.0 + mMoneyDisp);
        if (mMoneyDisp == mMoneyDispGoal)
            mCoinCatcherAppearing = false;
    }
}

void Board::SmallExplodeAt(Piece *thePiece, float theCenterX, float theCenterY, bool process, bool fromFlame)
{
    // process and fromFlame are constant-folded and do not show up in the exe
    if (WriteUReplayCmd(11))
        EncodePieceRef(thePiece);

    if (!thePiece->IsButton())
    {
        AddPoints((int)thePiece->mX, (int)thePiece->mY, 50, gAllGemColors[thePiece->mColor + 1],
                  thePiece->mMatchId, true, true, thePiece->mMoveCreditId);
    }

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_COIN) && !mInUReplay)
    {
        DeletePiece(thePiece);
        return;
    }

    int aXCenter = (int)(thePiece->mX + 64.0f);
    int aYCenter = (int)(thePiece->mY + 64.0f);
    float aDistVX = (aXCenter - theCenterX) * 0.01f;
    float aDistVY = (aYCenter - theCenterY) * 0.01f;
    if (aDistVX == 0.0f)
        aDistVY *= 2.0f;
    if (aDistVY == 0.0f)
        aDistVX *= 2.0f;

    for (int i = 0; i < 14; i++)
    {
        Effect* anEffect = new Effect(Effect::TYPE_STEAM);
        float anAngle = GetRandFloat() * SEXY_PI;
        float aSpeed = fabs(GetRandFloat()) * 2.0f;
        anEffect->mDX = cos(anAngle) * aSpeed + aDistVX;
        anEffect->mDY = sin(anAngle) * aSpeed + aDistVY;
        anEffect->mX = cos(anAngle) * 24.0f * fabs(GetRandFloat()) + aXCenter;
        anEffect->mY = sin(anAngle) * 24.0f * fabs(GetRandFloat()) + aYCenter;
        anEffect->mColor = gAllGemColors[thePiece->mColor + 1];
        anEffect->mDScale = 0.02f;
        anEffect->mIsAdditive = false;
        anEffect->mScale = fabs(GetRandFloat()) + 0.1f;
        mPostFXManager->AddEffect(anEffect);
    }

    for (int i = 0; i < 25; i++)
    {
        Effect* anEffect = new Effect(Effect::TYPE_GEM_SHARD);
        anEffect->mColor = gAllGemColors[thePiece->mColor + 1];

        int aDist = S(i * (int)((i + 120) / 120.0));
        float anAngle = (Rand() % 100) / 800.0f + i * 0.503f;
        float aSpeed = fabs(GetRandFloat()) * 1.2f + 1.2f;
        anEffect->mDX = cos(anAngle) * aSpeed + aDistVX;
        anEffect->mDY = sin(anAngle) * aSpeed - 2.0f + aDistVY;

        if (aDistVX == 0.0f && aDistVY == 0.0f)
        {
            float anOffset = aDist * -1.2f;
            anEffect->mX = (aXCenter - (int)(anEffect->mDX * anOffset)) + 14.0f;
            anEffect->mY = (aYCenter - (int)(anEffect->mDY * anOffset)) + 10.0f;
        }
        else
        {
            anAngle = GetRandFloat() * 3.14159f;
            float aRadius = (float)(int)(S(48) * GetRandFloat());
            anEffect->mX = (float)(aXCenter + (int)(cos(anAngle) * aRadius));
            anEffect->mY = (float)(aYCenter + (int)(sin(anAngle) * aRadius));
            anAngle = atan2f(anEffect->mY - theCenterY, anEffect->mX - theCenterX) + GetRandFloat() * 0.3f;
            aSpeed = fabs(GetRandFloat()) + 3.5f;
            anEffect->mDX = cos(anAngle) * aSpeed;
            anEffect->mDY = sin(anAngle) * aSpeed - 2.0f;
            anEffect->mDecel = GetRandFloat() * 0.005f + 0.98f;
        }

        anEffect->mAngle = anAngle;
        anEffect->mDAngle = GetRandFloat() * 0.05f;
        anEffect->mGravity = 0.06f;
        anEffect->mValue[0] = GetRandFloat() * SEXY_PI * 2.0f;
        anEffect->mValue[1] = GetRandFloat() * SEXY_PI * 2.0f;
        anEffect->mValue[2] = (fabs(GetRandFloat()) * 3.0f + 1.0f) * 0.045f;
        anEffect->mValue[3] = (fabs(GetRandFloat()) * 3.0f + 1.0f) * 0.045f;
        anEffect->mDAlpha = (fabs(GetRandFloat()) * 2.0f + 4.0f) * -0.0025f;
        mPostFXManager->AddEffect(anEffect);
    }

    for (int i = 0; i < 14; i++)
    {
        Effect* anEffect = new Effect(Effect::TYPE_STEAM);
        float anAngle = (i * SEXY_PI + i * SEXY_PI) / 20.0f;
        float aSpeed = fabs(GetRandFloat()) * 5.75f + 0.5f;
        anEffect->mDX = cos(anAngle) * aSpeed + aDistVX;
        anEffect->mDY = sin(anAngle) * aSpeed + aDistVY;
        anEffect->mX = cos(anAngle) * 25.0f * fabs(GetRandFloat()) + aXCenter;
        anEffect->mY = sin(anAngle) * 25.0f * fabs(GetRandFloat()) + aYCenter;
        anEffect->mIsAdditive = false;
        anEffect->mScale = 0.5f;
        anEffect->mDScale = 0.005f;
        anEffect->mValue[1] = (1.0f - fabs(GetRandFloat() * 0.5f)) * anEffect->mValue[1];
        anEffect->mColor = Color(128, 128, 128);
        mPostFXManager->AddEffect(anEffect);
    }

    if (thePiece->mElectrocutePercent > 0.0f)
    {
        for (int i = 0; i < 15; i++)
        {
            Effect* anEffect = new Effect(Effect::TYPE_FRUIT_SPARK);
            float aSpeed = fabs(GetRandFloat()) * 2.0f + 1.0f;
            float anAngle = GetRandFloat() * SEXY_PI;
            anEffect->mScale = GetRandFloat() * 0.5f + 1.0f;
            anEffect->mDX = cos(anAngle) * aSpeed;
            anEffect->mDY = sin(anAngle) * aSpeed;
            anEffect->mX = thePiece->mX + 64.0f + cos(anAngle) * 128.0f * 0.5f;
            anEffect->mY = thePiece->mY + 64.0f + sin(anAngle) * 128.0f * 0.5f;
            anEffect->mIsAdditive = true;
            anEffect->mAlpha = 1.0f;
            anEffect->mDAlpha = -0.005f;
            anEffect->mGravity = 0.0f;
            mPostFXManager->AddEffect(anEffect);
        }

        DistortEffect* aHeatwave = mPostFXManager->AddHeatwave(thePiece->mX + 64.0f, thePiece->mY + 64.0f, 0.8f);
        aHeatwave->mTexturePos.SetCurve("b+0,1,0.02,1,#.<_         ~~Vf1");
        aHeatwave->mRadius.SetCurve("b+0,175,0.02,1,#59{         ~~###");
        aHeatwave->mIntensity.SetCurve("b+0,1,0.02,1,####  >~###       c####");
    }

    if (!mInUReplay)
    {
        thePiece->mIsExploding = true;
        DeletePiece(thePiece);
    }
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
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr || !aPiece->IsFlagSet(Piece::PIECEFLAG_MYSTERY))
                continue;

            aPiece->ClearFlag(Piece::PIECEFLAG_MYSTERY);

            int aType = 0;
            switch (mRand.Next() % 3)
            {
            case 0:
                aType = 1;
                Flamify(aPiece);
                break;
            case 1:
                aType = 3;
                Hypercubeify(aPiece);
                break;
            case 2:
                aType = 2;
                Laserify(aPiece);
                break;
            }

            if (WriteUReplayCmd(19))
            {
                EncodePieceRef(aPiece);
                mUReplayBuffer.WriteByte(aType);
            }
            break;  // Only one mystery gem per row
        }
    }
}

void Board::FlipHeldSwaps()
{
    for (int i = 0; i < (int)mSwapDataVector.size(); i++)
    {
        SwapData& aSwapData = mSwapDataVector[i];
        Piece* aPiece1 = aSwapData.mPiece1;
        Piece* aPiece2 = aSwapData.mPiece2;
        if (!aSwapData.mHoldingSwap || aPiece1 == nullptr || aPiece2 == nullptr)
            continue;

        std::swap(aPiece1->mCol, aPiece2->mCol);
        std::swap(aPiece1->mRow, aPiece2->mRow);
        mBoard[aPiece1->mRow][aPiece1->mCol] = aPiece1;
        mBoard[aPiece2->mRow][aPiece2->mCol] = aPiece2;
        aSwapData.mSwapDir.mX = -aSwapData.mSwapDir.mX;
        aSwapData.mSwapDir.mY = -aSwapData.mSwapDir.mY;
    }
}

// Colours of the match score popups, indexed by mColor + 1
static const Color gPointColorsArr[9] =
{
    Color(255, 255, 255), Color(255, 153, 153), Color(255, 255, 255), Color(64, 255, 64),
    Color(255, 255, 64), Color(255, 64, 255), Color(255, 181, 145), Color(64, 128, 255),
    Color(64, 64, 64)
};

// Returns 0 if nothing matched, 1 if something did and 2 if the match has to wait
int Board::FindSets(bool fromUpdateSwapping, Piece *thePiece1, Piece *thePiece2)
{
    int aFoundCount = 0;
    int aFoundChains = 0;
    int aCumSetX = 0;
    bool needsDelay = false;

    std::set<Piece*> aBulgeTriggerPieceSet;
    std::set<Piece*> aDelayingPieceSet;
    std::set<Piece*> aTallyPieceSet;
    std::vector<MatchSet> aMatchedSets;
    std::set<int> aMoveCreditSet;
    std::map<Piece*, std::pair<int, Piece*> > aDeferPowerupMap;   // piece -> (match size, fallback piece)
    std::set<Piece*> aDeferLaserSet;
    std::vector<Piece*> aDeferExplodeVector;

    // Pass 0 scans the columns for runs, pass 1 scans the rows
    for (int aPass = 0; aPass < 2; aPass++)
    {
        for (int aLine = 0; aLine < 8; aLine++)
        {
            int aMatchCount = 0;
            int aLastType = -1;
            int aFirstRow = 0;
            int aFirstCol = 0;
            int aLastRow = 0;
            int aLastCol = 0;
            bool runHasDelayed = false;

            for (int aPos = 0; aPos < 8; aPos++)
            {
                int aRow = aPass != 0 ? aLine : aPos;
                int aCol = aPass != 0 ? aPos : aLine;
                Piece* aPiece = mBoard[aRow][aCol];
                int aCurType = -1;

                bool isDelayed = true;
                if ((aPiece != nullptr && IsPieceStill(aPiece)) || aTallyPieceSet.count(aPiece) != 0)
                    isDelayed = aDelayingPieceSet.count(aPiece) != 0;

                if (aPiece != nullptr)
                {
                    bool isEligible = aPiece->mScale.mRamp != CurvedVal::RAMP_CURVEDATA
                        && !IsPieceSwapping(aPiece, false, true) && aPiece->mCanMatch
                        && aPiece->mExplodeDelay == 0 && aPiece->mDestPct.GetOutVal() == 0.0
                        && !aPiece->IsFlagSet(Piece::PIECEFLAG_MYSTERY);

                    if (isEligible || aTallyPieceSet.count(aPiece) != 0)
                    {
                        aCurType = aPiece->mChangedTick == mUpdateCnt ? aPiece->mLastColor : aPiece->mColor;
                        if (aCurType == aLastType && aCurType != -1)
                        {
                            runHasDelayed |= isDelayed;
                            aMatchCount++;
                            aLastRow = aRow;
                            aLastCol = aCol;
                            if (aPos != 7)
                                continue;
                        }
                    }
                }

                if (aMatchCount >= 3)
                {
                    MatchSet aMatchSet;
                    aMatchSet.mMatchId = mCurMoveCreditId++;
                    aMatchSet.mExplosionCount = 0;

                    int aMoveCreditId = -1;
                    int aLastMoveCreditId = -1;
                    bool needsSettling = false;
                    bool isSwapMatch = false;
                    bool deferPowerups = false;

                    for (int r = aFirstRow; r <= aLastRow; r++)
                    {
                        for (int c = aFirstCol; c <= aLastCol; c++)
                        {
                            Piece* aSetPiece = mBoard[r][c];
                            if (aSetPiece == nullptr)
                                continue;

                            deferPowerups |= aBulgeTriggerPieceSet.count(aSetPiece) != 0;

                            static const int anOffsets[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
                            int aCrossCount = 0;
                            bool crossIsMoving = false;
                            for (int k = 0; k < 4; k++)
                            {
                                for (int aDist = 1; aDist < 8; aDist++)
                                {
                                    int r2 = aSetPiece->mRow + anOffsets[k][0] * aDist;
                                    int c2 = aSetPiece->mCol + anOffsets[k][1] * aDist;
                                    if ((uint)r2 > 7 || (uint)c2 > 7)
                                        break;

                                    Piece* anOther = mBoard[r2][c2];
                                    if (anOther == nullptr || anOther->mColor != aSetPiece->mColor)
                                        break;

                                    bool isMoving = !IsPieceStill(anOther)
                                        && anOther->mScale.mRamp != CurvedVal::RAMP_CURVEDATA
                                        && !IsPieceSwapping(anOther, false, true) && anOther->mCanMatch
                                        && anOther->mExplodeDelay == 0 && anOther->mDestPct.GetOutVal() == 0.0
                                        && !anOther->IsFlagSet(Piece::PIECEFLAG_MYSTERY);

                                    if (k / 2 == aPass)
                                        needsSettling |= isMoving;
                                    else
                                    {
                                        aCrossCount++;
                                        crossIsMoving |= isMoving;
                                    }
                                }
                            }
                            needsSettling |= aCrossCount >= 2 && crossIsMoving;

                            if (aSetPiece->mColor == aLastType)
                            {
                                isSwapMatch |= aSetPiece->mSwapTick == mUpdateCnt;
                                aMatchSet.mPieces.push_back(aSetPiece);
                            }
                            aMoveCreditId = max(aMoveCreditId, aSetPiece->mMoveCreditId);
                            aLastMoveCreditId = max(aLastMoveCreditId, aSetPiece->mLastMoveCreditId);
                        }
                    }

                    if (aMoveCreditId == -1)
                        aMoveCreditId = aLastMoveCreditId;
                    aMatchSet.mMoveCreditId = aMoveCreditId;

                    if (runHasDelayed || needsSettling)
                    {
                        needsDelay = true;
                        for (int r = aFirstRow; r <= aLastRow; r++)
                        {
                            for (int c = aFirstCol; c <= aLastCol; c++)
                            {
                                Piece* aSetPiece = mBoard[r][c];
                                if (aSetPiece != nullptr)
                                {
                                    aSetPiece->mMoveCreditId = aMoveCreditId;
                                    aDelayingPieceSet.insert(aSetPiece);
                                }
                            }
                        }
                    }
                    else
                    {
                        aFoundCount++;
                        if (!isSwapMatch)
                            aFoundChains++;

                        std::vector<Piece*> aPowerupCandidates;
                        std::vector<Piece*> aNewestCandidates;
                        int aNewestTick = 0;
                        bool matchedCombo = false;

                        for (int r = aFirstRow; r <= aLastRow; r++)
                        {
                            for (int c = aFirstCol; c <= aLastCol; c++)
                            {
                                Piece* aSetPiece = mBoard[r][c];
                                if (aSetPiece == nullptr || !aSetPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
                                    continue;

                                if (WriteUReplayCmd(13))
                                    EncodePieceRef(aSetPiece);
                                IncPointMult(aSetPiece);
                                aSetPiece->ClearFlag(Piece::PIECEFLAG_POINT_MULTIPLIER);
                                mPostFXManager->FreePieceEffect(aSetPiece->mId);
                            }
                        }

                        for (int r = aFirstRow; r <= aLastRow; r++)
                        {
                            for (int c = aFirstCol; c <= aLastCol; c++)
                            {
                                Piece* aSetPiece = mBoard[r][c];
                                if (aSetPiece == nullptr)
                                    continue;

                                aSetPiece->mMatchId = aMatchSet.mMatchId;
                                aSetPiece->mMoveCreditId = aMoveCreditId;
                                if (aSetPiece->IsFlagSet(Piece::PIECEFLAG_COIN))
                                {
                                    TallyCoin(aSetPiece);
                                    aSetPiece->ClearFlag(Piece::PIECEFLAG_COIN);
                                }
                                if (!matchedCombo)
                                    matchedCombo = ComboProcess(aSetPiece->mColor);
                                if (aSetPiece->IsFlagSet(Piece::PIECEFLAG_FLAME))
                                {
                                    aDeferExplodeVector.push_back(aSetPiece);
                                    aMatchSet.mExplosionCount++;
                                }

                                bool changedThisTick = aSetPiece->mChangedTick == mUpdateCnt;
                                if (aSetPiece->IsFlagSet(Piece::PIECEFLAG_LASER) && !changedThisTick)
                                {
                                    // An existing star gem goes off
                                    if (FindStormIdxFor(aSetPiece) == -1)
                                    {
                                        AddToStat(4, 1, aMoveCreditId, true);
                                        LightningStorm* aStorm = new LightningStorm(this, aSetPiece,
                                            mFullLaser ? LightningStorm::STORM_BOTH : LightningStorm::STORM_SHORT);
                                        mLightningStorms.push_back(aStorm);
                                        EncodeLightningStorm(aStorm);
                                    }
                                }
                                else if (!changedThisTick)
                                {
                                    // Shrink the gem away
                                    bool isPlain = aSetPiece->mFlags == 0 || aSetPiece->IsFlagSet(Piece::PIECEFLAG_FRAGMENT);
                                    if (isSwapMatch)
                                        aSetPiece->mScale.SetCurve("b+1,1.2,0.333333,1,#+Ky         ~~###");
                                    else if (WantBulgeCascades())
                                        aSetPiece->mScale.SetCurve("b+1,1.22,0.033333,1,#+Kx      uw*7u   ,~###");
                                    else
                                        aSetPiece->mScale.SetCurve("b+1,1.22,0.066667,1,#+Kx      uw*7t   ,~###");

                                    if (!gIs3D)
                                        aSetPiece->mRotPct = 0.0f;
                                    aSetPiece->mScale.mIncRate *= GetMatchSpeed();
                                    aSetPiece->mChangedTick = mUpdateCnt;
                                    aSetPiece->mLastColor = aSetPiece->mColor;
                                    aTallyPieceSet.insert(aSetPiece);

                                    if (isPlain)
                                    {
                                        if (aSetPiece->mLastActiveTick > aNewestTick)
                                        {
                                            aNewestTick = aSetPiece->mLastActiveTick;
                                            aNewestCandidates.clear();
                                        }
                                        if (aSetPiece->mLastActiveTick == aNewestTick)
                                            aNewestCandidates.push_back(aSetPiece);
                                        aPowerupCandidates.push_back(aSetPiece);
                                    }
                                }
                                else if ((uint)aSetPiece->mColor <= 6
                                         && (aSetPiece->mFlags == 0 || aSetPiece->IsFlagSet(Piece::PIECEFLAG_FLAME)))
                                {
                                    // Already matched in the other direction, so make a star gem here
                                    if (AllowPowerups())
                                    {
                                        if (WantsTutorial(3))
                                        {
                                            DeferTutorialDialog(3, aSetPiece);
                                            deferPowerups = true;
                                        }
                                        else if (!deferPowerups)
                                        {
                                            aSetPiece->mScale.SetConstant(1.0);
                                            aSetPiece->mChangedTick = mUpdateCnt;
                                            aTallyPieceSet.erase(aSetPiece);
                                            aSetPiece->mMoveCreditId = aMoveCreditId;
                                            aDeferLaserSet.insert(aSetPiece);
                                        }
                                    }
                                    else
                                    {
                                        Coinify(aSetPiece);
                                        aSetPiece->mScale.SetConstant(1.0);
                                    }
                                }
                            }
                        }

                        if (!aPowerupCandidates.empty())
                        {
                            // Prefer the most recently moved gem, then one in the middle of a crossing line
                            Piece* aPowerupPiece = aNewestCandidates[aNewestCandidates.size() / 2];
                            for (int i = 0; i < (int)aPowerupCandidates.size(); i++)
                            {
                                Piece* aCandidate = aPowerupCandidates[i];
                                Piece* aNext = aPass != 0
                                    ? GetPieceAtRowCol(aCandidate->mRow + 1, aCandidate->mCol)
                                    : GetPieceAtRowCol(aCandidate->mRow, aCandidate->mCol + 1);
                                Piece* aPrev = aPass != 0
                                    ? GetPieceAtRowCol(aCandidate->mRow - 1, aCandidate->mCol)
                                    : GetPieceAtRowCol(aCandidate->mRow, aCandidate->mCol - 1);
                                if (aNext != nullptr && aNext->mColor == aCandidate->mColor
                                    && aPrev != nullptr && aPrev->mColor == aCandidate->mColor)
                                {
                                    aPowerupPiece = aCandidate;
                                }
                            }

                            // A second gem next to it, used if the first turns out to be taken
                            int aPieceRow = aPowerupPiece->mRow;
                            int aPieceCol = aPowerupPiece->mCol;
                            int aDistFirst = max(abs(aFirstRow - aPieceRow), abs(aFirstCol - aPieceCol));
                            int aDistLast = max(abs(aLastRow - aPieceRow), abs(aLastCol - aPieceCol));
                            Piece* aSecondPiece = nullptr;
                            for (int n = 1; n <= 2; n++)
                            {
                                if (aDistFirst <= aDistLast)
                                {
                                    aSecondPiece = aPass == 0
                                        ? GetPieceAtRowCol(min(aLastRow, aPieceRow + n), aPieceCol)
                                        : GetPieceAtRowCol(aPieceRow, min(aLastCol, aPieceCol + n));
                                }
                                else
                                {
                                    aSecondPiece = aPass == 0
                                        ? GetPieceAtRowCol(max(aFirstRow, aPieceRow - n), aPieceCol)
                                        : GetPieceAtRowCol(aPieceRow, max(aFirstCol, aPieceCol - n));
                                }
                                if (aSecondPiece != nullptr && aSecondPiece->mFlags == 0)
                                    break;
                            }

                            bool createdPowerup = false;
                            if (AllowPowerups())
                            {
                                bool wantHypercube = aMatchCount >= 5
                                    && !aPowerupPiece->IsFlagSet(Piece::PIECEFLAG_LASER)
                                    && aBulgeTriggerPieceSet.count(aPowerupPiece) == 0;
                                int aTutorial = wantHypercube ? 4 : 2;

                                if (wantHypercube || aMatchCount >= 4)
                                {
                                    if (WantsTutorial(aTutorial))
                                    {
                                        DeferTutorialDialog(aTutorial, aPowerupPiece);
                                        deferPowerups = true;
                                    }
                                    else if (!deferPowerups)
                                    {
                                        aPowerupPiece->mMoveCreditId = aMoveCreditId;
                                        if (aSecondPiece != nullptr)
                                            aSecondPiece->mMoveCreditId = aMoveCreditId;
                                        aDeferPowerupMap.insert(std::make_pair(aPowerupPiece,
                                            std::make_pair(aMatchCount, aSecondPiece)));
                                        createdPowerup = true;
                                    }
                                }
                            }

                            if (aMatchCount == 3 && MatchThree(aPowerupPiece))
                            {
                                aTallyPieceSet.erase(aPowerupPiece);
                                aPowerupPiece->mScale.SetConstant(1.0);
                                createdPowerup = true;
                            }

                            if (mWantNewCoin || (!AllowPowerups() && aMatchCount > 3))
                            {
                                if (createdPowerup)
                                {
                                    // Find another gem in the set to turn into the coin
                                    int aCount = (int)aPowerupCandidates.size();
                                    for (int j = aCount / 2 - 1; j < aCount * 1.5 - 1.0; j++)
                                    {
                                        Piece* aCoinPiece = aPowerupCandidates[(j + aCount) % aCount];
                                        if (aCoinPiece != aPowerupPiece)
                                        {
                                            aTallyPieceSet.erase(aCoinPiece);
                                            Coinify(aCoinPiece);
                                            aCoinPiece->mScale.SetConstant(1.0);
                                            break;
                                        }
                                    }
                                }
                                else
                                {
                                    aTallyPieceSet.erase(aPowerupPiece);
                                    Coinify(aPowerupPiece);
                                    aPowerupPiece->mScale.SetConstant(1.0);
                                }
                                mWantNewCoin = false;
                            }
                        }

                        if (deferPowerups)
                        {
                            for (int r = aFirstRow; r <= aLastRow; r++)
                            {
                                for (int c = aFirstCol; c <= aLastCol; c++)
                                {
                                    Piece* aSetPiece = mBoard[r][c];
                                    if (aSetPiece != nullptr)
                                    {
                                        aBulgeTriggerPieceSet.insert(aSetPiece);
                                        aDeferLaserSet.erase(aSetPiece);
                                    }
                                }
                            }
                        }

                        aMatchedSets.push_back(aMatchSet);
                    }
                }

                // Start a new run at this cell
                aLastType = aCurType;
                aMatchCount = 1;
                runHasDelayed = isDelayed;
                aFirstRow = aLastRow = aRow;
                aFirstCol = aLastCol = aCol;
            }
        }
    }

    for (int i = 0; i < (int)aDeferExplodeVector.size(); i++)
    {
        aDeferExplodeVector[i]->mExplodeDelay = 1;
        aDeferExplodeVector[i]->mScale.SetConstant(1.0);
    }

    for (std::set<Piece*>::iterator anItr = aDeferLaserSet.begin(); anItr != aDeferLaserSet.end(); ++anItr)
    {
        Piece* aPiece = *anItr;
        if (aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME))
        {
            aPiece->mExplodeDelay = 1;
            aPiece->ClearFlags();
        }

        bool allowLaser = AllowLaserGems();
        AddToStat(2, 1, aPiece->mMoveCreditId, true);
        if (allowLaser)
        {
            AddToStat(9, 1, aPiece->mMoveCreditId, true);
            Laserify(aPiece);
        }
        else
        {
            AddToStat(8, 1, aPiece->mMoveCreditId, true);
            Flamify(aPiece);
        }
    }

    for (std::map<Piece*, std::pair<int, Piece*> >::iterator anItr = aDeferPowerupMap.begin();
         anItr != aDeferPowerupMap.end(); ++anItr)
    {
        Piece* aPiece = anItr->first;
        if (aPiece->IsFlagSet(Piece::PIECEFLAG_LASER))
            aPiece = anItr->second.second;

        if (aPiece == nullptr || aPiece->mFlags != 0 || aBulgeTriggerPieceSet.count(aPiece) != 0)
            continue;

        aTallyPieceSet.erase(aPiece);
        if (anItr->second.first <= 4)
        {
            Flamify(aPiece);
            AddToStat(2, 1, aPiece->mMoveCreditId, true);
            AddToStat(8, 1, aPiece->mMoveCreditId, true);
        }
        else
        {
            AddToStat(2, 1, aPiece->mMoveCreditId, true);
            AddToStat(10, 1, aPiece->mMoveCreditId, true);
            Hypercubeify(aPiece);
            aPiece->mScale.SetConstant(1.0);
        }

        aPiece->mChangedTick = mUpdateCnt;
        if (aPiece->mColor != -1)
            aPiece->mLastColor = aPiece->mColor;
        aPiece->mScale.SetConstant(1.0);
    }

    bool wantMatchSound = false;
    for (int s = 0; s < (int)aMatchedSets.size(); s++)
    {
        MatchSet& aMatchSet = aMatchedSets[s];
        int aSize = (int)aMatchSet.mPieces.size();

        Piece* aSpecialPiece = nullptr;
        bool hasLaser = false;
        bool wasBulgeTriggered = false;
        bool wasSwapped = false;
        int aTotalX = 0;
        int aTotalY = 0;

        for (int i = 0; i < aSize; i++)
        {
            Piece* aPiece = aMatchSet.mPieces[i];
            wasSwapped |= aPiece->mSwapTick == mUpdateCnt;
            aTotalX += (int)aPiece->mX;
            aTotalY += (int)aPiece->mY;

            bool isSpecial = aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME)
                || aPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE) || aPiece->IsFlagSet(Piece::PIECEFLAG_LASER);
            if (isSpecial && !aPiece->mDestructing && aTallyPieceSet.count(aPiece) == 0)
                aSpecialPiece = aPiece;
            if (aPiece->IsFlagSet(Piece::PIECEFLAG_LASER) && aPiece->mChangedTick != mUpdateCnt)
                hasLaser = true;
            if (aBulgeTriggerPieceSet.count(aPiece) != 0)
                wasBulgeTriggered = true;

            // A supernova only counts as one special gem
            if (aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME) && aPiece->IsFlagSet(Piece::PIECEFLAG_LASER)
                && GetMoveStat(aPiece->mMoveCreditId, 12, 0) == 0)
            {
                AddToStat(8, -1, aPiece->mMoveCreditId, true);
                AddToStat(9, -1, aPiece->mMoveCreditId, true);
            }
        }

        if (WriteUReplayCmd(2))
        {
            uchar aBits = fromUpdateSwapping ? 1 : 0;
            if (wasSwapped)
                aBits |= 2;
            if (wasBulgeTriggered)
                aBits |= 4;
            if (hasLaser)
                aBits |= 8;
            mUReplayBuffer.WriteByte(aBits);
            if (!wasSwapped)
                mUReplayBuffer.WriteByte(GetMaxMovesStat(18));
            mUReplayBuffer.WriteByte(aSize);

            for (int i = 0; i < aSize; i++)
            {
                Piece* aPiece = aMatchSet.mPieces[i];
                EncodePieceRef(aPiece);

                uchar aType = 0;
                bool isSpecial = aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME)
                    || aPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE) || aPiece->IsFlagSet(Piece::PIECEFLAG_LASER);
                if (isSpecial && !aPiece->mDestructing && aTallyPieceSet.count(aPiece) == 0)
                    aType = aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME) ? 1 : EncodePieceFlags(aPiece->mFlags);
                mUReplayBuffer.WriteByte(aType);
            }
        }

        if (fromUpdateSwapping && mSpeedBonusFlameModePct > 0.0f)
        {
            // In Blazing Speed the most recently swapped gem explodes
            Piece* aSwappedPiece = nullptr;
            int aNewestSwap = 0;
            for (int i = 0; i < aSize; i++)
            {
                if (aMatchSet.mPieces[i]->mSwapTick > aNewestSwap)
                {
                    aSwappedPiece = aMatchSet.mPieces[i];
                    aNewestSwap = aSwappedPiece->mSwapTick;
                }
            }
            if (aSwappedPiece != nullptr)
            {
                aSwappedPiece->SetFlag(Piece::PIECEFLAG_INFERNO_SWAP, true);
                AddToStat(7, 1, -1, true);
                aSwappedPiece->mExplodeDelay = 1;
            }
        }

        if (!wasBulgeTriggered)
        {
            wantMatchSound = true;
            if (hasLaser)
            {
                for (int i = 0; i < aSize; i++)
                {
                    aMatchSet.mPieces[i]->mScale.SetConstant(1.0);
                    aMatchSet.mPieces[i]->mCanMatch = false;
                }
            }
            else if (aSpecialPiece != nullptr)
            {
                // The other gems slide into the special gem
                for (int i = 0; i < aSize; i++)
                {
                    Piece* aPiece = aMatchSet.mPieces[i];
                    if (aPiece == aSpecialPiece
                        || (aPiece->mFlags != 0 && !aPiece->IsFlagSet(Piece::PIECEFLAG_SKULL)))
                    {
                        continue;
                    }

                    aPiece->mScale.SetCurve("b+0,1,0.033333,1,~zL>         %]Bt(|#:M@");
                    aPiece->mScale.mIncRate *= GetMatchSpeed();
                    aPiece->mDestPct.SetCurve("b+0,1,0.033333,1,#.ht         ~~W[d");
                    aPiece->mDestPct.mIncRate *= GetMatchSpeed();
                    aPiece->mAlpha.SetCurve("b+0,1,0.033333,1,~r)6         H;?D,X#>3Z");
                    aPiece->mAlpha.mIncRate *= GetMatchSpeed();
                    aPiece->mDestCol = aSpecialPiece->mCol;
                    aPiece->mDestRow = aSpecialPiece->mRow;

                    if (aSpecialPiece->IsFlagSet(Piece::PIECEFLAG_FLAME))
                    {
                        int aDX = aSpecialPiece->mCol - aPiece->mCol;
                        int aDY = aSpecialPiece->mRow - aPiece->mRow;

                        PopAnimEffect* anEffect = new PopAnimEffect(POPANIM_FLAMEGEMCREATION);
                        anEffect->mPieceIdRel = aPiece->mId;
                        anEffect->mX = aPiece->mX + 64.0f;
                        anEffect->mY = aPiece->mY + 64.0f;
                        anEffect->mOverlay = true;
                        anEffect->mDoubleSpeed = true;

                        bool isFlipped;
                        if (aDX == 0)
                        {
                            anEffect->Play("smear vertical");
                            isFlipped = aDY < 0;
                        }
                        else
                        {
                            anEffect->Play("smear horizontal");
                            isFlipped = aDX < 0;
                        }
                        if (isFlipped)
                            anEffect->mAngle = SEXY_PI;
                        mPostFXManager->AddEffect(anEffect);
                    }
                }
            }

            int anAvgX = aTotalX / aSize;
            int anAvgY = aTotalY / aSize;
            aCumSetX += anAvgX;

            int aMoveCreditId = aMatchSet.mMoveCreditId;
            AddToStat(17, 1, aMoveCreditId, true);
            int aMoveMatches = max(GetMoveStat(aMoveCreditId, 17, 0), 1);
            int aPoints = 50 * (aMoveMatches + aSize - 3);
            if (aSize >= 5)
                aPoints += 350 * (aSize - 4);

            AddPoints(anAvgX + 64, anAvgY + 56, aPoints,
                      gPointColorsArr[aMatchSet.mPieces[0]->mColor + 1], aMatchSet.mMatchId,
                      true, true, aMoveCreditId);
            MaxStat(15, aSize, aMoveCreditId);
            aMoveCreditSet.insert(aMoveCreditId);
        }
        else
        {
            for (int i = 0; i < aSize; i++)
            {
                Piece* aPiece = aMatchSet.mPieces[i];
                aPiece->mScale.SetCurve("b+0,2,0.006667,1,PzL;  >l### ~H### P`### qK### fV###ZP###");
                aPiece->mIsBulging = true;
                aPiece->mExplodeDelay = 0;

                int aStormIdx = FindStormIdxFor(aPiece);
                if (aStormIdx != -1)
                {
                    delete mLightningStorms[aStormIdx];
                    mLightningStorms.erase(mLightningStorms.begin() + aStormIdx);
                }
                aTallyPieceSet.erase(aPiece);
            }
        }
    }

    if (!aMatchedSets.empty())
        ProcessMatches(aMatchedSets);

    if (wantMatchSound)
    {
        int aPan = (int)((aCumSetX / aFoundCount - 972) / 512.0 * 800.0);
        if (aFoundCount > 1)
            gApp->PlaySample(SOUND_DOUBLESET, aPan, 1.0, 0.0);

        int aCombo = GetMaxMovesStat(18) + 1;
        aCombo = aFoundChains != 0 ? min(aCombo, 6) : 1;

        if (fromUpdateSwapping && mSpeedBonusCount > 0)
        {
            const int aSpeedSounds[] =
            {
                SOUND_SPEEDMATCH1, SOUND_SPEEDMATCH2, SOUND_SPEEDMATCH3, SOUND_SPEEDMATCH4, SOUND_SPEEDMATCH5,
                SOUND_SPEEDMATCH6, SOUND_SPEEDMATCH7, SOUND_SPEEDMATCH8, SOUND_SPEEDMATCH9
            };
            int aSound = mSpeedBonusNum <= 0.01 ? aSpeedSounds[min(mSpeedBonusCount, 8)] : SOUND_FLAMESPEED1;
            gApp->PlaySample(aSound, aPan, 1.0, mSpeedBonusNum);
        }
        else
            gApp->PlaySample(SOUND_COMBO_1 + aCombo, aPan, 1.0, 0.0);

        for (std::set<int>::iterator anItr = aMoveCreditSet.begin(); anItr != aMoveCreditSet.end(); ++anItr)
            AddToStat(18, 1, *anItr, true);
    }

    for (std::set<Piece*>::iterator anItr = aTallyPieceSet.begin(); anItr != aTallyPieceSet.end(); ++anItr)
        TallyPiece(*anItr);

    if (needsDelay && fromUpdateSwapping
        && (aDelayingPieceSet.count(thePiece1) != 0 || aDelayingPieceSet.count(thePiece2) != 0))
    {
        return 2;
    }

    return aFoundCount > 0 ? 1 : 0;
}

void Board::UpdateMoveData()
{
    int aReplayMoves = 0;
    int aKeptReplayMoves = 0;

    for (int i = 0; i < (int)mMoveDataVector.size(); i++)
    {
        const MoveData& aMoveData = mMoveDataVector[i];
        if (aMoveData.mPartOfReplay)
            aReplayMoves++;

        bool aStillActive = !mLightningStorms.empty();
        if (!aStillActive)
        {
            for (int aRow = 0; aRow < 8; aRow++)
            {
                for (int aCol = 0; aCol < 8; aCol++)
                {
                    Piece* aPiece = mBoard[aRow][aCol];
                    if (aPiece == nullptr || aPiece->mMoveCreditId != aMoveData.mMoveCreditId)
                        continue;

                    if (IsPieceStill(aPiece))
                    {
                        aPiece->mLastMoveCreditId = aPiece->mMoveCreditId;
                        aPiece->mMoveCreditId = -1;
                        aPiece->mLastActiveTick = 0;
                    }
                    else
                        aStillActive = true;
                }
            }

            for (int aCol = 0; aCol < 8; aCol++)
            {
                if (mNextColumnCredit[aCol] == aMoveData.mMoveCreditId)
                    aStillActive = true;
            }
        }

        if (aStillActive)
        {
            if (aMoveData.mPartOfReplay)
                aKeptReplayMoves++;
        }
        else
        {
            mMoveDataVector.erase(mMoveDataVector.begin() + i);
            i--;
        }
    }

    // Offer the replay once its last move has settled
    if (aReplayMoves == 1 && aKeptReplayMoves == 0)
    {
        mReplayWidgetShowPct.SetCurve("b;0,1,0.02,1,####         ~~###");
        gApp->PlaySample(SOUND_REPLAY_POPUP, 0, 1.0, 0.0);
        if (!mInReplay)
            mReplayIgnoredMoves = 0;
    }
}

void Board::UpdateSwapping()
{
    for (int i = 0; i < (int)mSwapDataVector.size(); i++)
    {
        SwapData& aSwapData = mSwapDataVector[i];
        aSwapData.mGemScale.IncInVal();
        bool isDone = !aSwapData.mSwapPct.IncInVal();

        int aCenterY = (aSwapData.mSwapDir.mY * 128) / 2 + aSwapData.mPiece1->mRow * 128 + 75;
        int aCenterX = (aSwapData.mSwapDir.mX * 128) / 2 + aSwapData.mPiece1->mCol * 128 + 524;
        aSwapData.mPiece1->mX = aCenterX - aSwapData.mSwapPct.GetOutVal() * aSwapData.mSwapDir.mX * 128.0 * 0.5;
        aSwapData.mPiece1->mY = aCenterY - aSwapData.mSwapPct.GetOutVal() * aSwapData.mSwapDir.mY * 128.0 * 0.5;
        if (aSwapData.mPiece2 != nullptr)
        {
            aSwapData.mPiece2->mX = aSwapData.mSwapPct.GetOutVal() * aSwapData.mSwapDir.mX * 128.0 * 0.5 + aCenterX;
            aSwapData.mPiece2->mY = aSwapData.mSwapPct.GetOutVal() * aSwapData.mSwapDir.mY * 128.0 * 0.5 + aCenterY;
        }

        if (!isDone)
            continue;

        if (WriteUReplayCmd(1))
        {
            mUReplayBuffer.WriteByte(aSwapData.mForwardSwap ? 2 : 3);
            EncodePieceRef(aSwapData.mPiece1);
            EncodePieceRef(aSwapData.mPiece2);
        }

        if (aSwapData.mForwardSwap && !mInUReplay)
        {
            bool isForced = aSwapData.mForceSwap || ForceSwaps();
            int aSwapCol = aSwapData.mSwapDir.mX + aSwapData.mPiece1->mCol;
            int aSwapRow = aSwapData.mSwapDir.mY + aSwapData.mPiece1->mRow;
            bool isMatch = false;
            int aPass = 0;

            // Pass 0 swaps the board and tests it, pass 1 swaps it back
            for (;;)
            {
                Piece* aPiece1 = aSwapData.mPiece1;
                Piece* aPiece2 = aSwapData.mPiece2;
                if (aPiece2 != nullptr)
                {
                    std::swap(aPiece1->mCol, aPiece2->mCol);
                    std::swap(aPiece1->mRow, aPiece2->mRow);
                    mBoard[aPiece1->mRow][aPiece1->mCol] = aPiece1;
                    mBoard[aPiece2->mRow][aPiece2->mCol] = aPiece2;
                }
                else
                {
                    std::swap(aPiece1->mCol, aSwapCol);
                    std::swap(aPiece1->mRow, aSwapRow);
                    mBoard[aPiece1->mRow][aPiece1->mCol] = aPiece1;
                    mBoard[aSwapRow][aSwapCol] = nullptr;
                }

                aSwapData.mIgnore = aPass == 0;
                aPiece1->mSwapTick = mUpdateCnt;
                if (aPiece2 != nullptr)
                    aPiece2->mSwapTick = mUpdateCnt;
                mLastComboCount = mComboCount;
                if (aPass == 1)
                    break;

                int aSets = FindSets(true, aPiece1, aPiece2);
                if (aSets != 0 || isForced)
                {
                    if (aSets != 2)
                    {
                        if (aSets != 0)
                        {
                            MatchMade(&aSwapData);
                            isMatch = true;
                        }
                        break;
                    }
                    aSwapData.mHoldingSwap = true;
                }
                else
                {
                    if (WriteUReplayCmd(1))
                    {
                        mUReplayBuffer.WriteByte(1);
                        EncodePieceRef(aSwapData.mPiece1);
                        EncodePieceRef(aSwapData.mPiece2);
                    }

                    AddToStat(6, 1, -1, true);
                    SwapFailed(&aSwapData);
                    gApp->PlaySample(SOUND_BADMOVE, 0, 1.0, 0.0);
                    aSwapData.mHoldingSwap = false;
                    aSwapData.mForwardSwap = false;
                    aSwapData.mSwapPct.SetCurve("b+-1,1,0.022222,1,#$)h B####    cObb4   z~LPQ");
                    if (gIs3D)
                        aSwapData.mGemScale.SetCurve("b+-0.075,0.075,0.022222,1,P#FJ FP###    C~###    :PL=H");
                    aSwapData.mIgnore = false;
                }

                isDone = false;
                aPass++;
            }

            if (isForced && !isMatch)
                DecrementAllDoomGems();

            if (aPass == 0)
            {
                if (mLastComboCount == mComboCount && aSwapData.mPiece1->mColor == mLastPlayerSwapColor)
                    ComboFailed();
                AddToStat(6, 1, -1, true);
                AddToStat(11, 1, -1, true);
                SwapSucceeded(&aSwapData);
            }
        }

        if (isDone && !mInUReplay)
        {
            mSwapDataVector.erase(mSwapDataVector.begin() + i);
            i--;
        }
    }
}

bool Board::IsBoardStill()
{
    if (mSettlingDelay != 0)
        return false;

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && !IsPieceStill(aPiece))
                return false;
        }
    }

    return !HasSet(nullptr) && mLightningStorms.empty();
}

void Board::ExplodeAt(int theX, int theY)
{
    gExplodeCount = 0;
    gShardCount = 0;

    if (WriteUReplayCmd(10))
    {
        mUReplayBuffer.WriteShort(EncodeX((float)theX));
        mUReplayBuffer.WriteShort(EncodeY((float)theY));
    }

    BumpColumns(theX, theY, 1.0f);

    Piece* aPiece = GetPieceAt(theX, theY);
    int aChainReactionCount = 0;
    if (aPiece != nullptr)
        aChainReactionCount = GetMoveStat(aPiece->mMoveCreditId, 3, 0);

    ExplodeAtHelper(theX, theY);

    PopAnimEffect* anEffect = new PopAnimEffect(POPANIM_FLAMEGEMEXPLODE);
    anEffect->mOverlay = true;
    anEffect->mDoubleSpeed = true;
    anEffect->mX = (float)theX;
    anEffect->mY = (float)theY;
    anEffect->mScale = 2.0f;
    anEffect->Play();
    mPostFXManager->AddEffect(anEffect);

    if (!mIsOneMoveReplay)
        mPostFXManager->AddHeatwave((float)theX, (float)theY, aChainReactionCount + 1.0f);
}

void Board::EncodeLightningStorm(LightningStorm *theLightningStorm)
{
    if (theLightningStorm->mStormType == LightningStorm::STORM_BOTH)
    {
        if (WriteUReplayCmd(14))
            EncodePieceRef(GetPieceById(theLightningStorm->mElectrocuterId));
    }
    else if (theLightningStorm->mStormType == LightningStorm::STORM_HYPERCUBE && WriteUReplayCmd(15))
    {
        EncodePieceRef(GetPieceById(theLightningStorm->mElectrocuterId));
        mUReplayBuffer.WriteByte(theLightningStorm->mColor);
    }
}

void Board::AddToStat(int theStatNum, int theNumber, int theMoveCreditId, bool addToProfile)
{
    mGameStats[theStatNum] += theNumber;
    if (!mIsWholeGameReplay && !mInReplay && addToProfile)
        gApp->mProfile->mStats[theStatNum] += theNumber;

    if (theMoveCreditId != -1)
    {
        for (int i = 0; i < (int)mMoveDataVector.size(); i++)
        {
            if (mMoveDataVector[i].mMoveCreditId == theMoveCreditId)
                mMoveDataVector[i].mStats[theStatNum] += theNumber;
        }
    }
}

bool Board::TriggerSpecial(Piece *theSrc, Piece *thePiece)
{
    if (thePiece->mDestructing)
        return false;

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_FLAME))
    {
        thePiece->mExplodeDelay = 1;
        return true;
    }

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE) && FindStormIdxFor(thePiece) == -1)
    {
        int aColor;
        if (theSrc != nullptr)
        {
            aColor = theSrc->mColor;
            if (aColor == -1)
                aColor = theSrc->mLastColor;
        }
        else
        {
            aColor = thePiece->mLastColor;
            if (aColor == -1)
                aColor = mRand.Next() % 7;
        }

        DoHypercube(thePiece, aColor);
        return true;
    }

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_LASER) && FindStormIdxFor(thePiece) == -1)
    {
        AddToStat(4, 1, thePiece->mMoveCreditId, true);
        thePiece->mDestructing = true;
        LightningStorm* aStorm = new LightningStorm(this, thePiece, LightningStorm::STORM_BOTH);
        mLightningStorms.push_back(aStorm);
        EncodeLightningStorm(aStorm);
        return true;
    }

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
    {
        thePiece->mDestructing = true;
        thePiece->mExplodeDelay = 1;
        return true;
    }

    return false;
}

void Board::CheckForTutorialDialogs()
{
    if (gApp->GetDialog(DIALOG_TUTORIAL) != nullptr)
        return;

    while (!mDeferredTutorialVector.empty())
    {
        if (mTimeExpired)
        {
            mDeferredTutorialVector.clear();
            return;
        }

        DeferredTutorial& aTutorial = mDeferredTutorialVector.front();
        if (GetPieceById(aTutorial.mPieceId) == nullptr)
        {
            // The piece is gone, so allow this tutorial to be shown again later
            int aMask = ~(1 << aTutorial.mTutorialFlag);
            mTutorialFlags &= aMask;
            if (!mIsWholeGameReplay)
                gApp->mProfile->mTutorialFlags &= aMask;
            mDeferredTutorialVector.erase(mDeferredTutorialVector.begin());
            continue;
        }

        std::wstring aHeader;
        std::wstring aText;
        switch (aTutorial.mTutorialFlag)
        {
        case 2:
            aHeader = gSexyAppBase->GetString("FLAME GEM", L"FLAME GEM");
            aText = gSexyAppBase->GetString(
                "You made a ^007700^FLAME GEM^000000^ by matching 4 gems in a row. Match it for an explosion!",
                L"You made a ^007700^FLAME GEM^000000^ by matching 4 gems in a row. Match it for an explosion!");
            break;
        case 3:
            aHeader = gSexyAppBase->GetString("STAR GEM", L"STAR GEM");
            aText = gSexyAppBase->GetString(
                "You made a ^007700^STAR GEM^000000^ by creating\ntwo intersecting matches!",
                L"You made a ^007700^STAR GEM^000000^ by creating\ntwo intersecting matches!");
            break;
        case 4:
            aHeader = gSexyAppBase->GetString("HYPERCUBE", L"HYPERCUBE");
            aText = gSexyAppBase->GetString(
                "You made a ^007700^HYPERCUBE^000000^ by matching 5 gems in a row. Swap it to trigger!",
                L"You made a ^007700^HYPERCUBE^000000^ by matching 5 gems in a row. Swap it to trigger!");
            break;
        case 5:
            aHeader = gSexyAppBase->GetString("MULTIPLIER GEM", L"MULTIPLIER GEM");
            aText = gSexyAppBase->GetString(
                "You have received a ^007700^MULTIPLIER GEM^000000^! Match it to multiply your score for the rest of the game.",
                L"You have received a ^007700^MULTIPLIER GEM^000000^! Match it to multiply your score for the rest of the game.");
            break;
        case 9:
            aHeader = gSexyAppBase->GetString("COIN", L"COIN");
            aText = gSexyAppBase->GetString(
                "You have received a ^007700^COIN^000000^! Collect them to buy Boosts to power you up!",
                L"You have received a ^007700^COIN^000000^! Collect them to buy Boosts to power you up!");
            break;
        }

        HintDialog* aDialog = new HintDialog(aHeader, aText);
        gApp->AddDialog(DIALOG_TUTORIAL, aDialog);
        aDialog->mFlushPriority = 1;

        // Place the hint above gems in the lower half of the board and below the others
        Piece* aPiece = GetPieceById(aTutorial.mPieceId);
        if (aPiece != nullptr)
        {
            int aX = S(1036) - aDialog->mWidth / 2;
            if (aPiece->mRow >= 4)
                aDialog->Move(aX, (int)(S(aPiece->mY - S(15)) - aDialog->mHeight));
            else
                aDialog->Move(aX, (int)S(aPiece->mY + 128.0f + 15.0f));
        }

        mTutorialPieceIrisPct.SetCurve("b;0,1,0.028571,1,####         ~~###");
        return;
    }
}

void Board::UpdateLightning()
{
    mBoardDarken = max(mBoardDarken - 0.02f, 0.0f);
    if (!mLightningStorms.empty())
        mBoardDarken = min(mBoardDarken + 0.05f, 1.0f);

    int aWantDelay = 0;

    for (int aStormIdx = 0; aStormIdx < (int)mLightningStorms.size();)
    {
        LightningStorm* aStorm = mLightningStorms[aStormIdx];
        aStorm->Update();
        bool doDelete = false;

        if (aStorm->mStormType <= LightningStorm::STORM_FLAMING)
        {
            bool isStormOver = true;
            int aSpread = aStorm->mStormType == LightningStorm::STORM_FLAMING ? 1 : 0;

            // Entry 0 is the piece that started the storm
            for (int i = 1; i < (int)aStorm->mPieceIds.size();)
            {
                Piece* aPiece = GetPieceById(aStorm->mPieceIds[i]);
                if (aPiece == nullptr || !aPiece->mCanDestroy)
                {
                    i++;
                    continue;
                }

                aPiece->mElectrocutePercent += 0.015f;
                if (aPiece->mElectrocutePercent < 1.0f)
                {
                    isStormOver = false;
                    i++;
                    continue;
                }

                Piece* aSrcPiece = GetPieceById(aStorm->mElectrocuterId);
                if (!aPiece->mDestructing)
                {
                    aPiece->mMoveCreditId = max(aPiece->mMoveCreditId, aStorm->mMoveCreditId);
                    aPiece->mMatchId = aStorm->mMatchId;
                    if (aPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
                        aPiece->mExplodeDelay = 5;
                    else if (!TriggerSpecial(aSrcPiece, aPiece) && !aPiece->mDestructing)
                        aPiece->mExplodeDelay = 1;
                }
                aStorm->mPieceIds.erase(aStorm->mPieceIds.begin() + i);
            }

            aStorm->mTimer -= 0.01f;
            if (aStorm->mTimer <= 0.0f)
            {
                aStorm->mTimer = 0.1f;

                int aOffsets[64][2] =
                {
                    {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {-1, -1}, {-1, 1}, {1, -1}, {1, 1}
                };
                int anOffsetStart = 0;
                int anOffsetEnd = 4;
                if (aStorm->mStormType == LightningStorm::STORM_HORZ)
                    anOffsetEnd = 2;
                if (aStorm->mStormType == LightningStorm::STORM_VERT)
                    anOffsetStart = 2;
                if (aStorm->mStormType == LightningStorm::STORM_STAR)
                    anOffsetEnd = 8;
                if (aStorm->mStormType == LightningStorm::STORM_SCREEN)
                {
                    // The ring of cells at the current distance
                    int aDist = min(aStorm->mDist, 7);
                    int aCount = 0;
                    for (int x = -aDist; x <= aDist; x++)
                    {
                        aOffsets[aCount][0] = x;
                        aOffsets[aCount++][1] = -aDist;
                        aOffsets[aCount][0] = x;
                        aOffsets[aCount++][1] = aDist;
                    }
                    for (int y = 1 - aDist; y <= aDist - 1; y++)
                    {
                        aOffsets[aCount][0] = -aDist;
                        aOffsets[aCount++][1] = y;
                        aOffsets[aCount][0] = aDist;
                        aOffsets[aCount++][1] = y;
                    }
                    anOffsetEnd = aCount;
                }

                for (int anOffset = anOffsetStart; anOffset < anOffsetEnd; anOffset++)
                {
                    for (int aSub = -aSpread; aSub <= aSpread; aSub++)
                    {
                        int aDirX = aOffsets[anOffset][0];
                        int aDirY = aOffsets[anOffset][1];
                        int aDist = aStorm->mStormType == LightningStorm::STORM_SCREEN ? 1 : aStorm->mDist;
                        int aX = aStorm->mCX + (aSub * aDirY + aDist * aDirX) * 128;
                        int aY = aStorm->mCY + (aSub * aDirX + aDist * aDirY) * 128;

                        Piece* aPiece = GetPieceAt(aX, aY);
                        if (aDist > aStorm->mStormLength || (uint)(aX - 524) > 1023 || (uint)(aY - 75) > 1023
                            || aPiece == nullptr || aPiece->mDestructing)
                        {
                            continue;
                        }

                        bool isClaimed = false;
                        for (int s = 0; s < (int)mLightningStorms.size(); s++)
                        {
                            for (int p = 0; p < (int)mLightningStorms[s]->mPieceIds.size(); p++)
                            {
                                if (mLightningStorms[s]->mPieceIds[p] == aPiece->mId)
                                    isClaimed = true;
                            }
                        }
                        if (isClaimed)
                            continue;

                        isStormOver = false;
                        if (aPiece->mElectrocutePercent != 0.0f)
                            continue;

                        aStorm->mPieceIds.push_back(aPiece->mId);
                        aPiece->mElectrocutePercent = 0.01f;

                        float anAbsX = (float)abs(aDirX);
                        float anAbsY = (float)abs(aDirY);
                        for (int i = 0; i < 20; i++)
                        {
                            Effect* anEffect = new Effect(Effect::TYPE_SPARKLE_SHARD);
                            anEffect->mX = GetRandFloat() * anAbsX * 128.0f / 3.0f + aX;
                            anEffect->mY = GetRandFloat() * anAbsY * 128.0f / 3.0f + aY;
                            anEffect->mDX = (float)(int)(GetRandFloat() * (anAbsY + 0.5f) * 10.0f);
                            anEffect->mDY = (float)(int)(GetRandFloat() * (anAbsX + 0.5f) * 10.0f);
                            mPostFXManager->AddEffect(anEffect);
                        }

                        aPiece->mShakeScale = min(max(aPiece->mElectrocutePercent, aPiece->mShakeScale), 1.0f);
                    }
                }

                if (aStorm->mDist == 0 && !gApp->mIgnoreSound && gApp->mSoundManager != nullptr)
                {
                    SoundInstance* aSound = gApp->mSoundManager->GetSoundInstance(SOUND_ELECTRO_EXPLODE);
                    if (aSound != nullptr)
                    {
                        aSound->SetVolume(1.0);
                        aSound->SetPan(0);
                        aSound->AdjustPitch(0.0);
                        aSound->Play(false, true);
                    }
                }

                if (++aStorm->mDist >= aStorm->mStormLength && isStormOver)
                {
                    mComboBonusSlowdownPct = 1.0f;
                    Piece* aPiece = GetPieceById(aStorm->mPieceIds[0]);
                    if (aPiece != nullptr)
                    {
                        aPiece->ClearFlag(Piece::PIECEFLAG_LASER);
                        if (aPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE))
                            TriggerSpecial(aPiece, aPiece);
                        else
                            aPiece->mExplodeDelay = 1;
                    }

                    aStorm->mHoldDelay -= 0.25f;
                    for (int aRow = 0; aRow < 8; aRow++)
                    {
                        for (int aCol = 0; aCol < 8; aCol++)
                        {
                            if (mBoard[aRow][aCol] != nullptr)
                                mBoard[aRow][aCol]->mFallVelocity = 0.0f;
                        }
                    }
                    if (aStorm->mHoldDelay <= 0.0f)
                        doDelete = true;
                }
            }
        }

        if ((aStorm->mDoneDelay > 0 && --aStorm->mDoneDelay == 0) || doDelete)
        {
            // The exe does not delete the storm here
            mLightningStorms.erase(mLightningStorms.begin() + aStormIdx);
            if (mLightningStorms.empty() && !mInUReplay)
                FillInBlanks(true);
        }
        else
        {
            if (aStorm->mUpdateCnt < aWantDelay)
                return;
            aWantDelay += 25;
            aStormIdx++;
        }
    }
}


void Board::UpdateCountPopups()
{
    int aGemCount = GetTotalMovesStat(2);
    if (aGemCount >= 10 && aGemCount > mGemCountValueCheck)
    {
        DoGemCountPopup(aGemCount);
        if (WriteUReplayCmd(17))
            mUReplayBuffer.WriteByte(min(aGemCount, 255));
    }

    if (aGemCount == 0 || aGemCount > mGemCountValueCheck)
        mGemCountValueCheck = aGemCount;
    else if (aGemCount < mGemCountValueCheck - 4)
        mGemCountValueCheck = aGemCount + 4;

    int aCascadeCount = GetMaxMovesStat(18);
    if (aCascadeCount >= 3 && aCascadeCount > mCascadeCountValueCheck)
    {
        DoCascadePopup(aCascadeCount);
        if (WriteUReplayCmd(18))
            mUReplayBuffer.WriteByte(aCascadeCount);
    }
    mCascadeCountValueCheck = aCascadeCount;
}


void Board::UpdateBar()
{
    float aLevelPct = GetLevelPct();
    float aDiff = aLevelPct - mLevelBarPct;
    if (aDiff <= 0.0f)
        mLevelBarPct = max(aDiff * 0.05f + mLevelBarPct - 0.0001f, aLevelPct);
    else
        mLevelBarPct = min(aDiff * 0.025f + mLevelBarPct + 0.0005f, aLevelPct);

    if (mTimeSlider != nullptr && !mTimeSlider->mIsDown && mSliderSetTicks == -1 && aLevelPct != mTimeSlider->mVal)
        mTimeSlider->SetValue(aLevelPct);

    int aHeight = IMAGE_INGAMEUI_BOTTOM_FRAME_BACK->GetCelHeight();
    float aWidth = (float)IMAGE_INGAMEUI_BOTTOM_FRAME_BACK->GetCelWidth();
    PILayer* aLayer = PIEFFECT_LEVELBAR->GetLayer(0);
    for (int i = 0; i < 2; i++)
    {
        PIEmitterInstanceDef* aDef = aLayer->GetEmitter(i)->mEmitterInstanceDef;
        aDef->mPoints[0].mValuePoint2DVector[0].mValue.mX = 0.0;
        aDef->mPoints[0].mValuePoint2DVector[0].mValue.mY = aHeight / 2;
        aDef->mPoints[1].mValuePoint2DVector[0].mValue.mX = aWidth * mLevelBarPct;
        aDef->mPoints[1].mValuePoint2DVector[0].mValue.mY = aHeight / 2;
    }

    CheckLevelBar();

#ifdef FIX_UNTIMED
    if (GetTimeLimit() == 0)
        return;
#endif

    if (GetTicksLeft() < 1000 && !mLevelBarWarning.IsInitialized())
    {
        mLevelBarWarning.SetCurve("b;0,1,0.02,1,####    {~###     &####");
        mLevelBarWarning.SetMode(1);
    }
}

void Board::EncodeSpeedBonus()
{
    if (WriteUReplayCmd(8))
    {
        mUReplayBuffer.WriteByte(mSpeedBonusCount);
        mUReplayBuffer.WriteByte((uchar)(min(max(mSpeedBonusNum, 0.0), 1.0) * 255.0));
    }
}

void Board::RemoveFromPieceMap(int theId)
{
    PieceMap::iterator anItr = mPieceMap.find(theId);
    if (anItr != mPieceMap.end())
        mPieceMap.erase(anItr);
}

bool Board::WriteUReplayCmd(int theCmd)
{
    if (mInUReplay || !WantsWholeGameReplay())
        return false;

    // The top two bits say how the time since the last command is stored
    int aDelta = mUpdateCnt - mUReplayLastTick;
    uchar aCmd = theCmd;
    if (aDelta > 255)
        aCmd |= 0x40;
    else if (aDelta > 0)
        aCmd |= 0x80;

    mUReplayBuffer.WriteByte(aCmd);
    if (aDelta > 255)
        mUReplayBuffer.WriteShort(aDelta);
    else if (aDelta > 0)
        mUReplayBuffer.WriteByte(aDelta);

    mUReplayLastTick = mUpdateCnt;
    return true;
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
    if (mLevelCompleteCount != 0 || mGameOverCount != 0 || GetTicksLeft() == 0)
        return false;

    // A bomb that has run out blocks input
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr &&
                (aPiece->IsFlagSet(Piece::PIECEFLAG_BOMB) || aPiece->IsFlagSet(Piece::PIECEFLAG_REALTIME_BOMB)) &&
                aPiece->mCounter == 0)
                return false;
        }
    }

    return !mWantLevelup && mHyperspace == nullptr;
}

bool Board::IsGameSuspended()
{
    if (mInUReplay)
        return (mUReplayGameFlags & 2) != 0;

    return mLevelCompleteCount != 0
        || gApp->GetDialog(DIALOG_TUTORIAL) != nullptr
        || !mLightningStorms.empty();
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
    if (thePiece->mTallied)
        return;

    AddToStat(2, 1, thePiece->mMoveCreditId, true);
    thePiece->mTallied = true;

    if (thePiece->mMoveCreditId != -1)
    {
        // Stat 16 is the best single-move gem count
        int aMoveStat = GetMoveStat(thePiece->mMoveCreditId, 2, 0);
        mGameStats[16] = max(mGameStats[16], aMoveStat);
        if (!mIsWholeGameReplay)
            gApp->mProfile->mStats[16] = max(gApp->mProfile->mStats[16], aMoveStat);
    }

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
        IncPointMult(thePiece);

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_COIN))
    {
        thePiece->mAlpha.SetConstant(0.0);
        TallyCoin(thePiece);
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

Points *Board::AddPoints(int theX, int theY, int thePoints, Color theColor, uint theId, bool addtotube, bool usePointMultiplier, int theMoveCreditId)
{
    if (mInUReplay)
        return nullptr;

    if (WriteUReplayCmd(3))
    {
        mUReplayBuffer.WriteShort(EncodeX(theX));
        mUReplayBuffer.WriteShort(EncodeY(theY));
        mUReplayBuffer.WriteLong(thePoints);
        mUReplayBuffer.WriteLong(theColor.ToInt());
        mUReplayBuffer.WriteShort(theId);
        mUReplayBuffer.WriteBoolean(usePointMultiplier);
    }

    return DoAddPoints(theX, theY, thePoints, theColor, theId, addtotube, usePointMultiplier, theMoveCreditId);
}

int Board::GetLevelPoints()
{
    return 750 * mLevel + 2500;
}

void Board::GameOver(bool visible)
{
    mCursorSelectPos.mX = -1;
    mCursorSelectPos.mY = -1;

    if (mGameOverCount > 0 || mLevelCompleteCount > 0 || mWantLevelup || mHyperspace != nullptr)
        return;

    DeleteSavedGame();
    if (visible)
    {
        mGameOverAlpha.SetCurve("b+0,1,0.005556,1,#### q~###        0~###");
        mGameOverScale.SetCurve("b+0,1,0.005556,1,#### B~###        _~###");
        gApp->PlayVoice(SOUND_VOICE_GAMEOVER, -1, 1.0, 0);
    }

    if (!mInReplay)
    {
        if (mIsFacebookGame)
            gApp->mProfile->mOnlineRankPoints += mPoints;
        else
            gApp->mProfile->mOfflineRankPoints += mPoints;
    }

    mGameOverCount = 1;
    gApp->mCustomBassMusicInterface->QueueEvent(L"GameOver", L"", false);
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
    TallyPiece(thePiece);
    if (WriteUReplayCmd(4))
        EncodePieceRef(thePiece);

    for (int i = 0; i < (int)mSwapDataVector.size(); i++)
    {
        SwapData& aSwapData = mSwapDataVector[i];
        if (aSwapData.mPiece1 != thePiece && aSwapData.mPiece2 != thePiece)
            continue;

        if (aSwapData.mSwapPct.GetOutVal() < 0.0)
        {
            std::swap(aSwapData.mPiece1->mCol, aSwapData.mPiece2->mCol);
            std::swap(aSwapData.mPiece1->mRow, aSwapData.mPiece2->mRow);
            std::swap(mBoard[aSwapData.mPiece1->mRow][aSwapData.mPiece1->mCol],
                      mBoard[aSwapData.mPiece2->mRow][aSwapData.mPiece2->mCol]);
        }

        if (aSwapData.mPiece1 != nullptr)
        {
            aSwapData.mPiece1->mX = (float)GetColX(aSwapData.mPiece1->mCol);
            aSwapData.mPiece1->mY = (float)GetRowY(aSwapData.mPiece1->mRow);
            aSwapData.mPiece1 = nullptr;
        }
        if (aSwapData.mPiece2 != nullptr)
        {
            aSwapData.mPiece2->mX = (float)GetColX(aSwapData.mPiece2->mCol);
            aSwapData.mPiece2->mY = (float)GetRowY(aSwapData.mPiece2->mRow);
            aSwapData.mPiece2 = nullptr;
        }

        mSwapDataVector.erase(mSwapDataVector.begin() + i);
        i--;
    }

    for (int aRow = 0; aRow < thePiece->mRow; aRow++)
    {
        Piece* anAbovePiece = mBoard[aRow][thePiece->mCol];
        if (anAbovePiece != nullptr)
            anAbovePiece->mMoveCreditId = max(anAbovePiece->mMoveCreditId, thePiece->mMoveCreditId);
    }

    mNextColumnCredit[thePiece->mCol] = max(mNextColumnCredit[thePiece->mCol], thePiece->mMoveCreditId);
    mBoard[thePiece->mRow][thePiece->mCol] = nullptr;
    delete thePiece;
}

bool Board::IsGameIdle()
{
    if (mSettlingDelay != 0)
        return false;

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr || (!IsPieceStill(aPiece) && !IsPieceSwapping(aPiece, false, false)))
                return false;
        }
    }

    return !HasSet(nullptr) && mLightningStorms.empty();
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
    if (theSelected == nullptr || (uint)theSwappedRow > 7 || (uint)theSwappedCol > 7
        || !IsSwapLegal(theSelected, theSwappedRow, theSwappedCol))
        return false;

    if (playerSwapped)
        mLastPlayerSwapColor = theSelected->mColor;

    if (mHasReplayData && !mInReplay)
    {
        if (mWatchedCurReplay)
            mReplayIgnoredMoves = 3;
        else
            mReplayIgnoredMoves++;
    }

    mLastMoveSave.Clear();
    SaveGame(mLastMoveSave);

    if (playerSwapped)
    {
        theSelected->mSelected = false;
        theSelected->mSelectorAlpha.SetCurve("b+0,1,0.066667,1,~###         ~#@yd");
    }

    int aMoveCreditId = mCurMoveCreditId;
    PushMoveData(theSelected, theSwappedRow, theSwappedCol);

    Piece* aSwapPiece = GetPieceAtRowCol(theSwappedRow, theSwappedCol);
    theSelected->mMoveCreditId = aMoveCreditId;
    if (aSwapPiece != nullptr)
        aSwapPiece->mMoveCreditId = aMoveCreditId;

    if (theSelected->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE))
    {
        if (aSwapPiece != nullptr)
        {
            if (!aSwapPiece->mCanDestroy)
                return false;
            mWantHintTicks = 0;
            DoHypercube(theSelected, aSwapPiece);
            return true;
        }
    }
    else if (aSwapPiece != nullptr && aSwapPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE))
    {
        if (!theSelected->mCanDestroy)
            return false;
        mWantHintTicks = 0;
        DoHypercube(aSwapPiece, theSelected);
        return true;
    }

    if (playerSwapped)
        gApp->PlaySample(SOUND_START_ROTATE, 0, 1.0, 0.0);

    if (WriteUReplayCmd(1))
    {
        Piece* aPiece = GetPieceAtRowCol(theSwappedRow, theSwappedCol);
        mUReplayBuffer.WriteByte(0);
        EncodePieceRef(theSelected);
        EncodePieceRef(aPiece);
    }

    theSelected->mLastActiveTick = mUpdateCnt;
    if (aSwapPiece != nullptr)
        aSwapPiece->mLastActiveTick = mUpdateCnt - 1;

    SwapData aSwapData;
    aSwapData.mPiece1 = theSelected;
    aSwapData.mPiece2 = aSwapPiece;
    aSwapData.mSwapDir.mX = theSwappedCol - theSelected->mCol;
    aSwapData.mSwapDir.mY = theSwappedRow - theSelected->mRow;
    aSwapData.mSwapPct.SetCurve("b+-1,1,0.033333,1,~x:*    }Ppt+     $#LPR");
    if (gIs3D)
        aSwapData.mGemScale.SetCurve("b+-0.075,0.075,0.033333,1,P&X%     '~###    zPL=I");
    aSwapData.mSwapPct.mIncRate *= GetSwapSpeed();
    aSwapData.mGemScale.mIncRate *= GetSwapSpeed();
    aSwapData.mForwardSwap = true;
    aSwapData.mHoldingSwap = false;
    aSwapData.mIgnore = false;
    aSwapData.mForceSwap = forceSwap;
    mSwapDataVector.push_back(aSwapData);
    return true;
}

bool Board::HasIllegalSet()
{
    // A set holding a point multiplier gem that was created this update
    for (int aPass = 0; aPass < 2; aPass++)
    {
        for (int i = 0; i < 8; i++)
        {
            int aCount = 0;
            int aColor = -1;
            bool hasNewMultiplier = false;

            for (int j = 0; j < 8; j++)
            {
                Piece* aPiece = aPass == 0 ? mBoard[i][j] : mBoard[j][i];
                if (aPiece == nullptr)
                {
                    aColor = -1;
                    continue;
                }

                bool isNew = aPiece->mCreatedTick == mUpdateCnt
                    && aPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER);
                if (aPiece->mColor == -1 || aPiece->mColor != aColor)
                {
                    aColor = aPiece->mColor;
                    aCount = 1;
                    hasNewMultiplier = isNew;
                }
                else
                {
                    hasNewMultiplier |= isNew;
                    if (++aCount >= 3 && hasNewMultiplier)
                        return true;
                }
            }
        }
    }

    return false;
}

void Board::ShowHint(bool fromButton)
{
    if (mInReplay)
        return;

    if (fromButton)
        mHintCooldownTicks = 250;
    mWantHintTicks = 0;

    int aCoords[4];
    if (!FindMove(aCoords))
        return;

    Piece* aPiece = mBoard[aCoords[3]][aCoords[2]];
    if (mBoard[aCoords[1]][aCoords[0]]->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE))
        aPiece = mBoard[aCoords[1]][aCoords[0]];

    if (WriteUReplayCmd(16))
        EncodePieceRef(aPiece);

    aPiece->mHintScale.SetCurve("b+1,1.5,0.033333,1,#+Kx  >~###       c####");
    aPiece->mHintAlpha.SetCurve("b+0,1,0.006667,1,#### ;~###       O~### 9####");
    aPiece->mHintArrowPos.SetCurve("b+80,64,0.006667,1,####  &}### |####  #~### z####  &~###");

    if (fromButton)
    {
        ParticleEffect* anEffect = new ParticleEffect(PIEFFECT_HINTFLASH);
        anEffect->mPieceIdRel = aPiece->mId;
        anEffect->mDoubleSpeed = true;
        mPostFXManager->AddEffect(anEffect);
    }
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
    if (!CanPiecesFall())
    {
        if (mGemFallDelay > 0)
            mGemFallDelay--;

        for (int aRow = 0; aRow < 8; aRow++)
        {
            for (int aCol = 0; aCol < 8; aCol++)
            {
                Piece* aPiece = mBoard[aRow][aCol];
                if (aPiece != nullptr && aPiece->mFallVelocity != 0.0f)
                    aPiece->mFallVelocity = 0.01f;
            }
        }

        for (int i = 0; i < 8; i++)
            mBumpVelocities[i] = 0.0f;
        return;
    }

    int aHitCount = 0;
    int aCumHitX = 0;

    for (int aCol = 0; aCol < 8; aCol++)
    {
        float aLastY = 1200.0f;
        float aLastVelY = 0.0f;

        for (int aRow = 7; aRow >= 0; aRow--)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece == nullptr)
                continue;

            if ((IsPieceSwapping(aPiece, false, false) || aPiece->mScale.mRamp == CurvedVal::RAMP_CURVEDATA)
                && aPiece->mFallVelocity >= 0.0f)
            {
                continue;
            }

            aPiece->mY += aPiece->mFallVelocity;
            float aRowY = (float)GetRowY(aRow);
            if (aRowY > aPiece->mY)
            {
                if (aLastY - 128.0f > aPiece->mY)
                    aPiece->mFallVelocity += GetGravityFactor() * 0.275f;
                else
                {
                    aPiece->mY = aLastY - 128.0f;
                    aPiece->mFallVelocity = aLastVelY;
                }
            }
            else
            {
                aPiece->mY = aRowY;
                if (aPiece->mFallVelocity >= 2.0f)
                {
                    aHitCount++;
                    aCumHitX += (int)aPiece->mX + 64;
                }
                if (aPiece->mFallVelocity > 0.0f)
                    aPiece->mFallVelocity = 0.0f;
            }

            if (aPiece->mFallVelocity != 0.0f)
                aPiece->mLastActiveTick = mUpdateCnt;
            aLastY = aPiece->mY;
            aLastVelY = aPiece->mFallVelocity;
        }
    }

    if (aHitCount > 0 && abs(mLastHitSoundTick - mUpdateCnt) >= 8)
    {
        mLastHitSoundTick = mUpdateCnt;
        int aPan = (int)((aCumHitX / aHitCount - 1036) / 512.0 * 800.0);
        gApp->PlaySample(SOUND_GEM_HIT, aPan, 1.0, 0.0);
    }
}

void Board::UpdateTooltip()
{
    if (mWidgetManager == nullptr)
        return;

    int aTooltipWidth = S(320);
    if (!IsBoardStill() || !gApp->mDialogMap.empty() || GetPieceAlpha() != 1.0f || mGameOverCount != 0)
        return;

    int aMouseX = (int)(mWidgetManager->mLastMouseX / S(1.0f));
    int aMouseY = (int)(mWidgetManager->mLastMouseY / S(1.0f));

    Rect anExclude; // Always empty in this build
    if (anExclude.Contains(aMouseX, aMouseY))
        return;

    Piece* aPiece = GetPieceAt(aMouseX, aMouseY);
    if (aPiece == nullptr)
        return;

    int aDistX = (int)(aMouseX - (aPiece->mX + 64.0f));
    int aDistY = (int)(aMouseY - (aPiece->mY + 64.0f));
    if (sqrtf((float)(aDistX * aDistX + aDistY * aDistY)) > 38.4f)
        return;

    const char* aHeaderId;
    const wchar_t* aHeaderDefault;
    const char* aTextId;
    const wchar_t* aTextDefault;
#define TOOLTIP(header, text) \
    aHeaderId = header; aHeaderDefault = L##header; aTextId = text; aTextDefault = L##text

    if (aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME))
    {
        if (aPiece->IsFlagSet(Piece::PIECEFLAG_LASER))
        {
            TOOLTIP("SUPERNOVA GEM", "Created by matching 6+ gems in a row, this powerful gem explodes with the force of a million suns when matched.");
        }
        else
        {
            TOOLTIP("FLAME GEM", "Created by forming 4 gems of the same color in a line. Explodes when matched!");
        }
    }
    else if (aPiece->IsFlagSet(Piece::PIECEFLAG_LASER))
    {
        TOOLTIP("STAR GEM", "Created by making two intersecting matches. Match it to fire lightning 4 ways!");
    }
    else if (aPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE))
    {
        TOOLTIP("HYPERCUBE", "Created by matching 5 gems in a line. Swap it with a gem to zap all gems of the same color onscreen.");
    }
    else if (aPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
    {
        TOOLTIP("MULTIPLIER GEM", "Randomly drops onto your board. Match it to increase your score multiplier by 1!");
    }
    else if (aPiece->IsFlagSet(Piece::PIECEFLAG_DETONATOR))
    {
        TOOLTIP("DETONATOR", "Click to detonate all Special Gems on the board.");
    }
    else if (aPiece->IsFlagSet(Piece::PIECEFLAG_SCRAMBLE))
    {
        TOOLTIP("SCRAMBLER", "Click to scramble all gems on the board.");
    }
    else if (aPiece->IsFlagSet(Piece::PIECEFLAG_COIN))
    {
        TOOLTIP("COIN", "Clear this gem to collect the coin inside! Save money to buy Boosts!");
    }
    else
        return;
#undef TOOLTIP

    std::wstring aHeader = gSexyAppBase->GetString(aHeaderId, aHeaderDefault);
    std::wstring aText = gSexyAppBase->GetString(aTextId, aTextDefault);

    Point aPos((int)S(aPiece->mX + 64.0f), (int)S(aPiece->mY + 64.0f));
    int anArrowDir = mWidth * 0.8f >= aPos.mX ? 2 : 3;
    gApp->mTooltipManager->RequestTooltip(this, aHeader, L"^FFAACC^" + aText, aPos, aTooltipWidth, anArrowDir, 100);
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
    BackToMenu();
}

void Board::DrawPieceShadow(Graphics* g, Piece* thePiece)
{
    if (thePiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
        return;

    float aScale = (float)(thePiece->mScale.GetOutVal() * thePiece->mHintScale.GetOutVal());
    int anOfsX = (int)(thePiece->mShakeOfsX + thePiece->mX);
    int anOfsY = (int)(thePiece->mShakeOfsY + thePiece->mY);

    g->PushState();
    if (aScale != 1.0f)
        g->SetScale(aScale, aScale, S(thePiece->mX + 64.0f), S(thePiece->mY + 64.0f));

    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255, (int)(thePiece->mAlpha.GetOutVal() * 255.0 * GetPieceAlpha())));

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
    {
        int aCel = (int)min(IMAGE_GEMS_RED->GetCelCount() * thePiece->mRotPct,
                            (float)(IMAGE_GEMS_RED->GetCelCount() - 1));
        gGR->DrawImageCel(g, *(Image**)gResources[IMAGE_GEMSSHADOW_RED_ID + thePiece->mColor],
                          S(anOfsX), S(anOfsY), aCel);
    }
    else if ((uint)thePiece->mColor <= 6 || thePiece->IsFlagSet(Piece::PIECEFLAG_LASER))
    {
        int aCel = (int)min(IMAGE_GEMS_RED->GetCelCount() * thePiece->mRotPct,
                            (float)(IMAGE_GEMS_RED->GetCelCount() - 1));
        gGR->DrawImageCel(g, *(Image**)gResources[IMAGE_GEMSSHADOW_RED_ID + thePiece->mColor],
                          S(anOfsX), S(anOfsY), aCel);
    }
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_DRAGONSTONE))
    {
        g->DrawImage(IMAGE_DRAGONSTONE_SHADOW, S(anOfsX), S(anOfsY));
    }
    else if (thePiece->IsButton())
    {
        int aY = (int)(S(thePiece->mY + 64.0f + thePiece->mShakeOfsY) - IMAGE_BOOST_BUTTON_SHADOW->GetCelHeight() / 2);
        int aX = (int)(S(thePiece->mX + 64.0f + thePiece->mShakeOfsX) - IMAGE_BOOST_BUTTON_SHADOW->GetCelWidth() / 2);
        g->DrawImage(IMAGE_BOOST_BUTTON_SHADOW, aX, aY);
    }

    g->PopState();
}

void Board::DrawPiece(Graphics* g, Piece* thePiece, float theScale)
{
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

#ifdef FIX_UNTIMED
    if (GetTimeLimit() == 0)
        return;
#endif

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
    g->SetColorizeImages(true);
    double anAlpha = pow((double)GetAlpha(), 4.0);
    g->SetColor(Color(255, 255, 255, (int)(GetAlpha() * 255.0f)));

    int aX = S(ImgXOfs(IMAGE_INGAMEUI_BOTTOM_FRAME_BACK_ID) - 160);
    int aY = S(ImgYOfs(IMAGE_INGAMEUI_BOTTOM_FRAME_BACK_ID));
    Rect aBarRect(aX, aY, IMAGE_INGAMEUI_BOTTOM_FRAME_BACK->GetCelWidth(),
                  IMAGE_INGAMEUI_BOTTOM_FRAME_BACK->GetCelHeight());
    g->DrawImage(IMAGE_INGAMEUI_BOTTOM_FRAME_BACK, aX, aY);

    g->SetColor(Color(64, 32, 8, (int)(anAlpha * 255.0)));
    if (mLevelBarWarning.GetOutVal() > 0.0)
    {
        g->PushState();
        g->SetDrawMode(1);
        int aWarningAlpha = (int)(anAlpha * mLevelBarWarning.GetOutVal() * GetPieceAlpha() * 255.0);
        g->SetColor(Color(255, 255, 255, aWarningAlpha));
        g->DrawImage(IMAGE_INGAMEUI_BOTTOM_FRAME_BACK, aX, aY);
        g->PopState();
    }

    aBarRect.mWidth = (int)(aBarRect.mWidth * mLevelBarPct);
    g->FillRect(aBarRect);

    SexyTransform2D aTrans = PIEFFECT_LEVELBAR->mDrawTransform;
    Rect anOldClip = g->mClipRect;
    if (g->Get3D() != nullptr)
    {
        float aScale = (float)mScale.GetOutVal();
        aBarRect.Scale(aScale, aScale, S(960), S(600));
        PIEFFECT_LEVELBAR->mDrawTransform.Translate((float)S(-960), (float)S(-600));
        PIEFFECT_LEVELBAR->mDrawTransform.Scale(aScale, aScale);
        PIEFFECT_LEVELBAR->mDrawTransform.Translate((float)S(960), (float)S(600));
    }

    g->SetClipRect(aBarRect);
    PIEFFECT_LEVELBAR->mColor = Color(255, 255, 255, (int)(anAlpha * 255.0));
    PIEFFECT_LEVELBAR->Draw(g);
    PIEFFECT_LEVELBAR->mDrawTransform = aTrans;
    g->SetColor(Color(255, 255, 0));
    g->SetClipRect(anOldClip);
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
            aTrans.Translate(0.0f, S((float)aPiece->mHintArrowPos.GetOutVal()));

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
    if (GetTimeLimit() == 0 || mIsWholeGameReplay)
        return;

    int aTicksLeft = GetTicksLeft();

    // The large timer moves from the bottom bar to the middle of the board as it inflates
    int aCenterY = S(500);
    int aCenterX = S(1036);
    int aBarX = S(1036);
    int aBarY = S(1127);
    double aBarPct = 1.0 - mTimerInflate.GetOutVal();
    int aY = (int)(aBarY * aBarPct) + (int)(aCenterY * mTimerInflate.GetOutVal());
    int aX = (int)(aBarPct * aCenterX) + (int)(mTimerInflate.GetOutVal() * aCenterX);

    float aScale = (float)(mTimerInflate.GetOutVal() + 0.22f);
    if (!gApp->Is3DAccelerated())
        aScale = (float)(mTimerInflate.GetOutVal() * 0.78f + 0.22f);

    SexyString aString = StrFormat(L"%d:%02d", (aTicksLeft + 99) / 100 / 60, (aTicksLeft + 99) / 100 % 60);

    if (mTimerInflate.GetOutVal() > 0.0)
    {
        g->PushState();
        g->SetFont(FONT_TIMER_LARGE);
        Utils::SetFontLayerColor((ImageFont*)FONT_TIMER_LARGE, "OUTLINE", Color::White);
        g->SetColor(Color(255, 255, 255, (int)(GetAlpha() * 255.0f)));
        g->SetScale(aScale, aScale, (float)aX, (float)aY);
        g->WriteString(aString, aX, aY + S(30), -1, 0);
        g->PopState();
    }
    else if (mTimerInflate.GetOutVal() == 0.0)
    {
        g->SetFont(FONT_TIMER_SMALL);
        Utils::SetFontLayerColor((ImageFont*)FONT_TIMER_SMALL, "GLOW", Color::White);
        g->SetColor(Color(255, 255, 255, (int)(GetAlpha() * 255.0f)));
        g->WriteString(aString, aBarX, aBarY + S(16), -1, 0);
    }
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

bool Board::IsPieceStill(Piece *thePiece)
{
    return thePiece->mFallVelocity == 0.0f &&
           !thePiece->mDestPct.IsDoingCurve() &&
           thePiece->mY == GetRowY(thePiece->mRow) &&
           thePiece->mScale.mRamp != CurvedVal::RAMP_CURVEDATA &&
           !IsPieceSwapping(thePiece, false, false) &&
           thePiece->mCanMatch &&
           thePiece->mExplodeDelay == 0 &&
           thePiece->mDestPct.GetOutVal() == 0.0 &&
           !thePiece->IsFlagSet(Piece::PIECEFLAG_MYSTERY);
}

void Board::MouseUp(int x, int y)
{
    mMouseDown = false;

    Piece* aPiece = GetSelectedPiece();

    // Releasing on the piece that was already selected deselects it
    if (aPiece != nullptr && aPiece == mMouseUpPiece && !IsPieceSwapping(aPiece, false, false))
    {
        aPiece->mSelected = false;
        aPiece->mSelectorAlpha.SetConstant(0.0);
        mMouseUpPiece = nullptr;
    }
    else
        mMouseUpPiece = aPiece;
}

void Board::KeyChar(SexyChar theChar)
{
    if (!mInReplay && theChar == ' ' && mCursorSelectPos.mX == -1
        && (GetTicksLeft() != 0 || mUserPaused))
        mUserPaused = !mUserPaused;
}

void Board::SliderVal(int theId, double theVal)
{
    mSliderSetTicks = (int)(mUReplayTotalTicks * (1.0 - theVal) + 0.5);
}

void Board::RemovedFromManager(WidgetManager *theWidgetManager)
{
    Widget::RemovedFromManager(theWidgetManager);

    if (mBackground != nullptr)
    {
        if (mBackground->mParent != nullptr && (gApp->mBoard == nullptr || gApp->mBoard == this))
            mBackground->mParent->RemoveWidget(mBackground);

        // The app owns these two, so they must not be deleted with the board
        if (mBackground == gApp->mBlitzBackground || mBackground == gApp->mBlitzBackgroundLo)
            mBackground = nullptr;
    }

    if (mGameOverCount == 0)
        SaveGame();
}

void Board::Laserify(Piece *thePiece)
{
    if (thePiece->mColor == -1)
        return;

    gApp->PlaySample(SOUND_LASERGEM_CREATED, 0, 1.0, 0.0);

    thePiece->ClearFlag(Piece::PIECEFLAG_BOMB);
    thePiece->ClearFlag(Piece::PIECEFLAG_REALTIME_BOMB);
    thePiece->ClearFlag(Piece::PIECEFLAG_SKULL);
    thePiece->ClearFlag(Piece::PIECEFLAG_COUNTER);
    thePiece->SetFlag(Piece::PIECEFLAG_LASER, true);
    thePiece->mImmunityCount = 25;
    StartLaserGemEffect(thePiece);
}

void Board::Hypercubeify(Piece *thePiece)
{
    gApp->PlaySample(SOUND_HYPERCUBE_CREATE, 0, 1.0, 0.0);

    thePiece->ClearFlags();
    thePiece->SetFlag(Piece::PIECEFLAG_HYPERCUBE, true);
    thePiece->mChangedTick = mUpdateCnt;
    thePiece->mLastColor = thePiece->mColor;
    thePiece->mColor = -1;
    thePiece->mImmunityCount = 25;
    StartHypercubeEffect(thePiece);
}

void Board::StartPieceEffect(Piece *thePiece)
{
    if (thePiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
        StartMultiplierGemEffect(thePiece);
    else if (thePiece->IsFlagSet(Piece::PIECEFLAG_LASER))
        StartLaserGemEffect(thePiece);
    else if (!thePiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
    {
        if (thePiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE))
            StartHypercubeEffect(thePiece);
        else if (thePiece->IsButton())
            StartBoostGemEffect(thePiece);
    }
}

int Board::FindStormIdxFor(Piece *thePiece)
{
    for (int i = 0; i < (int)mLightningStorms.size(); i++)
    {
        if (mLightningStorms[i]->mElectrocuterId == thePiece->mId)
            return i;
    }

    return -1;
}

void Board::DrawLightning(Graphics *g)
{
    for (int i = 0; i < (int)mLightningStorms.size(); i++)
        mLightningStorms[i]->Draw(g);
}

void Board::LevelUp()
{
    if (!mWantLevelup && mHyperspace == nullptr && mGameOverCount <= 0)
    {
        mWantLevelup = true;
        gApp->PlayVoice(SOUND_VOICE_LEVELCOMPLETE, -1, 1.0, 0);
    }
}

void Board::CheckLevelBar()
{
    int aLevelPoints = GetLevelPoints();

    if (GetTimeLimit() != 0)
    {
        if (aLevelPoints > 0 && mLevelPointsTotal >= aLevelPoints)
            LevelUp();
    }
    else if (mLevelBarPct >= 1.0f && mLevelPointsTotal >= aLevelPoints)
        LevelUp();
}

void Board::HyperspaceHalfway()
{
    mLevel++;
    mLevelPointsTotal = 0;
    mPreFXManager->Clear();
    mPostFXManager->Clear();
    RandomizeBoard(false);
}

void Board::HyperspaceDone()
{
    if (mHyperspace != nullptr)
    {
        if (mHyperspace->mParent != nullptr)
            mHyperspace->mParent->RemoveWidget(mHyperspace);
        gApp->SafeDeleteWidget(mHyperspace);
        mHyperspace = nullptr;
    }

    mBackground->mVisible = true;
}

bool Board::WantsTutorial(int theTutorialFlag)
{
    return (mTutorialFlags & (1 << theTutorialFlag)) == 0
        && mSpeedBonusFlameModePct == 0.0f
        && !mTimeExpired;
}

bool Board::ComboProcess(int theColor)
{
    if (!WantColorCombos())
        return false;

    if (mComboColors[mComboCount] == theColor)
    {
        if (++mComboCount == mComboLen)
            ComboCompleted();
        return true;
    }

    // The previous colour matched again
    if (mComboCount > 0 && mComboColors[mComboCount - 1] == theColor && mComboCount == mLastComboCount)
        mLastComboCount = mComboCount - 1;

    return false;
}

void Board::ComboFailed()
{
    if (WantColorCombos())
        mComboCount = max(mComboCount - 1, 0);
}

void Board::DepositCoin()
{
    if (!mIsWholeGameReplay && !mInUReplay)
        mMoneyDispGoal += 100;

    mPendingCoinAnimations--;

    if (mCoinCatcherPctPct >= 1.0)
        mCoinCatcherPctPct = 4.0;
}

void Board::CoinBalanceChanged()
{
    mMoneyDisp = mMoneyDispGoal = gApp->GetCoinCount();
}

float Board::GetMatchSpeed()
{
    return mSpeedModeFactor.GetOutVal();
}

void Board::SafeSaveGame(Buffer &theBuffer)
{
    // Fall back to the save made before the last move
    if (!SaveGame(theBuffer) && !mMoveDataVector.empty())
        theBuffer = mMoveDataVector.back().mPreSaveBuffer;
}

bool Board::QueueSwap(Piece *theSelected, int theSwappedRow, int theSwappedCol, bool forceSwap, bool playerSwapped)
{
    if (!IsSwapLegal(theSelected, theSwappedRow, theSwappedCol))
        return false;

    QueuedMove aQueuedMove;
    aQueuedMove.mUpdateCnt = mUpdateCnt;
    aQueuedMove.mSelectedId = theSelected->mId;
    aQueuedMove.mSwappedRow = theSwappedRow;
    aQueuedMove.mSwappedCol = theSwappedCol;
    aQueuedMove.mForceSwap = forceSwap;
    aQueuedMove.mPlayerSwapped = playerSwapped;

    mQueuedMoveVector.push_back(aQueuedMove);
    if (WantsWholeGameReplay())
        mWholeGameReplay.mReplayMoves.push_back(aQueuedMove);

    return true;
}

void Board::DecrementAllDoomGems(bool theUnknown)
{
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && aPiece->IsFlagSet(Piece::PIECEFLAG_DOOM) && aPiece->mCounter > 0)
            {
                if (aPiece->IsFlagSet(Piece::PIECEFLAG_COUNTER))
                {
                    aPiece->mSpinFrame = 1.0f;
                    aPiece->mSpinSpeed = 0.33f;
                }
                else if (aPiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
                    aPiece->mCounter--;
            }
        }
    }
}

bool Board::DecrementAllCounterGems(bool theUnknown)
{
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && !aPiece->IsFlagSet(Piece::PIECEFLAG_REALTIME_BOMB)
                && !aPiece->IsFlagSet(Piece::PIECEFLAG_DOOM) && aPiece->mCounter > 0)
            {
                if (aPiece->IsFlagSet(Piece::PIECEFLAG_COUNTER))
                {
                    aPiece->mSpinFrame = 1.0f;
                    aPiece->mSpinSpeed = 0.33f;
                }
                else if (aPiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
                    aPiece->mCounter--;
            }
        }
    }

    return false;
}

int Board::GetTotalMovesStat(int theStatNum)
{
    int aTotal = 0;

    for (int i = 0; i < (int)mMoveDataVector.size(); i++)
        aTotal += mMoveDataVector[i].mStats[theStatNum];

    return aTotal;
}

int Board::GetColAt(int theX)
{
    for (int aCol = 0; aCol < 8; aCol++)
    {
        if (theX >= GetColX(aCol) && theX < GetColX(aCol) + 128)
            return aCol;
    }

    return -1;
}

int Board::GetRowAt(int theY)
{
    for (int aRow = 0; aRow < 8; aRow++)
    {
        if (theY >= GetRowY(aRow) && theY < GetRowY(aRow) + 128)
            return aRow;
    }

    return -1;
}

Piece *Board::GetPieceAtRowCol(int theRow, int theCol)
{
    if ((uint)theRow > 7 || (uint)theCol > 7)
        return nullptr;

    return mBoard[theRow][theCol];
}

int Board::DecodePieceFlags(uchar theType)
{
    switch (theType)
    {
    case 2:
        return 1 << Piece::PIECEFLAG_LASER;
    case 3:
        return 1 << Piece::PIECEFLAG_HYPERCUBE;
    case 4:
        return 1 << Piece::PIECEFLAG_POINT_MULTIPLIER;
    case 5:
        return 1 << Piece::PIECEFLAG_COIN;
    case 6:
        return 1 << Piece::PIECEFLAG_MYSTERY;
    case 7:
        return 1 << Piece::PIECEFLAG_SCRAMBLE;
    case 8:
        return 1 << Piece::PIECEFLAG_DETONATOR;
    default:
        return 0;
    }
}

Piece *Board::DecodePieceRef()
{
    uchar aRef = mUReplayBuffer.ReadByte();
    if (aRef == 0xFF)
        return nullptr;

    return mBoard[aRef >> 3][aRef & 7];
}

float Board::DecodeX(short theX)
{
    return (theX * 128) / 256.0 + 524.0;
}

float Board::DecodeY(short theY)
{
    return (theY * 128) / 256.0 + 75.0;
}

float Board::ReadDouble(const Buffer &theBuffer)
{
    double aNum;
    theBuffer.ReadBytes((uchar*)&aNum, sizeof(aNum));
    return aNum;
}

bool Board::IsSwapLegal(Piece *theSelected, int theSwappedRow, int theSwappedCol)
{
    if (!mLightningStorms.empty())
        return false;

    Piece* aSwappedPiece = GetPieceAtRowCol(theSwappedRow, theSwappedCol);

    if (!IsPieceStill(theSelected) || theSelected->IsFlagSet(Piece::PIECEFLAG_DOOM))
        return false;
    if (aSwappedPiece != nullptr
        && (!IsPieceStill(aSwappedPiece) || aSwappedPiece->IsFlagSet(Piece::PIECEFLAG_DOOM)))
        return false;
    if (!mDeferredTutorialVector.empty())
        return false;

    // Buttons are pressed in place; everything else swaps with a neighbour
    int aDist = abs(theSwappedCol - theSelected->mCol) + abs(theSwappedRow - theSelected->mRow);
    return theSelected->IsButton() ? aDist == 0 : aDist == 1;
}

void Board::ComboCompleted()
{
    if (!WantColorCombos())
        return;

    mComboCount = 0;
    mComboFlashPct.SetCurve("b-0,1,0.006667,1,#### 3{### oO### jk### TI### ]W###  &####");

    Piece* aCoinPiece = nullptr;
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && aPiece->IsFlagSet(Piece::PIECEFLAG_COIN) && aPiece->mCounter < 3)
                aCoinPiece = aPiece;
        }
    }

    if (aCoinPiece != nullptr)
        Coinify(aCoinPiece);
    else
        mWantNewCoin = true;
}

void Board::RandomizeBoard(bool clearFlags)
{
    do
    {
        for (int aRow = 0; aRow < 8; aRow++)
        {
            for (int aCol = 0; aCol < 8; aCol++)
            {
                Piece* aPiece = mBoard[aRow][aCol];
                if (aPiece == nullptr)
                    continue;

                if (aPiece->IsFlagSet(Piece::PIECEFLAG_SKULL))
                    aPiece->ClearFlags();
                if (clearFlags)
                {
                    aPiece->mColor = 0;
                    aPiece->ClearFlags();
                }
                if (aPiece->mColor != -1 && !aPiece->IsFlagSet(Piece::PIECEFLAG_COIN))
                    aPiece->mColor = mRand.Next() % 7;
            }
        }
    } while (HasSet(nullptr));

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr)
                StartPieceEffect(aPiece);
        }
    }
}

void Board::BackToMenu()
{
    if (gApp->mMainMenu == nullptr || mKilling)
        return;

    gApp->mFacebookWidget->mButtonsAlpha.SetCurveMult("b;0,1,0.04,1,~###         ~####");
    if (mPostGameWidget != nullptr && mPostGameWidget->mOfflineStatsWidget != nullptr)
        mPostGameWidget->mOfflineStatsWidget->mAlpha.SetCurveMult("b;0,1,0.04,1,~###         ~####");

    gApp->mFacebookWidget->mWebBrowserWidgets[0]->mBrowserAlpha.GetOutVal(); // Result unused in the exe
    gApp->mFacebookWidget->mWebBrowserWidgets[0]->mDisplayAlpha.SetCurveMult("b;0,1,0.04,1,~###         ~####");
    gApp->mFacebookWidget->mWebBrowserWidgets[0]->mMouseVisible = false;

    gApp->mMainMenu->SetVisible(true);
    gApp->mMainMenu->mBackground->SetVisible(true);
    gApp->mMainMenu->mPlayCrystalBall->mFullPct.SetCurve("b;0,1,0.006667,1,~###         ~####");
    if (gApp->Is3DAccelerated())
        gApp->mMainMenu->mPlayCrystalBall->mScale.SetCurve("b;0.17,1,0.006667,1,~###         ~#Q(j");
    gApp->mMainMenu->mTitleAlpha.SetConstant(1.0);

    gApp->mCustomBassMusicInterface->QueueEvent(L"FadeOut", L"", false);
    gApp->mCustomBassMusicInterface->QueueEvent(L"Play", L"MainMenu", false);

    mBackground->SetVisible(false);
    if (mAlpha.GetOutVal() > 0.0)
        mAlpha.SetCurve("b;0,1,0.02,1,~###         ~#EAC");
    mScale.SetCurve("b;1,1.2,0.02,1,####         ~~^bn");

    if (gApp->mBoostWidget != nullptr)
    {
        gApp->mBoostWidget->mWidgetFlagsMod.mRemoveFlags |= WIDGETFLAGS_ALLOW_MOUSE;
        gApp->mBoostWidget->mAlpha.SetCurve("b;0,1,0.04,1,~###         ~####");
    }

    gApp->PlaySample(SOUND_BACKTOMAIN, 0, 1.0, 0.0);
    mKilling = true;
    DisableUI(true);
}

void Board::MouseDrag(int x, int y)
{
    Piece* aPiece = GetSelectedPiece();
    if (!mMouseDown || aPiece == nullptr)
        return;

    int aDistX = x - mMouseDownX;
    int aDistY = y - mMouseDownY;
    if (abs(aDistX) < S(40) && abs(aDistY) < S(40))
        return;

    int aRow;
    int aCol;
    if (abs(aDistX) > abs(aDistY))
    {
        aRow = aPiece->mRow;
        if (aDistX > 0 && aPiece->mCol < 7)
            aCol = aPiece->mCol + 1;
        else if (aDistX < 0 && aPiece->mCol > 0)
            aCol = aPiece->mCol - 1;
        else
            return;
    }
    else
    {
        aCol = aPiece->mCol;
        if (aDistY > 0 && aPiece->mRow < 7)
            aRow = aPiece->mRow + 1;
        else if (aDistY < 0 && aPiece->mRow > 0)
            aRow = aPiece->mRow - 1;
        else
            return;
    }

    QueueSwap(aPiece, aRow, aCol);
}

Piece *Board::GetPieceAt(int theX, int theY)
{
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr && aPiece->mX <= theX && aPiece->mY <= theY
                && aPiece->mX + 128.0 > theX && aPiece->mY + 128.0 > theY)
                return aPiece;
        }
    }

    return nullptr;
}

void Board::EndSpeedBonus()
{
    mSpeedBonusNum = 0.0;
    mLastMatchTick = -1000;
    mLastMatchTime = 1000;
    mSpeedBonusLastCount = mSpeedBonusCount;
    mSpeedBonusCount = 0;
    EncodeSpeedBonus();

    mSpeedBonusDisp.SetCurve("b+0,1,0.003333,1,~###       +~###  @####X####");
    mSpeedBonusPointsScale.SetCurve("b+0,2,0.003333,1,P###  RF###  t`###    X####");
}

short Board::EncodeX(float theX)
{
    return (short)((theX - 524.0) / 128.0 * 256.0);
}

short Board::EncodeY(float theY)
{
    return (short)((theY - 75.0) / 128.0 * 256.0);
}

void Board::Coinify(Piece *thePiece)
{
    gApp->PlaySample(SOUND_COIN_CREATED, 0, 1.0, 0.0);

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_COIN))
    {
        thePiece->mCounter = 3;
        return;
    }

    thePiece->ClearFlags();
    thePiece->SetFlag(Piece::PIECEFLAG_COIN, true);
    thePiece->mImmunityCount = 25;
    thePiece->mCounter = 3;
    thePiece->mColor = gApp->mFacebookWidget->mLoggedIn ? 3 : 1;
}

void Board::DeferTutorialDialog(int theTutorialFlag, Piece *thePiece)
{
    if (mSpeedBonusFlameModePct != 0.0f)
        return;

    DeferredTutorial aDeferredTutorial;
    aDeferredTutorial.mTutorialFlag = theTutorialFlag;
    aDeferredTutorial.mPieceId = thePiece->mId;
    SaveReplay(aDeferredTutorial.mReplayData);
    mDeferredTutorialVector.push_back(aDeferredTutorial);

    mTutorialFlags |= 1 << theTutorialFlag;
    if (!mIsWholeGameReplay)
        gApp->mProfile->mTutorialFlags |= 1 << theTutorialFlag;
}

int Board::GetMoveStat(int theMoveCreditId, int theStatNum, int theDefault)
{
    for (int i = 0; i < (int)mMoveDataVector.size(); i++)
    {
        if (mMoveDataVector[i].mMoveCreditId == theMoveCreditId)
            return mMoveDataVector[i].mStats[theStatNum];
    }

    return theDefault;
}

int Board::GetMaxMovesStat(int theStatNum)
{
    int aMax = 0;

    for (int i = 0; i < (int)mMoveDataVector.size(); i++)
    {
        if (i == 0 || mMoveDataVector[i].mStats[theStatNum] > aMax)
            aMax = mMoveDataVector[i].mStats[theStatNum];
    }

    return aMax;
}

void Board::HideReplayWidget()
{
    if (mReplayWidgetShowPct.GetOutVal() > 0.0)
        mReplayWidgetShowPct.SetCurve("b;0,1,0.02,1,~###         ~####");
}

void Board::LoadReplay(const ReplayData &theReplayData)
{
    mHadReplayError = false;
    theReplayData.mSaveBuffer.SeekFront();
    if (!LoadGame(theReplayData.mSaveBuffer, true))
        mHadReplayError = true;

    mQueuedMoveVector = theReplayData.mReplayMoves;
    mTutorialFlags = theReplayData.mTutorialFlags;
    mStateInfoVector = theReplayData.mStateInfoVector;
}

bool Board::SaveReplay(ReplayData &theReplayData)
{
    if (mMoveDataVector.empty() || mMoveDataVector.front().mPreSaveBuffer.GetDataLen() == 0)
        return false;

    theReplayData.mSaveBuffer = mMoveDataVector.front().mPreSaveBuffer;
    theReplayData.mReplayMoves = mQueuedMoveVector;
    theReplayData.mTutorialFlags = mTutorialFlags;
    theReplayData.mReplayTicks = 0;
    return true;
}

bool Board::SaveUReplay(Buffer &theBuffer)
{
    theBuffer.WriteLong(1354408503);    // Magic number
    theBuffer.WriteLong(3);
    theBuffer.WriteLong(1);
    theBuffer.WriteLong(mBoostsEnabled);
    theBuffer.WriteLong(mUpdateCnt);

    uLongf aCompressedLen = (uLongf)(mUReplayBuffer.GetDataLen() * 1.001 + 12.0);
    Bytef* aCompressed = new Bytef[aCompressedLen];
    if (compress(aCompressed, &aCompressedLen,
                 (const Bytef*)mUReplayBuffer.GetDataPtr(), mUReplayBuffer.GetDataLen()) == Z_OK)
    {
        theBuffer.WriteLong(mUReplayBuffer.GetDataLen());
        theBuffer.WriteLong(aCompressedLen);
        theBuffer.WriteBytes(aCompressed, aCompressedLen);
    }
    delete[] aCompressed;
    return true;
}

bool Board::SaveQueuedMoves(Buffer &theBuffer, const QueuedMoveVector &theQueuedMoves)
{
    theBuffer.WriteLong((int)theQueuedMoves.size());

    for (int i = 0; i < (int)theQueuedMoves.size(); i++)
    {
        const QueuedMove& aMove = theQueuedMoves[i];
        theBuffer.WriteLong(aMove.mUpdateCnt);
        theBuffer.WriteLong(aMove.mSelectedId);
        theBuffer.WriteByte(aMove.mSwappedCol);
        theBuffer.WriteByte(aMove.mSwappedRow);
        theBuffer.WriteBoolean(aMove.mForceSwap);
        theBuffer.WriteBoolean(aMove.mPlayerSwapped);
    }

    return true;
}

bool Board::LoadQueuedMoves(const Buffer &theBuffer, QueuedMoveVector &theQueuedMoves)
{
    int aMoveCount = theBuffer.ReadLong();
    theQueuedMoves.clear();

    for (int i = 0; i < aMoveCount; i++)
    {
        QueuedMove aMove;
        aMove.mUpdateCnt = theBuffer.ReadLong();
        aMove.mSelectedId = theBuffer.ReadLong();
        aMove.mSwappedCol = theBuffer.ReadByte();
        aMove.mSwappedRow = theBuffer.ReadByte();
        aMove.mForceSwap = theBuffer.ReadBoolean();
        aMove.mPlayerSwapped = theBuffer.ReadBoolean();
        theQueuedMoves.push_back(aMove);
    }

    return true;
}

void Board::RewindToReplay(const ReplayData &theReplayData)
{
    SafeSaveGame(mPreReplaySave);

    if (mRewindSound == nullptr)
        mRewindSound = gSexyApp->mSoundManager->GetSoundInstance(SOUND_REWIND);
    if (mRewindSound != nullptr)
        mRewindSound->Play(true, false);

    mRewinding = true;
    mInReplay = true;
    mPlaybackTimestamp = gGR->GetLastOperationTimestamp();
    DisableUI(true);
    LoadReplay(theReplayData);
    mHadReplayError = false;
}

void Board::DoGemCountPopup(int theCount)
{
    mGemCountValueDisp = theCount;
    mGemCountCurve.SetCurve("b+1,2,0.008,1,$###7h6t6qjk=] ,.n[(  c####     .####");
    mGemCountAlpha.SetCurve("b+0,1,0.01,1,~###         ~####");
    mGemScalarAlpha.SetCurve("b+0,1,0.01,1,~###         ~####");
}

void Board::DoCascadePopup(int theCount)
{
    mCascadeCountValueDisp = theCount;
    mCascadeCountCurve.SetCurve("b+1,2,0.008,1,$###7h6t6qjk=] ,.n[(  c####     .####");
    mCascadeCountAlpha.SetCurve("b+0,1,0.01,1,~###         ~####");
    mGemScalarAlpha.SetCurve("b+0,1,0.01,1,~###         ~####"); // Sic: not mCascadeScalarAlpha
}

void Board::Flamify(Piece *thePiece)
{
    if (thePiece->mColor == -1)
        return;

    gApp->PlaySample(SOUND_POWERGEM_CREATED, 0, 1.0, 0.0);

    thePiece->ClearFlag(Piece::PIECEFLAG_BOMB);
    thePiece->ClearFlag(Piece::PIECEFLAG_REALTIME_BOMB);
    thePiece->ClearFlag(Piece::PIECEFLAG_SKULL);
    thePiece->ClearFlag(Piece::PIECEFLAG_COUNTER);
    thePiece->SetFlag(Piece::PIECEFLAG_FLAME, true);
    thePiece->mImmunityCount = 25;

    PopAnimEffect* anEffect = new PopAnimEffect(POPANIM_FLAMEGEMCREATION);
    anEffect->mX = thePiece->mX + 64.0f;
    anEffect->mY = thePiece->mY + 64.0f;
    anEffect->mDoubleSpeed = true;
    anEffect->mScale = 2.0f;
    anEffect->Play("Creation_Below Gem_Horizontal");
    anEffect->Update();
    mPreFXManager->AddEffect(anEffect);

    anEffect = new PopAnimEffect(POPANIM_FLAMEGEMCREATION);
    anEffect->mX = thePiece->mX + 64.0f;
    anEffect->mY = thePiece->mY + 64.0f;
    anEffect->mOverlay = true;
    anEffect->mDoubleSpeed = true;
    anEffect->mScale = 2.0f;
    anEffect->Play("Creation_Above Gem");
    anEffect->Update();
    mPostFXManager->AddEffect(anEffect);
}

void Board::TallyCoin(Piece *thePiece)
{
    gApp->PlaySample(SOUND_COINS_CASHED, 0, 1.0, 0.0);

    if (!thePiece->mDestructing)
    {
        AddPoints((int)(thePiece->mX + 64.0f), (int)(thePiece->mY + 64.0f), 250,
                  gAllGemColors[thePiece->mColor + 1], thePiece->mMatchId, true, true, -1);
    }

    // TODO: The int argument (theCounter) was optimized out
    CoinFlyEffect* anEffect = new CoinFlyEffect(0, thePiece);
    mPostFXManager->AddEffect(anEffect);

    mPendingCoinAnimations++;
    mCoinCatcherAppearing = true;

    static const int aCoinValues[] = { 10, 25, 50, 100 };
    int aValue = aCoinValues[thePiece->mCounter];
    mGameStats[19] += aValue;
    if (!mIsWholeGameReplay && !mInReplay && !gApp->mFacebookWidget->mLoggedIn)
        gApp->mProfile->mStats[19] += aValue;
    if (!mInReplay)
        mCoinsEarned += aValue;
}

void Board::MaxStat(int theStatNum, int theNumber, int theMoveCreditId)
{
    mGameStats[theStatNum] = max(mGameStats[theStatNum], theNumber);
    if (!mIsWholeGameReplay)
        gApp->mProfile->mStats[theStatNum] = max(gApp->mProfile->mStats[theStatNum], theNumber);

    if (theMoveCreditId != -1)
    {
        for (int i = 0; i < (int)mMoveDataVector.size(); i++)
        {
            if (mMoveDataVector[i].mMoveCreditId == theMoveCreditId)
                mMoveDataVector[i].mStats[theStatNum] = max(mMoveDataVector[i].mStats[theStatNum], theNumber);
        }
    }
}

void Board::DoSpeedText(int theIndex)
{
    // theIndex is not used by the exe
    WriteUReplayCmd(9);
    gApp->PlaySample(SOUND_FLAMEBONUS, 0, 1.0, 0.0);
    gApp->PlayVoice(SOUND_VOICE_BLAZINGSPEED, -2, 1.0, 0);
    DoComplement(6);

    for (int i = 0; i < 2; i++)
    {
        PIEffect* anEffect = PIEFFECT_SPEEDBOARD_FLAME->Duplicate();
        anEffect->mDrawTransform.Translate(1040.0f, i == 0 ? 70.0f : 1105.0f);
        anEffect->mDrawTransform.Scale(S(1.0f), S(1.0f));
        mSpeedFireBarPIEffect[i] = anEffect;
    }

    mSpeedBonusFlameModePct = 1.0f;
    AddToStat(14, 1, -1, true);
}

void Board::DoComplement(int theComplementNum)
{
    gApp->PlayVoice(*(int*)gResources[gComplements[theComplementNum]], -1, 1.0, 0);
    mComplementNum = theComplementNum;
    mComplementAlpha.SetCurve("b+0,1,0.005714,1,#### 0~r2d        q#G_h");
    mComplementScale.SetCurve("b+0,1,0,1,#7+F  td,P9       -~P##", &mComplementAlpha);
    mLastComplement = theComplementNum;
}

int Board::CalcAwesomeness(int theMoveCreditId)
{
    int aCascades = max(0, GetMoveStat(theMoveCreditId, 18, 0) - 1);

    int aScore = (int)max(pow((double)aCascades, 1.5), 0.0);
    aScore += max(2 * GetMoveStat(theMoveCreditId, 3, 0) - 1, 0);
    aScore += max((int)(GetMoveStat(theMoveCreditId, 4, 0) * 2.5) - 1, 0);
    aScore += max(3 * GetMoveStat(theMoveCreditId, 5, 0) - 1, 0);
    aScore += GetMoveStat(theMoveCreditId, 8, 0);
    aScore += GetMoveStat(theMoveCreditId, 9, 0);
    aScore += 2 * GetMoveStat(theMoveCreditId, 10, 0);
    aScore += max(8 * GetMoveStat(theMoveCreditId, 15, 0) - 40, 0);
    aScore += (int)pow(GetMoveStat(theMoveCreditId, 2, 0) / 15.0, 1.5);
    return aScore;
}

void Board::UpdateSpeedBonus()
{
    if (gApp->GetDialog(DIALOG_TUTORIAL) != nullptr || mHyperspace != nullptr || !mLightningStorms.empty())
        mLastMatchTick = mIdleTicks;

    float aTicks = (float)(uint)(mIdleTicks - mLastMatchTick);
    if (180.0 - mSpeedBonusNum * 80.0 <= aTicks && mSpeedBonusNum > 0.0 && mSpeedBonusFlameModePct == 0.0f)
    {
        mSpeedBonusNum *= 0.993f;
        if (mUpdateCnt % 10 == 0)
            EncodeSpeedBonus();
        if (mSpeedBonusNum <= 0.005)
        {
            mSpeedBonusNum = 0.0;
            EncodeSpeedBonus();
        }
    }

    mSpeedModeFactor.SetConstant(GetSpeedModeFactorScale() * (mSpeedBonusNum * 0.65f + 1.0));
    mSpeedNeedle += (S(132.0f) * (0.5 - mSpeedBonusNum) - mSpeedNeedle) * 0.1f;

    if (min(mSpeedBonusCount + 1, 10) * 13.75 + 100.0 <= aTicks && mSpeedBonusCount > 0)
        EndSpeedBonus();
}

void Board::UpdateComplements()
{
    int aScore = 0;
    for (int i = 0; i < (int)mMoveDataVector.size(); i++)
        aScore += CalcAwesomeness(mMoveDataVector[i].mMoveCreditId);

    int aComplement = -1;
    for (int i = 5; i >= 0; i--)
    {
        if (aScore >= gComplementPoints[i])
        {
            aComplement = i;
            if (i > mLastComplement)
            {
                if (i >= 1 && !mIsOneMoveReplay && !mIsWholeGameReplay)
                    DoReplaySetup();
                DoComplement(i);
            }
            break;
        }
    }

    if (aScore == 0 || aComplement > mLastComplement)
        mLastComplement = aComplement;
    else if (aComplement < mLastComplement - 1)
        mLastComplement = aComplement + 1;

    if (mComplementNum != -1
        && (gApp->mCurVoiceId == *(int*)gResources[gComplements[mComplementNum]] || mComplementAlpha.mInVal != 0.0))
    {
        mComplementAlpha.IncInVal();
    }
}

Points *Board::DoAddPoints(int theX, int theY, int thePoints, Color theColor, uint theId, bool addtotube, bool usePointMultiplier, int theMoveCreditId)
{
    if (thePoints <= 0)
        return nullptr;

    float aMultiplier = usePointMultiplier ? GetModePointMultiplier() * mPointMultiplier : 1.0f;
    int aPointsToAdd = (int)(thePoints * aMultiplier);
    Points* aPoints = nullptr;

    if (theX >= 0 && theY >= 0)
    {
        int aCorrectedPoints = (int)(pow((float)mPointMultiplier, 0.45f) * thePoints);
        int aScalePoints = thePoints;

        if (theId != (uint)-1)
        {
            PointsList& aList = mPointsManager->mPointsList;
            for (int i = 0; i < (int)aList.size(); i++)
            {
                Points* aCheck = aList[i];
                if (aCheck->mId != theId)
                    continue;

                aPoints = aCheck;
                aPoints->mValue += aPointsToAdd;
                aPoints->mAlpha = 1.0f;
                aPoints->mState = 0;
                aPoints->mDestScale = min(aPoints->mDestScale + 0.05f, 1.0f);
                aPoints->mTimer = 1.0f;
                aCorrectedPoints += aPoints->mCorrectedPoints;
                aScalePoints += aPoints->mScalePoints;
                break;
            }
        }

        std::string aString = StrFormat("%d", aPoints != nullptr ? (int)aPoints->mValue : aPointsToAdd);

        float aScalePct = max(0.0f, min((aScalePoints - 50.0f) / 1000.0f, 1.0f));
        float aCorrectedPct = max(0.0f, min((aCorrectedPoints - 50.0f) / 1000.0f, 1.0f));
        float aDestScale = min(aScalePct * 2.0f, 1.0f) * 0.4f + 0.6f;
        theY = max(theY, 120);

        if (aPoints != nullptr)
        {
            aPoints->mString = ToSexyString(aString);
            aPoints->mWobbleScale = 0.3f;
            if (!aPoints->mDrawn)
            {
                aPoints->mX = (theX + aPoints->mX) * 0.5f;
                aPoints->mY = (theY + aPoints->mY) * 0.5f;
            }
        }
        else if (FONT_FLOATERS != nullptr)
        {
            // The justification and animation arguments were optimized out
            aPoints = new Points(gApp, FONT_FLOATERS, aString, theX, theY, 1.0f, 0, theColor, 0);
            aPoints->mDestScale = aDestScale;
            aPoints->mScaleDifMult = 0.15f;
            aPoints->mId = theId;
            aPoints->mMoveCreditId = theMoveCreditId;
            aPoints->mScaleDampening = min((float)(aScalePoints * 0.0015 + 0.46), 0.962f);
            aPoints->mValue = aPointsToAdd;
            mPointsManager->mPointsList.push_back(aPoints);
        }

        if (aPoints != nullptr)
        {
            static const Color aCycleColors[6] =
            {
                Color(255, 0, 0), Color(255, 255, 0), Color(0, 255, 0),
                Color(0, 255, 255), Color(0, 0, 255), Color(255, 0, 255)
            };

            aPoints->mColor = theColor;
            aPoints->mColorCycle[0].mCycleColors.clear();
            aPoints->mColorCycle[1].mCycleColors.clear();

            for (int i = 0; i < 6; i++)
            {
                for (int j = 0; j < 3; j++)
                {
                    float aColorPct;
                    float aLightness;
                    float aAlphaPct;

                    if (j == 0)
                    {
                        aColorPct = max(0.0f, min((aCorrectedPct - 0.3f) * 2.0f, 1.0f));
                        aLightness = 0.5f;
                        if (i % 2 != 0)
                            aLightness += max(aCorrectedPct - 0.5f, 0.0f);
                        aAlphaPct = 1.0f;
                    }
                    else if (j == 1)
                    {
                        aColorPct = max(0.0f, min((aCorrectedPct - 0.3f) * 2.0f, 1.0f));
                        aLightness = 0.5f;
                        if (i % 2 != 0)
                            aLightness += max(aCorrectedPct - 0.1f, 0.0f);
                        aAlphaPct = max((aCorrectedPct - 0.5f) * 3.0f, 0.0f);
                    }
                    else
                    {
                        aColorPct = max(0.0f, min(aCorrectedPct - 1.0f, 1.0f));
                        aLightness = 1.0f;
                        aAlphaPct = 0.7f;
                    }

                    float aBase = 1.0f - aColorPct;
                    Color aColor;
                    aColor.mRed = (int)(min(theColor.mRed * aLightness * aBase, 255.0f) + aCycleColors[i].mRed * aColorPct);
                    aColor.mGreen = (int)(min(theColor.mGreen * aLightness * aBase, 255.0f) + aCycleColors[i].mGreen * aColorPct);
                    aColor.mBlue = (int)(min(theColor.mBlue * aLightness * aBase, 255.0f) + aCycleColors[i].mBlue * aColorPct);
                    aColor.mAlpha = (int)(255.0f * aAlphaPct);
                    aPoints->mColorCycle[j].mCycleColors.push_back(aColor);
                }
            }

            aPoints->mColorCycle[0].SetPosition(0.25f);
            aPoints->mColorCycle[1].SetPosition(0.75f);
            aPoints->mColorCycling = true;
            aPoints->mCorrectedPoints = aCorrectedPoints;
            aPoints->mScalePoints = aScalePoints;
            aPoints->mWobbleScale = 0.7f * aScalePct;
            aPoints->mColor.mAlpha = (int)(min(aCorrectedPct * 0.0f + 0.75f, 1.0f) * 255.0f);
            aPoints->mTimer = aScalePct * 1.6f + 0.6f;
            aPoints->mScale = aPoints->mDestScale * 0.1f;
        }
    }

    int aRemaining = (int)(aPointsToAdd / GetModePointMultiplier());
    while (aRemaining > 0)
    {
        int aCurPointAdd = min(aRemaining, 10);
        int aCurMovePts = (int)(GetMoveStat(theMoveCreditId, 1, 0) / GetModePointMultiplier());
        if (addtotube)
        {
            mLevelPointsTotal += (int)((pow((double)(aCurPointAdd + aCurMovePts), 0.8)
                                        - pow((double)aCurMovePts, 0.8)) * 3.0);
        }
        aRemaining -= aCurPointAdd;
        AddToStat(1, (int)(GetModePointMultiplier() * aCurPointAdd), theMoveCreditId, !gApp->mFacebookWidget->mLoggedIn);
    }

    mPoints += aPointsToAdd;
    return aPoints;
}

void Board::IncPointMult(Piece *thePiece)
{
    int aNextMult = mPointMultiplier + 1;

    if (!mTimeExpired)
    {
        if (mBackground != nullptr)
            mBackground->mScoreWaitLevel = mPointMultiplier;

        if (mPointMultSoundQueue.empty())
            mPointMultSoundDelay = 0;

        const int aSounds[] =
        {
            SOUND_MULTIPLIER_UP2_1, SOUND_MULTIPLIER_UP2_2, SOUND_MULTIPLIER_UP2_3, SOUND_MULTIPLIER_UP2_4
        };
        mPointMultSoundQueue.push_back(aSounds[min(mPointMultiplier - 1, 3)]);
        mPointMultiplier++;

        mPrevPointMultAlpha.SetCurve("b+0,1,0.01,1,~###         ~####");
        mSrcPointMultPos.mX = (int)(thePiece->mX + 64.0f);
        mSrcPointMultPos.mY = (int)(thePiece->mY + 64.0f);
        if (thePiece->mColor == 6)
            mSrcPointMultPos.mY -= 10;
        if (thePiece->mColor == 4)
            mSrcPointMultPos.mY += 12;

        mPointMultPosPct.SetCurve("b+0,1,0.006667,1,####M&0:N uP###   OP###   Nz-xH`~P##");
        mPointMultTextMorph.SetConstant(0.0);
        mPointMultScale.SetCurve("b+0,1.25,0,1,F### q[/8@sPXY5  d~###    U8=f}", &mPointMultPosPct);
        mPointMultAlpha.SetCurve("b+0,1,0,1,####     6~###    k~###", &mPointMultPosPct);
        mPointMultYAdd.SetCurve("b+0,-80,0,1,####     g####  7~|4(  &#;-0", &mPointMultPosPct);
        mPointMultDarkenPct.SetCurve("b+0,1,0,1,####     $~###    }####", &mPointMultPosPct);

        const Color aMultColors[7] =
        {
            Color(255, 128, 128), Color(255, 255, 255), Color(128, 255, 128), Color(255, 255, 128),
            Color(255, 128, 255), Color(255, 192, 128), Color(128, 255, 255)
        };
        mPointMultColor = aMultColors[thePiece->mColor];
    }

    AddPoints((int)(thePiece->mX + 64.0f), (int)(thePiece->mY + 64.0f), 1000 * aNextMult,
              gAllGemColors[thePiece->mColor + 1], thePiece->mMatchId, false, false, -1);
}

void Board::WriteCurvedVal(Buffer &theBuffer, const CurvedVal &theCurvedVal)
{
    // 0 = unset, 1 = constant, 2 = full curve
    int aType;
    if (theCurvedVal.mRamp == 0)
        aType = 0;
    else if (theCurvedVal.mRamp == 1 && theCurvedVal.mInMax == theCurvedVal.mInMin
             && theCurvedVal.mOutMax == theCurvedVal.mOutMin)
        aType = 1;
    else
        aType = 2;

    theBuffer.WriteByte(aType);

    if (aType == 1)
        WriteDouble(theBuffer, theCurvedVal.mOutMin);
    else if (aType == 2)
    {
        if (theCurvedVal.mCurveCacheRecord != nullptr)
            theBuffer.WriteString(theCurvedVal.mCurveCacheRecord->mDataStr);
        else
            theBuffer.WriteString("");

        theBuffer.WriteByte(theCurvedVal.mMode);
        theBuffer.WriteByte(theCurvedVal.mRamp);
        WriteDouble(theBuffer, theCurvedVal.mIncRate);
        WriteDouble(theBuffer, theCurvedVal.mOutMin);
        WriteDouble(theBuffer, theCurvedVal.mOutMax);
        theBuffer.WriteLong(gApp->mUpdateCount - theCurvedVal.mInitAppUpdateCount);
        WriteDouble(theBuffer, theCurvedVal.mCurOutVal);
        WriteDouble(theBuffer, theCurvedVal.mPrevOutVal);
        WriteDouble(theBuffer, theCurvedVal.mInMin);
        WriteDouble(theBuffer, theCurvedVal.mInMax);
        theBuffer.WriteBoolean(theCurvedVal.mNoClip);
        theBuffer.WriteBoolean(theCurvedVal.mSingleTrigger);
        theBuffer.WriteBoolean(theCurvedVal.mOutputSync);
        theBuffer.WriteBoolean(theCurvedVal.mTriggered);
        theBuffer.WriteBoolean(theCurvedVal.mIsHermite);
        theBuffer.WriteBoolean(theCurvedVal.mAutoInc);
        WriteDouble(theBuffer, theCurvedVal.mPrevInVal);
        WriteDouble(theBuffer, theCurvedVal.mInVal);
    }
}

void Board::ReadCurvedVal(const Buffer &theBuffer, CurvedVal &theCurvedVal)
{
    int aType = theBuffer.ReadByte();

    if (aType == 0)
    {
        theCurvedVal.SetConstant(0.0);
        theCurvedVal.mRamp = 0;
    }
    else if (aType == 1)
    {
        theCurvedVal.SetConstant((float)ReadDouble(theBuffer));
    }
    else if (aType == 2)
    {
        std::string aDataStr = theBuffer.ReadString();
        if (!aDataStr.empty())
            theCurvedVal.SetCurve(aDataStr);

        theCurvedVal.mMode = theBuffer.ReadByte();
        theCurvedVal.mRamp = theBuffer.ReadByte();
        theCurvedVal.mIncRate = ReadDouble(theBuffer);
        theCurvedVal.mOutMin = ReadDouble(theBuffer);
        theCurvedVal.mOutMax = ReadDouble(theBuffer);
        theCurvedVal.mInitAppUpdateCount = gApp->mUpdateCount - theBuffer.ReadLong();
        theCurvedVal.mCurOutVal = ReadDouble(theBuffer);
        theCurvedVal.mPrevOutVal = ReadDouble(theBuffer);
        theCurvedVal.mInMin = ReadDouble(theBuffer);
        theCurvedVal.mInMax = ReadDouble(theBuffer);
        theCurvedVal.mNoClip = theBuffer.ReadBoolean();
        theCurvedVal.mSingleTrigger = theBuffer.ReadBoolean();
        theCurvedVal.mOutputSync = theBuffer.ReadBoolean();
        theCurvedVal.mTriggered = theBuffer.ReadBoolean();
        theCurvedVal.mIsHermite = theBuffer.ReadBoolean();
        theCurvedVal.mAutoInc = theBuffer.ReadBoolean();
        theCurvedVal.mPrevInVal = ReadDouble(theBuffer);
        theCurvedVal.mInVal = ReadDouble(theBuffer);
    }
}

bool Board::LoadGame(const Buffer &theBuffer, bool resetReplay)
{
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece* aPiece = mBoard[aRow][aCol];
            if (aPiece != nullptr)
            {
                aPiece->mTallied = true;
                DeletePiece(aPiece);
            }
        }
    }

    theBuffer.SeekFront();
    if (theBuffer.ReadLong() != 37803)
        return false;

    int aVersion = theBuffer.ReadLong();
    if (theBuffer.ReadLong() != 1)
        return false;

    mUpdateCnt = theBuffer.ReadLong();
    mPreFXManager->Clear();
    mPostFXManager->Clear();

    int aHighestId = 0;
    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            delete mBoard[aRow][aCol];
            mBoard[aRow][aCol] = nullptr;

            if (!theBuffer.ReadBoolean())
                continue;

            Piece* aPiece = new Piece(this, theBuffer.ReadLong());
            aHighestId = max(aHighestId, aPiece->mId);
            aPiece->mRow = aRow;
            aPiece->mCol = aCol;
            aPiece->mX = ReadFloat(theBuffer);
            aPiece->mY = ReadFloat(theBuffer);
            aPiece->mCreatedTick = theBuffer.ReadLong();
            aPiece->mFallVelocity = ReadFloat(theBuffer);
            ReadCurvedVal(theBuffer, aPiece->mScale);
            ReadCurvedVal(theBuffer, aPiece->mAlpha);
            ReadCurvedVal(theBuffer, aPiece->mSelectorAlpha);
            aPiece->mRotPct = ReadFloat(theBuffer);
            aPiece->mDestructing = theBuffer.ReadBoolean();
            aPiece->mIsExploding = theBuffer.ReadBoolean();
            aPiece->mCanMatch = theBuffer.ReadBoolean();
            aPiece->mTallied = theBuffer.ReadBoolean();
            aPiece->mCanDestroy = theBuffer.ReadBoolean();
            aPiece->mIsBulging = theBuffer.ReadBoolean();
            aPiece->mImmunityCount = theBuffer.ReadShort();
            aPiece->mMoveCreditId = theBuffer.ReadLong();
            aPiece->mLastMoveCreditId = theBuffer.ReadLong();
            aPiece->mMatchId = theBuffer.ReadLong();
            ReadCurvedVal(theBuffer, aPiece->mDestPct);
            aPiece->mDestCol = theBuffer.ReadByte();
            aPiece->mDestRow = theBuffer.ReadByte();
            aPiece->mChangedTick = theBuffer.ReadLong();
            aPiece->mSwapTick = theBuffer.ReadLong();
            aPiece->mLastActiveTick = theBuffer.ReadLong();
            aPiece->mLastColor = (char)theBuffer.ReadByte();
            aPiece->mColor = (char)theBuffer.ReadByte();
            aPiece->mFlags = theBuffer.ReadLong();
            aPiece->mExplodeDelay = theBuffer.ReadShort();
            aPiece->mSelected = theBuffer.ReadBoolean();
            aPiece->mCounter = theBuffer.ReadByte();
            aPiece->mCounterDelay = theBuffer.ReadShort();
            aPiece->mShakeOfsX = ReadFloat(theBuffer);
            aPiece->mShakeOfsY = ReadFloat(theBuffer);
            aPiece->mShakeTime = ReadFloat(theBuffer);
            aPiece->mShakeScale = ReadFloat(theBuffer);
            aPiece->mShakeAngle = ReadFloat(theBuffer);
            aPiece->mSpinFrame = ReadFloat(theBuffer);
            aPiece->mSpinSpeed = ReadFloat(theBuffer);
            aPiece->mDestSpinSpeed = ReadFloat(theBuffer);
            aPiece->mSpinSpeedHoldTime = ReadFloat(theBuffer);
            StartPieceEffect(aPiece);
            mBoard[aRow][aCol] = aPiece;
        }
    }

    for (int i = 0; i < 8; i++)
        mBumpVelocities[i] = ReadFloat(theBuffer);
    for (int i = 0; i < 8; i++)
        mNextColumnCredit[i] = theBuffer.ReadLong();

    mRand.SRand(theBuffer.ReadString());

    mSwapDataVector.clear();
    int aSwapCount = theBuffer.ReadShort();
    for (int i = 0; i < aSwapCount; i++)
    {
        SwapData aSwapData;
        aSwapData.mPiece1 = GetPieceById(theBuffer.ReadLong());
        aSwapData.mPiece2 = GetPieceById(theBuffer.ReadLong());
        aSwapData.mSwapDir.mX = theBuffer.ReadByte();
        aSwapData.mSwapDir.mY = theBuffer.ReadByte();
        ReadCurvedVal(theBuffer, aSwapData.mSwapPct);
        ReadCurvedVal(theBuffer, aSwapData.mGemScale);
        aSwapData.mForwardSwap = theBuffer.ReadBoolean();
        aSwapData.mHoldingSwap = false;
        aSwapData.mIgnore = theBuffer.ReadBoolean();
        aSwapData.mForceSwap = theBuffer.ReadBoolean();
        mSwapDataVector.push_back(aSwapData);
    }

    mMoveDataVector.clear();
    int aMoveCount = theBuffer.ReadShort();
    for (int i = 0; i < aMoveCount; i++)
    {
        MoveData aMoveData;
        aMoveData.mUpdateCnt = theBuffer.ReadLong();
        aMoveData.mSelectedId = theBuffer.ReadLong();
        aMoveData.mSwappedRow = theBuffer.ReadByte();
        aMoveData.mSwappedCol = theBuffer.ReadByte();
        aMoveData.mPartOfReplay = false;
        if (aVersion == 1)
            theBuffer.ReadBuffer(&aMoveData.mPreSaveBuffer.mData);
        aMoveData.mMoveCreditId = theBuffer.ReadLong();
        for (int j = 0; j < NUM_GAME_STATS; j++)
            aMoveData.mStats[j] = theBuffer.ReadLong();
        mMoveDataVector.push_back(aMoveData);
    }

    if (aVersion < 5)
        mQueuedMoveVector.clear();
    else
        LoadQueuedMoves(theBuffer, mQueuedMoveVector);

    mNextPieceId = aHighestId + 1;

    if (aVersion < 9 || aVersion > 11)
        return false;

    for (int i = 0; i < NUM_GAME_STATS; i++)
        mGameStats[i] = theBuffer.ReadLong();

    mPoints = theBuffer.ReadLong();
    mDispPoints = mPoints;
    if (aVersion >= 11)
        mMoneyDisp = theBuffer.ReadLong();
    mMoneyDispGoal = mMoneyDisp;
    mLevelBarPct = ReadFloat(theBuffer);
    mLevelPointsTotal = theBuffer.ReadLong();
    mLevel = theBuffer.ReadShort();
    mPointMultiplier = theBuffer.ReadShort();
    mCurMoveCreditId = theBuffer.ReadLong();
    mCurMatchId = theBuffer.ReadLong();
    mGemFallDelay = theBuffer.ReadLong();
    if (aVersion >= 10)
        mScrambleUsesLeft = theBuffer.ReadLong();
    mGameTicks = theBuffer.ReadLong();
    mIdleTicks = theBuffer.ReadLong();
    mLastMatchTick = theBuffer.ReadLong();
    mLastMatchTime = theBuffer.ReadLong();
    mMatchTallyCount = theBuffer.ReadLong();
    ReadCurvedVal(theBuffer, mSpeedModeFactor);
    mSpeedBonusAlpha = (float)theBuffer.ReadLong();
    mSpeedBonusAlpha = ReadFloat(theBuffer);    // Saved twice
    mSpeedBonusText = theBuffer.ReadUTF8String();
    ReadCurvedVal(theBuffer, mSpeedometerPopup);
    ReadCurvedVal(theBuffer, mSpeedometerGlow);
    ReadCurvedVal(theBuffer, mSpeedBonusDisp);
    mSpeedNeedle = ReadFloat(theBuffer);
    mSpeedBonusPoints = theBuffer.ReadLong();
    if (aVersion >= 10)
    {
        mSpeedBonusNum = ReadFloat(theBuffer);
        mSpeedBonusCount = theBuffer.ReadLong();
        mSpeedBonusCountHighest = theBuffer.ReadLong();
        mSpeedBonusLastCount = theBuffer.ReadLong();
    }
    for (int i = 0; i < 5; i++)
        mComboColors[i] = theBuffer.ReadByte();
    mComboCount = theBuffer.ReadByte();
    mComboLen = theBuffer.ReadByte();
    mComboCountDisp = ReadFloat(theBuffer);
    ReadCurvedVal(theBuffer, mComboFlashPct);
    mLastPlayerSwapColor = theBuffer.ReadShort();

    if (aVersion == 3)
    {
        theBuffer.ReadLong();
        mWholeGameReplay.mReplayMoves.clear();
    }
    else if (aVersion >= 5 && mUpdateCnt > 0)
        LoadReplayData(theBuffer, mWholeGameReplay);
    else
        mWholeGameReplay.mReplayMoves.clear();

    mLightningStorms.clear();
    mPrevPointMultAlpha.SetConstant(0.0);
    mPointMultPosPct.SetConstant(1.0);
    mPointMultTextMorph.SetConstant(0.0);
    mPointMultScale.SetConstant(1.0);
    mPointMultAlpha.SetConstant(0.0);
    mPointMultYAdd.SetConstant(0.0);
    mTimerInflate.SetConstant(0.0);
    mGemCountValueDisp = 0;
    mGemCountValueCheck = 0;
    mGemCountAlpha.SetConstant(0.0);
    mGemScalarAlpha.SetConstant(0.0);
    mGemCountCurve.SetConstant(0.0);
    mCascadeCountValueDisp = 0;
    mCascadeCountValueCheck = 0;
    mCascadeCountAlpha.SetConstant(0.0);
    mCascadeScalarAlpha.SetConstant(0.0);
    mCascadeCountCurve.SetConstant(0.0);
    mComplementAlpha.SetConstant(0.0);
    mComplementScale.SetConstant(0.0);
    mComplementNum = -1;
    mLastComplement = -1;

    // max() is a macro in the exe, so ReadLong() runs a second time when the saved id is larger
    mNextPieceId = max((int)theBuffer.ReadLong(), mNextPieceId);
    mWantHintTicks = 0;
    mDeferredTutorialVector.clear();

    if (mHyperspace != nullptr)
    {
        if (mHyperspace->mParent != nullptr)
            mHyperspace->mParent->RemoveWidget(mHyperspace);
        gApp->SafeDeleteWidget(mHyperspace);
        mHyperspace = nullptr;
    }

    mWantLevelup = false;
    LoadGameExtra(theBuffer);

    if (resetReplay)
    {
        HideReplayWidget();
        mHasReplayData = false;
    }
    if (!mRewinding)
        gGR->ClearOperationsFrom(0);

    return true;
}

bool Board::DeleteSavedGame()
{
    std::string aSavedGameName = GetSavedGameName();
    if (aSavedGameName.empty())
        return false;

    std::string aPath = gApp->mProfile->GetProfileDir(gApp->mProfile->mProfileName) + "\\" + aSavedGameName;
    return DeleteFileA(aPath.c_str()) != 0;
}

bool Board::SaveReplayData(Buffer &theBuffer, const ReplayData &theReplayData)
{
    theBuffer.WriteLong(1);
    theBuffer.WriteString("BlitzDeluxe");
    theBuffer.WriteBuffer(theReplayData.mSaveBuffer.mData);
    if (theReplayData.mSaveBuffer.GetDataLen() == 0)
        return false;

    SaveQueuedMoves(theBuffer, theReplayData.mReplayMoves);
    theBuffer.WriteLong(theReplayData.mTutorialFlags);

    theBuffer.WriteLong((int)theReplayData.mStateInfoVector.size());
    for (int i = 0; i < (int)theReplayData.mStateInfoVector.size(); i++)
    {
        const StateInfo& aStateInfo = theReplayData.mStateInfoVector[i];
        theBuffer.WriteLong(aStateInfo.mUpdateCnt);
        theBuffer.WriteLong(aStateInfo.mPoints);
        theBuffer.WriteLong(aStateInfo.mMoneyDisp);
        theBuffer.WriteLong(aStateInfo.mNextPieceId);
        theBuffer.WriteLong(aStateInfo.mIdleTicks);
    }

    theBuffer.WriteLong(theReplayData.mReplayTicks);
    return true;
}

bool Board::LoadReplayData(const Buffer &theBuffer, ReplayData &theReplayData)
{
    if (theBuffer.ReadLong() != 1)
        return false;

    std::string aClientId = theBuffer.ReadString(); // Not checked
    theBuffer.ReadBuffer(&theReplayData.mSaveBuffer.mData);

    if (theReplayData.mSaveBuffer.GetDataLen() == 0 || theReplayData.mSaveBuffer.ReadLong() != 37803)
        return false;
    int aVersion = theReplayData.mSaveBuffer.ReadLong();
    if (aVersion < 9 || aVersion > 11)
        return false;
    theReplayData.mSaveBuffer.SeekFront();

    LoadQueuedMoves(theBuffer, theReplayData.mReplayMoves);
    theReplayData.mTutorialFlags = theBuffer.ReadLong();

    theReplayData.mStateInfoVector.clear();
    int aCount = theBuffer.ReadLong();
    for (int i = 0; i < aCount; i++)
    {
        StateInfo aStateInfo;
        aStateInfo.mUpdateCnt = theBuffer.ReadLong();
        aStateInfo.mPoints = theBuffer.ReadLong();
        if (aVersion >= 11)
            aStateInfo.mMoneyDisp = theBuffer.ReadLong();
        aStateInfo.mNextPieceId = theBuffer.ReadLong();
        aStateInfo.mIdleTicks = theBuffer.ReadLong();
        theReplayData.mStateInfoVector.push_back(aStateInfo);
    }

    theReplayData.mReplayTicks = theBuffer.ReadLong();
    return true;
}

void Board::DoReplaySetup()
{
    if (!SupportsReplays())
        return;

    for (int i = 0; i < (int)mMoveDataVector.size(); i++)
    {
        if (mMoveDataVector[i].mPartOfReplay)
            return;
    }

    HideReplayWidget();
    if (!SaveReplay(mCurReplayData))
        return;

    for (int i = 0; i < (int)mMoveDataVector.size(); i++)
        mMoveDataVector[i].mPartOfReplay = true;

    if (!mMoveDataVector.empty())
        gGR->ClearOperationsTo(mMoveDataVector[0].mUpdateCnt - 1);

    mHasReplayData = true;
    if (!mInReplay)
        mWatchedCurReplay = false;
}

bool Board::LoadUReplay(const Buffer &theBuffer)
{
    if (theBuffer.ReadLong() != 1354408503)
        return false;

    int aVersion = theBuffer.ReadLong();
    if (aVersion < 1 || aVersion > 3)
        return false;

    mUReplayVersion = aVersion;
    theBuffer.ReadLong();
    mBoostsEnabled = theBuffer.ReadLong();
    mUReplayTotalTicks = aVersion < 2 ? 0 : theBuffer.ReadLong();

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            delete mBoard[aRow][aCol];
            mBoard[aRow][aCol] = nullptr;
        }
    }

    uLongf aDataLen = theBuffer.ReadLong();
    uLongf aCompressedLen = theBuffer.ReadLong();
    Bytef* aData = new Bytef[aDataLen];
    if (uncompress(aData, &aDataLen,
                   (const Bytef*)theBuffer.GetDataPtr() + theBuffer.mReadBitPos / 8, aCompressedLen) != Z_OK)
    {
        delete[] aData;
        return false;
    }

    mUReplayBuffer.Clear();
    mUReplayBuffer.WriteBytes(aData, aDataLen);
    mUReplayTicksLeft = 6000;
    mInUReplay = true;
    delete[] aData;
    return true;
}

float Board::GetLevelPct()
{
    int aLevelPoints = GetLevelPoints();
    int aTimeLimit = GetTimeLimit();
    bool writeCmd = mUpdateCnt % 20 == 0;
    float aPct;

    if (aTimeLimit == 0)
    {
        aPct = min((float)((double)mLevelPointsTotal / aLevelPoints), 1.0f);
    }
    else
    {
        aPct = max((float)(GetTicksLeft() / (aTimeLimit * 100.0)), 0.0f);
        if (aPct <= 0.0f && IsBoardStill() && mDeferredTutorialVector.empty() && mGameOverCount == 0)
        {
            mLevelBarWarning.SetConstant(0.0);
            mTimeExpired = true;
            GameOver(true);
        }

        int aTicksLeft = GetTicksLeft();
        if (mUpdateCnt - mLastWarningTick >= 35 - (int)(-0.1f * aTicksLeft)
            && aTicksLeft >= 1 && aTicksLeft <= 1000)
        {
            float aVolume = min(0.5f - aTicksLeft * 0.0005f, 1.0f);
            gApp->PlaySample(SOUND_COUNTDOWN_WARNING, 0, aVolume, 0.0);
            mLastWarningTick = mUpdateCnt;
        }

        if (aTicksLeft == 3000 && mDoThirtySecondVoice)
        {
            gApp->PlayVoice(SOUND_VOICE_THIRTYSECONDS, -1, 1.0, 0);
            if (mInUReplay)
                mUReplayTicksLeft--;
            writeCmd = true;
        }
    }

    if (writeCmd && WriteUReplayCmd(7))
        mUReplayBuffer.WriteShort(GetTicksLeft());

    return aPct;
}

void Board::PushMoveData(Piece *theSelected, int theSwappedRow, int theSwappedCol)
{
    MoveData aMoveData;
    aMoveData.mUpdateCnt = mUpdateCnt;
    aMoveData.mSelectedId = theSelected->mId;
    aMoveData.mSwappedRow = theSwappedRow;
    aMoveData.mSwappedCol = theSwappedCol;
    aMoveData.mPreSaveBuffer.WriteBytes(mLastMoveSave.GetDataPtr(), mLastMoveSave.GetDataLen());
    aMoveData.mPartOfReplay = false;
    aMoveData.mMoveCreditId = mCurMoveCreditId++;
    memset(aMoveData.mStats, 0, sizeof(aMoveData.mStats));
    mMoveDataVector.push_back(aMoveData);
}

void Board::DoHypercube(Piece *thePiece, int theColor)
{
    AddToStat(5, 1, thePiece->mMoveCreditId, true);
    ComboProcess(theColor);
    thePiece->mDestructing = true;

    LightningStorm* aStorm = new LightningStorm(this, thePiece, LightningStorm::STORM_HYPERCUBE);
    aStorm->mColor = theColor;
    mLightningStorms.push_back(aStorm);
    EncodeLightningStorm(aStorm);
    DecrementAllCounterGems();

    Effect* anEffect = new Effect(Effect::TYPE_HYPERCUBE_ENERGIZE);
    anEffect->mX = thePiece->mX + 64.0f;
    anEffect->mY = thePiece->mY + 64.0f;
    anEffect->mCurvedAlpha.SetCurve("b+0,255,0.006667,1,#6=B     $~###    }####");
    anEffect->mCurvedScale.SetCurve("b+0,4,0.006667,1,#6tu kP###    :M%fw   z~###");
    anEffect->mDScale = 0.0f;
    anEffect->mIsAdditive = true;
    anEffect->mDAlpha = 0.0f;
    anEffect->mOverlay = true;
    anEffect->mAngle = 0.0f;
    anEffect->mDAngle = 1.0f;
    anEffect->mGravity = 0.0f;
    mPostFXManager->AddEffect(anEffect);
}

void Board::DoHypercube(Piece *thePiece, Piece *theSwappedPiece)
{
    DoHypercube(thePiece, theSwappedPiece->mColor);
    gApp->PlaySample(SOUND_ELECTRO_PATH, 0, 1.0, 0.0);
    mLightningStorms.back()->AddLightning((int)thePiece->mX + 64, (int)thePiece->mY + 64,
                                          (int)theSwappedPiece->mX + 64, (int)theSwappedPiece->mY + 64);

    Effect* anEffect = new Effect(Effect::TYPE_LIGHT);
    anEffect->mFlags = 2;
    anEffect->mX = theSwappedPiece->mX + 64.0f;
    anEffect->mY = theSwappedPiece->mY + 64.0f;
    anEffect->mZ = 0.08f;
    anEffect->mValue[0] = 16.1f;
    anEffect->mValue[1] = -0.8f;
    anEffect->mAlpha = 0.0f;
    anEffect->mDAlpha = 0.1f;
    anEffect->mScale = 140.0f;
    mPostFXManager->AddEffect(anEffect);
}

void Board::BumpColumns(int theX, int theY, float thePower)
{
    if (mInUReplay)
        return;

    for (int aCol = 0; aCol < 8; aCol++)
    {
        Piece* aFirstBumpedPiece = nullptr;
        float aNewVel = 0.0f;
        float aBumpVel = 0.0f;

        // Row -1 stands for the floor just above the board
        for (int aRow = 10; aRow >= -1; aRow--)
        {
            Piece* aPiece = aRow >= 0 && aRow < 8 ? mBoard[aRow][aCol] : nullptr;
            bool setPiece = false;
            float aDX;
            float aDY;

            if (aPiece != nullptr && theY > aPiece->mY + 64.0f)
            {
                setPiece = true;
                aDX = aPiece->mX + 64.0f - theX;
                aDY = aPiece->mY + 64.0f - theY;
            }
            else if (aRow == -1)
            {
                aDX = (float)(aCol * 128 + 588 - theX);
                aDY = (float)(11 - theY);
            }
            else
                continue;

            float anAngle = atan2f(aDY, aDX);
            float aDist = max(sqrtf(aDX * aDX + aDY * aDY) / 128.0f - 1.0f, 0.0f);
            aBumpVel = fabs(sin(anAngle)) * (thePower / (aDist + 1.0f)) * S(-7.0f);

            if (!setPiece)
                continue;

            float aVel = aNewVel;
            if (aVel == 0.0f)
                aVel = aNewVel = aBumpVel;
            aVel = min(aVel, aPiece->mFallVelocity);
            aPiece->mFallVelocity = aVel;

            if (IsPieceSwapping(aPiece, false, false))
            {
                aFirstBumpedPiece = nullptr;
                for (int i = aRow; i < 8; i++)
                {
                    if (mBoard[i][aCol] != nullptr)
                        mBoard[i][aCol]->mFallVelocity = max(mBoard[i][aCol]->mFallVelocity, 0.0f);
                }
            }
            else if (aFirstBumpedPiece == nullptr)
                aFirstBumpedPiece = aPiece;
        }

        if (aFirstBumpedPiece != nullptr && WriteUReplayCmd(12))
        {
            EncodePieceRef(aFirstBumpedPiece);
            mUReplayBuffer.WriteShort((int)(aFirstBumpedPiece->mFallVelocity / 128.0f * 256.0f * 100.0f));
        }

        mBumpVelocities[aCol] = min(aBumpVel, aNewVel);
    }
}

void Board::ExplodeAtHelper(int theX, int theY)
{
    static const int aSmCheckPositions[9][2] =
    {
        {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}, {0, 0}
    };
    static const int aLgCheckPositions[13][2] =
    {
        {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1},
        {0, -2}, {-2, 0}, {2, 0}, {0, 2}, {0, 0}
    };

    int aXCenter = theX;
    int aYCenter = theY;
    Piece* aCenterPiece = GetPieceAt(theX, theY);
    if (aCenterPiece != nullptr)
    {
        aXCenter = (int)(aCenterPiece->mX + 64.0f);
        aYCenter = (int)(aCenterPiece->mY + 64.0f);
    }

    gExplodePoints[gExplodeCount][0] = aXCenter;
    gExplodePoints[gExplodeCount][1] = aYCenter;
    gExplodeCount++;

    Effect* aLight = new Effect(Effect::TYPE_LIGHT);
    aLight->mFlags = 2;
    aLight->mX = (float)theX;
    aLight->mY = (float)theY;
    aLight->mZ = 0.08f;
    aLight->mValue[0] = 45.1f;
    aLight->mValue[1] = -0.5f;
    aLight->mAlpha = 0.3f;
    aLight->mDAlpha = 0.06f;
    aLight->mScale = 300.0f;
    mPostFXManager->AddEffect(aLight);

    bool isLarge = HasLargeExplosions();
    int aNumOffsets = isLarge ? 13 : 9;
    const int (*aCheckPositions)[2] = isLarge ? aLgCheckPositions : aSmCheckPositions;

    for (int anOffset = 0; anOffset < aNumOffsets; anOffset++)
    {
        int anOffsetX = aCheckPositions[anOffset][0];
        int anOffsetY = aCheckPositions[anOffset][1];
        int aX = theX + anOffsetX * 128;
        int aY = theY + anOffsetY * 128;

        // Index 8 is only the centre in the small table
        Piece* aPiece = GetPieceAt(aX, aY);
        if (aPiece == nullptr || (aPiece->mExplodeDelay != 0 && anOffset != 8))
            continue;

        int aPieceCenterX = (int)(aPiece->mX + 64.0f);
        int aPieceCenterY = (int)(aPiece->mY + 64.0f);
        bool doChainReaction = false;
        int aDistVX = (int)((aX - theX) * 0.013f);
        int aDistVY = (int)((aY - theY) * 0.013f);

        if (anOffsetX != 0 || anOffsetY != 0)
        {
            for (int i = 0; i < 14; i++)
            {
                Effect* anEffect = new Effect(Effect::TYPE_STEAM);
                float anAngle = GetRandFloat() * SEXY_PI;
                float aSpeed = fabs(GetRandFloat()) * 2.0f;
                anEffect->mDX = cos(anAngle) * aSpeed + aDistVX;
                anEffect->mDY = sin(anAngle) * aSpeed + aDistVY;
                anEffect->mDX = fabs(GetRandFloat()) * 2.5f * anEffect->mDX;
                anEffect->mDY = fabs(GetRandFloat()) * 2.5f * anEffect->mDY;

                float aPct = fabs(GetRandFloat());
                aPct *= aPct;
                anEffect->mX = aXCenter * aPct + aPieceCenterX * (1.0f - aPct)
                    + cos(anAngle) * 64.0f * fabs(GetRandFloat());
                anEffect->mY = aYCenter * aPct + aPieceCenterY * (1.0f - aPct)
                    + sin(anAngle) * 64.0f * fabs(GetRandFloat());
                anEffect->mColor = Color(255, 96, 32, 64);
                anEffect->mDScale = 0.015f;
                anEffect->mIsAdditive = true;
                anEffect->mScale = fabs(GetRandFloat()) + 0.1f;
                mPostFXManager->AddEffect(anEffect);
            }

            for (int i = 0; i < 25; i++)
            {
                Effect* anEffect = new Effect(Effect::TYPE_GEM_SHARD);
                anEffect->mColor = gAllGemColors[aPiece->mColor + 1];

                float anAngle = (Rand() % 100) / 800.0f + i * 0.503f;
                float aSpeed = fabs(GetRandFloat()) * 1.2f + 1.2f;
                anEffect->mDX = cos(anAngle) * aSpeed + aDistVX;
                anEffect->mDY = sin(anAngle) * aSpeed + S(-2.0f) + aDistVY;

                if (aDistVX != 0 || aDistVY != 0)
                {
                    anAngle = GetRandFloat() * 3.14159f;
                    float aRadius = (float)(int)(GetRandFloat() * 48.0f);
                    anEffect->mX = (float)(aPieceCenterX + (int)(cos(anAngle) * aRadius));
                    anEffect->mY = (float)(aPieceCenterY + (int)(sin(anAngle) * aRadius));
                    anAngle = atan2f(anEffect->mY - aYCenter, anEffect->mX - aXCenter) + GetRandFloat() * 0.3f;
                    aSpeed = fabs(GetRandFloat()) + 3.5f;
                    anEffect->mDX = cos(anAngle) * aSpeed;
                    anEffect->mDY = sin(anAngle) * aSpeed - 2.0f;
                    anEffect->mDecel = GetRandFloat() * 0.005f + 0.98f;
                }
                else
                {
                    float aDist = i * (int)((i + 120) / 120.0) * -1.2f;
                    anEffect->mX = (aPieceCenterX - (int)(anEffect->mDX * aDist)) + 14.0f;
                    anEffect->mY = (aPieceCenterY - (int)(aDist * anEffect->mDY)) + 10.0f;
                }

                anEffect->mAngle = anAngle;
                anEffect->mDAngle = GetRandFloat() * 0.05f;
                anEffect->mGravity = 0.06f;
                anEffect->mValue[0] = GetRandFloat() * SEXY_PI * 2.0f;
                anEffect->mValue[1] = GetRandFloat() * SEXY_PI * 2.0f;
                anEffect->mValue[2] = (fabs(GetRandFloat()) * 3.0f + 1.0f) * 0.045f;
                anEffect->mValue[3] = (fabs(GetRandFloat()) * 3.0f + 1.0f) * 0.045f;
                anEffect->mDAlpha = (fabs(GetRandFloat()) * 2.0f + 4.0f) * -0.0025f;
                mPostFXManager->AddEffect(anEffect);
            }

            for (int i = 0; i < 14; i++)
            {
                Effect* anEffect = new Effect(Effect::TYPE_STEAM);
                float anAngle = (i * SEXY_PI + i * SEXY_PI) / 20.0f;
                float aSpeed = fabs(GetRandFloat()) * 5.75f + 0.5f;
                anEffect->mDX = cos(anAngle) * aSpeed + aDistVX;
                anEffect->mDY = sin(anAngle) * aSpeed + aDistVY;
                anEffect->mX = cos(anAngle) * 25.0f * fabs(GetRandFloat()) + aPieceCenterX;
                anEffect->mIsAdditive = false;
                anEffect->mY = sin(anAngle) * 25.0f * fabs(GetRandFloat()) + aPieceCenterY;
                anEffect->mScale = 0.5f;
                anEffect->mDScale = 0.005f;
                anEffect->mValue[1] = (1.0f - fabs(GetRandFloat() * 0.5f)) * anEffect->mValue[1];
                anEffect->mColor = Color(128, 128, 128);
                mPostFXManager->AddEffect(anEffect);
            }

            if (aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME))
                doChainReaction = true;
        }

        if (aPiece->mImmunityCount != 0)
            continue;

        if (aCenterPiece != nullptr)
        {
            aPiece->mMoveCreditId = max(aPiece->mMoveCreditId, aCenterPiece->mMoveCreditId);
            if (aCenterPiece->mMatchId == -1)
                aCenterPiece->mMatchId = mCurMoveCreditId++;
            aPiece->mMatchId = aCenterPiece->mMatchId;
        }

        if (doChainReaction)
            aPiece->mExplodeDelay = 15;
        else if (aPiece->IsFlagSet(Piece::PIECEFLAG_POINT_MULTIPLIER))
            aPiece->mExplodeDelay = 5;
        else if (!mInUReplay)
        {
            if (aPiece->IsFlagSet(Piece::PIECEFLAG_LASER))
            {
                // Cancel a row or column storm that has not started yet
                int anIdx = FindStormIdxFor(aPiece);
                if (anIdx != -1)
                {
                    LightningStorm* aStorm = mLightningStorms[anIdx];
                    if (aStorm->mUpdateCnt == 0 && (uint)aStorm->mStormType <= LightningStorm::STORM_VERT)
                    {
                        delete aStorm;
                        mLightningStorms.erase(mLightningStorms.begin() + anIdx);
                        aPiece->mDestructing = false;
                    }
                }
            }

            if ((aPiece->IsFlagSet(Piece::PIECEFLAG_FLAME) || !TriggerSpecial(aCenterPiece, aPiece))
                && aPiece->mCanDestroy)
            {
                aPiece->mIsExploding = true;
                AddPoints((int)aPiece->mX, (int)aPiece->mY, 20, gAllGemColors[aPiece->mColor + 1],
                          aPiece->mMatchId, true, true, aPiece->mMoveCreditId);
                DeletePiece(aPiece);
            }
        }
    }
}

void Board::MatchMade(SwapData *theSwapData)
{
    int aNewTime = mIdleTicks - mLastMatchTick;

    if (theSwapData != nullptr && !theSwapData->mForceSwap)
        DecrementAllCounterGems();

    if (!AllowSpeedBonus())
        return;

    float aModePointMultiplier = 0.0f;
    mMatchTallyCount++;
    mWantHintTicks = 0;

    if (mSpeedBonusCount >= 9 && mSpeedBonusFlameModePct == 0.0f)
    {
        // The unsigned conversion is in the exe: times under 100 wrap and clamp to 1.5
        float aPct = max(0.0f, min(1.0f + (uint)(aNewTime - 100) / 80.0f, 1.5f));
        float aDiff = aPct - (float)mSpeedBonusNum;
        if (aDiff > 0.0f)
        {
            mSpeedBonusNum = min(mSpeedBonusNum + min(aDiff * 0.075f, 0.1f), 1.0);
            if (mSpeedBonusNum >= 1.0 && mSpeedBonusFlameModePct == 0.0f)
            {
                mSpeedBonusNum = 1.0;
                mSpeedBonusDisp.SetCurve("b+0,1,0.05,1,####         ~~###");
                DoSpeedText(0);
            }
        }
    }

    if (mSpeedBonusCount > 0 || (mLastMatchTime >= 0 && (uint)(aNewTime + mLastMatchTime) <= 300))
    {
        if (mSpeedBonusCount == 0)
            mSpeedBonusDisp.SetCurve("b+0,1,0.05,1,####         ~~###");

        mSpeedBonusCount++;
        mSpeedBonusCountHighest = max(mSpeedBonusCountHighest, mSpeedBonusCount);
        mSpeedBonusPointsGlow.SetCurve("b+0,1,0.033333,1,#### ;I-7l        f####");
        mSpeedBonusPointsScale.SetCurve("b+1,2,0.033333,1,####  >4###       c####");

        PointsList& aList = mPointsManager->mPointsList;
        for (int i = 0; i < (int)aList.size(); i++)
        {
            Points* aPoints = aList[i];
            if (aPoints->mUpdateCnt != 0)
                continue;

            int aBonus = min(20 * (mSpeedBonusCount + 1), 200);
            aModePointMultiplier = GetModePointMultiplier();
            mSpeedBonusPoints = (int)(aModePointMultiplier * (aBonus * mPointMultiplier) + mSpeedBonusPoints);
            AddPoints((int)aPoints->mX, (int)aPoints->mY, aBonus, aPoints->mColor, aPoints->mId,
                      false, true, aPoints->mMoveCreditId);
            aPoints->mUpdateCnt++;
            break;
        }
    }

    mLastMatchTime = aNewTime;
    mLastMatchTick = mIdleTicks;
    EncodeSpeedBonus();
}

void Board::MouseDown(int x, int y, int theBtnNum, int theClickCount)
{
    if (mInReplay)
        return;

    if (mUserPaused || mVisPausePct > 0.5f)
    {
        mUserPaused = false;
        return;
    }

    if (!CanPlay())
        return;

    mCursorSelectPos.mX = -1;
    mCursorSelectPos.mY = -1;
    mMouseDownX = x;
    mMouseDownY = y;
    mMouseDown = true;

    int aBoardX = (int)(x / S(1.0f));
    int aBoardY = (int)(y / S(1.0f));
    int aCol = GetColAt(aBoardX);
    int aRow = GetRowAt(aBoardY);
    Piece* aSelected = GetSelectedPiece();
    Piece* aPiece = nullptr;

    if (theBtnNum == 0)
    {
        aPiece = GetPieceAt(aBoardX, aBoardY);
        if (aPiece == aSelected)
            return;

        if (aPiece != nullptr)
        {
            aRow = aPiece->mRow;
            aCol = aPiece->mCol;
        }
        else
            aPiece = GetPieceAtRowCol(aRow, aCol);
    }

    // A right click, a click on a gem that is still moving or a second click all deselect
    bool isMovingPiece = theBtnNum == 0 && aPiece != nullptr && GetPieceAt(aBoardX, aBoardY) == nullptr;
    if (theBtnNum != 0 || isMovingPiece || aPiece == aSelected)
    {
        if (aSelected != nullptr)
        {
            aSelected->mSelected = false;
            aSelected->mSelectorAlpha.SetConstant(0.0);
        }
        return;
    }

    if (aSelected != nullptr)
    {
        if (mLightningStorms.empty() && !QueueSwap(aSelected, aRow, aCol))
        {
            aSelected->mSelected = false;
            aSelected->mSelectorAlpha.SetConstant(0.0);
            if (aPiece != nullptr)
            {
                aPiece->mSelected = true;
                aPiece->mSelectorAlpha.SetConstant(1.0);
            }
        }
    }
    else if (aPiece != nullptr)
    {
        if (aPiece->IsButton())
            QueueSwap(aPiece, aPiece->mRow, aPiece->mCol);
        else
        {
            aPiece->mSelected = true;
            aPiece->mSelectorAlpha.SetConstant(1.0);
            gSexyApp->PlaySample(SOUND_SELECT);
        }
    }
}

void Board::KeyDown(KeyCode theKeyCode)
{
    if (mInReplay)
        return;

    int aDirX = 0;
    int aDirY = 0;
    bool selectPiece = false;    // WASD swaps the selected gem
    bool moveCursor = false;     // The arrows move the cursor

    switch ((int)theKeyCode)
    {
    case 27:    // Escape
        if (!mTimeExpired)
            ButtonDepress(1);
        break;
    case KEYCODE_SPACE:
    {
        Piece* aSelected = GetSelectedPiece();
        if (aSelected != nullptr)
        {
            aSelected->mSelected = false;
            aSelected->mSelectorAlpha.SetConstant(0.0);
        }
        else
            selectPiece = true;
        break;
    }
    case KEYCODE_LEFT:  moveCursor = true; aDirX = -1; break;
    case KEYCODE_UP:    moveCursor = true; aDirY = -1; break;
    case KEYCODE_RIGHT: moveCursor = true; aDirX = 1;  break;
    case KEYCODE_DOWN:  moveCursor = true; aDirY = 1;  break;
    case 'A':           selectPiece = true; aDirX = -1; break;
    case 'D':           selectPiece = true; aDirX = 1;  break;
    case 'S':           selectPiece = true; aDirY = 1;  break;
    case 'W':           selectPiece = true; aDirY = -1; break;
    }

    if (mTimeExpired || !CanPlay())
        return;

    Piece* aSwapPiece = nullptr;
    if (selectPiece && GetSelectedPiece() == nullptr)
    {
        // Pick the gem under the cursor, or under the mouse if there is no cursor yet
        int aCursorX = mCursorSelectPos.mX;
        Piece* aPiece;
        if (aCursorX == -1)
        {
            aPiece = GetPieceAt((int)(mWidgetManager->mLastMouseX / S(1.0f)),
                                (int)(mWidgetManager->mLastMouseY / S(1.0f)));
        }
        else
            aPiece = GetPieceAt(aCursorX * 128 + 588, mCursorSelectPos.mY * 128 + 139);

        if (aPiece != nullptr)
        {
            if (aPiece->IsButton())
            {
                if (aCursorX != -1)
                    aSwapPiece = aPiece;
            }
            else
            {
                if (aDirX == 0 && aDirY == 0 && aCursorX == -1)
                    return;
                if (!IsPieceSwapping(aPiece, false, false))
                {
                    aPiece->mSelected = true;
                    aPiece->mSelectorAlpha.SetConstant(1.0);
                }
            }
        }
    }

    if (aDirX == 0 && aDirY == 0 && aSwapPiece == nullptr)
        return;

    Piece* aPiece = aSwapPiece != nullptr ? aSwapPiece : GetSelectedPiece();
    if (aPiece != nullptr)
    {
        Piece* aTarget = GetPieceAtRowCol(aPiece->mRow + aDirY, aPiece->mCol + aDirX);
        if (IsGameSuspended() || aTarget == nullptr
            || !QueueSwap(aPiece, aPiece->mRow + aDirY, aPiece->mCol + aDirX))
        {
            aPiece->mSelected = false;
            aPiece->mSelectorAlpha.SetCurve("b+0,1,0.066667,1,~###         ~#@yd");
            return;
        }
    }

    if (mCursorSelectPos.mX == -1)
    {
        if (!selectPiece)
        {
            mCursorSelectPos.mX = aDirX < 0 ? 3 : aDirX + 3;
            mCursorSelectPos.mY = aDirY < 0 ? 3 : aDirY + 3;
        }
        return;
    }

    if (moveCursor)
    {
        mCursorSelectPos.mX = max(0, min(aDirX + mCursorSelectPos.mX, 7));
        mCursorSelectPos.mY = max(0, min(aDirY + mCursorSelectPos.mY, 7));
    }
}

void Board::ButtonDepress(int theId)
{
    gApp->PlaySample(SOUND_BUTTON_RELEASE, 0, 1.0, 0.0);

    switch (theId)
    {
    case 0: // Hint
        if (mBoardHidePct == 0.0f)
            ShowHint(true);
        break;

    case 1: // Menu
    {
        OptionsDialog* aDialog = new OptionsDialog(true);
        gApp->AddDialog(DIALOG_OPTIONS, aDialog);
        gApp->ShowBoostWidget(aDialog->mWidth / 2 - IMAGE_BOOSTBAR_BKG->mWidth / 2, S(-300), aDialog, false);
        aDialog->mX = S(1036) - aDialog->mWidth / 2;
        aDialog->mY = S(400);
        BringToFront(aDialog);
        break;
    }

    case 2: // Reset
        if (mGameOverCount == 0)
        {
            Bej3Dialog* aDialog = (Bej3Dialog*)gApp->DoDialog(DIALOG_RESET, true, L"RESET",
                L"Abandon the current game and start over?", L"", Dialog::BUTTONS_YES_NO);
            aDialog->mX = S(1036) - aDialog->mWidth / 2;
            aDialog->mY = S(500);
            gApp->ShowBoostWidget(aDialog->mWidth / 2 - IMAGE_BOOSTBAR_BKG->mWidth / 2, S(-300), aDialog, false);
            aDialog->mDialogListener = this;
            aDialog->mFlushPriority = 1;
        }
        break;

    case 3: // Replay
        mWatchedCurReplay = true;
        RewindToReplay(mCurReplayData);
        mReplayButton->SetDisabled(true);
        break;
    }
}

void Board::DialogButtonDepress(int theDialogId, int theButtonId)
{
    Bej3Dialog* aDialog = (Bej3Dialog*)gApp->GetDialog(theDialogId);

    if (theDialogId == DIALOG_TUTORIAL)
    {
        if (!mDeferredTutorialVector.empty())
        {
            if (theButtonId == Dialog::ID_YES)
            {
                mDeferredTutorialVector.erase(mDeferredTutorialVector.begin());
                if (((HintDialog*)aDialog)->mNoHintsCheckbox->IsChecked())
                {
                    gApp->mProfile->mTutorialFlags |= 0xFFFFFFFC;
                    mTutorialFlags = gApp->mProfile->mTutorialFlags;
                    mDeferredTutorialVector.clear();
                }
            }
            else
            {
                // Watch the match that triggered the hint again
                ReplayData aReplayData(mDeferredTutorialVector.front().mReplayData);
                RewindToReplay(aReplayData);
                mReplayIgnoredMoves = 0;
            }
        }
        mTutorialPieceIrisPct.SetConstant(0.0);
    }
    else if (theDialogId == DIALOG_RESET)
    {
        if (gApp->mBoostWidget != nullptr)
            gApp->mBoostWidget->CommitChanges();

        if (theButtonId == Dialog::ID_YES)
        {
            aDialog->SetVisible(false);
            gApp->DoNewBlitzGame();
            aDialog->SetVisible(true);
        }
    }
    else
        return;

    aDialog->Kill();
}

void Board::ProcessMatches(std::vector<MatchSet> theMatches)
{
}

void Board::DrawGemLighting(Graphics *g, Piece *thePiece, float theX, float theY, float theZ, float theBrightness,
                            float theFalloffFactor, float theFalloffBias)
{
    Graphics3D* g3D = g->Get3D();
    if (GetPieceAlpha() < 1.0f || mInReplay || g3D == nullptr || !g3D->SupportsPixelShaders())
        return;

    gFrameLightCount++;
    g->PushState();
    g->SetColorizeImages(true);
    g->SetDrawMode(1);

    int aCel = (int)min(IMAGE_GEMS_RED->GetCelCount() * thePiece->mRotPct,
                        (float)(IMAGE_GEMS_RED->GetCelCount() - 1));
    RenderEffect* anEffect = g3D->GetEffect(EFFECT_GEM_LIGHT);
    Image* anImage = *(Image**)gResources[IMAGE_GEMSNORMAL_RED_ID + thePiece->mColor];
    Rect aCelRect = anImage->GetCelRect(aCel);

    float aLightPosition[4] =
    {
        (S(theX) - S(thePiece->mX) + aCelRect.mX) / anImage->mWidth,
        (S(theY) - S(thePiece->mY) + aCelRect.mY) / anImage->mHeight,
        theZ,
        0.0f
    };
    anEffect->SetParameter("LightPosition", aLightPosition, 4);

    float aLightParams[4] = { theBrightness, theFalloffFactor, theFalloffBias, 0.0f };
    anEffect->SetParameter("LightParams", aLightParams, 4);

    for (RenderEffectAutoState aState(g, anEffect, 1); !aState.IsDone(); ++aState)
        g->DrawImageCel(anImage, (int)S(thePiece->mX), (int)S(thePiece->mY), aCel);

    g->PopState();
}

void Board::DrawCountPopups(Graphics *g)
{
    int aX = S(524) - S(95);

    g->SetColorizeImages(true);
    g->SetDrawMode(0);
    Color aShadowColor(0, 0, 0, 128);

    if (mGemCountAlpha.GetOutVal() != 0.0)
    {
        Color aColor(96, 96, 255);
        int aY = (int)(S(459) - S(128) * 0.185f);
        double aVisibility = mGemScalarAlpha.GetOutVal() * GetPieceAlpha();
        float aScale = (float)((1.0 - mGemScalarAlpha.GetOutVal()) * 2.0 + 2.0);
        aColor.mAlpha = (int)(aVisibility * 255.0);
        g->SetColor(aColor);
        g->PushState();

        SexyString aString = StrFormat(L"%d", mGemCountValueDisp);
        int aWidth = FONT_POPUP_COUNT->StringWidth(aString);
        int anAscent = FONT_POPUP_COUNT->GetAscent();
        g->SetFont(FONT_POPUP_COUNT);
        g->SetScale(aScale, aScale, (float)aX, (float)aY);
        g->DrawString(aString, aX - aWidth / 2, aY + anAscent / 2);

        // A larger copy with a drop shadow bursts outwards
        float aBurstScale = (float)(mGemCountCurve.GetOutVal() * 0.9f);
        double aBurstAlpha = mGemCountAlpha.GetOutVal();
        g->SetScale(aBurstScale, aBurstScale, (float)aX, (float)aY);
        aShadowColor.mAlpha = (int)(aBurstAlpha * 128.0);
        g->SetColor(aShadowColor);
        g->DrawString(aString, aX + S(8) - aWidth / 2, aY + S(8) + anAscent / 2);
        aColor.mAlpha = (int)(aBurstAlpha * 255.0);
        g->SetColor(aColor);
        g->DrawString(aString, aX - aWidth / 2, aY + anAscent / 2);
        g->PopState();

        g->SetFont(FONT_POPUP_TEXT);
        aString = L"GEMS";
        int aTextX = aX + S(10) - g->StringWidth(aString) / 2;
        g->SetColor(Color(255, 255, 255, (int)(aBurstAlpha * 255.0)));
        g->DrawString(aString, aTextX, S(130) + aY);
    }

    if (mCascadeCountAlpha.GetOutVal() > 0.0)
    {
        int aY = (int)S(663.8f);
        Color aColor(255, 64, 64);
        double aVisibility = mCascadeScalarAlpha.GetOutVal() * GetPieceAlpha();
        float aScale = (float)((1.0 - mCascadeScalarAlpha.GetOutVal()) * 0.9f + 1.0);
        aColor.mAlpha = (int)(aVisibility * 255.0);

        SexyString aString = StrFormat(L"%d", mCascadeCountValueDisp);
        int aWidth = FONT_POPUP_COUNT->StringWidth(aString);
        int anAscent = FONT_POPUP_COUNT->GetAscent();
        g->PushState();
        g->SetFont(FONT_POPUP_COUNT);
        g->SetColor(aColor);
        g->SetScale(aScale, aScale, (float)aX, (float)aY);
        g->DrawString(aString, aX - aWidth / 2, aY + anAscent / 2);

        float aBurstScale = (float)mCascadeCountCurve.GetOutVal();
        double aBurstAlpha = mCascadeCountAlpha.GetOutVal();
        g->SetScale(aBurstScale, aBurstScale, (float)aX, (float)aY);
        aShadowColor.mAlpha = (int)(aBurstAlpha * 128.0);
        g->SetColor(aShadowColor);
        g->DrawString(aString, aX + S(8) - aWidth / 2, aY + S(8) + anAscent / 2);
        aColor.mAlpha = (int)(aBurstAlpha * 255.0);
        g->SetColor(aColor);
        g->DrawString(aString, aX - aWidth / 2, aY + anAscent / 2);
        g->PopState();

        g->SetFont(FONT_POPUP_TEXT);
        aString = L"CASCADES";
        int aTextX = aX - g->StringWidth(aString) / 2;
        g->SetColor(Color(255, 255, 255, (int)(aBurstAlpha * 255.0)));
        g->DrawString(aString, aTextX, S(130) + aY);
    }
}

void Board::DrawComplements(Graphics *g)
{
    if (mComplementAlpha.GetOutVal() == 0.0)
        return;

    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255, (int)(mComplementAlpha.GetOutVal() * 255.0 * GetPieceAlpha())));

    float aScale = (float)mComplementScale.GetOutVal();
    Utils::DrawImageCentered(g, *(Image**)gResources[IMAGE_COMPLEMENT_GOOD_ID + mComplementNum],
                             (float)S(1036), (float)S(450), 0, aScale, aScale);
}

void Board::DrawPointMultiplier(Graphics *g, bool front)
{
    Rect anOldClip = g->mClipRect;
    Graphics3D* g3D = g->Get3D();
    SexyTransform2D aTrans;

    if (g3D != nullptr && mIsWholeGameReplay)
        g3D->PopTransform(aTrans);

    int aBaseX = mIsWholeGameReplay ? S(420) : S(241);
    int aBaseY = mIsWholeGameReplay ? S(435) : S(255);

    if (!front)
    {
        if (mPrevPointMultAlpha.GetOutVal() != 0.0 && mPointMultiplier > 2)
        {
            g->SetColor(Color(255, 255, 255, (int)(mPrevPointMultAlpha.GetOutVal() * 255.0)));
            g->SetFont(FONT_MULTIPLIER);
            SexyString aString = StrFormat(L"x%d", mPointMultiplier - 1);
            int aWidth = FONT_MULTIPLIER->StringWidth(aString);
            g->DrawString(aString, (int)(aBaseX - aWidth * 0.5), aBaseY + 4 * S(5));
        }

        if (mPointMultPosPct.GetOutVal() == 1.0 && mPointMultiplier >= 1)
        {
            Color aColor = Color::White;
            aColor.mAlpha = (int)(GetAlpha() * 255.0f);
            g->SetColor(aColor);
            g->SetFont(FONT_MULTIPLIER);
            SexyString aString = StrFormat(L"x%d", mPointMultiplier);
            double aSlidePct = mSlideUIPct.GetOutVal();
            int aWidth = FONT_MULTIPLIER->StringWidth(aString);
            g->DrawString(aString, (int)(aBaseX - aWidth * 0.5 + S(-700) * aSlidePct), aBaseY + 4 * S(5));
        }

        // Matches the exe, which leaves without restoring the transform here
        return;
    }

    if (mPointMultiplier > 1 && (mPointMultTextMorph.IsDoingCurve() || mPointMultAlpha.IsDoingCurve()))
    {
        SexyString aString = StrFormat(L"x%d", mPointMultiplier);

        Point aSrc = S(mSrcPointMultPos);
        int aSrcX = aSrc.mX;
        int aSrcY = aSrc.mY;
        int aCenterX = S(1036);
        int aCenterY = S(500);
        int aDestX = aBaseX - S(3);
        int aDestY = aBaseY - S(2);
        int aX;
        int aY;

        double aPct = mPointMultPosPct.GetOutVal();
        if (mTimeExpired)
        {
            double aSecondHalf = max((aPct - 0.5) * 2.0, 0.0);
            double aFirstHalf = max(1.0 - aPct * 2.0, 0.0);
            double aMiddle = 1.0 - fabs((aPct - 0.5) * 2.0);
            aX = (int)(aMiddle * aCenterX) + (int)(aFirstHalf * aSrcX) + (int)(aDestX * aSecondHalf);
            aY = (int)(aDestY * aSecondHalf) + (int)(aCenterY * aMiddle) + (int)(aSrcY * aFirstHalf);
        }
        else
        {
            float aDestPct = (float)max(aPct, 0.0);
            double aSrcPct = max(1.0 - aPct, 0.0);
            aX = (int)(aDestPct * aDestX) + (int)(aSrcPct * aSrcX);
            aY = (int)(aSrcY * aSrcPct) + (int)(aDestY * aDestPct);
        }

        aY += (int)S((float)mPointMultYAdd.GetOutVal());

        if (mTimeExpired)
        {
            double aMiddle = fabs((mPointMultPosPct.GetOutVal() - 0.5) * 2.0);
            int anOldY = aY;
            aY = (int)(S(480) * (1.0 - aMiddle)) + (int)(anOldY * aMiddle);
            aX = (int)(aMiddle * aX) + (int)((1.0 - aMiddle) * S(1036));
        }

        g->PushState();
        if (mTimeExpired)
            gGR->SetScale(g, 0.292f, 0.292f, (float)aX, (float)aY);
        else if (mPointMultScale.GetOutVal() != 1.0)
        {
            float aScale = (float)mPointMultScale.GetOutVal();
            gGR->SetScale(g, aScale, aScale, (float)aX, (float)aY);
        }

        Color aColor = mPointMultColor;
        float aWhitePct = (float)mPointMultAlpha.GetOutVal();
        aColor.mRed = (int)((255 - mPointMultColor.mRed) * aWhitePct + mPointMultColor.mRed);
        aColor.mGreen = (int)((255 - mPointMultColor.mGreen) * aWhitePct + mPointMultColor.mGreen);
        aColor.mBlue = (int)((255 - mPointMultColor.mBlue) * aWhitePct + mPointMultColor.mBlue);
        aColor.mAlpha = (int)(GetPieceAlpha() * 255.0 * (1.0 - mSlideUIPct.GetOutVal())
                              * mPointMultAlpha.GetOutVal() * (1.0 - mPointMultTextMorph.GetOutVal()) * 0.5);
        g->SetColor(aColor);
        gGR->DrawImageCel(g, IMAGE_MULTIPLIER_LARGE_BACK,
                        aX - IMAGE_MULTIPLIER_LARGE_BACK->GetCelWidth() / 2,
                        aY - IMAGE_MULTIPLIER_LARGE_BACK->GetCelHeight() / 2, mPointMultiplier - 1);

        aColor.mAlpha = (int)(GetPieceAlpha() * 255.0 * (1.0 - mSlideUIPct.GetOutVal())
                              * (1.0 - mPointMultTextMorph.GetOutVal()));
        g->SetColor(aColor);
        gGR->DrawImageCel(g, IMAGE_MULTIPLIER_LARGE_FRONT,
                        aX - IMAGE_MULTIPLIER_LARGE_BACK->GetCelWidth() / 2,
                        aY - IMAGE_MULTIPLIER_LARGE_BACK->GetCelHeight() / 2, mPointMultiplier - 1);
        g->PopState();
    }

    if (g3D != nullptr && mIsWholeGameReplay)
        g3D->PushTransform(aTrans);

    g->mClipRect = anOldClip;
}

void Board::DrawAnnouncement(Graphics *g, const SexyString &theString, float theScale, float theAlpha)
{
    if (theScale == 0.0f)
        return;

    g->PushState();
    g->SetFont(FONT_HUGE);
    g->SetColor(Color::White);
    g->mColor.mAlpha = (int)(GetAlpha() * theAlpha * (1.0f - mVisPausePct));

    Graphics3D* g3D = g->Get3D();
    if (g3D != nullptr)
    {
        SexyTransform2D aTrans;
        aTrans.Translate((float)(S(-1036) - g->mTransX), (float)S(-480));
        aTrans.Scale(theScale, theScale);
        aTrans.Translate((float)(S(1036) + g->mTransX), (float)S(480));
        g3D->PushTransform(aTrans);
    }
    else
        g->SetScale(theScale, theScale, (float)S(1036), (float)S(500));

    g->WriteString(theString, S(1036), S(500), -1, 0);

    if (g3D != nullptr)
        g3D->PopTransform();
    g->PopState();
}

void Board::DrawIris(Graphics *g, int theCX, int theCY, float theAlpha, float theScale)
{
    Graphics3D* g3D = g->Get3D();
    float anAlpha = GetAlpha() * theAlpha;

    if (g3D != nullptr)
    {
        // A screen sized quad with the hole texture centred on the point
        int aWidth = S(1920);
        int aHeight = S(1200);
        float aSize = (float)aWidth;
        float aU0 = -((theCX + g->mTransX) / aSize) * theScale + 0.5f;
        float aV0 = -theCY / aSize * theScale + 0.5f;
        float aU1 = ((aWidth - theCX) - g->mTransX) / aSize * theScale + 0.5f;
        float aV1 = (aHeight - theCY) / aSize * theScale + 0.5f;

        SexyVertex2D aVertices[4] =
        {
            SexyVertex2D(0.0f, 0.0f, aU0, aV0),
            SexyVertex2D(aSize, 0.0f, aU1, aV0),
            SexyVertex2D(0.0f, (float)aHeight, aU0, aV1),
            SexyVertex2D(aSize, (float)aHeight, aU1, aV1)
        };

        g3D->SetTextureWrap(0, false);
        g3D->SetTexture(0, IMAGE_TRANSPARENT_HOLE);
        g3D->DrawPrimitiveEx(SexyVF_XYZRHW | SexyVF_Diffuse | SexyVF_Specular | SexyVF_Tex1, Graphics3D::PT_TriangleStrip, aVertices, 2,
                             Color(0, 0, 0, (int)(anAlpha * 255.0f)), 0, 0.0f, 0.0f);
    }
    else
    {
        int aWidth = (int)(IMAGE_TRANSPARENT_HOLE->mWidth / theScale * 6.0);
        int aHeight = (int)(6.0 * (IMAGE_TRANSPARENT_HOLE->mHeight / theScale));
        int aLeft = theCX - aWidth / 2;
        int aTop = theCY - aHeight / 2;

        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, (int)(anAlpha * 255.0f)));
        g->DrawImage(IMAGE_TRANSPARENT_HOLE, Rect(aLeft, aTop, aWidth, aHeight),
                     Rect(0, 0, IMAGE_TRANSPARENT_HOLE->mWidth, IMAGE_TRANSPARENT_HOLE->mHeight));

        g->SetColor(Color(0, 0, 0, (int)(anAlpha * 255.0f)));
        g->FillRect(0, 0, mWidth, aTop);
        g->FillRect(0, aTop, aLeft, aHeight);
        g->FillRect(aWidth + aLeft, aTop, mWidth - aLeft - aWidth, aHeight);
        g->FillRect(0, aHeight + aTop, mWidth, mHeight - aTop - aHeight);
    }
}

void Board::DrawReplayOverlay(Graphics *g)
{
    Graphics3D* g3D = g->Get3D();
    g->SetDrawMode(0);

    bool wasRewinding = false;
    if (mRewinding)
    {
        g->PushState();
        g->Translate((int)-g->mTransX, (int)-g->mTransY);
        int aTimestamp = gGR->GetLastOperationTimestamp();
        gGR->ExecuteOperations(g, aTimestamp);
        g->PopState();
        gGR->ClearOperationsFrom(mPlaybackTimestamp);
        wasRewinding = true;
    }

    if ((mInReplay || wasRewinding) && !mIsOneMoveReplay && !mIsWholeGameReplay)
    {
        MTRand::SetRandAllowed(true);

        if (g3D != nullptr)
        {
            // Tape noise. The one pixel widths are what the exe passes
            if (mRewinding)
            {
                g->SetColor(Color(0x201000));
                g->FillRect(gApp->mScreenBounds.mX, 0, 1, mHeight);

                int anAge = mPlaybackTimestamp - gGR->GetFirstOperationTimestamp();
                for (int i = 0; i < min(5 * anAge, 50); i++)
                {
                    g->SetColor(Color(255, 0, 0, 40));
                    int aLength = mRewindRand.Next() % 30 + 30;
                    g->FillRect(gApp->mScreenBounds.mX, mRewindRand.Next() % mHeight, 1, aLength);
                }

                g->SetDrawMode(1);
                for (int i = 0; i < min(anAge / 3, 5); i++)
                {
                    g->SetColor(Color(0, 255, 0, 64));
                    int aLength = mRewindRand.Next() % 10 + 2;
                    g->FillRect(gApp->mScreenBounds.mX, mRewindRand.Next() % mHeight, 1, aLength);
                }
            }
            else
            {
                g->SetColor(Color(0, 0, 0));
                g->FillRect(gApp->mScreenBounds.mX, 0, 1, mHeight);
                g->SetDrawMode(1);
                for (int i = 0; i < (int)(mRewindRand.Next() % 3) + 2; i++)
                {
                    g->SetColor(Color(0, 255, 0, 4));
                    int aLength = mRewindRand.Next() % 6 + 4;
                    g->FillRect(gApp->mScreenBounds.mX, mRewindRand.Next() % mHeight, 1, aLength);
                }
            }

            if (g3D->SupportsPixelShaders())
            {
                g->SetColor(Color::White);
                g->SetDrawMode(0);

                SharedRenderTarget aSharedRT;
                DDImage* aScreenImage = aSharedRT.LockScreenImage("Rewind");
                Rect aScreenRect = gApp->mScreenBounds;
                RenderEffect* anEffect = g3D->GetEffect(EFFECT_REWIND);
                for (RenderEffectAutoState aState(g, anEffect, 1); !aState.IsDone(); ++aState)
                {
                    g->DrawImage(aScreenImage, aScreenRect,
                                 Rect(0, 0, aScreenImage->mWidth, aScreenImage->mHeight));
                }
                aSharedRT.Unlock();
            }
        }
        else if (mRewinding)
        {
            g->SetColor(Color(64, 64, 64, 128));
            g->FillRect(0, 0, mWidth, mHeight);
            g->SetDrawMode(0);
            for (int i = 0; i < (int)(mRewindRand.Next() % 10) + 6; i++)
            {
                g->SetColor(Color(255, 255, 255, 64));
                int aThickness = (mRewindRand.Next() & 1) + 1;
                g->FillRect(0, mRewindRand.Next() % mHeight, mWidth, aThickness);
            }
        }

        MTRand::SetRandAllowed(false);
    }

    bool isWatching = mInReplay && !mRewinding && !mIsOneMoveReplay && !mIsWholeGameReplay;
    if (((mIsWholeGameReplay || mIsOneMoveReplay) && (g3D == nullptr || gApp->mBoard == this)) || isWatching)
    {
        // Blinking replay indicator
        if ((gApp->mUpdateCount / 10) % 2 == 0)
        {
            g->SetColorizeImages(false);
            g->DrawImage(IMAGE_REPLAY, (int)(mWidth - 1.1f * IMAGE_REPLAY->mWidth),
                         (int)(mHeight - IMAGE_REPLAY->mHeight * 1.1f));
        }
    }
}

void Board::DrawOverlay(Graphics *g, int thePriority)
{
    DrawPointMultiplier(g, false);

    if (mSlideUIPct.GetOutVal() >= 1.0 && mGameOverCount > 0)
    {
        double aPct = mTutorialPieceIrisPct.GetOutVal();
        if (aPct != 0.0 && mTimeExpired)
        {
            DrawIris(g, S(800), S(100), (float)(aPct * 0.78), (float)(1.2 - (1.0 - aPct) * 2.0));
        }
        return;
    }

    DrawTimer(g);

    if (mBoardDarken > 0.0f)
    {
        g->SetClipRect(gApp->mScreenBounds);
        g->SetColor(Color(0, 0, 0, (int)(GetAlpha() * mBoardDarken * 128.0f)));
        g->FillRect(S(-160), 0, S(1920), S(1200));
        g->SetColor(Color::White);
        DrawPieces(g, true);
    }

    DrawLightning(g);

    if (WantsHideOnPause())
    {
        g->SetFont(FONT_HUGE);
        g->SetColor(Color(255, 255, 255, (int)(mVisPausePct * 255.0f)));
        SexyString aString = L"PAUSED";
        int aWidth = g->GetFont()->StringWidth(aString);
        g->DrawString(aString, S(1036) - aWidth / 2, S(540));
    }

    mWidgetManager->FlushDeferredOverlayWidgets(1);
    DrawCountPopups(g);
    DrawComplements(g);
    DrawPointMultiplier(g, true);
    DrawReplayOverlay(g);

    if (mTutorialPieceIrisPct.GetOutVal() != 0.0 && !mDeferredTutorialVector.empty())
    {
        Piece* aPiece = GetPieceById(mDeferredTutorialVector.front().mPieceId);
        if (aPiece != nullptr)
        {
            double aPct = mTutorialPieceIrisPct.GetOutVal();
            DrawIris(g, (int)S(aPiece->mX + 64.0f), (int)S(aPiece->mY + 64.0f),
                     (float)(aPct * 0.78), (float)(3.0 - (1.0 - aPct) * 2.0));
        }
    }

    if (mGameOverCount > 0)
    {
        DrawAnnouncement(g, L"GAME OVER", (float)mGameOverScale.GetOutVal(),
                         (float)(mGameOverAlpha.GetOutVal() * 255.0));
    }

    if (mLevelCompleteCount > 0 && mLevelCompleteCount < 200)
    {
        g->SetFont(FONT_HUGE);
        g->SetColor(Color::White);
        WriteCenteredLine(g, S(500), L"YOU WIN!");
    }

    if (mReplayFadeout.GetOutVal() != 0.0)
    {
        g->SetColor(Color(255, 255, 255, (int)(mReplayFadeout.GetOutVal() * 255.0)));
        g->FillRect(S(-160), 0, S(1920), S(1200));
    }

    // Debug readout
    if (gApp->mShowFPS)
    {
        g->SetFont(FONT_TOOLTIP);
        g->SetColor(Color::White);
        if (mBackground != nullptr)
            g->DrawString(GetFileName(mBackground->mPath), S(6), S(22));
        g->DrawString(StrFormat(L"%d", mUpdateCnt), S(1520), S(22));
        if (mSettlingDelay > 0)
        {
            g->SetColor(Color(255, 0, 0));
            g->FillRect(25, 25, 25, 25);
        }
    }

    // The previous board sliding away after a restart
    if (mRestartPrevImage != nullptr)
    {
        DDImage* anImage = gApp->mRestartRT.Lock(gApp->mScreenBounds.mWidth, gApp->mScreenBounds.mHeight,
                                                     0, nullptr);
        g->SetColor(Color::White);

        int aScreenHeight = gApp->mScreenBounds.mHeight;
        int aSplit = (int)(mRestartPct.GetOutVal() * aScreenHeight);
        int aTop = max(0, min(aSplit, aScreenHeight));
        if (mRestartPrevImage == anImage)
        {
            g->DrawImage(mRestartPrevImage,
                         Rect(gApp->mScreenBounds.mX, aTop, gApp->mScreenBounds.mWidth, aScreenHeight - aTop),
                         Rect(0, aTop, gApp->mScreenBounds.mWidth, aScreenHeight - aTop));
        }

        g->SetDrawMode(1);
        g->DrawImage(IMAGE_RESTART_BAR, S(-160), aSplit - S(85));
        g->SetDrawMode(0);
        gApp->mRestartRT.Unlock();
    }
}
