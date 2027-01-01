#include "Hyperspace.h"

#include "Background.h"
#include "Bej3App.h"
#include "Board.h"
#include "CrystalBall.h"
#include "Graphics.h"
#include "Point.h"

using namespace Sexy;

Hyperspace::Hyperspace(Board *theBoard)
{
    mBoard = theBoard;
    mFromBall = new CrystalBall(L"", 0, nullptr);
    mToBall = new CrystalBall(L"", 0, nullptr);

    mFromCenterPct.SetCurve("b+0,1,0.0025,1,~###  .~###   4####    b####");
    mToCenterPct.SetCurve("b+0,1,0.003333,1,####   g####     K~###m~###", &mFromCenterPct);
    mFromBall->mFullPct.SetCurve("b+0,1,0.003333,1,~###x~###   ]####     J####", &mFromCenterPct);
    mFromBall->mScale.SetCurve("b+0,1,0,1,~###|~###  @/k=] 3####     R####", &mFromCenterPct);
    mToBall->mFullPct.SetCurve("b+0,1,0.003333,1,####    i####     8~###", &mFromCenterPct);
    mToBall->mScale.SetCurve("b+0,1,0.003333,1,####     A####~9e3u 0i1T6  R~###", &mFromCenterPct);
}

Hyperspace::~Hyperspace()
{
    delete mFromBall;
    delete mToBall;
}

void Hyperspace::Update()
{
    Widget::Update();

    if (!mFromCenterPct.IncInVal())
        mBoard->HyperspaceDone();

    if (mUpdateCnt == 200)
    {
        mToBall->mImage = mBoard->mBackground->GetBackgroundImage();
        mBoard->HyperspaceHalfway();
    }

    mFromBall->Update();
    mToBall->Update();
}

void Hyperspace::Draw(Graphics *g)
{
    DPoint aPositions[2] =
    {
        DPoint(S(250), S(600)),
        DPoint(S(1100), S(800))
    };
    CrystalBall *aBalls[2] = { mFromBall, mToBall };
    float aCenterPct[2] = { (float)mFromCenterPct.GetOutVal(), (float)mToCenterPct.GetOutVal() };

    for (int i = 0; i < 2; i++)
    {
        g->PushState();

        DPoint aPos;
        aPos.mX = (1.0 - aCenterPct[i]) * aPositions[i].mX + (mWidth / 2) * aCenterPct[i];
        aPos.mY = (1.0 - aCenterPct[i]) * aPositions[i].mY + (mHeight / 2) * aCenterPct[i];

        int aTransX = (int)aPos.mX;
        int aTransY = (int)aPos.mY;
        g->Translate(aTransX, aTransY);

        // The fraction lost by the integer translation goes into the ball's offset
        aBalls[i]->mOffset.mX = aPos.mX - aTransX;
        aBalls[i]->mOffset.mY = aPos.mY - aTransY;
        aBalls[i]->Draw(g);

        g->PopState();
    }
}
