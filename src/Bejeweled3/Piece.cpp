#include "Piece.h"

#include "Bej3App.h"
#include "Board.h"
#include "DDInterface.h"
#include "Effects.h"
#include "Font.h"
#include "Graphics.h"
#include "ImageFont.h"
#include "MemoryImage.h"
#include "Resources.h"
#include "Utils.h"

#include <math.h>

#include "GemOutlines.h"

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

Piece::~Piece()
{
    mBoard->RemoveFromPieceMap(mId);
    delete mOverlay;
    delete mOverlayGlow;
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
    ClearFlags();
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
    return mScale.mRamp == CurvedVal::RAMP_CURVEDATA;
}

bool Piece::IsButton()
{
    return IsFlagSet(PIECEFLAG_DETONATOR) || IsFlagSet(PIECEFLAG_SCRAMBLE);
}

float Piece::CX()
{
    return mX + 64.0f;
}

float Piece::CY()
{
    return mY + 64.0f;
}

int Piece::GetRow()
{
    return mRow;
}

int Piece::GetCol()
{
    return mCol;
}

void Piece::SetFlag(int theFlag, bool enabled)
{
    if (enabled)
        mFlags |= 1 << theFlag;
    else
        ClearFlag(theFlag);
}

void Piece::ClearFlag(int theFlag)
{
    mFlags &= ~(1 << theFlag);
}

void Piece::ClearFlags()
{
    mFlags = 0;
}

float Piece::GetAngleRadius(float theAngle)
{
    while (theAngle >= (float)(SEXY_PI * 2))
        theAngle -= (float)(SEXY_PI * 2);
    while (theAngle < 0.0f)
        theAngle += (float)(SEXY_PI * 2);

    float aPct = theAngle * 256.0 / (float)(SEXY_PI * 2);
    int aFrame = (int)min(mRotPct * 20.0, 19.0);
    int anIndex = (int)aPct;

    if (anIndex < 0)
        return GEM_OUTLINE_RADIUS_POINTS[aFrame][mColor][0];
    if (anIndex >= 255)
        return GEM_OUTLINE_RADIUS_POINTS[aFrame][mColor][255];

    float aLerp = aPct - anIndex;
    return GEM_OUTLINE_RADIUS_POINTS[aFrame][mColor][anIndex] * (1.0 - aLerp)
         + GEM_OUTLINE_RADIUS_POINTS[aFrame][mColor][anIndex + 1] * aLerp;
}

void Piece::Update()
{
    mOverlayBulge.IncInVal();
    mOverlayCurve.IncInVal();

    if (mShakeScale > 0.0f)
    {
        mShakeAngle = GetRandFloat() * (float)SEXY_PI;
        mShakeOfsX = mShakeScale * cosf(mShakeAngle) * 128.0 / 20.0;
        mShakeOfsY = mShakeScale * sinf(mShakeAngle) * 128.0 / 20.0;
    }
    else
    {
        mShakeOfsY = 0.0f;
        mShakeOfsX = 0.0f;
    }

    // Idle skull animations
    if (IsFlagSet(PIECEFLAG_SKULL)
        && !mBoard->IsPieceSwapping(this, false, false)
        && (mBoard->mUpdateCnt + 10 * mId) % 400 == 0)
    {
        switch (Rand(3))
        {
        case 0:
            mAnimCurve.SetCurve("b;0,0.5,0.005,1,#### x~###   XY###|s###   P####");
            break;
        case 1:
            mAnimCurve.SetCurve("b;0,0.5,0.005,1,####     /~###  17###f@### |####");
            break;
        case 2:
            mAnimCurve.SetCurve("b;0,0.5,0.005,1,####   T~### B5### (@### ')### &@### |####");
            break;
        }
    }

    if (IsFlagSet(PIECEFLAG_FLAME))
    {
        for (int i = 0; i < 3; i++)
        {
            bool isFlame = Rand() % 2 == 0;
            EffectsManager* aManager;
            Effect* anEffect;

            if (isFlame)
            {
                aManager = Rand() % 32 == 0 ? mBoard->mPostFXManager : mBoard->mPreFXManager;

                anEffect = new Effect(Effect::TYPE_EMBER_FADEINOUT);
                anEffect->mAngle = 0.0f;
                anEffect->mDAngle = 0.0f;
                anEffect->mAlpha = 0.0f;
                anEffect->mDAlpha = GetRandFloat() * 0.0015f + 0.0075f;
                if (gIs3D)
                {
                    anEffect->mScale = GetRandFloat() * 0.035f + 0.12f;
                    anEffect->mDScale = GetRandFloat() * 0.005f + 0.01f;
                }
                anEffect->mDY = -0.12f - GetRandFloat() * 0.05f;

                if (mColor == 3)
                    anEffect->mColor = Color(255, 128, 128);
                else
                    anEffect->mColor = Color(255, 255, 255);
            }
            else
            {
                aManager = Rand() % 2 == 0 ? mBoard->mPostFXManager : mBoard->mPreFXManager;

                anEffect = new Effect(Effect::TYPE_EMBER);
                anEffect->mAlpha = 1.0f;
                if (gIs3D)
                    anEffect->mScale = 2.0f;
                anEffect->mDScale = -0.01f;
                anEffect->mFrame = 0;
                anEffect->mImage = gIs3D ? IMAGE_SPARKLET : IMAGE_SPARKLET_FAT;
                anEffect->mDY = GetRandFloat() * 0.15f - 0.4f;
                anEffect->mColor = Color(128, Rand() % 32 + 48, Rand() % 24 + 24);

                if (mColor == 0)
                    anEffect->mColor = Color(240, 128, 64);
                else if (mColor == 3)
                    anEffect->mColor = Color(255, 0, 0);
            }

            // Start on the gem's outline
            float anAngle = fabs(GetRandFloat() * (float)SEXY_PI * 2.0f) + (float)SEXY_PI;
            float aRadius = GetAngleRadius(anAngle);
            float aCos = cosf(anAngle);
            float aSin = sinf(anAngle);

            if (isFlame && aSin > 0.0f && Rand() % 2 != 0)
            {
                // Blend the velocity towards the outline's tangent
                float anAngDelta = aCos >= 0.0f ? -0.001f : 0.001f;
                float anAngle1 = anAngle + anAngDelta;
                float anAngle2 = anAngle + anAngDelta * 2;
                float aDistX = (cosf(anAngle2) + cosf(anAngle1)) * 0.5 - aCos;
                float aDistY = (sinf(anAngle2) + sinf(anAngle1)) * 0.5 - aSin;
                float aTanAng = atan2f(aDistY, aDistX);
                float aSpeed = GetRandFloat() * 0.05f + 0.12f;
                anEffect->mDX = (cosf(aTanAng) * aSpeed + anEffect->mDX) * 0.5;
                anEffect->mDY = (sinf(aTanAng) * aSpeed + anEffect->mDY) * 0.5;
            }

            anEffect->mX = CX() + aCos * aRadius;
            anEffect->mY = CY() + aRadius * aSin + 2.0;

            // Most particles follow the piece, with coordinates relative to it
            if (Rand() % 6 != 0)
            {
                anEffect->mX -= mX;
                anEffect->mY -= mY;
                anEffect->mPieceIdRel = mId;
            }

            aManager->AddEffect(anEffect);
        }

        if ((gApp->mUpdateCount + mId) % 12 == 0 || Rand() % 30 == 0)
        {
            Effect* anEffect = new Effect(Effect::TYPE_LIGHT);
            anEffect->mFlags = 2;
            anEffect->mX = GetRandFloat() * 20.0 + CX();
            anEffect->mY = GetRandFloat() * 20.0 + CY() - 5.0;
            anEffect->mZ = 0.08f;
            anEffect->mValue[0] = 30.0f;
            anEffect->mValue[1] = -0.1f;
            anEffect->mAlpha = 0.0f;
            anEffect->mDAlpha = 0.1f;
            anEffect->mScale = 140.0f;
            anEffect->mColor = Color(255, 140, 48);
            if (Rand() % 2 != 0)
                anEffect->mPieceId = mId;
            mBoard->mPostFXManager->AddEffect(anEffect);
        }
    }

    if (IsFlagSet(PIECEFLAG_HYPERCUBE))
    {
        if ((gApp->mUpdateCount + mId) % 12 == 0 || Rand() % 35 == 0)
        {
            Effect* anEffect = new Effect(Effect::TYPE_LIGHT);
            anEffect->mFlags = 2;
            anEffect->mX = GetRandFloat() * 30.0 + CX();
            anEffect->mY = GetRandFloat() * 30.0 + CY();
            anEffect->mZ = 0.08f;
            anEffect->mValue[0] = 30.0f;
            anEffect->mValue[1] = -0.3f;
            anEffect->mAlpha = 0.0f;
            anEffect->mDAlpha = 0.07f;
            anEffect->mScale = 140.0f;
            anEffect->mColor = Color(gApp->HSLToRGB(Rand() % 255, 255, 128));
            if (Rand() % 2 != 0)
                anEffect->mPieceId = mId;
            mBoard->mPostFXManager->AddEffect(anEffect);
        }
    }

    if (IsFlagSet(PIECEFLAG_COUNTER) && mOverlay == nullptr)
        StampOverlay();
}

bool Piece::IsFlagSet(int theFlag)
{
    return (mFlags & (1 << theFlag)) != 0;
}

// Renders the counter number and its glow into mOverlay and mOverlayGlow
void Piece::StampOverlay()
{
    SexyString aString = StrFormat(_S("%d"), mCounter);
    int aWidth = (int)(FONT_COUNTER->StringWidth(aString) * 1.3f);
    int aHeight = max(FONT_COUNTER->mHeight - FONT_COUNTER->mAscent, 128) + S(18);

    if (mOverlay == nullptr)
    {
        mOverlay = new MemoryImage(gApp);
        mOverlay->SetImageMode(true, true);
        mOverlay->mImageFlags = ImageFlag_NoTriRep;
    }
    if (mOverlayGlow == nullptr)
    {
        mOverlayGlow = new MemoryImage(gApp);
        mOverlayGlow->SetImageMode(true, true);
        mOverlayGlow->mImageFlags = ImageFlag_NoTriRep;
    }

    if (aWidth > mOverlay->mWidth || aHeight > mOverlay->mHeight)
    {
        mOverlay->Create(aWidth, aHeight);
        mOverlayGlow->Create(aWidth, aHeight);
    }

    mOverlay->Clear();
    mOverlayGlow->Clear();

    Graphics gOverlay(mOverlay);
    gOverlay.SetColorizeImages(true);

    // Half-brightness gem colour
    Color aColor = gAllGemColors[mColor + 1];
    aColor.mRed /= 2;
    aColor.mGreen /= 2;
    aColor.mBlue /= 2;

    ImageFont* aFont = (ImageFont*)FONT_COUNTER;
    Utils::SetFontLayerColor(aFont, 0, Color::Black);
    Utils::SetFontLayerColor(aFont, 1, aColor);
    Utils::SetFontLayerColor(aFont, 2, Color::White);
    Utils::SetFontLayerColor(aFont, 3, Color::White);
    gOverlay.SetFont(FONT_COUNTER);

    int anX = (mOverlay->mWidth - gOverlay.StringWidth(aString)) / 2 + S(-5);
    if (mCounter >= 10 && mCounter <= 19)
        anX += S(-15);
    if (mCounter == 1)
        anX += S(-15);
    int aY = mOverlay->mHeight / 2 + S(28) - gOverlay.GetFont()->mAscent + gOverlay.GetFont()->mHeight;

    gOverlay.SetColor(Color(255, 255, 255));
    gOverlay.DrawString(aString, anX, aY);

    Utils::SetFontLayerColor(aFont, 0, Color::Black);
    Utils::SetFontLayerColor(aFont, 1, Color::White);
    Utils::SetFontLayerColor(aFont, 2, Color(255, 0, 0));
    Utils::SetFontLayerColor(aFont, 3, Color(255, 0, 0));

    Graphics gGlow(mOverlayGlow);
    gGlow.SetColorizeImages(true);
    gGlow.SetFont(FONT_COUNTER);
    gGlow.SetColor(Color(255, 255, 255));
    gGlow.DrawString(aString, anX, aY);

    // Shake and pulse when the counter is running out
    if (mCounter <= 8)
    {
        int aDanger = max(8 - mCounter, 1);
        mShakeScale = aDanger * 0.15f;

        if (mOverlayCurve.mIncRate == 0.0)
        {
            mOverlayCurve.SetCurve("b#0,1,0.002857,1,#rA #w +x|<   |#  +#");
            mOverlayCurve.mMode = CurvedVal::MODE_REPEAT;
        }
    }
    else
    {
        mOverlayCurve.mInVal = 0.0;
        mOverlayCurve.mIncRate = 0.0;
    }
}
