#pragma once

#include <Common.h>

#include "CurvedVal.h"
#include "DescParser.h"
#include "Point.h"

namespace Sexy
{
    class Graphics;
    class Piece;
    class Board;

    class LightningZap
    {
    public:
        // TODO: Implement
    };
    typedef std::vector<LightningZap*> LightningZapVector;

    struct Lightning
    {
        FPoint mPoints[8][2];
        float mPercentDone;
        float mPullX;
        float mPullY;
    };
    typedef std::vector<Lightning*> LightningVector;

    class LightningStorm
    {
    public:
        enum
        {
            STORM_HORZ,
            STORM_VERT,
            STORM_BOTH,
            STORM_SHORT,
            STORM_STAR,
            STORM_SCREEN,
            STORM_FLAMING,
            STORM_HYPERCUBE,
        };

    public:
        Board* mBoard;
        int mCX;
        int mCY;
        int mUpdateCnt;
        int mColor;
        int mStormLength;
        int mLastElectroSound;
        int mMatchType;
        int mLightningCount;
        int mStormType;
        float mExplodeTimer;
        float mHoldDelay;
        int mElectrocuterId;
        int mMoveCreditId;
        int mMatchId;
        int mDist;
        float mTimer;
        LightningZapVector mZaps;
        LightningVector mLightningVector;
        IntVector mPieceIds;
        CurvedVal mNovaScale;
        CurvedVal mNovaAlpha;
        CurvedVal mNukeScale;
        CurvedVal mNukeAlpha;
        CurvedVal mLightningAlpha;
        float mGemAlpha;
        int mDoneDelay;

    public:
        LightningStorm(Board* theBoard, Piece* thePiece, int theType);
        // TODO: Implement

        void AddLightning(int theStartX, int theStartY, int theEndX, int theEndY);

        void Update();
        void Draw(Graphics* g);

        // TODO: Implement
    };
}
