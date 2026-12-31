#pragma once

#include "Bezier.h"
#include "Color.h"
#include "Common.h"
#include "ImageFont.h"
#include "MTRand.h"
#include "ObjectPool.h"
#include "SexyMatrix.h"

namespace Sexy
{
    class PIEmitter;
    class PIEmitterInstance;
    class PIFreeEmitterInstance;
    class PIParticleInstance;

    struct PIValuePoint2D
    {
        float mTime;
        DPoint mValue;
    };

    struct PIValuePoint
    {
        float mTime;
        float mValue;
    };

    struct PIInterpolatorPoint
    {
        int mValue;
        float mTime;
    };

    class PIInterpolator
    {
    public:
        std::vector<PIInterpolatorPoint> mInterpolatorPointVector;

    public:
        int GetValueAt(float theTime);
        int GetKeyframeNum(int theIdx);
    };

    class PIValue
    {
    public:
        std::vector<float> mQuantTable;
        std::vector<PIValuePoint> mValuePointVector;
        Bezier mBezier;
        float mLastTime;
        float mLastValue;
        float mLastCurveT;
        float mLastCurveTDelta;

    public:
        PIValue();
        float GetValueAt(float theTime, float theDefault);
        void QuantizeCurve();
        int GetNextKeyframeIdx(float theTime);
        float GetNextKeyframeTime(float theTime);
        float GetLastKeyframe(float theTime);
        float GetLastKeyframeTime(float theTime);
        // TODO: Implement
    };

    class PIValue2D
    {
    public:
        std::vector<PIValuePoint2D> mValuePoint2DVector;
        Bezier mBezier;
        float mLastTime;
        DPoint mLastPoint;
        float mLastVelocityTime;
        DPoint mLastVelocity;

    public:
        PIValue2D() { mLastTime = -1.0f; }

        DPoint GetValueAt(float theTime);
        DPoint GetVelocityAt(float theTime);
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

    struct PIEmitterInstanceDef
    {
        enum
        {
            VALUE_ACTIVE = 0xD,
            VALUE_ANGLE = 0xE,
            VALUE_XRADIUS = 0xF,
            VALUE_YRADIUS = 0x10,
            VALUE_UNKNOWN4 = 0x12,

            // TODO: Get correct names from PDB
            VALUE_LIFE = 0x0,
            VALUE_NUMBER = 0x1,
            VALUE_SIZE_X = 0x2,
            VALUE_VELOCITY = 0x3,
            VALUE_WEIGHT = 0x4,
            VALUE_SPIN = 0x5,
            VALUE_MOTION_RAND = 0x6,
            VALUE_BOUNCE = 0x7,
            VALUE_ZOOM = 0x8,
            VALUE_EMISSION_ANGLE = 0xB,
            VALUE_EMISSION_RANGE = 0xC,
            VALUE_SIZE_Y = 0x11,
        };

        std::string mName;
        int mFramesToPreload;
        int mEmitterDefIdx;
        int mEmitterGeom;
        bool mEmitIn;
        bool mEmitOut;
        int mEmitAtPointsNum;
        int mEmitAtPointsNum2;
        bool mIsSuperEmitter;
        IntVector mFreeEmitterIndices;
        bool mInvertMask;
        PIValue2D mPosition;
        PIValue mValues[19];
        std::vector<PIValue2D> mPoints;
    };

    class PIParticleDef
    {
    public:
        enum
        {
            // TODO: Get correct names from PDB
            PVALUE_LIFE = 0x0,
            PVALUE_NUMBER = 0x1,
            PVALUE_SIZE_X = 0x2,
            PVALUE_VELOCITY = 0x3,
            PVALUE_WEIGHT = 0x4,
            PVALUE_SPIN = 0x5,
            PVALUE_MOTION_RAND = 0x6,
            PVALUE_BOUNCE = 0x7,
            PVALUE_LIFE_VARIATION = 0x8,
            PVALUE_NUMBER_VARIATION = 0x9,
            PVALUE_SIZE_X_VARIATION = 0xA,
            PVALUE_VELOCITY_VARIATION = 0xB,
            PVALUE_WEIGHT_VARIATION = 0xC,
            PVALUE_SPIN_VARIATION = 0xD,
            PVALUE_MOTION_RAND_VARIATION = 0xE,
            PVALUE_BOUNCE_VARIATION = 0xF,
            PVALUE_SIZE_X_OVER_LIFE = 0x10,
            PVALUE_VELOCITY_OVER_LIFE = 0x11,
            PVALUE_WEIGHT_OVER_LIFE = 0x12,
            PVALUE_SPIN_OVER_LIFE = 0x13,
            PVALUE_MOTION_RAND_OVER_LIFE = 0x14,
            PVALUE_BOUNCE_OVER_LIFE = 0x15,
            PVALUE_EMISSION_ANGLE = 0x17,
            PVALUE_EMISSION_RANGE = 0x18,
            PVALUE_SIZE_Y = 0x19,
            PVALUE_SIZE_Y_VARIATION = 0x1A,
            PVALUE_SIZE_Y_OVER_LIFE = 0x1B,
        };

        PIEmitter *mParent;
        std::string mName;
        int mTextureIdx;
        PIValue mValues[28];
        DPoint mRefPointOfs;
        bool mLockAspect;
        bool mIntense;
        bool mSingleParticle;
        bool mPreserveColor;
        bool mAttachToEmitter;
        int mAnimSpeed;
        bool mAnimStartOnRandomFrame;
        float mAttachVal;
        bool mFlipHorz;
        bool mFlipVert;
        int mRepeatColor;
        int mRepeatAlpha;
        bool mRandomGradientColor;
        bool mUseNextColorKey;
        bool mGetColorFromLayer;
        bool mUpdateColorFromLayer;
        bool mGetTransparencyFromLayer;
        bool mUpdateTransparencyFromLayer;
        int mNumberOfEachColor;
        bool mLinkTransparencyToColor;
        bool mUseKeyColorsOnly;
        bool mUseEmitterAngleAndRange;
        bool mAngleAlignToMotion;
        bool mAngleKeepAlignedToMotion;
        bool mAngleRandomAlign;
        int mAngleAlignOffset;
        int mAngleValue;
        int mAngleRange;
        int mAngleOffset;
        PIInterpolator mColor;
        PIInterpolator mAlpha;

    public:
        // TODO: Implement
    };

    class PIEmitter
    {
    public:
        enum
        {
            VALUE_F_LIFE = 0x0,
            VALUE_F_NUMBER = 0x1,
            VALUE_F_VELOCITY = 0x2,
            VALUE_F_WEIGHT = 0x3,
            VALUE_F_SPIN = 0x4,
            VALUE_F_MOTION_RAND = 0x5,
            VALUE_F_BOUNCE = 0x6,
            VALUE_F_ZOOM = 0x7,
            VALUE_LIFE = 0x8,
            VALUE_NUMBER = 0x9,
            VALUE_SIZE_X = 0xA,
            VALUE_SIZE_Y = 0xB,
            VALUE_VELOCITY = 0xC,
            VALUE_WEIGHT = 0xD,
            VALUE_SPIN = 0xE,
            VALUE_MOTION_RAND = 0xF,
            VALUE_BOUNCE = 0x10,
            VALUE_ZOOM = 0x11,
            VALUE_VISIBILITY = 0x12,
            VALUE_UNKNOWN3 = 0x13,
            VALUE_TINT_STRENGTH = 0x14,
            VALUE_EMISSION_ANGLE = 0x15,
            VALUE_EMISSION_RANGE = 0x16,
            VALUE_F_LIFE_VARIATION = 0x17,
            VALUE_F_NUMBER_VARIATION = 0x18,
            VALUE_F_SIZE_X_VARIATION = 0x19,
            VALUE_F_SIZE_Y_VARIATION = 0x1A,
            VALUE_F_VELOCITY_VARIATION = 0x1B,
            VALUE_F_WEIGHT_VARIATION = 0x1C,
            VALUE_F_SPIN_VARIATION = 0x1D,
            VALUE_F_MOTION_RAND_VARIATION = 0x1E,
            VALUE_F_BOUNCE_VARIATION = 0x1F,
            VALUE_F_ZOOM_VARIATION = 0x20,
            VALUE_F_NUMBER_OVER_LIFE = 0x21,
            VALUE_F_SIZE_X_OVER_LIFE = 0x22,
            VALUE_F_SIZE_Y_OVER_LIFE = 0x23,
            VALUE_F_VELOCITY_OVER_LIFE = 0x24,
            VALUE_F_WEIGHT_OVER_LIFE = 0x25,
            VALUE_F_SPIN_OVER_LIFE = 0x26,
            VALUE_F_MOTION_RAND_OVER_LIFE = 0x27,
            VALUE_F_BOUNCE_OVER_LIFE = 0x28,
            VALUE_F_ZOOM_OVER_LIFE = 0x29,
            NUM_VALUES = 0x2A,
        };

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
        std::string mName;
        std::vector<SharedImageRef> mImageVector;
        SharedImageRef mImageStrip;
        int mNumCels;
        bool mPadded;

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

    typedef std::vector<PIEmitterInstance> EmitterInstanceVector;
    class PILayer
    {
    public:
        PILayerDef *mLayerDef;
        EmitterInstanceVector mEmitterInstanceVector;
        bool mVisible;
        Color mColor;
        DDImage* mBkgImage;
        Point mBkgImgDrawOfs;
        SexyMatrix3 mBkgTransform;

    public:
        PILayer();

        PIEmitterInstance* GetEmitter(int theId);
        PIEmitterInstance* GetEmitter(const std::string& theName = "");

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
        PIEffectDef();
        ~PIEffectDef();
        // TODO: Implement
    };

    class PIParticleGroup
    {
    public:
        PIParticleInstance* mHead;
        PIParticleInstance* mTail;
        int mCount;
        bool mIsSuperEmitter;
        bool mWasEmitted;

    public:
        PIParticleGroup();
        // TODO: Implement
    };

    class PIParticleDefInstance
    {
    public:
        float mNumberAcc;
        float mCurNumberVariation;
        int mParticlesEmitted;
        int mTicks;

    public:
        void Reset();
        // TODO: Implement
    };

    typedef std::vector<PIParticleDefInstance> ParticleDefInstanceVector;
    class PIEmitterBase
    {
    public:
        ParticleDefInstanceVector mParticleDefInstanceVector;
        PIParticleGroup mParticleGroup;
    };

    class PIEmitterInstance : public PIEmitterBase
    {
    public:
        PIEmitterInstanceDef* mEmitterInstanceDef;
        bool mWasActive;
        bool mWithinLifeFrame;
        ParticleDefInstanceVector mSuperEmitterParticleDefInstanceVector;
        PIParticleGroup mSuperEmitterGroup;
        ParticleDefInstanceVector mParticleDefInstanceVector;
        PIParticleGroup mParticleGroup;
        Color mTintColor;
        SharedImageRef mMaskImage;
        SexyTransform2D mTransform;
        DPoint mOffset;
        float mNumberScale;
        bool mVisible;

    public:
        PIEmitterInstance();
        void SetVisible(bool theVisible);
    };

    class PIParticleInstance
    {
    public:
        enum
        {
            VARIATION_LIFE,
            VARIATION_SIZE_X,
            VARIATION_SIZE_Y,
            VARIATION_VELOCITY,
            VARIATION_WEIGHT,
            VARIATION_SPIN,
            VARIATION_MOTION_RAND,
            VARIATION_BOUNCE,
            VARIATION_ZOOM,
            NUM_VARIATIONS,
        };

        PIParticleInstance* mPrev;
        PIParticleInstance* mNext;
        PIParticleDef* mParticleDef;
        PIEmitter* mEmitterSrc;
        int mNum;
        PIFreeEmitterInstance* mParentFreeEmitter;
        DPoint mPos;
        DPoint mOrigPos;
        DPoint mEmittedPos;
        DPoint mLastEmitterPos;
        DPoint mVel;
        float mImgAngle;
        float mVariationValues[9];
        float mZoom;
        float mSrcSizeXMult;
        float mSrcSizeYMult;
        float mGradientRand;
        float mOrigEmitterAng;
        int mAnimFrameRand;
        Transform mTransform;
        float mTransformScaleFactor;
        int mImgIdx;
        float mThicknessHitVariation;
        float mTicks;
        float mLife;
        float mLifePct;
        bool mHasDrawn;
        uint mBkgColor;

        static int mCount;

    public:
        PIParticleInstance();
        ~PIParticleInstance();
    };

    class PIFreeEmitterInstance : public PIParticleInstance
    {
    public:
        PIEmitterBase mEmitter;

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
        uchar mBuf[1024];
        int mBufTemp;
        int mBufPos;
        std::string mNotes;
        int mFileIdx;
        StringVector mStringVector;
        int mWidth;
        int mHeight;
        Color mBkgColor;
        int mFramerate;
        int mFirstFrameNum;
        int mLastFrameNum;
        DDImage* mThumbnail;
        StringStringMap mNotesParams;
        PIEffectDef *mDef;
        std::vector<PILayer> mLayerVector;
        std::string mError;
        bool mLoaded;
        int mUpdateCnt;
        float mFrameNum;
        bool mIsNewFrame;
        ObjectPool<PIParticleInstance> mParticlePool;
        ObjectPool<PIFreeEmitterInstance> mFreeEmitterPool;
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

        void Deref();
        bool Fail(const std::string& theError);

        void Clear();

        bool LoadEffect(const std::string& thePath);

        bool ExpectCmd(const std::string& theExpectedCmd);

        void SetImageOpts(DDImage* theImage);

        void ResetAnim();

        // TODO: Implement

        PIEffect* Duplicate();

        // TODO: Implement

        PILayer* GetLayer(int theIndex);
        PILayer* GetLayer(const std::string& theName);

        SharedImageRef GetImage(const std::string& theName, const std::string& theFilename);

        std::string GetNotesParam(const std::string& theName, const std::string& theDefault);

        bool IsActive();

        float GetRandFloat();
        float GetRandFloatU();
        float GetRandSign();
        float GetVariationScalar();
        void LoadParticleDefInstance(const Buffer& theBuffer, PIParticleDefInstance* theParticleDefInstance);
        void LoadParticle(const Buffer& theBuffer, PILayer* theLayer, PIParticleInstance* theParticleInstance);
        bool LoadState(const Buffer& theBuffer, bool shortened);
        DPoint GetGeomPos(PIEmitterInstance* theEmitterInstance, PIParticleInstance* theParticleInstance, float* theTravelAngle, bool* isMaskedOut);
        DPoint GetEmitterPos(PIEmitterInstance* theEmitterInstance, bool doTransform);
        void CalcParticleTransform(PILayer* theLayer, PIEmitterInstance* theEmitterInstance, PIEmitter* theEmitter, PIParticleDef* theParticleDef, PIParticleGroup* theParticleGroup, PIParticleInstance* theParticleInstance);
        void UpdateParticleDef(PILayer* theLayer, PIEmitter* theEmitter, PIEmitterInstance* theEmitterInstance, PIParticleDef* theParticleDef, PIParticleDefInstance* theParticleDefInstance, PIParticleGroup* theParticleGroup, PIFreeEmitterInstance* theFreeEmitter);
        void UpdateParticleGroup(PILayer* theLayer, PIEmitterInstance* theEmitterInstance, PIParticleGroup* theParticleGroup);

        void Update();
        void Draw(Graphics* g);

        void DrawLayer(Graphics* g, PILayer* theLayer);
        void DrawParticleGroup(Graphics* g, PILayer* theLayer, PIEmitterInstance* theEmitterInstance, PIParticleGroup* theParticleGroup, bool isDarkenPass);

        void* ReadBytes(void* theData, int theSize);
        uchar ReadByte()  { return *(uchar*)ReadBytes(&mBufTemp, 1); }
        short ReadShort() { return *(short*)ReadBytes(&mBufTemp, 2); }
        int   ReadInt()   { return *(int*)ReadBytes(&mBufTemp, 4); }
        float ReadFloat() { return *(float*)ReadBytes(&mBufTemp, 4); }
        bool ReadBool() { return mIsPPF ? (ReadByte() != 0) : (ReadInt() != 0); }
        std::string ReadString();
        std::string ReadStringS();
        void ReadValue2D(PIValue2D* theValue2D);
        void ReadEPoint(PIValue2D* theValue2D);
        void ReadValue(PIValue* theValue);
        void ReadEmitterType(PIEmitter* theEmitter);

        void WriteToCache();
    };
}
