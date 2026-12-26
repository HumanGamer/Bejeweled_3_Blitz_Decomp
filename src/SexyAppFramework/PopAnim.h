#pragma once

#include "Buffer.h"
#include "Common.h"
#include "MTRand.h"
#include "SexyMatrix.h"
#include "SharedImage.h"
#include "Widget.h"

namespace Sexy
{
    class PASpriteDef;
    class PopAnimListener;

    class PASpriteInst
    {
    public:
        PASpriteInst* mParent;
        int mDelayFrames;
        float mFrameNum;
        int mFrameRepeats;
        bool mOnNewFrame;
        int mLastUpdated;
        // TODO: Implement

    public:
        // TODO: Implement
    };

    class PAObjectPos
    {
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
        // TODO: Implement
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

        bool LoadFile(const std::string& fileName, bool unknownFolded = false); // TODO: Figure out folded bool

        bool Play(int frame, bool constantFolded = false); // TODO: Figure out folded bool

        virtual SharedImageRef Load_GetImageHook(const std::string& theFileDir, const std::string& theOrigName, const std::string& theRemappedName);
    };
}
