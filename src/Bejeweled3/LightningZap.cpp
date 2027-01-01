#include "LightningZap.h"

#include <math.h>

#include "Bej3App.h"
#include "Board.h"
#include "DDInterface.h"
#include "Effects.h"
#include "Graphics.h"
#include "Image.h"
#include "Piece.h"
#include "Resources.h"
#include "SexyVector.h"
#include "Utils.h"

using namespace Sexy;

Color Sexy::gElectColors[8] =
{
    Color(255,  32,  32),   // red
    Color(255, 255, 255),   // white
    Color(  0, 255,   0),   // green
    Color(255, 255,   0),   // yellow
    Color(255,   0, 255),   // purple
    Color(255, 128,   0),   // orange
    Color(  0, 128, 255),   // blue
    Color(  0,   0,   0)
};

LightningZap::LightningZap(Board *theBoard, int theStartX, int theStartY, int theEndX, int theEndY, Color theColor, float theTime, bool isFlaming)
{
    mBoard = theBoard;
    mDeleteMe = false;
    mRainbowSize.SetCurve("b;0,1,0.006667,1,#6P4 dG==] 9e###OH###Qm###bD###Mb###V?###LS###O8###|?<i^  G####");
    mRainbowAlpha.SetCurve("b;0,1,0.006667,1,####    *(###`:###O'###    i####");
    mPercentDone = 0.0f;
    mDoneTime = theTime;
    mColor = theColor;
    mTimer = 0.0f;
    mFlaming = isFlaming;
    mStartPoint.mX = (float)theStartX;
    mStartPoint.mY = (float)theStartY;
    mEndPoint.mX = (float)theEndX;
    mEndPoint.mY = (float)theEndY;

    float aYDiff = mEndPoint.mY - mStartPoint.mY;
    float aXDiff = mEndPoint.mX - mStartPoint.mX;
    mAngle = atan2f(aYDiff, aXDiff);
    mLength = sqrtf(aXDiff * aXDiff + aYDiff * aYDiff);
    mFrame = 0;
    mUpdates = 0;
    Update();
}

void LightningZap::Update()
{
    mTimer += 0.1f;
    mUpdates++;

    Image *anImage = IMAGE_LIGHTNING;
    float aDiffX = mEndPoint.mX - mStartPoint.mX;
    float aDiffY = mEndPoint.mY - mStartPoint.mY;
    float aDist = sqrtf(aDiffY * aDiffY + aDiffX * aDiffX);
    if (aDist < 1.0)
        aDist = 1.0f;

    float aXOff = (float)(aDiffY * 80.0 / aDist);
    float aYOff = (float)(80.0 * aDiffX / aDist);

    if (mUpdates % 5 == 0)
    {
        mPoints[0].clear();
        mPoints[1].clear();
        mFrame = Rand() % anImage->GetCelCount();

        float aWidth = (float)(gApp->mArtRes * mLength / 1200.0);
        int aNumPoints = (int)(max(1.0, aWidth * 0.5 / anImage->GetCelHeight()) + 1.0);

        for (int i = 0; i < aNumPoints; i++)
        {
            float aRatio = (float)i / (float)(aNumPoints - 1);
            int aRange = 1;
            if (i != 0 && i < aNumPoints - 1)
            {
                int aWobble = (int)(mTimer * 160.0 / mDoneTime);
                aRange = max(80, aWobble);
            }

            float aHalfRange = (float)(aRange / 2);
            FPoint aPoint[2];
            aPoint[1].mX = aRatio * aDiffX + mStartPoint.mX + aHalfRange - Rand() % aRange;
            aPoint[1].mY = aRatio * aDiffY + mStartPoint.mY + aHalfRange - Rand() % aRange;
            aPoint[0].mX = aPoint[1].mX - aXOff;
            aPoint[1].mX = aXOff + aPoint[1].mX;
            aPoint[0].mY = aPoint[1].mY + aYOff;
            aPoint[1].mY = aPoint[1].mY - aYOff;
            mPoints[0].push_back(aPoint[0]);
            mPoints[1].push_back(aPoint[1]);
        }
    }

    mPercentDone = mTimer / mDoneTime;
    if (mPercentDone >= 1.0f)
        mDeleteMe = true;
}

void LightningZap::Draw(Graphics *g)
{
    Image *anImage = IMAGE_LIGHTNING;
    Graphics3D *g3D = g->Get3D();

    float aCelWidth = (float)(1.0 / anImage->GetCelCount());
    float aFrameU = mFrame * aCelWidth;
    float aU0 = aFrameU;
    float aU1 = aCelWidth + aU0;
    aU0 += 0.02f;
    aU1 -= 0.02f;

    float aBrightness = (float)((1.0 - mPercentDone) * 8.0);
    aBrightness = max(0.0f, min(aBrightness, 1.0f));
    float anAlphaPct = mBoard->GetPieceAlpha() * aBrightness;

    bool is3D = gApp->Is3DAccelerated();
    int aNumPoints = (int)mPoints[0].size();

    g->PushState();
    g->SetColorizeImages(true);
    if (g3D != nullptr)
        g3D->SetTextureWrap(0, true);

    int anAlpha = (int)(anAlphaPct * 800.0f);

    for (int i = 0; i < aNumPoints - 1; i++)
    {
        SexyVertex2D aVert[4];

        if (is3D)
        {
            float aDX = mPoints[0][i].mX - mPoints[0][i + 1].mX + mPoints[1][i].mX - mPoints[1][i + 1].mX;
            float aDY = mPoints[0][i].mY - mPoints[0][i + 1].mY + mPoints[1][i].mY - mPoints[1][i + 1].mY;
            float aMag = sqrtf(aDX * aDX + aDY * aDY);
            if (aMag < 1.0)
                aMag = 1.0f;

            float anOfsX = aDY * 0.0f / aMag;
            float anOfsY = aDX * 0.0f / aMag;

            aVert[0].x = (float)((mPoints[0][i].mX - anOfsX) * gApp->mArtRes / 1200.0) + g->mTransX;
            aVert[0].y = (float)((mPoints[0][i].mY - anOfsY) * gApp->mArtRes / 1200.0) + g->mTransY;
            aVert[0].u = 0.0f;
            aVert[0].v = 0.0f;
            aVert[1].x = (float)((mPoints[1][i].mX + anOfsX) * gApp->mArtRes / 1200.0) + g->mTransX;
            aVert[1].y = (float)((mPoints[1][i].mY + anOfsY) * gApp->mArtRes / 1200.0) + g->mTransY;
            aVert[1].u = 1.0f;
            aVert[1].v = 0.0f;
            aVert[2].x = (float)((mPoints[1][i + 1].mX + anOfsX) * gApp->mArtRes / 1200.0) + g->mTransX;
            aVert[2].y = (float)((mPoints[1][i + 1].mY + anOfsY) * gApp->mArtRes / 1200.0) + g->mTransY;
            aVert[2].u = 1.0f;
            aVert[2].v = 1.0f;
            aVert[3].x = (float)((mPoints[0][i + 1].mX - anOfsX) * gApp->mArtRes / 1200.0) + g->mTransX;
            aVert[3].y = (float)((mPoints[0][i + 1].mY - anOfsY) * gApp->mArtRes / 1200.0) + g->mTransY;
            aVert[3].u = 0.0f;
            aVert[3].v = 1.0f;

            Color aColor = mColor;
            aColor.mAlpha = min(anAlpha, 255);

            SexyVertex2D aTri[2][3] =
            {
                { aVert[0], aVert[1], aVert[2] },
                { aVert[2], aVert[3], aVert[0] }
            };
            g->DrawTrianglesTex(IMAGE_GRITTYBLURRY, aTri, 2, aColor, Graphics::DRAWMODE_ADDITIVE, 0.0f, 0.0f, true, nullptr);
            g->DrawTrianglesTex(IMAGE_GRITTYBLURRY, aTri, 2, aColor, Graphics::DRAWMODE_ADDITIVE, 0.0f, 0.0f, true, nullptr);

            aVert[0].x = (float)((mPoints[0][i].mX - anOfsX) * gApp->mArtRes / 1200.0) + g->mTransX;
            aVert[0].y = (float)((mPoints[0][i].mY - anOfsY) * gApp->mArtRes / 1200.0) + g->mTransY;
            aVert[0].u = aU0;
            aVert[0].v = 0.0f;
            aVert[1].x = (float)((mPoints[1][i].mX + anOfsX) * gApp->mArtRes / 1200.0) + g->mTransX;
            aVert[1].y = (float)((mPoints[1][i].mY + anOfsY) * gApp->mArtRes / 1200.0) + g->mTransY;
            aVert[1].u = aU1;
            aVert[1].v = 0.0f;
            aVert[2].x = (float)((mPoints[1][i + 1].mX + anOfsX) * gApp->mArtRes / 1200.0) + g->mTransX;
            aVert[2].y = (float)((mPoints[1][i + 1].mY + anOfsY) * gApp->mArtRes / 1200.0) + g->mTransY;
            aVert[2].u = aU1;
            aVert[2].v = 1.0f;
            aVert[3].x = (float)((mPoints[0][i + 1].mX - anOfsX) * gApp->mArtRes / 1200.0) + g->mTransX;
            aVert[3].y = (float)((mPoints[0][i + 1].mY - anOfsY) * gApp->mArtRes / 1200.0) + g->mTransY;
            aVert[3].u = aU0;
            aVert[3].v = 1.0f;

            Color aCoreColor;
            aCoreColor = Color(255, 255, 255);
            aCoreColor.mRed = (aCoreColor.mRed + mColor.mRed) / 2;
            aCoreColor.mGreen = (aCoreColor.mGreen + mColor.mGreen) / 2;
            aCoreColor.mBlue = (aCoreColor.mBlue + mColor.mBlue) / 2;
            aCoreColor.mAlpha = min(anAlpha, 255);

            SexyVertex2D aCoreTri[2][3] =
            {
                { aVert[0], aVert[1], aVert[2] },
                { aVert[2], aVert[3], aVert[0] }
            };
            g->DrawTrianglesTex(anImage, aCoreTri, 2, aCoreColor, Graphics::DRAWMODE_ADDITIVE, 0.0f, 0.0f, true, nullptr);
            g->DrawTrianglesTex(anImage, aCoreTri, 2, aCoreColor, Graphics::DRAWMODE_ADDITIVE, 0.0f, 0.0f, true, nullptr);
        }
        else
        {
            float aDX = mPoints[0][i].mX - mPoints[0][i + 1].mX + mPoints[1][i].mX - mPoints[1][i + 1].mX;
            float aDY = mPoints[0][i].mY - mPoints[0][i + 1].mY + mPoints[1][i].mY - mPoints[1][i + 1].mY;
            float aMag = sqrtf(aDY * aDY + aDX * aDX);
            if (aMag < 1.0)
                aMag = 1.0f;

            float anOfsX = aDY * 0.0f / aMag;
            float anOfsY = aDX * 0.0f / aMag;

            aVert[0].x = (float)((mPoints[0][i].mX - anOfsX) * gApp->mArtRes / 1200.0);
            aVert[0].y = (float)((mPoints[0][i].mY - anOfsY) * gApp->mArtRes / 1200.0);
            aVert[0].u = 0.0f;
            aVert[0].v = 0.0f;
            aVert[1].x = (float)((mPoints[1][i].mX + anOfsX) * gApp->mArtRes / 1200.0);
            aVert[1].y = (float)((mPoints[1][i].mY + anOfsY) * gApp->mArtRes / 1200.0);
            aVert[1].u = 1.0f;
            aVert[1].v = 0.0f;
            aVert[2].x = (float)((mPoints[1][i + 1].mX + anOfsX) * gApp->mArtRes / 1200.0);
            aVert[2].y = (float)((mPoints[1][i + 1].mY + anOfsY) * gApp->mArtRes / 1200.0);
            aVert[2].u = 1.0f;
            aVert[2].v = 1.0f;
            aVert[3].x = (float)((mPoints[0][i + 1].mX - anOfsX) * gApp->mArtRes / 1200.0);
            aVert[3].y = (float)((mPoints[0][i + 1].mY - anOfsY) * gApp->mArtRes / 1200.0);
            aVert[3].u = 0.0f;
            aVert[3].v = 1.0f;

            Color aColor = mColor;
            aColor.mAlpha = min(anAlpha, 255);

            SexyVertex2D aTri[2][3] =
            {
                { aVert[0], aVert[1], aVert[2] },
                { aVert[2], aVert[3], aVert[0] }
            };
            g->SetColor(aColor);
            g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
            g->DrawTrianglesTex(IMAGE_GRITTYBLURRY, aTri, 2);
            g->DrawTrianglesTex(IMAGE_GRITTYBLURRY, aTri, 2);

            aVert[0].x = (float)((mPoints[0][i].mX - anOfsX) * gApp->mArtRes / 1200.0);
            aVert[0].y = (float)((mPoints[0][i].mY - anOfsY) * gApp->mArtRes / 1200.0);
            aVert[0].u = aU0;
            aVert[0].v = 0.0f;
            aVert[1].x = (float)((mPoints[1][i].mX + anOfsX) * gApp->mArtRes / 1200.0);
            aVert[1].y = (float)((mPoints[1][i].mY + anOfsY) * gApp->mArtRes / 1200.0);
            aVert[1].u = aU1;
            aVert[1].v = 0.0f;
            aVert[2].x = (float)((mPoints[1][i + 1].mX + anOfsX) * gApp->mArtRes / 1200.0);
            aVert[2].y = (float)((mPoints[1][i + 1].mY + anOfsY) * gApp->mArtRes / 1200.0);
            aVert[2].u = aU1;
            aVert[2].v = 1.0f;
            aVert[3].x = (float)((mPoints[0][i + 1].mX - anOfsX) * gApp->mArtRes / 1200.0);
            aVert[3].y = (float)((mPoints[0][i + 1].mY - anOfsY) * gApp->mArtRes / 1200.0);
            aVert[3].u = aU0;
            aVert[3].v = 1.0f;

            Color aWhite = Color(255, 255, 255);
            Color aCoreColor((aWhite.mRed + mColor.mRed) / 2,
                             (aWhite.mGreen + mColor.mGreen) / 2,
                             (aWhite.mBlue + mColor.mBlue) / 2);
            aCoreColor.mAlpha = min(anAlpha, 255);

            SexyVertex2D aCoreTri[2][3] =
            {
                { aVert[0], aVert[1], aVert[2] },
                { aVert[2], aVert[3], aVert[0] }
            };
            g->SetColor(aCoreColor);
            g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
            g->DrawTrianglesTex(anImage, aCoreTri, 2);
            g->DrawTrianglesTex(anImage, aCoreTri, 2);
        }
    }

    g->PopState();
}

LightningStorm::LightningStorm(Board *theBoard, Piece *thePiece, int theType)
{
    mGemAlpha = 1.0f;
    mUpdateCnt = 0;
    mBoard = theBoard;
    mLightningCount = 1;
    mMatchType = thePiece->mColor;
    mPieceIds.push_back(thePiece->mId);
    mDoneDelay = 0;
    mLastElectroSound = 0;
    mMoveCreditId = thePiece->mMoveCreditId;
    mExplodeTimer = 0.0f;
    mMatchId = thePiece->mMatchId;

    if (thePiece->IsFlagSet(Piece::PIECEFLAG_FLAME))
    {
        mNovaScale.SetCurve("b+0,1.5,0.013333,1,#4I(         ~~P##");
        mNovaAlpha.SetCurve("b+0,1,0,1,####    e~###     <####", &mNovaScale);
        mNukeScale.SetCurve("b+0,2,0.006667,1,####   ^X### bX### S~###   /####");
        mNukeAlpha.SetCurve("b+0,1,0,1,#### o~###     Y}###  V####", &mNukeScale);
        mStormType = STORM_FLAMING;
    }
    else
        mStormType = theType;

    mElectrocuterId = thePiece->mId;
    mCX = (int)thePiece->CX();
    mCY = (int)thePiece->CY();

    thePiece->mIsElectrocuting = true;
    if (mStormType != STORM_HYPERCUBE)
        thePiece->mElectrocutePercent = 0.9f;

    mTimer = 0.0f;
    mHoldDelay = 1.0f;
    mColor = -1;
    mDist = 0;
    mStormLength = mStormType == STORM_SHORT ? 3 : 7;

    if (mStormType == STORM_HYPERCUBE)
    {
        if (thePiece->mColor == -1)
            thePiece->mDestructing = true;
        return;
    }

    for (int i = -(mStormType == STORM_FLAMING ? 1 : 0); i <= (mStormType == STORM_FLAMING ? 1 : 0); i++)
    {
        float anOffset = (float)(i * 128);

        // Horizontal zap
        int aRow = mBoard->GetRowAt((int)(thePiece->CY() + anOffset));
        if (aRow >= 0 && aRow < 8 && mStormType != STORM_VERT)
        {
            int aStartX = max(mCX - mStormLength * 128 - 64, mBoard->GetColX(0));
            int aY = (int)(thePiece->CY() + anOffset);
            int aEndX = min(mCX + mStormLength * 128 + 64, mBoard->GetColX(8));

            mZaps.push_back(new LightningZap(mBoard, aStartX, aY, aEndX, aY, gElectColors[mMatchType], 10.0f,
                                             mStormType == STORM_FLAMING));
        }

        // Vertical zap
        int aCol = mBoard->GetColAt((int)(thePiece->CX() + anOffset));
        if (aCol >= 0 && aCol < 8 && mStormType != STORM_HORZ)
        {
            int aStartY = max(mCY - mStormLength * 128 - 64, mBoard->GetRowY(0));
            int aX = (int)(thePiece->CX() + anOffset);
            int aEndY = min(mCY + mStormLength * 128 + 64, mBoard->GetRowY(8));

            mZaps.push_back(new LightningZap(mBoard, aX, aStartY, aX, aEndY, gElectColors[mMatchType], 10.0f,
                                             mStormType == STORM_FLAMING));
        }
    }

    mLightingAlpha.SetCurve("b;0,1,0.00885,1,####oCh;uZV###X^8.tQ<###Uqh*Kzk###QG###R~###hI###u~### $#### 2y### *####");
}

LightningStorm::~LightningStorm()
{
    for (uint i = 0; i < mZaps.size(); i++)
        delete mZaps[i];
}

void LightningStorm::AddLightning(int theStartX, int theStartY, int theEndX, int theEndY)
{
    Lightning *aLightning = new Lightning;
    aLightning->mPercentDone = 0.0f;

    float aDiffY = (float)(theEndY - theStartY);
    float aDiffX = (float)(theEndX - theStartX);
    float anAngle = atan2f(aDiffY, aDiffX);
    float aDist = sqrtf(aDiffX * aDiffX + aDiffY * aDiffY);
    float aPerpAngle = anAngle - 1.570795f;
    aLightning->mPullX = cosf(aPerpAngle) * aDist * 0.4f;
    aLightning->mPullY = sinf(aPerpAngle) * aDist * 0.4f;

    for (int i = 0; i < 8; i++)
    {
        float aRatio = (float)(i / 7.0);
        float aX = (float)((float)theEndX * aRatio + (float)theStartX * (1.0 - aRatio));
        float aY = (float)(aRatio * (float)theEndY + (1.0 - aRatio) * (float)theStartY);
        aLightning->mPoints[i][0] = FPoint(aX, aY);
        aLightning->mPoints[i][1] = FPoint(aX, aY);
    }

    mLightningVector.push_back(aLightning);
}

void LightningStorm::UpdateLightning()
{
    if (mDoneDelay > 0)
        return;

    Piece *aMatchingPieces[64];
    Piece *anElectrocuterPieces[64];
    Piece *anElectrocutedPieces[64];
    int aNumElectrocutedPieces = 0;
    int aNumElectrocuterPieces = 0;
    int aNumMatchingPieces = 0;
    bool hasExplodingPieces = false;

    for (int aRow = 0; aRow < 8; aRow++)
    {
        for (int aCol = 0; aCol < 8; aCol++)
        {
            Piece *aPiece = mBoard->mBoard[aRow][aCol];
            if (aPiece == nullptr)
                continue;

            if (aPiece->mExplodeDelay > 0)
                hasExplodingPieces = true;

            if (aPiece->mIsElectrocuting)
            {
                aPiece->mElectrocutePercent += aPiece->IsFlagSet(Piece::PIECEFLAG_HYPERCUBE) ? 0.01f : 0.015f;

                if (aPiece->mElectrocutePercent > 1.0f)
                {
                    aPiece->mMoveCreditId = max(aPiece->mMoveCreditId, mMoveCreditId);
                    if (!mBoard->TriggerSpecial(mBoard->GetPieceById(mElectrocuterId), aPiece))
                        aPiece->mExplodeDelay = 1;
                }
                else
                {
                    if (aPiece->mElectrocutePercent < 0.04)
                        anElectrocuterPieces[aNumElectrocuterPieces++] = aPiece;
                    anElectrocutedPieces[aNumElectrocutedPieces++] = aPiece;
                }
            }
            else if ((aPiece->mColor == mColor || mColor == -1) && aPiece->mY > -128.0f
                && !aPiece->IsFlagSet(Piece::PIECEFLAG_DETONATOR) && !aPiece->IsFlagSet(Piece::PIECEFLAG_SCRAMBLE))
            {
                aMatchingPieces[aNumMatchingPieces++] = aPiece;
            }
        }
    }

    int aChance = 20 / (aNumElectrocutedPieces + 1) + 5;
    if (mColor == -1)
        aChance /= 2;

    if (aNumMatchingPieces > 0)
    {
        if (mLightningVector.empty() || mBoard->mRand.Next() % aChance == 0)
        {
            Piece *aTargetPiece = nullptr;
            Piece *aSourcePiece = nullptr;

            if (aNumElectrocuterPieces > 0)
                aSourcePiece = anElectrocuterPieces[mBoard->mRand.Next() % aNumElectrocuterPieces];
            else if (aNumElectrocutedPieces > 0)
                aSourcePiece = anElectrocutedPieces[mBoard->mRand.Next() % aNumElectrocutedPieces];

            if (aSourcePiece != nullptr)
            {
                int aClosestDist = 0x7FFFFFFF;
                for (int i = 0; i < aNumMatchingPieces; i++)
                {
                    Piece *aPiece = aMatchingPieces[i];
                    int aDist = min(abs(aPiece->mCol - aSourcePiece->mCol), abs(aPiece->mRow - aSourcePiece->mRow));
                    // aClosestDist is never updated, so the last matching piece wins
                    if (aDist < aClosestDist)
                        aTargetPiece = aPiece;
                }

                AddLightning((int)aTargetPiece->mX + 64, (int)aTargetPiece->mY + 64,
                             (int)aSourcePiece->mX + 64, (int)aSourcePiece->mY + 64);

                Effect *anEffect = new Effect(Effect::TYPE_LIGHT);
                anEffect->mFlags = 2;
                anEffect->mX = aTargetPiece->mX + 64.0f;
                anEffect->mY = aTargetPiece->mY + 64.0f;
                anEffect->mZ = 0.08f;
                anEffect->mValue[0] = 16.1f;
                anEffect->mValue[1] = -0.8f;
                anEffect->mAlpha = 0.0f;
                anEffect->mDAlpha = 0.1f;
                anEffect->mScale = 140.0f;
                mBoard->mPostFXManager->AddEffect(anEffect);

                if (mUpdateCnt - mLastElectroSound >= 20 || mLastElectroSound == 0)
                {
                    gApp->PlaySample(SOUND_ELECTRO_PATH2, 0, 1.0, 0.0);
                    mLastElectroSound = 0;
                }
            }
            else
                aTargetPiece = aMatchingPieces[mBoard->mRand.Next() % aNumMatchingPieces];

            aTargetPiece->mIsElectrocuting = true;
        }
    }

    for (int i = 0; i < (int)mLightningVector.size(); i++)
    {
        Lightning *aLightning = mLightningVector[i];
        aLightning->mPercentDone += 0.012f;

        if (aLightning->mPercentDone > 1.0f)
        {
            mLightningVector.erase(mLightningVector.begin() + i);
            i--;
            continue;
        }

        float aPullPct = (float)(1.0 - (1.0 - aLightning->mPercentDone) * 3.0);
        aPullPct = max(0.0f, aPullPct);

        if (mUpdateCnt % 4 == 0)
        {
            float aStartX = aLightning->mPoints[0][0].mX;
            float aStartY = aLightning->mPoints[0][0].mY;
            float anEndX = aLightning->mPoints[7][0].mX;
            float anEndY = aLightning->mPoints[7][0].mY;

            for (int j = 0; j < 8; j++)
            {
                float aRatio = (float)(j / 7.0);
                float aDistFromMid = (float)(1.0 - (aRatio + aRatio));
                aDistFromMid = fabsf(aDistFromMid);
                float aCenterPct = (float)(1.0 - aDistFromMid);

                float aRandX = GetRandFloat();
                float aX = (float)(aRatio * anEndX + aStartX * (1.0 - aRatio)
                    + (40.0 * aRandX + aLightning->mPullX * aPullPct) * aCenterPct);
                float aRandY = GetRandFloat();
                float aY = (float)((1.0 - aRatio) * aStartY + aRatio * anEndY
                    + aCenterPct * (aRandY * 40.0 + aPullPct * aLightning->mPullY));

                if (j == 0 || j == 7)
                {
                    aLightning->mPoints[j][0] = FPoint(aX, aY);
                    aLightning->mPoints[j][1] = FPoint(aX, aY);
                }
                else
                {
                    float aWidthMult = gIs3D ? 32.0f : 24.0f;
                    aLightning->mPoints[j][0].mX = GetRandFloat() * aWidthMult + aX;
                    aLightning->mPoints[j][0].mY = GetRandFloat() * aWidthMult + aY;
                    aLightning->mPoints[j][1].mX = aX + GetRandFloat() * aWidthMult;
                    aLightning->mPoints[j][1].mY = aY + aWidthMult * GetRandFloat();
                }
            }
        }
    }

    if (!hasExplodingPieces && aNumElectrocutedPieces == 0 && aNumMatchingPieces == 0 && mLightningVector.empty())
    {
        for (int aRow = 0; aRow < 8; aRow++)
        {
            for (int aCol = 0; aCol < 8; aCol++)
            {
                if (mBoard->mBoard[aRow][aCol] != nullptr)
                    mBoard->mBoard[aRow][aCol]->mFallVelocity = 0.0f;
            }
        }

        mDoneDelay = 50;
    }
}

void LightningStorm::DrawLightning(Graphics *g)
{
    Graphics3D *g3D = g->Get3D();

    for (int i = 0; i < (int)mLightningVector.size(); i++)
    {
        Lightning *aLightning = mLightningVector[i];
        double aBrightness = min((1.0 - aLightning->mPercentDone) * 8.0, 1.0);
        float anAlphaPct = (float)(mBoard->GetPieceAlpha() * aBrightness);
        int aCoreColorVal = (int)(255.0 * anAlphaPct);

        if (g3D != nullptr)
        {
            SexyVertex2D aTri[14][3];
            int aNumTris = 0;

            for (int j = 0; j < 7; j++)
            {
                float aV0 = (float)(j / 7.0);
                float aV1 = (float)((j + 1) / 7.0);
                // [0], [1] are the two sides of this segment's start, [2], [3] of its end
                FPoint *aPoints = aLightning->mPoints[j];

                if (j == 0)
                {
                    SexyVertex2D *aVert = aTri[aNumTris++];
                    aVert[0].x = (float)(gApp->mArtRes * aPoints[0].mX / 1200.0);
                    aVert[0].y = (float)(gApp->mArtRes * aPoints[0].mY / 1200.0);
                    aVert[0].u = 0.5f;
                    aVert[0].v = aV0;
                    aVert[1].x = (float)(gApp->mArtRes * aPoints[3].mX / 1200.0);
                    aVert[1].y = (float)(gApp->mArtRes * aPoints[3].mY / 1200.0);
                    aVert[1].u = 1.0f;
                    aVert[1].v = aV1;
                    aVert[2].x = (float)(gApp->mArtRes * aPoints[2].mX / 1200.0);
                    aVert[2].y = (float)(gApp->mArtRes * aPoints[2].mY / 1200.0);
                    aVert[2].u = 0.0f;
                    aVert[2].v = aV1;
                }
                else if (j == 6)
                {
                    SexyVertex2D *aVert = aTri[aNumTris++];
                    aVert[0].x = (float)(gApp->mArtRes * aPoints[0].mX / 1200.0);
                    aVert[0].y = (float)(gApp->mArtRes * aPoints[0].mY / 1200.0);
                    aVert[0].u = 0.0f;
                    aVert[0].v = aV0;
                    aVert[1].x = (float)(gApp->mArtRes * aPoints[1].mX / 1200.0);
                    aVert[1].y = (float)(gApp->mArtRes * aPoints[1].mY / 1200.0);
                    aVert[1].u = 1.0f;
                    aVert[1].v = aV0;
                    aVert[2].x = (float)(gApp->mArtRes * aPoints[2].mX / 1200.0);
                    aVert[2].y = (float)(gApp->mArtRes * aPoints[2].mY / 1200.0);
                    aVert[2].u = 0.5f;
                    aVert[2].v = aV1;
                }
                else
                {
                    SexyVertex2D *aVert = aTri[aNumTris++];
                    aVert[0].x = (float)(gApp->mArtRes * aPoints[0].mX / 1200.0);
                    aVert[0].y = (float)(gApp->mArtRes * aPoints[0].mY / 1200.0);
                    aVert[0].u = 0.0f;
                    aVert[0].v = aV0;
                    aVert[1].x = (float)(gApp->mArtRes * aPoints[3].mX / 1200.0);
                    aVert[1].y = (float)(gApp->mArtRes * aPoints[3].mY / 1200.0);
                    aVert[1].u = 1.0f;
                    aVert[1].v = aV1;
                    aVert[2].x = (float)(gApp->mArtRes * aPoints[2].mX / 1200.0);
                    aVert[2].y = (float)(gApp->mArtRes * aPoints[2].mY / 1200.0);
                    aVert[2].u = 0.0f;
                    aVert[2].v = aV1;

                    aVert = aTri[aNumTris++];
                    aVert[0].x = (float)(gApp->mArtRes * aPoints[0].mX / 1200.0);
                    aVert[0].y = (float)(gApp->mArtRes * aPoints[0].mY / 1200.0);
                    aVert[0].u = 0.0f;
                    aVert[0].v = aV0;
                    aVert[1].x = (float)(gApp->mArtRes * aPoints[1].mX / 1200.0);
                    aVert[1].y = (float)(gApp->mArtRes * aPoints[1].mY / 1200.0);
                    aVert[1].u = 1.0f;
                    aVert[1].v = aV0;
                    aVert[2].x = (float)(gApp->mArtRes * aPoints[3].mX / 1200.0);
                    aVert[2].y = (float)(gApp->mArtRes * aPoints[3].mY / 1200.0);
                    aVert[2].u = 1.0f;
                    aVert[2].v = aV1;
                }
            }

            g->DrawTrianglesTex(IMAGE_LIGHTNING_TEX, aTri, aNumTris,
                                Color((int)(gElectColors[mColor].mRed * anAlphaPct),
                                      (int)(gElectColors[mColor].mGreen * anAlphaPct),
                                      (int)(gElectColors[mColor].mBlue * anAlphaPct)),
                                Graphics::DRAWMODE_ADDITIVE, g->mTransX, g->mTransY, true, nullptr);
            g->DrawTrianglesTex(IMAGE_LIGHTNING_CENTER, aTri, aNumTris,
                                Color(aCoreColorVal, aCoreColorVal, aCoreColorVal),
                                Graphics::DRAWMODE_ADDITIVE, g->mTransX, g->mTransY, true, nullptr);
        }
        else
        {
            g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
            Color aColor((int)(gElectColors[mColor].mRed * anAlphaPct),
                         (int)(gElectColors[mColor].mGreen * anAlphaPct),
                         (int)(gElectColors[mColor].mBlue * anAlphaPct));

            for (int j = 0; j < 7; j++)
            {
                // [0], [1] are the two sides of this segment's start, [2], [3] of its end
                FPoint *aPoints = aLightning->mPoints[j];

                // 30% and 70% of the way across each end of the segment
                float aNearAX = aPoints[0].mX * 0.7f + aPoints[1].mX * 0.3f;
                float aNearAY = aPoints[0].mY * 0.7f + aPoints[1].mY * 0.3f;
                float aNearBX = aPoints[0].mX * 0.3f + aPoints[1].mX * 0.7f;
                float aNearBY = aPoints[0].mY * 0.3f + aPoints[1].mY * 0.7f;
                float aFarAX = aPoints[2].mX * 0.7f + aPoints[3].mX * 0.3f;
                float aFarAY = aPoints[2].mY * 0.7f + aPoints[3].mY * 0.3f;
                float aFarBX = aPoints[2].mX * 0.3f + aPoints[3].mX * 0.7f;
                float aFarBY = aPoints[2].mY * 0.3f + aPoints[3].mY * 0.7f;

                Point aPt[3];
                g->SetColor(aColor);

                aPt[0] = Point((int)(gApp->mArtRes * aPoints[0].mX / 1200.0), (int)(gApp->mArtRes * aPoints[0].mY / 1200.0));
                aPt[1] = Point((int)(gApp->mArtRes * aPoints[3].mX / 1200.0), (int)(gApp->mArtRes * aPoints[3].mY / 1200.0));
                aPt[2] = Point((int)(gApp->mArtRes * aPoints[2].mX / 1200.0), (int)(gApp->mArtRes * aPoints[2].mY / 1200.0));
                g->PolyFill(aPt, 3);

                aPt[0] = Point((int)(gApp->mArtRes * aPoints[0].mX / 1200.0), (int)(gApp->mArtRes * aPoints[0].mY / 1200.0));
                aPt[1] = Point((int)(gApp->mArtRes * aPoints[1].mX / 1200.0), (int)(gApp->mArtRes * aPoints[1].mY / 1200.0));
                aPt[2] = Point((int)(gApp->mArtRes * aPoints[3].mX / 1200.0), (int)(gApp->mArtRes * aPoints[3].mY / 1200.0));
                g->PolyFill(aPt, 3);

                g->SetColor(Color(aCoreColorVal, aCoreColorVal, aCoreColorVal));

                aPt[0] = Point((int)(gApp->mArtRes * aNearBX / 1200.0), (int)(gApp->mArtRes * aNearBY / 1200.0));
                aPt[1] = Point((int)(gApp->mArtRes * aFarAX / 1200.0), (int)(gApp->mArtRes * aFarAY / 1200.0));
                aPt[2] = Point((int)(gApp->mArtRes * aFarBX / 1200.0), (int)(gApp->mArtRes * aFarBY / 1200.0));
                g->PolyFill(aPt, 3);

                aPt[0] = Point((int)(gApp->mArtRes * aNearBX / 1200.0), (int)(gApp->mArtRes * aNearBY / 1200.0));
                aPt[1] = Point((int)(gApp->mArtRes * aNearAX / 1200.0), (int)(gApp->mArtRes * aNearAY / 1200.0));
                aPt[2] = Point((int)(gApp->mArtRes * aFarAX / 1200.0), (int)(gApp->mArtRes * aFarAY / 1200.0));
                g->PolyFill(aPt, 3);
            }

            g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
        }
    }
}

void LightningStorm::Update()
{
    mUpdateCnt++;
    mNovaScale.IncInVal();
    mNukeScale.IncInVal();

    if (mStormType == STORM_FLAMING && mNukeScale.CheckInThreshold(1.6))
        gApp->PlaySample(SOUND_BOMB_EXPLODE, 0, 1.0, 0.0);

    for (int i = 0; i < (int)mZaps.size(); i++)
        mZaps[i]->Update();

    mGemAlpha = max(mGemAlpha - 0.01f, 0.0f);

    if (mStormType == STORM_HYPERCUBE)
        UpdateLightning();
}

void LightningStorm::Draw(Graphics *g)
{
    if (mNovaAlpha.GetOutVal() != 0.0)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, (int)(mNovaAlpha.GetOutVal() * 255.0)));
        Utils::DrawImageCentered(g, IMAGE_BOOM_NOVA, (float)S(mCX), (float)S(mCY),
                                 Utils::JUST_CENTERX | Utils::JUST_CENTERY,
                                 (float)mNovaScale.GetOutVal(), (float)mNovaScale.GetOutVal());
    }

    if (mNukeAlpha.GetOutVal() != 0.0)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, (int)(mNukeAlpha.GetOutVal() * 255.0)));
        Utils::DrawImageCentered(g, IMAGE_BOOM_NUKE, (float)S(mCX), (float)S(mCY),
                                 Utils::JUST_CENTERX | Utils::JUST_CENTERY,
                                 (float)mNukeScale.GetOutVal(), (float)mNukeScale.GetOutVal());
    }

    for (uint i = 0; i < mZaps.size(); i++)
        mZaps[i]->Draw(g);

    if (mStormType == STORM_HYPERCUBE)
        DrawLightning(g);
}
