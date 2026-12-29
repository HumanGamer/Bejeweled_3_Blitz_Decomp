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
    class PASpriteInst;
    class PASpriteDef;
    class PopAnimListener;

    class PATransform
    {
    public:
        SexyMatrix3 mMatrix;

    public:
        PATransform() { mMatrix.LoadIdentity(); }

        PATransform InterpolateTo(const PATransform& theNextTransform, float thePct);
        PATransform TransformSrc(const PATransform& theSrcTransform);
        // TODO: Implement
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

    class PAParticleEffect
    {
    public:
        ResourceManager::ResourceRef mResourceRef;
        PIEffect* mEffect;
        std::string mName;
        int mLastUpdated;
        bool mBehind;
        bool mAttachEmitter;
        bool mTransform;
        double mXOfs;
        double mYOfs;

    public:
        // TODO: Implement
    };

    class PASpriteInst
    {
    public:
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

    public:
        // TODO: Implement
    };

    class PAObjectPos
    {
    public:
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

    public:
        // TODO: Implement
    };

    class PACommand
    {
    public:
        std::string mCommand;
        std::string mParam;

    public:
        // TODO: Implement
    };

    typedef std::vector<PAObjectPos> FrameObjectPosVector;
    typedef std::vector<PACommand> PACommandVector;

    class PAFrame
    {
    public:
        FrameObjectPosVector mFrameObjectPosVector;
        bool mHasStop;
        PACommandVector mCommandVector;

    public:
        // TODO: Implement
    };

    class PAObjectDef
    {
    public:
        const char* mName;
        PASpriteDef* mSpriteDef;

    public:
        // TODO: Implement
    };

    typedef std::vector<PAFrame> PAFrameVector;
    typedef std::vector<PAObjectDef> ObjectDefVector;
    typedef std::map<std::string, int> StringToIntMap;

    class PASpriteDef
    {
    public:
        const char* mName;
        PAFrameVector mFrames;
        int mWorkAreaStart;
        int mWorkAreaDuration;
        StringToIntMap mLabels;
        ObjectDefVector mObjectDefVector;
        float mAnimRate;

    public:
        // TODO: Implement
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
        // TODO: Implement
    };

    class PAImage
    {
    public:
        std::vector<SharedImageRef> mImages;
        int mOrigWidth;
        int mOrigHeight;
        int mCols;
        int mRows;
        std::string mImageName;
        int mDrawMode;
        PATransform mTransform;

    public:
        // TODO: Implement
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

        void SetParamHelper(PASpriteDef* theSpriteDef, const std::string& theParam, int* unk1, const std::string& unk2);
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

        // TODO: Implement

        bool Fail(const std::string& theError);

        void Clear();

        const std::string& Remap(const std::string& theString);

        bool LoadFile(const std::string& theFileName, bool doMirror = false); // TODO: Figure out folded bool

        bool LoadSpriteDef(Buffer* theBuffer, PASpriteDef* theSpriteDef);

        void ResetAnim();

        bool Play(int frame = 0, bool constantFolded = false); // TODO: Figure out folded bool

        void InitSpriteInst(PASpriteInst *theSpriteInst, PASpriteDef *theSpriteDef);
        bool SetupSpriteInst(const std::string& theName = "");

        void GetToFirstFrame();

        void UpdateTransforms(PASpriteInst* theSpriteInst, PATransform* theTransform, const Color& theColor, bool parentFrozen);

        void CalcObjectPos(PASpriteInst* theSpriteInst, int theObjectPosIdx, bool frozen, PATransform* theTransform, Color* theColor);

        virtual void Load_Init();
        virtual bool Load_LoadPam(const std::string& theFileName);
        virtual bool Load_LoadMod(const std::string& theFileName);
        virtual SharedImageRef Load_GetImageHook(const std::string& theFileDir, const std::string& theOrigName, const std::string& theRemappedName);
        virtual bool Load_GetImage(PAImage* theImage, const std::string& theFileDir, const std::string& theOrigName, const std::string& theRemappedName);
        virtual void Load_PostImageLoadHook(PAImage* theImage);

        void DrawParticleEffects(Graphics* g, PASpriteInst* theSpriteInst, PATransform* theTransform, const Color& theColor, bool front);

        virtual void DrawSpriteMirrored(Graphics* g, PASpriteInst* theSpriteInst, PATransform* theTransform, const Color& theColor, bool additive, bool parentFrozen);
        virtual void DrawSprite(Graphics* g, PASpriteInst* theSpriteInst, PATransform* theTransform, const Color& theColor, bool additive, bool parentFrozen);

        void Draw(Graphics *g) override;
        void Update() override;
        void UpdateF(float theFrac) override;
    };
}
