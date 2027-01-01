#pragma once

#include <Common.h>

#include "Color.h"
#include "CurvedVal.h"
#include "DescParser.h"
#include "Point.h"

namespace Sexy
{
    class Graphics;
    class Piece;
    class Board;

    extern Color gElectColors[8];

    class LightningZap
    {
    public:
        Board* mBoard;
        FPoint mStartPoint;
        FPoint mEndPoint;
        CurvedVal mRainbowSize;
        CurvedVal mRainbowAlpha;
        std::vector<FPoint> mPoints[2];
        float mPercentDone;
        float mTimer;
        float mDoneTime;
        float mAngle;
        float mLength;
        Color mColor;
        int mUpdates;
        int mFrame;
        bool mDeleteMe;
        bool mFlaming;

    public:
        LightningZap(Board* theBoard, int theStartX, int theStartY, int theEndX, int theEndY, Color theColor, float theTime, bool isFlaming);

        void Update();
        void Draw(Graphics* g);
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
        CurvedVal mLightingAlpha;
        float mGemAlpha;
        int mDoneDelay;

    public:
        LightningStorm(Board* theBoard, Piece* thePiece, int theType);
        ~LightningStorm();

        void AddLightning(int theStartX, int theStartY, int theEndX, int theEndY);

        void UpdateLightning();
        void DrawLightning(Graphics* g);

        void Update();
        void Draw(Graphics* g);
    };
}
