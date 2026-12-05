#include "MainMenu.h"

#include "Background.h"
#include "Bej3App.h"
#include "CrystalBall.h"
#include "SexyCache.h"
#include "WidgetManager.h"

namespace Sexy
{
    class Font;
    class Background;
}

using namespace Sexy;

MainMenu::MainMenu()
{
    mHighestVirtFPS = 0.0f;
    mBackground = nullptr;
    mClip = false;
    mHasAlpha = true;

    mRotation.SetConstant(0.0);

    mLeftButton = new CrystalBall(L"OPTIONS", 100, this);
    AddWidget(mLeftButton);

    mRightButton = new CrystalBall(L"RECORDS", 101, this);
    AddWidget(mRightButton);

    mPlayCrystalBall = new CrystalBall(L"PLAY", 2, this);
    mPlayCrystalBall->SetVisible(false);
    AddWidget(mPlayCrystalBall);

    mUserButton = nullptr;
    mUserNameFont = nullptr;
#ifndef BEJ_BLITZ_109_7400
    mBoostButton = nullptr;
#endif
    mFacebookButton = nullptr;
    mLogoutButton = nullptr;
    mHelpButton = nullptr;
    mQuitButton = nullptr;
    mRecordsScreen = nullptr;

    if (!SexyCache::Connected())
    {
        mBkgBlackAlpha.SetConstant(0.0);
        mForeBlackAlpha.SetCurve("b;0,1,0.00125,1,~### Q~###        O####", nullptr);
        mBWPct.SetConstant(1.0);
        mLogoAlpha.SetCurve("b;0,1,0.005,1,####         ~~###", nullptr);
        mLoaderAlpha.SetCurve("b;0,1,0.005,1,####         ~~###", nullptr);
        mTipTextAlpha.SetCurve("b;0,1,0.002,1,#### O####    R~###   }~###", nullptr);
        mGeomGlowAlpha.SetConstant(1.0);
        mCrystalAppearAlpha.SetConstant(0.0);
        mTitleAlpha.SetConstant(0.0);
        mOfflineUIAlpha.SetConstant(0.0);
        mButtonRotationAdd.SetConstant(0.3);
        mRotation.SetConstant(-1.0);

        mLeftButton->SetVisible(false);
        mRightButton->SetVisible(false);
    }
    else
    {
        mBkgBlackAlpha.SetConstant(1.0);
        mCrystalAppearAlpha.SetConstant(1.0);
        mTitleAlpha.SetConstant(1.0);
        mOfflineUIAlpha.SetConstant(1.0);
    }

    mLoaded = false;
    mSwitchedMusic = false;
    mDispLoadPct = 0.0f;
    mOptionsDialog = nullptr;
    mPlayBackground = nullptr;
    mFinishedLoadSequence = false;
    mWantsLoginScreen = false;
#ifdef BEJ_BLITZ_109_7400
    mBoostUIDialogLogin = false;
#endif
    mWantsCloseBrowser = false;
    mFirstRotate = true;
    mFirstLoginRotate = true;

    SetupBackground();

    if (SexyCache::Connected())
        Update();
}

MainMenu::~MainMenu()
{
    // TODO: Implement
}

void MainMenu::ResizeButtons()
{
    // TODO: Implement
}

void MainMenu::SetupBackground()
{
    if (gApp->Is3DAccelerated())
    {
        mBackground = new Background(_S("images\\1200\\backgrounds\\main_menu\\main_menu.pam"), false, true);
        mBackground->mExtraImgScale = 0.5;
    }
    else
    {
        mBackground = new Background(_S("images\\NonResize\\2donly\\mainmenu\\background"), false, true);
        mBackground->mClip = false;
        gApp->mWidgetManager->AddWidget(mBackground);
    }

    mBackground->mZOrder = -1;

    // TODO: Implement
}

void MainMenu::Update()
{
    // TODO: Implement
}

void MainMenu::Draw(Graphics *g)
{
    // TODO: Implement
}
