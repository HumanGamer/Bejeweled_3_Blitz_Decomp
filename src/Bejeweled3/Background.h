#pragma once

#include <Common.h>
#include <Widget.h>
#include <PopAnimListener.h>

#include "CurvedVal.h"
#include "ImageFont.h"
#include "PopAnim.h"
#include "SexyAppBase.h"
#include "SharedImage.h"
#include "WorkerThread.h"

namespace Sexy
{
    class BkgPopAnim;
    class PASpriteDef;
    class PASpriteInst;

    class Background : public Widget, PopAnimListener
    {
    public:
        WorkerThread mImageThread;
        WorkerThread mAnimThread;
        std::wstring mPath;
        SharedImageRef mImage;
        BkgPopAnim* mAnim;
        bool mAnimActive;
        bool mWantAnim;
        bool mKeepFlatImage;
        double mExtraImgScale;
        int mStage;
        StringVector mLoadedImages;
        StringVector mLoadedSounds;
        IntVector mDirectLoadedSounds;
        int mScoreWaitLevel;
        int mScoreWaitsPassed;
        float mUpdateAcc;
        CurvedVal mUpdateSpeed;
        CurvedVal mFlash;

    public:
        Background(const SexyString& thePath, bool keepFlatImage = false, bool wantAnim = true);
        ~Background() override;

        SharedImageRef GetBackgroundImage(bool wait = true);
        PopAnim* GetPopAnim(bool wait);
        int GetSoundId(const std::string& theSampleName);

        void Update() override;
        void Draw(Graphics *g) override;

        void PrecacheResources(PASpriteDef* theSpriteDef);

        void PopAnimPlaySample(const std::string& theSampleName, int thePan, double theVolume, double theNumSteps);
        bool PopAnimCommand(int theId, PASpriteInst* theSpriteInst, const std::string& theCommand, const std::string& theParam);

        void LoadImageProc();
        static void LoadImageProcStatic(void* theThis);

        void LoadAnimProc();
        static void LoadAnimProcStatic(void* theThis);
    };

    class BkgPopAnim : public PopAnim
    {
    public:
        Background* mBackground;

    public:
        BkgPopAnim(int theId, PopAnimListener* theListener, Background* theBackground);

        SharedImageRef Load_GetImageHook(const std::string &theFileDir, const std::string &theOrigName, const std::string &theRemappedName) override;
    };
}
