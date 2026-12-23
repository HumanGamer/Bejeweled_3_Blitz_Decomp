#pragma once

#include <Common.h>
#include <Widget.h>

#include "CurvedVal.h"

namespace Sexy
{
    class PIEffect;
    class Image;
    class Board;
    class Effect;

    class EffectsManager : public Widget
    {
    public:
        // TODO: Implement
        float mAlpha;

    public:
        EffectsManager(Board* board);
        // TODO: Implement
        void AddEffect(Effect* theEffect);
        // TODO: Implement
    };

    class Effect
    {
    public:
        enum
        {
            TYPE_CUSTOMCLASS = 1,
            TYPE_BLAST_RING = 2,
            TYPE_EMBER = 3,
            TYPE_EMBER_FADEINOUT = 4,
            TYPE_FRUIT_SPARK = 5,
            TYPE_GEM_SHARD = 6,
            TYPE_SPARKLE_SHARD = 7,
            TYPE_STEAM = 8,
            TYPE_GLITTER_SPARK = 9,
            TYPE_CURSOR_RING = 10,
            TYPE_LIGHT = 11,
            TYPE_WALL_ROCK = 12,
            TYPE_QUAKE_DUST = 13,
            TYPE_HYPERCUBE_ENERGIZE = 14,
            TYPE_PI = 15,
            TYPE_POPANIM = 16,
        };

    public:
        int mType;
        bool mOverlay;
        float mX;
        float mY;
        float mZ;
        float mDX;
        float mDY;
        float mDZ;
        int mPieceIdRel;
        float mDXScalar;
        float mDYScalar;
        float mDZScalar;
        float mGravity;
        int mFrame;
        float mDelay;
        int mGemType;
        float mDecel;
        float mAlpha;
        float mDAlpha;
        float mMaxAlpha;
        float mScale;
        float mDScale;
        float mMinScale;
        float mMaxScale;
        Color mColor;
        Color mColor2;
        float mAngle;
        float mDAngle;
        int mStage;
        float mTimer;
        CurvedVal mCurvedAlpha;
        CurvedVal mCurvedScale;
        Image* mImage;
        bool mDoubleSpeed;
        int mUpdateDiv;
        bool mIsCyclingColor;
        int mCurHue;
        bool mIsAdditive;
        float mValue[4];
        unsigned int mPieceId;
        int mFlags;
        bool mDeleteMe;
        EffectsManager* mFXManager;
        bool mDeleteImage;

    public:
        Effect(int theType);
        virtual ~Effect();

        virtual void Update();
        virtual void Draw(Graphics* g);
    };

    class ParticleEffect : public Effect
    {
    public:
        PIEffect* mPIEffect;
        bool mDoDrawTransform;

    public:
        ParticleEffect(PIEffect* thePIEffect);
        ~ParticleEffect() override;

        void Update() override;
        void Draw(Graphics *g) override;
    };
}
