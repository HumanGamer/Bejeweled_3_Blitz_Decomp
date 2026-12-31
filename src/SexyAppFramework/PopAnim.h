#pragma once

#include "Buffer.h"
#include "Common.h"
#include "DescParser.h"
#include "MTRand.h"
#include "ResourceManager.h"
#include "SexyMatrix.h"
#include "SharedImage.h"
#include "Widget.h"

namespace Sexy
{
    class PIEffect;
    struct PASpriteInst;
    struct PASpriteDef;
    class PopAnimListener;

    class PATransform
    {
    public:
        SexyMatrix3 mMatrix;

    public:
        PATransform() { mMatrix.LoadIdentity(); }

        PATransform InterpolateTo(const PATransform& theNextTransform, float thePct);
        PATransform TransformSrc(const PATransform& theSrcTransform);
    };

    struct PAObjectInst
    {
        const char* mName;
        PASpriteInst* mSpriteInst;
        SexyTransform2D mTransform;
        Color mColorMult;
        bool mPredrawCallback;
        bool mPostdrawCallback;
    };

    struct PAParticleEffect
    {
        ResourceManager::ResourceRef mResourceRef;
        PIEffect* mEffect;
        std::string mName;
        int mLastUpdated;
        bool mBehind;
        bool mAttachEmitter;
        bool mTransform;
        double mXOfs;
        double mYOfs;
    };

    struct PASpriteInst
    {
        PASpriteInst* mParent;
        int mDelayFrames;
        float mFrameNum;
        int mFrameRepeats;
        bool mOnNewFrame;
        int mLastUpdated;
        PATransform mCurTransform;
        Color mCurColor;
        std::vector<PAObjectInst> mChildren;
        PASpriteDef *mDef;
        std::vector<PAParticleEffect> mParticleEffectVector;

        ~PASpriteInst();
    };

    struct PAObjectPos
    {
        const char* mName;
        int         mObjectNum;
        bool        mIsSprite;
        bool        mIsAdditive;
        int         mResNum;
        int         mPreloadFrames;
        int         mAnimFrameNum;
        float       mTimeScale;
        PATransform mTransform;
        bool        mHasSrcRect;
        Rect        mSrcRect;
        Color       mColor;
    };

    struct PACommand
    {
        std::string mCommand;
        std::string mParam;
    };

    typedef std::vector<PAObjectPos> FrameObjectPosVector;
    typedef std::vector<PACommand> PACommandVector;

    struct PAFrame
    {
        FrameObjectPosVector mFrameObjectPosVector;
        bool mHasStop;
        PACommandVector mCommandVector;

        PAFrame() : mHasStop(false) {}
    };

    struct PAObjectDef
    {
        const char* mName;
        PASpriteDef* mSpriteDef;
    };

    typedef std::vector<PAFrame> PAFrameVector;
    typedef std::vector<PAObjectDef> ObjectDefVector;
    typedef std::map<std::string, int> StringToIntMap;

    struct PASpriteDef
    {
        const char* mName;
        PAFrameVector mFrames;
        int mWorkAreaStart;
        int mWorkAreaDuration;
        StringToIntMap mLabels;
        ObjectDefVector mObjectDefVector;
        float mAnimRate;

        int GetLabelFrame(const std::string& theFrameLabel);
    };

    typedef std::vector<PASpriteDef> PASpriteDefVector;
    typedef std::list<std::string> StringList;

    class PopAnimDef
    {
    public:
        PASpriteDef* mMainSpriteDef;
        PASpriteDefVector mSpriteDefVector;
        StringList mObjectNamePool;
        int mRefCount;

    public:
        PopAnimDef() : mMainSpriteDef(nullptr), mRefCount(0) {}
        ~PopAnimDef() { delete mMainSpriteDef; }
    };

    struct PAImage
    {
        std::vector<SharedImageRef> mImages;
        int mOrigWidth;
        int mOrigHeight;
        int mCols;
        int mRows;
        std::string mImageName;
        int mDrawMode;
        PATransform mTransform;
    };

    class PopAnimModParser : public DescParser
    {
    public:
        int mPassNum;
        PopAnim* mPopAnim;
        std::string mErrorHeader;

    public:
        PopAnimModParser();

        bool Error(const std::string& theError);

        void SetParamHelper(PASpriteDef *theSpriteDef, const std::string& theCommandName, int* theOccurrence, const std::string& theNewParam);
        bool HandleCommand(const ListDataElement &theParams) override;
    };

    typedef std::vector<std::string> ImageSearchPathVector;

    typedef std::pair<std::string, std::string> StringPair;
    typedef std::list<StringPair> StringPairList;

    typedef std::vector<PAImage> PAImageVector;

    class PopAnim : public Widget
    {
    public:
        int mId;
        PopAnimListener* mListener;
        ImageSearchPathVector mImageSearchPathVector;
        int mVersion;
        Buffer mCRCBuffer;
        float mDrawScale;
        float mImgScale;
        bool mLoaded;
        int mMotionFilePos;
        std::string mModPamFile;
        std::string mLoadedPamFile;
        StringPairList mRemapList;
        int mAnimRate;
        Rect mAnimRect;
        std::string mError;
        std::string mLastPlayedFrameLabel;
        PAImageVector mImageVector;
        PASpriteInst* mMainSpriteInst;
        PopAnimDef* mMainAnimDef;
        MTRand mRand;
        bool mRandUsed;
        DPoint mParticleAttachOffset;
        SexyTransform2D mTransform;
        Color mColor;
        bool mAdditive;
        bool mTransDirty;
        bool mAnimRunning;
        bool mMirror;
        bool mInterpolate;
        bool mLoadedImageIsNew;
        bool mPaused;
        bool mColorizeType;

    public:
        PopAnim(int theId, PopAnimListener* theListener);
        PopAnim(const PopAnim& thePopAnim);

        PopAnim* Duplicate();

        bool IsActive();

        bool HasParticles(PASpriteInst* theSpriteInst);

        // TODO: Implement

        bool Fail(const std::string& theError);

        void Clear();

        const std::string& Remap(const std::string& theString);

        bool LoadFile(const std::string& theFileName, bool doMirror = false); // TODO: Figure out folded bool

        bool LoadSpriteDef(Buffer* theBuffer, PASpriteDef* theSpriteDef);

        void ResetAnimHelper(PASpriteInst* theSpriteInst);
        void ResetAnim();

        bool Play(int theFrameNum = 0, bool resetAnim = false); // TODO: Figure out folded bool
        bool Play(const std::string& theFrameLabel, bool resetAnim = false);

        void DoFramesHit(PASpriteInst* theSpriteInst, PAObjectPos* theObjectPos);

        void InitSpriteInst(PASpriteInst *theSpriteInst, PASpriteDef *theSpriteDef);
        bool SetupSpriteInst(const std::string& theName = "");

        void GetToFirstFrame();

        void AnimUpdate(float theFrac);

        void IncSpriteInstFrame(PASpriteInst* theSpriteInst, PAObjectPos* theObjectPos, float theFrac);
        void PrepSpriteInstFrame(PASpriteInst* theSpriteInst, PAObjectPos* theObjectPos);
        void FrameHit(PASpriteInst* theSpriteInst, PAFrame* theFrame, PAObjectPos* theObjectPos);

        void UpdateTransforms(PASpriteInst* theSpriteInst, PATransform* theTransform, const Color& theColor, bool parentFrozen);

        void UpdateParticles(PASpriteInst* theSpriteInst, PAObjectPos* theObjectPos);
        void CleanParticles(PASpriteInst* theSpriteInst, bool force);

        void CalcObjectPos(PASpriteInst* theSpriteInst, int theObjectPosIdx, bool frozen, PATransform* theTransform, Color* theColor);

        virtual void Load_Init();
        virtual bool Load_LoadPam(const std::string& theFileName);
        virtual bool Load_LoadMod(const std::string& theFileName);
        virtual SharedImageRef Load_GetImageHook(const std::string& theFileDir, const std::string& theOrigName, const std::string& theRemappedName);
        virtual bool Load_GetImage(PAImage* theImage, const std::string& theFileDir, const std::string& theOrigName, const std::string& theRemappedName);
        virtual void Load_PostImageLoadHook(PAImage* theImage);
        virtual void Load_AddRemap(const std::string& theWildcard, const std::string& theReplacement);

        void DrawParticleEffects(Graphics* g, PASpriteInst* theSpriteInst, PATransform* theTransform, const Color& theColor, bool front);

        virtual void DrawSpriteMirrored(Graphics* g, PASpriteInst* theSpriteInst, PATransform* theTransform, const Color& theColor, bool additive, bool parentFrozen);
        virtual void DrawSprite(Graphics* g, PASpriteInst* theSpriteInst, PATransform* theTransform, const Color& theColor, bool additive, bool parentFrozen);

        void Draw(Graphics *g) override;
        void Update() override;
        void UpdateF(float theFrac) override;
    };
}
