#pragma once

#include "Color.h"
#include "Common.h"
#include "ImageFont.h"
#include "MTRand.h"
#include "SexyMatrix.h"

namespace Sexy
{
    struct PIValuePoint2D
    {
        float mTime;
        DPoint mValue;
    };

    class PIValue
    {
    public:
        // TODO: Implement

    public:
        // TODO: Implement
    };

    class PIValue2D
    {
    public:
        std::vector<PIValuePoint2D> mValuePoint2DVector;
        // TODO: Implement

    public:
        // TODO: Implement
    };

    class PIDeflector
    {
    public:
        std::string mName;
        float mBounce;
        float mHits;
        float mThickness;
        bool mVisible;
        PIValue2D mPos;
        PIValue mActive;
        PIValue mAngle;
        std::vector<PIValue2D> mPoints;
        std::vector<DPoint> mCurPoints;

    public:
        // TODO: Implement
    };

    class PIEmitterInstanceDef
    {
    public:
        // TODO: Implement

    public:
        // TODO: Implement
    };

    class PIParticleDef
    {
    public:
        // TODO: Implement

    public:
        // TODO: Implement
    };

    class PIEmitter
    {
    public:
        std::string mName;
        PIValue mValues[42];
        std::vector<PIParticleDef> mParticleDefVector;
        bool mKeepInOrder;
        bool mOldestInFront;
        bool mIsSuperEmitter;

    public:
        // TODO: Implement
    };

    class PITexture
    {
    public:
        // TODO: Implement

    public:
        // TODO: Implement
    };

    class PIBlocker
    {
    public:
        std::string mName;
        bool mUseLayersBelowForBg;
        PIValue2D mPos;
        PIValue mActive;
        PIValue mAngle;
        std::vector<PIValue2D> mPoints;

    public:
        // TODO: Implement
    };

    class PIForce
    {
    public:
        std::string mName;
        bool mVisible;
        PIValue2D mPos;
        PIValue mStrength;
        PIValue mDirection;
        PIValue mActive;
        PIValue mAngle;
        PIValue mWidth;
        PIValue mHeight;
        DPoint mCurPoints[5];

    public:
        // TODO: Implement
    };

    class PILayerDef
    {
    public:
        std::string mName;
        std::vector<PIEmitterInstanceDef> mEmitterInstanceDefVector;
        std::vector<PIDeflector> mDeflectorVector;
        std::vector<PIBlocker> mBlockerVector;
        std::vector<PIForce> mForceVector;
        PIValue2D mOffset;
        DPoint mOrigOffset;
        PIValue mAngle;

    public:
        // TODO: Implement
    };

    class PILayer
    {
    public:
        PILayerDef *mLayerDef;
        // TODO: Implement

    public:
        // TODO: Implement

        void SetVisible(bool visible);
    };

    class PIEffectDef
    {
    public:
        int mRefCount;
        std::vector<PIEmitter*> mEmitterVector;
        std::vector<PITexture*> mTextureVector;
        std::vector<PILayerDef> mLayerDefVector;
        std::map<int, int> mEmitterRefMap;

    public:
        // TODO: Implement
    };

    class PIEffect
    {
    public:
        PFILE* mFP;
        int mFileChecksum;
        bool mIsPPF;
        bool mAutoPadImages;
        int mVersion;
        std::string mSrcFileName;
        std::string mDestFileName;
        MTRand mRand;
        Buffer mStartupState;

        // TODO: Implement

        int mWidth;
        int mHeight;
        Color mBkgColor;
        int mFramerate;
        int mFirstFrameNum;
        int mLastFrameNum;
        DDImage* mThumbnail;

        // TODO: Implement

        PIEffectDef *mDef;
        std::vector<PILayer> mLayerVector;
        std::string mError;
        bool mLoaded;
        int mUpdateCnt;
        float mFrameNum;
        bool mIsNewFrame;

        // TODO: Implement

        bool mHasEmitterTransform;
        bool mHasDrawTransform;
        bool mDrawTransformSimple;
        int mCurNumParticles;
        int mCurNumEmitters;
        int mLastDrawnPixelCount;
        float mAnimSpeed;
        Color mColor;
        bool mDebug;
        bool mDrawBlockers;
        bool mEmitAfterTimeline;
        IntVector mRandSeeds;
        bool mWantsSRand;
        SexyTransform2D mDrawTransform;
        SexyTransform2D mEmitterTransform;

    public:
        PIEffect();
        PIEffect(const PIEffect& thePIEffect);
        ~PIEffect();

        bool LoadEffect(const std::string& thePath);

        void ResetAnim();

        // TODO: Implement

        PIEffect* Duplicate();

        // TODO: Implement

        PILayer* GetLayer(int theIndex);
        PILayer* GetLayer(const std::string& theName);

        bool IsActive();

        void Update();
        void Draw(Graphics* g);
    };
}
