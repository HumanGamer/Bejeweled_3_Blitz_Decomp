#include "Background.h"

#include "Bej3App.h"
#include "DDInterface.h"
#include "Graphics.h"
#include "Image.h"
#include "MemoryImage.h"
#include "ResourceManager.h"
#include "Resources.h"
#include "SexyApp.h"
#include "SoundInstance.h"
#include "SoundManager.h"

using namespace Sexy;

Background::Background(const SexyString &thePath, bool keepFlatImage, bool wantAnim)
{
    mPath = thePath;
    mUpdateAcc = 0;
    mScoreWaitLevel = 0;
    mScoreWaitsPassed = 0;
    mAnim = nullptr;
    mAnimActive = false;
    mWantAnim = wantAnim;
    mStage = 0;
    mKeepFlatImage = keepFlatImage;
    mExtraImgScale = 1.0;

    mImageThread.DoTask(LoadImageProcStatic, this);
}

Background::~Background()
{
    mImageThread.WaitForTask();
    mAnimThread.WaitForTask();

    if (mAnim != nullptr)
    {
        RemoveWidget(mAnim);
        delete mAnim;
    }

    RemoveAllWidgets(true, false);

    for (int i = 0; i < (int)mLoadedImages.size(); i++)
        gApp->mResourceManager->DeleteImage(mLoadedImages[i]);

    for (int i = 0; i < (int)mLoadedSounds.size(); i++)
        gApp->mResourceManager->DeleteSound(mLoadedSounds[i]);

    for (int i = 0; i < (int)mDirectLoadedSounds.size(); i++)
        gApp->mSoundManager->ReleaseSound(mDirectLoadedSounds[i]);
}

SharedImageRef Background::GetBackgroundImage(bool wait /* constant-folded, never read */)
{
    if (mImageThread.mTask != nullptr)
        mImageThread.WaitForTask();

    if ((DDImage*)mImage == nullptr)
    {
        mAnimThread.WaitForTask();

        if (mAnim != nullptr)
        {
            mImage = gApp->GetSharedImage("!flatBkg", "", nullptr, true);
            mImage->Create(S(1920), S(1200));
            mImage->SetImageMode(false, false);
            mImage->mImageFlags = ImageFlag_RenderTarget | ImageFlag_MinimizeNumSubdivisions;

            Graphics g(mImage);
            mAnim->Draw(&g);

            delete mAnim;
            mAnim = nullptr;
            mAnimActive = false;
        }
    }

    return mImage;
}

PopAnim* Background::GetPopAnim(bool wait)
{
    if (mAnim == nullptr)
    {
        if (!wait)
            return nullptr;

        mImageThread.WaitForTask();

        if (mStage == 1)
        {
            mStage = 2;
            mAnimThread.DoTask(LoadAnimProcStatic, this);
        }

        if (mAnimThread.mTask != nullptr)
            mAnimThread.WaitForTask();
    }

    return mAnim;
}

int Background::GetSoundId(const std::string& theSampleName)
{
    std::string anId = gApp->mResourceManager->GetIdByPath("sounds\\backgrounds\\" + theSampleName);
    if (anId.empty())
        anId = gApp->mResourceManager->GetIdByPath("sounds\\" + theSampleName);

    int aSoundId = gApp->mResourceManager->GetSound(anId);
    if (aSoundId == -1)
    {
        aSoundId = gApp->mResourceManager->LoadSound(anId);
        if (aSoundId != -1)
        {
            mLoadedSounds.push_back(anId);
        }
        else
        {
            aSoundId = gApp->mSoundManager->LoadSound("sounds\\backgrounds\\" + theSampleName);
            if (aSoundId == -1)
                aSoundId = gApp->mSoundManager->LoadSound("sounds\\" + theSampleName);
            if (aSoundId != -1)
                mDirectLoadedSounds.push_back(aSoundId);
        }
    }

    return aSoundId;
}

void Background::Update()
{
    Widget::Update();

    if ((gIs3D) && (mWantAnim) && (mStage == 1) && ((mVisible) || (mParent == nullptr)))
    {
        mStage = 2;
        mAnimThread.DoTask(LoadAnimProcStatic, this);
    }

    if ((mAnimThread.mTask == nullptr) && (mAnim != nullptr) && (!mAnimActive) && (mVisible) && (gApp->mLoaded))
    {
        mAnim->Play(0 /*, bool: constant-folded */);
        mAnim->Resize(0, 0, S(1920), S(1200));

        if ((DDImage*)mImage != nullptr)
            mUpdateSpeed.SetCurve("b;0,1,0.002,1,####         ~~###", nullptr);
        else
            mUpdateSpeed.SetConstant(1.0);

        mAnimActive = true;
        if (!mKeepFlatImage)
            mImage.Release();
    }

    if (mAnimActive)
    {
        bool aOldVSyncUpdates = gSexyApp->mVSyncUpdates;
        gSexyApp->mVSyncUpdates = true;

        mAnim->UpdateF(mUpdateSpeed.GetOutVal());

        mUpdateAcc += mUpdateSpeed.GetOutVal();
        while (mUpdateAcc >= 1.0)
        {
            mAnim->Update();
            mUpdateAcc -= 1.0;
        }

        gSexyApp->mVSyncUpdates = aOldVSyncUpdates;

        if (mUpdateSpeed.GetOutVal() > 0)
            MarkDirty();
    }
}

void Background::Draw(Graphics* g)
{
    mImageThread.WaitForTask();
    if ((DDImage*)mImage == nullptr)
        mAnimThread.WaitForTask();

    if ((mAnim != nullptr) && (mAnim->mLoaded) && (mAnimActive))
    {
        mAnim->Draw(g);
    }
    else if ((DDImage*)mImage != nullptr)
    {
        if (mImage->mHeight == mHeight)
            g->DrawImage(mImage, 0, 0);
        else
            g->DrawImage(mImage, 0, 0, mImage->mWidth * 2, mImage->mHeight * 2);
    }
    else
    {
        g->SetColor(Color(64, 0, 0));
        g->FillRect(0, 0, mWidth * 2, mHeight);
    }

    if (mFlash.GetOutVal() > 0)
    {
        g->PushState();
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColor(Color(255, 255, 255, (int)(mFlash.GetOutVal() * 255)));
        g->FillRect(0, 0, mWidth, mHeight);
        g->PopState();
    }
}

void Background::PrecacheResources(PASpriteDef* theSpriteDef)
{
    for (int aFrameIdx = 0; aFrameIdx < (int)theSpriteDef->mFrames.size(); aFrameIdx++)
    {
        PAFrame* aFrame = &theSpriteDef->mFrames[aFrameIdx];
        for (int aCmdIdx = 0; aCmdIdx < (int)aFrame->mCommandVector.size(); aCmdIdx++)
        {
            PACommand* aCommand = &aFrame->mCommandVector[aCmdIdx];
            if (Upper(aCommand->mCommand) == "PLAYSAMPLE")
            {
                int aCommaPos = (int)aCommand->mParam.find(',');
                if (aCommaPos == std::string::npos)
                    aCommaPos = (int)aCommand->mParam.length();

                std::string aSampleName = Trim(aCommand->mParam.substr(0, aCommaPos));
                GetSoundId(aSampleName);
            }
        }
    }
}

void Background::PopAnimPlaySample(const std::string& theSampleName, int thePan, double theVolume, double theNumSteps)
{
    int aSoundId = GetSoundId(theSampleName);
    if (aSoundId == -1)
        aSoundId = SOUND_BADMOVE;

    SoundInstance* aSound = gApp->mSoundManager->GetSoundInstance(aSoundId);
    if (aSound != nullptr)
    {
        aSound->SetVolume(theVolume);
        aSound->SetPan(thePan);
        aSound->AdjustPitch(theNumSteps);
        aSound->Play(false, true);
    }
}

bool Background::PopAnimCommand(int theId, PASpriteInst* theSpriteInst, const std::string& theCommand, const std::string& theParam)
{
    if (stricmp(theCommand.c_str(), "waitForScore") == 0)
    {
        if (mScoreWaitLevel > mScoreWaitsPassed)
        {
            gApp->PlaySample(SOUND_BACKGROUND_CHANGE, 0, 1.0, 0.0);
            mScoreWaitsPassed++;
            mFlash.SetCurve("b;0,0.5,0.02,1,####~~###  B####zh###  C####~P###  B####");
        }
        else
        {
            theSpriteInst->mFrameNum -= 1.0;
        }
    }
    else if (stricmp(theCommand.c_str(), "waitForever") == 0)
    {
        theSpriteInst->mFrameNum -= 1.0;
    }

    return false;
}

void Background::LoadImageProc()
{
    std::string anId = gApp->mResourceManager->GetIdByPath(ToString(mPath));
    std::string aName = GetFileName(ToString(mPath), true);
    std::string aPath = GetFileDir(ToString(mPath), false);
    std::string anOrigPath = aPath;

    if (aPath.substr(0, 11) == "images\\1200")
        aPath = aPath.substr(0, 7) + StrFormat("%d", gApp->mArtRes) + aPath.substr(11) + "\\" + aName;

    if (Upper(mPath).find(L".PAM") != std::wstring::npos)
        anId = gApp->mResourceManager->GetIdByPath(anOrigPath.substr(0, 7) + StrFormat("%d", 1200) + anOrigPath.substr(11) + "\\" + aName);

    mImage = gApp->mResourceManager->GetImage(anId);
    if ((DDImage*)mImage == nullptr)
    {
        mImage = gApp->mResourceManager->LoadImage(anId);
        if ((DDImage*)mImage != nullptr)
            mLoadedImages.push_back(anId);
        else
            mImage = gApp->GetSharedImage(aPath, "", nullptr, true);
    }

    mStage++;
}

void Background::LoadImageProcStatic(void *theThis)
{
    Background* background = (Background*)theThis;
    background->LoadImageProc();
}

void Background::LoadAnimProc()
{
    if (Upper(mPath).find(L".PAM") != std::wstring::npos)
    {
        std::string aPath = GetFileDir(ToString(mPath), false);
        aPath = aPath.substr(0, 7) + StrFormat("%d", gApp->mArtRes) + aPath.substr(11);

        std::string aRelPath = "..\\";
        for (int i = 0; i < (int)aPath.length(); i++)
        {
            if ((aPath[i] == '\\') || (aPath[i] == '/'))
                aRelPath += "..\\";
        }
        aRelPath += aPath;

        BkgPopAnim* anAnim = new BkgPopAnim(0, this, this);
        anAnim->mImageSearchPathVector.clear();
        anAnim->mImageSearchPathVector.push_back(aRelPath);
        anAnim->mImgScale = (float)gApp->mArtRes / 1200.0f * mExtraImgScale;
        anAnim->mDrawScale = (float)gApp->mArtRes / 1200.0f;
        anAnim->LoadFile(ToString(mPath) /*, bool: constant-folded */);

        if (anAnim->mMainAnimDef != nullptr)
        {
            if (anAnim->mMainAnimDef->mMainSpriteDef != nullptr)
                PrecacheResources(anAnim->mMainAnimDef->mMainSpriteDef);
            for (int i = 0; i < (int)anAnim->mMainAnimDef->mSpriteDefVector.size(); i++)
                PrecacheResources(&anAnim->mMainAnimDef->mSpriteDefVector[i]);
        }

        mAnim = anAnim;
    }

    mStage++;
}

void Background::LoadAnimProcStatic(void *theThis)
{
    Background* background = (Background*)theThis;
    background->LoadAnimProc();
}

BkgPopAnim::BkgPopAnim(int theId, PopAnimListener *theListener, Background *theBackground)
    : PopAnim(theId, theListener)
{
    mBackground = theBackground;
}

SharedImageRef BkgPopAnim::Load_GetImageHook(const std::string &theFileDir, const std::string &theOrigName, const std::string &theRemappedName)
{
    return PopAnim::Load_GetImageHook(theFileDir, theOrigName, theRemappedName);
}
