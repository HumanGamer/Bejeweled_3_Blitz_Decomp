#pragma once

#include <Common.h>
#include <Widget.h>

#include "CurvedVal.h"
#include "SharedRenderTarget.h"

namespace Sexy
{
    class DDImage;
    class PopAnim;
    class Piece;
    class PIEffect;
    class Image;
    class Board;
    class Effect;
    class DistortEffect;

    typedef std::list<DistortEffect> DistortEffectList;
    class EffectsManager : public Widget
    {
    public:
        typedef std::multimap<int, Effect*> EffectMap;

        Board* mBoard;
        EffectMap mEffectMap;
        DistortEffectList mDistortEffectList;
        bool mApplyBoardTransformToDraw;
        bool mDisableMask;
        bool mDoDistorts;
        bool mIs3d;
        SharedRenderTarget mHeightImageSharedRT;
        DDImage* mHeightImage;
        bool mHeightImageUsed;
        bool mHeightImageDirty;
        bool mRewindEffect;
        float mAlpha;

    public:
        EffectsManager(Board* theBoard);
        ~EffectsManager() override;

        void Clear();

        void AddEffect(Effect* theEffect);
        void FreePieceEffect(int thePieceId);

        void AddedToManager(WidgetManager *theWidgetManager) override;
        void Update() override;

        void DrawOverlay(Graphics *g) override;
        void DoDraw(Graphics* g, bool isOverlay);
        void Draw(Graphics *g) override;
        void BltDouble(Graphics* g, Image* theImage, const DRect& theDestRect, const Color& theColor, float theDestScale);
        void BltDoubleFromSrcRect(Graphics* g, Image* theImage, const DRect& theDestRect, const DRect& theSrcRect, const Color& theColor, float theDestScale);
        void RenderDistortEffects(Graphics* g);

        void AddSteamExplosion(float theX, float theY, Color theColor);
        DistortEffect* AddHeatwave(float theX, float theY, float theScale);
        void CreateDistortionMap();
        void ClearDistortionMap(Graphics* g);

        bool IsEmpty();
        Effect* AllocEffect(int theType);
        void FreeEffect(Effect* theEffect);

        DDImage* GetHeightImage();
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

        void SetEmitAfterTimeline(bool theEmitAfterTimeline);
        void Stop();
    };

    class CoinFlyEffect : public Effect
    {
    public:
        float mRotPct;
        float mOrigX;
        float mOrigY;
        CurvedVal mTransPct;
        CurvedVal mSinkPct;

    public:
        CoinFlyEffect(int theCounter, Piece* thePiece); // TODO: theCounter was optimized out
        ~CoinFlyEffect() override;
        void Update() override;
        void Draw(Graphics *g) override;
    };

    class PopAnimEffect : public Effect
    {
    public:
        PopAnim* mPopAnim;
        bool mDoubleSpeed;

    public:
        PopAnimEffect(PopAnim* thePopAnim);
        ~PopAnimEffect() override;

        void Play();
        void Play(std::string theComposition);
        void Stop();

        void Update() override;
        void Draw(Graphics *g) override;
    };

    class DistortEffect
    {
    public:
        enum
        {
            TYPE_RING,
            TYPE_CIRCLE
        };

        int mType;
        DPoint mCenter;
        DPoint mMoveDelta;
        CurvedVal mTexturePos;
        CurvedVal mMovePct;
        CurvedVal mIntensity;
        CurvedVal mRadius;

    public:
        DistortEffect();
    };
}
