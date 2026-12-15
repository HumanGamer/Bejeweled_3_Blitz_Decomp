#include "MainMenu.h"

#include "Background.h"
#include "Bej3App.h"
#include "Bej3Button.h"
#include "Board.h"
#include "BoostWidget.h"
#include "CrystalBall.h"
#include "CustomBassMusicInterface.h"
#include "DDInterface.h"
#include "Debug.h"
#include "FacebookWidget.h"
#include "HelpDialog.h"
#include "Image.h"
#include "ImageFont.h"
#include "OptionsDialog.h"
#include "PopAnim.h"
#include "PopDRMComm.h"
#include "Profile.h"
#include "RecordsScreen.h"
#include "ResourceManager.h"
#include "Resources.h"
#include "SexyCache.h"
#include "SexyMatrix.h"
#include "SexyVector.h"
#include "Tooltip.h"
#include "Utils.h"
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
	delete mUserNameFont;

	if (mBackground != nullptr)
	{
		if (mBackground->mParent != nullptr)
			mBackground->mParent->RemoveWidget(mBackground);
		gApp->SafeDeleteWidget(mBackground);
		mBackground = nullptr;
	}

	if (mPlayBackground != nullptr)
	{
		if (mPlayBackground->mParent != nullptr)
			mPlayBackground->mParent->RemoveWidget(mPlayBackground);
		gApp->SafeDeleteWidget(mPlayBackground);
		mPlayBackground = nullptr;
	}

	RemoveAllWidgets(true, false);
}

void MainMenu::ResizeButtons()
{
	// TODO: Only checked for 1.0.6.7260, there are probably differences in 1.0.9.7400

	if (!mLoaded)
		return;

	if (mRotation.GetOutVal() != 0)
	{
		if ((mLeftButton->mDisabled) && (mRotation.GetOutVal() == -1.0))
		{
			mLeftButton->SetDisabled(false);
			mLeftButton->mRightArrowPct.SetCurve("b;0,1,0.02,1,#28b         ~~###");
		}
		else if ((mRightButton->mDisabled) && (mRotation.GetOutVal() == 1.0))
		{
			mRightButton->SetDisabled(false);
			mRightButton->mLeftArrowPct.SetCurve("b;0,1,0.02,1,#28b         ~~###");
		}
		return;
	}

	if (mFirstRotate)
	{
		if (gApp->mProfile->mProfileList.size() > 1)
			gApp->DoUserSelectionDialog();
		mFirstRotate = false;

		if (gApp->mDRMComm->mConnected && gApp->mIsRegistered && !gApp->mRegCodeNotNeeded)
		{
			bool aShown = false;
			gApp->RegistryReadBoolean("RegisteredDialogShown", &aShown);
			if (!aShown)
				gApp->mWaitingForRegUpdateTicks = 500;
		}
	}

	// TODO: Figure out what dialog '5' is supposed to be and use an enum
	if (mFirstLoginRotate && gApp->mProfile->mFacebookAutoLogin && gApp->GetDialog(5) == nullptr)
		mWantsLoginScreen = true;

	mLeftButton->SetDisabled(false);
	mRightButton->SetDisabled(false);
	mHelpButton->SetDisabled(false);
	mQuitButton->SetDisabled(false);
	mPlayCrystalBall->SetDisabled(false);

	if (mFacebookButton != nullptr)
		mFacebookButton->Resize(Rect(S(ImgXOfs(IMAGE_MAIN_MENU_LOGIN_BUTTON_ID)), S(ImgYOfs(IMAGE_MAIN_MENU_LOGIN_BUTTON_ID)),
			IMAGE_MAIN_MENU_LOGIN_BUTTON->GetCelWidth(), IMAGE_MAIN_MENU_LOGIN_BUTTON->GetCelHeight()));

	if (mBoostButton != nullptr)
		mBoostButton->Resize(Rect(S(ImgXOfs(IMAGE_MAIN_MENU_BOOST_BUTTON_ID)), S(ImgYOfs(IMAGE_MAIN_MENU_BOOST_BUTTON_ID)),
			IMAGE_MAIN_MENU_BOOST_BUTTON->GetCelWidth(), IMAGE_MAIN_MENU_BOOST_BUTTON->GetCelHeight()));

	if (mLogoutButton != nullptr)
		mLogoutButton->Resize(Rect(S(ImgXOfs(IMAGE_MAIN_MENU_LOGOUT_BUTTON_ID)), S(ImgYOfs(IMAGE_MAIN_MENU_LOGOUT_BUTTON_ID)),
			IMAGE_MAIN_MENU_LOGOUT_BUTTON->GetCelWidth(), IMAGE_MAIN_MENU_LOGOUT_BUTTON->GetCelHeight()));

	if (gApp->mBoostWidget != nullptr)
		gApp->mBoostWidget->SetVisible(true);
}

void MainMenu::SetupBackground()
{
    if (gApp->Is3DAccelerated())
    {
        mBackground = new Background(_S("images\\1200\\backgrounds\\main_menu\\main_menu.pam"));
        mBackground->mExtraImgScale = 0.5;
    }
    else
    {
        mBackground = new Background(_S("images\\NonResize\\2donly\\mainmenu\\background"));
        mBackground->mClip = false;
        gApp->mWidgetManager->AddWidget(mBackground);
    }

    mBackground->mZOrder = -1;

    double val = mRotation.GetOutVal(1920 * gApp->mArtRes);
    mBackground->Resize(S(-1120.0 - val * 960.0), 0, S(1920), S(1200));

	mPlayCrystalBall->mImage = gApp->mBlitzBackground->GetBackgroundImage();
}

void MainMenu::Update()
{
	// TODO: Only checked for 1.0.6.7260, there are probably differences in 1.0.9.7400
	Widget::Update();
	if (!mVisible)
		return;

	bool isLoggedIn = gApp->mFacebookWidget->mLoggedIn;

	//////////////////////////////////////////////////////////////////////////
	/// Board Transitions ///
	//////////////////////////////////////////////////////////////////////////

	if (gApp->mBoard != nullptr)
	{
		if (gApp->mBoard->mKilling)
		{
			if (mPlayCrystalBall->mFullPct.GetOutVal() == 0)
			{
				if (gApp->mBoard != nullptr)
				{
					if (gApp->mBoard->mParent != nullptr)
						gApp->mBoard->mParent->RemoveWidget(gApp->mBoard);
					gApp->SafeDeleteWidget(gApp->mBoard);
					gApp->mBoard = nullptr;
				}

				CustomBrowserWidget* aBrowser = gApp->mFacebookWidget->mWebBrowserWidgets[0];
				if (aBrowser->mDisplayAlpha.GetOutVal() * aBrowser->mBrowserAlpha.GetOutVal() == 0)
				{
					OutputDebugStrF("Board closed\r\n");
					gApp->mFacebookWidget->CloseBrowser();
					mWantsLoginScreen = true;
				}
			}
		}
		else if (mPlayCrystalBall->mFullPct.GetOutVal() == 1.0)
		{
			Board* aBoard = gApp->mBoard;
			if ((!aBoard->mBackground->mVisible) && (aBoard->mHyperspace == nullptr))
			{
				aBoard->mBackground->mVisible = true;
				mBackground->SetVisible(false);
				SetVisible(false);
			}
		}
	}
	else if (mLoaded)
	{
		gApp->mBlitzBackground->Update();
		if (gApp->mBlitzBackground->mAnim != nullptr)
			gApp->mBlitzBackgroundLo->Update();
	}

	//////////////////////////////////////////////////////////////////////////
	/// Facebook login / browser ///
	//////////////////////////////////////////////////////////////////////////
	if (mWantsLoginScreen && gApp->mFacebookWidget->mLogoutTimer == 0 &&
		mRotation.GetOutVal() == 0.0 && gApp->mDialogList.empty())
	{
		CustomBrowserWidget* aBrowser = gApp->mFacebookWidget->mWebBrowserWidgets[0];
		if (!aBrowser->mVisible || aBrowser->mDisplayAlpha.GetOutVal() * aBrowser->mBrowserAlpha.GetOutVal() == 0)
		{
			if (gApp->mFacebookWidget->mLoggedIn || mFirstLoginRotate)
			{
				OutputDebugStrF("Doing login\r\n");
				gApp->mFacebookWidget->Login();

				if (!mFirstLoginRotate && !aBrowser->mDisplayAlpha.IsDoingCurve())
					aBrowser->mDisplayAlpha.SetCurve("b;0,1,0.008333,1,####        +#### v~###");

				mFirstLoginRotate = false;
				mWantsLoginScreen = false;
			}
			else
			{
				mWantsLoginScreen = false;
			}
		}
	}

	if (mWantsCloseBrowser)
	{
		CustomBrowserWidget* aBrowser = gApp->mFacebookWidget->mWebBrowserWidgets[0];
		if (aBrowser->mDisplayAlpha.GetOutVal() * aBrowser->mBrowserAlpha.GetOutVal() == 0)
		{
			gApp->mFacebookWidget->CloseBrowser();
			mWantsCloseBrowser = false;
		}
	}

	//////////////////////////////////////////////////////////////////////////
	/// Loading ///
	//////////////////////////////////////////////////////////////////////////

	float aLoadPct = gApp->GetLoadingThreadProgress();
	mDispLoadPct += (aLoadPct - mDispLoadPct) * 0.02f;

	if (aLoadPct >= 1.0f && !mLoaded && mDispLoadPct >= 0.995f)
	{
		mDispLoadPct = 1.0f;

		if (!SexyCache::Connected())
		{
			mTipTextAlpha.SetCurveMult("b;0,1,0.005,1,~###   R~###      N####", nullptr);
			mBWPct.SetCurve("b;0,1,0.0025,1,~###b~###         ?####", nullptr);
			mLogoAlpha.SetCurve("b;0,1,0.006667,1,~###         ~####", nullptr);
			mRotation.SetCurve("b;-1,0,0.00303,1,####o####         2~###", nullptr);
			mButtonRotationAdd.SetCurveMult("b;0,1,0.00303,1,~###         ~####", nullptr);
			mGeomGlowAlpha.SetCurve("b;0,1,0.005,1,~###         ~####", nullptr);
			mLoaderAlpha.SetCurve("b;0,1,0.01,1,~###         ~####", nullptr);
			mCrystalAppearAlpha.SetCurve("b;0,1,0.006667,1,####         ~~###", nullptr);
			mTitleAlpha.SetCurve("b;0,1,0.003333,1,####   >####      c~###", nullptr);

			if (!gApp->mProfile->mProfileName.empty())
				mOfflineUIAlpha.SetCurve("b;0,1,0.003333,1,####   >####      c~###", nullptr);

			mUnderLoginUIAlpha.SetConstant(gApp->mProfile->mFacebookAutoLogin ? 0.0 : 1.0);

			mLeftButton->SetVisible(true);
			mRightButton->SetVisible(true);
		}

		if (!mSwitchedMusic)
		{
			mSwitchedMusic = true;
			gApp->mCustomBassMusicInterface->QueueEvent(L"Switch", L"", false);
		}

		mPlayCrystalBall->SetVisible(true);
		mLoaded = true;

		// Invisible hot-spot over the user name
		mUserButton = new ButtonWidget(4, this);
		mUserButton->mBtnNoDraw = true;
		mUserButton->mDoFinger = true;
		mUserButton->Resize(mWidth / 2 - S(250), S(795), S(500), S(90));
		AddWidget(mUserButton);

		mBoostButton = NewButton(IMAGE_MAIN_MENU_BOOST_BUTTON, 5, this);
		mBoostButton->mIconImage = IMAGE_MAIN_MENU_BOOSTS_TEXT;
		mBoostButton->Resize(Rect(S(ImgXOfs(IMAGE_MAIN_MENU_BOOST_BUTTON_ID)), S(ImgYOfs(IMAGE_MAIN_MENU_BOOST_BUTTON_ID)),
			IMAGE_MAIN_MENU_BOOST_BUTTON->GetCelWidth(), IMAGE_MAIN_MENU_BOOST_BUTTON->GetCelHeight()));
		mBoostButton->mAlpha = 0;
		PutInfront(mBoostButton, mBackground);
		AddWidget(mBoostButton);

		mFacebookButton = NewButton(IMAGE_MAIN_MENU_LOGIN_BUTTON, 0, this);
		mFacebookButton->Resize(Rect(S(ImgXOfs(IMAGE_MAIN_MENU_LOGIN_BUTTON_ID)), S(ImgYOfs(IMAGE_MAIN_MENU_LOGIN_BUTTON_ID)),
			IMAGE_MAIN_MENU_LOGIN_BUTTON->GetCelWidth(), IMAGE_MAIN_MENU_LOGIN_BUTTON->GetCelHeight()));
		mFacebookButton->mAlpha = 0;
		PutInfront(mFacebookButton, mBackground);
		AddWidget(mFacebookButton);

		mLogoutButton = NewButton(IMAGE_MAIN_MENU_LOGOUT_BUTTON, 6, this);
		mLogoutButton->Resize(Rect(S(ImgXOfs(IMAGE_MAIN_MENU_LOGOUT_BUTTON_ID)), S(ImgYOfs(IMAGE_MAIN_MENU_LOGOUT_BUTTON_ID)),
			IMAGE_MAIN_MENU_LOGOUT_BUTTON->GetCelWidth(), IMAGE_MAIN_MENU_LOGOUT_BUTTON->GetCelHeight()));
		mLogoutButton->mAlpha = 0;
		PutInfront(mLogoutButton, mBackground);
		AddWidget(mLogoutButton);

		mHelpButton = new Bej3ButtonWidget(7, this);
		mHelpButton->Resize(Rect(S(ImgXOfs(IMAGE_MAIN_MENU_HELP_BUTTON_ID)), S(ImgYOfs(IMAGE_MAIN_MENU_HELP_BUTTON_ID)),
			IMAGE_MAIN_MENU_HELP_BUTTON->GetCelWidth(), IMAGE_MAIN_MENU_HELP_BUTTON->GetCelHeight()));
		mHelpButton->mButtonImage = IMAGE_MAIN_MENU_HELP_BUTTON;
		mHelpButton->mNormalRect = IMAGE_MAIN_MENU_HELP_BUTTON->GetCelRect(1);
		mHelpButton->mOverRect = IMAGE_MAIN_MENU_HELP_BUTTON->GetCelRect(0);
		mHelpButton->mDownRect = IMAGE_MAIN_MENU_HELP_BUTTON->GetCelRect(0);
		mHelpButton->mOverAlphaSpeed = 0.1;
		mHelpButton->mOverAlphaFadeInSpeed = 0.2;
		mHelpButton->mFrameNoDraw = true;
		mHelpButton->mDoFinger = true;
		PutInfront(mHelpButton, mBackground);
		AddWidget(mHelpButton);

		mQuitButton = new Bej3ButtonWidget(3, this);
		mQuitButton->Resize(Rect(S(ImgXOfs(IMAGE_MAIN_MENU_QUIT_BUTTON_ID)), S(ImgYOfs(IMAGE_MAIN_MENU_QUIT_BUTTON_ID)),
			IMAGE_MAIN_MENU_QUIT_BUTTON->GetCelWidth(), IMAGE_MAIN_MENU_QUIT_BUTTON->GetCelHeight()));
		mQuitButton->mButtonImage = IMAGE_MAIN_MENU_QUIT_BUTTON;
		mQuitButton->mNormalRect = IMAGE_MAIN_MENU_QUIT_BUTTON->GetCelRect(1);
		mQuitButton->mOverRect = IMAGE_MAIN_MENU_QUIT_BUTTON->GetCelRect(0);
		mQuitButton->mDownRect = IMAGE_MAIN_MENU_QUIT_BUTTON->GetCelRect(0);
		mQuitButton->mOverAlphaSpeed = 0.1;
		mQuitButton->mOverAlphaFadeInSpeed = 0.2;
		mQuitButton->mFrameNoDraw = true;
		mQuitButton->mDoFinger = true;
		PutInfront(mQuitButton, mBackground);
		AddWidget(mQuitButton);

		ResizeButtons();

		if (gApp->mJumpToBlitz)
			gApp->DoNewBlitzGame(0); // TODO: it seems the argument got optimized out, figure out what it should be
	}

	if (mLogoAlpha.GetOutVal() == 0.0 && mDispLoadPct == 1.0f && mLoaderAlpha.GetOutVal() == 0 && mLoaded && IMAGE_LOADER_POPCAP != nullptr)
		gApp->mResourceManager->DeleteResources("Loader");

	//////////////////////////////////////////////////////////////////////////
	/// Background ///
	//////////////////////////////////////////////////////////////////////////

	PopAnim* aPopAnim = mBackground->GetPopAnim(SexyCache::Connected());
	if (aPopAnim != nullptr && aPopAnim->mClip)
	{
		aPopAnim->mClip = false;
		aPopAnim->mDrawScale *= 2;
	}

	if (mBackground->mParent == nullptr && (aLoadPct >= 0.2f || !gIs3D || SexyCache::Connected()))
	{
		mBackground->mClip = false;
		gApp->mWidgetManager->AddWidget(mBackground);
		if (!SexyCache::Connected())
			mBkgBlackAlpha.SetCurve("b;0,1,0.005,1,####         ~~###", nullptr);
	}

	mBackground->Update();

	if (mRotation.HasBeenTriggered())
		ResizeButtons();

	if (mRotation.IsInitialized())
		mBackground->Resize((S(-1120.0 - mRotation.GetOutVal() * 960.0)), 0, S(1920), S(1200));

	//////////////////////////////////////////////////////////////////////////
	/// 3D Cameras ///
	//////////////////////////////////////////////////////////////////////////

	float anAspectRatio = (float)gSexyApp->mScreenBounds.mWidth / (float)gSexyApp->mScreenBounds.mHeight;
	float aLensAngle = 47.0f * anAspectRatio;

	mCamera.Init(aLensAngle, anAspectRatio, 0.1f, 1000.0f);
	mCamera.LookAt(SexyVector3(0, 0, 0.35f), SexyVector3(0, 10.0f, 2.35f), SexyVector3(0, 0, 1.0f));

	mButtonCamera.Init(aLensAngle, anAspectRatio, 0.1f, 1000.0f);
	mButtonCamera.LookAt(SexyVector3(0, 0, 0.35f), SexyVector3(0, 10.0f, 2.35f), SexyVector3(0, 0, 1.0f));

	SexyCoords3 aTransCoords;
	aTransCoords.t = SexyVector3(0, 0, 0);
	mCamera.SetCoords(mCamera.GetCoords().Leave(aTransCoords));
	mButtonCamera.SetCoords(mButtonCamera.GetCoords().Leave(aTransCoords));

	aTransCoords = SexyCoords3();
	aTransCoords.r.RotateRadZ((float)(mRotation.GetOutVal() * -0.78f));
	mCamera.SetCoords(mCamera.GetCoords().Leave(aTransCoords));

	aTransCoords.r.RotateRadZ((float)mButtonRotationAdd.GetOutVal());
	mButtonCamera.SetCoords(mButtonCamera.GetCoords().Leave(aTransCoords));

	//////////////////////////////////////////////////////////////////////////
	/// Crystal Balls (projected from 3D) ///
	//////////////////////////////////////////////////////////////////////////

	// Play ball: follows the projected point, lerps to screen center as it fills
	{
		SexyVector3 aScreenPt = mButtonCamera.EyeToScreen(SexyVector3(0, 2.0f, 0.75f).Enter(mButtonCamera.GetCoords()));

		int aSize = S(180);
		double aScreenX = aScreenPt.x * gApp->mScreenBounds.mWidth + (gApp->mScreenBounds.mX + S(160));
		double aScreenY = aScreenPt.y * gApp->mScreenBounds.mHeight;

		double aPct = mPlayCrystalBall->mFullPct.GetOutVal();
		double aX = aScreenX * (1.0 - aPct) + (mWidth / 2) * aPct;
		double aY = aScreenY * (1.0 - aPct) + (mHeight / 2) * aPct;

		mPlayCrystalBall->mOffset = DPoint(aX - (int)aX, aY - (int)aY);
		mPlayCrystalBall->Resize((int)aX - aSize / 2, (int)aY - aSize / 2, aSize, aSize);
		mPlayCrystalBall->mZ = aScreenPt.z;
		mPlayCrystalBall->mMouseVisible = (gApp->mQuitCountdown == 0) && (!mRotation.IsDoingCurve());
	}

	int aSmallSize = S(120);

	{
		SexyVector3 aScreenPt = mButtonCamera.EyeToScreen(SexyVector3(-0.802f, 1.93f, 0.64f).Enter(mButtonCamera.GetCoords()));
		mLeftButton->Resize((int)(aScreenPt.x * gApp->mScreenBounds.mWidth + (gApp->mScreenBounds.mX + S(160))) - aSmallSize / 2,
			(int)(aScreenPt.y * gApp->mScreenBounds.mHeight) - aSmallSize / 2, aSmallSize, aSmallSize);
		mLeftButton->mScale.SetConstant(0.11f);
		mLeftButton->mZ = aScreenPt.z;
		mLeftButton->mMouseVisible = (gApp->mQuitCountdown == 0) && (!mRotation.IsDoingCurve());
		if (mRotation.GetOutVal() < 0)
			mLeftButton->mTextAlpha = (float)mTitleAlpha.GetOutVal();
	}

	{
		SexyVector3 aScreenPt = mButtonCamera.EyeToScreen(SexyVector3(0.802f, 1.93f, 0.64f).Enter(mButtonCamera.GetCoords()));
		mRightButton->Resize((int)(aScreenPt.x * gApp->mScreenBounds.mWidth + (gApp->mScreenBounds.mX + S(160))) - aSmallSize / 2,
			(int)(aScreenPt.y * gApp->mScreenBounds.mHeight) - aSmallSize / 2, aSmallSize, aSmallSize);
		mRightButton->mScale.SetConstant(0.11f);
		mRightButton->mZ = aScreenPt.z;
		mRightButton->mMouseVisible = (gApp->mQuitCountdown == 0) && (!mRotation.IsDoingCurve());
		if (mRotation.GetOutVal() > 0)
			mRightButton->mTextAlpha = (float)mTitleAlpha.GetOutVal();
	}

	//////////////////////////////////////////////////////////////////////////
	/// Side Screens ///
	//////////////////////////////////////////////////////////////////////////

	if (mLoaded && mRotation.GetOutVal() == 0 && !mFinishedLoadSequence)
	{
		mFinishedLoadSequence = true;

		mOptionsDialog = new OptionsDialog(false);
		mOptionsDialog->SetVisible(false);
		AddWidget(mOptionsDialog);

		mRecordsScreen = new RecordsScreen();
		mRecordsScreen->SetVisible(false);
		AddWidget(mRecordsScreen);

		gApp->PlayVoice((!gApp->mProfile->mProfileName.empty()) ? SOUND_VOICE_WELCOMEBACK : SOUND_VOICE_WELCOMETOBEJEWELED, -1, 1.0, 0);
	}

	if (mOptionsDialog != nullptr)
	{
		bool aVisible = false;
		if (mRotation.GetOutVal() < -0.001)
		{
			mOptionsDialog->Move((int)(mRotation.GetOutVal() * S(-1920.0) - S(1450.0)), S(280));
			aVisible = true;
		}
		mOptionsDialog->SetVisible(aVisible);
	}

	if (mRecordsScreen != nullptr)
	{
		bool aVisible = false;
		if (mRotation.GetOutVal() > 0.001)
		{
			mRecordsScreen->Resize((int)(mRotation.GetOutVal() * S(-1920.0) + S(2080.0)), 0, S(1600), S(1200));
			aVisible = true;
		}
		mRecordsScreen->SetVisible(aVisible);
	}

	//////////////////////////////////////////////////////////////////////////
	/// Profile <-> Facebook account matching ///
	//////////////////////////////////////////////////////////////////////////

	if (gApp->mFacebookWidget->mMyUserName != gApp->mProfile->mProfileName &&
		!gApp->mFacebookWidget->mMyUserName.empty() && gApp->mCreatingFBUser)
	{
		std::wstring aLastName = gApp->mProfile->mProfileName;
		std::wstring aNewName = gApp->mFacebookWidget->mMyUserName;
		gApp->mProfile->CreateProfile(aNewName, false);
		OutputDebugStrF("CreateProfile: %s\n", ToString(aNewName).c_str());
		gApp->mProfile->mFacebookAutoLogin = true;
		gApp->mProfile->mNeedMoveProfileFiles = true;
	}

	// TODO: Figure out dialog ids enum
	bool noDialogs = (gApp->mDialogList.size() == 0) ||
		((gApp->mDialogList.size() == 1) && (gApp->GetDialog(27) != nullptr));

	if ((gApp->mProfile->mProfileName.length() > 0) && (gApp->mFacebookWidget->mMyUserName.length() > 0) &&
		(gApp->mProfile->mFacebookName != gApp->mFacebookWidget->mMyUserName) && (noDialogs))
	{
		std::wstring aLastPlayer;
		Profile aTempProfile;
		aTempProfile.ReadProfileList(aLastPlayer);

		std::wstring aPlayerName;
		for (int i = 0; i < (int)aTempProfile.mProfileList.size(); i++)
		{
			if ((aTempProfile.LoadProfile(aTempProfile.GetProfile(i))) &&
				((aTempProfile.mFacebookName == gApp->mFacebookWidget->mMyUserName) ||
				 ((aTempProfile.mProfileName == gApp->mFacebookWidget->mMyUserName) &&
				  (aTempProfile.mProfileName != gApp->mProfile->mProfileName))))
			{
				aPlayerName = aTempProfile.GetProfile(i);
			}
		}

		if (!aPlayerName.empty())
		{
			gApp->DoDialog(7, true, L"SWITCH PROFILE",
				StrFormat(L"This Facebook Login already exists under the profile name '%s'.  Would you like to switch to that profile?", aPlayerName.c_str()),
				L"", Dialog::BUTTONS_YES_NO);
		}
		else if (!gApp->mProfile->mFacebookName.empty())
		{
			gApp->DoDialog(6, true, L"NEW PROFILE",
				L"This profile is already associated with a different Facebook Login.  Would you like to create a new profile?",
				L"", Dialog::BUTTONS_YES_NO);
		}
		else
		{
			gApp->mProfile->mFacebookName = gApp->mFacebookWidget->mMyUserName;
		}

		gApp->mSwitchProfileName = aPlayerName;
	}

	// TODO: Figure out dialog ids enum
	if ((mFinishedLoadSequence) && (mRotation.GetOutVal() == 0) && (gApp->GetDialog(1) == nullptr))
	{
		FacebookWidget* aFB = gApp->mFacebookWidget;
		if ((aFB->mState == 0) && (aFB->mGetDone) &&
			((!aFB->mNeedsPageLoadedCallback) || (aFB->mGetURL == "about:blank")))
		{
			Profile* aProfile = gApp->mProfile;
			if (aProfile->mProfileName.length() > 0)
			{
				// TODO: Figure out profile stats enum
				if ((aProfile->mFacebookName.length() == 0) && (gApp->mBoard == nullptr) &&
					((aProfile->mTutorialFlags & 2) == 0) && (aProfile->mStats[0] >= 1800) &&
					(gApp->mDialogMap.size() == 0) &&
					(mFacebookButton->mVisible) && (mFacebookButton->mAlpha == 1.0f))
				{
					aProfile->mTutorialFlags |= 2;
					// TODO: Figure out dialog ids enum
					gApp->DoDialog(39, false, L"PLAYING OFFLINE?",
						L"Try connecting to Facebook to compete with your friends.  It's easy!  Just click the big, blue button below to sign in or create a new account.",
						L"OK", Dialog::BUTTONS_FOOTER);
				}
			}
			else if (gApp->mLastUser.length() > 0)
			{
				gApp->mProfile->LoadProfile(gApp->mLastUser);
				gApp->mLastUser.clear();
			}
			else if (gApp->mDialogMap.size() == 0)
			{
				OutputDebugStrF("No profile. FBName: %s  CreatingUser: %d\n",
					ToString(gApp->mFacebookWidget->mMyUserName).c_str(), gApp->mCreatingFBUser);
				gApp->DoWelcomeDialog();
			}
		}
	}

	//////////////////////////////////////////////////////////////////////////
	/// UI fades ///
	//////////////////////////////////////////////////////////////////////////

	if ((isLoggedIn) || (gApp->mProfile->mProfileName.empty()))
	{
		if ((!mOfflineUIAlpha.IsDoingCurve()) && (mOfflineUIAlpha.GetOutVal() > 0))
			mOfflineUIAlpha.SetCurveMult("b;0,1,0.025,1,~###         ~####", nullptr);
	}
	else if ((!mOfflineUIAlpha.IsDoingCurve()) && (mOfflineUIAlpha.GetOutVal() == 0) &&
			 (mRotation.GetOutVal() == 0) && (!mRotation.IsDoingCurve()))
	{
		mOfflineUIAlpha.SetCurve("b;0,1,0.025,1,####         ~~###", nullptr);
	}

	if ((mRotation.GetOutVal() == 0) && (!mUnderLoginUIAlpha.IsDoingCurve()) && (mUnderLoginUIAlpha.GetOutVal() == 0) &&
		(!mWantsLoginScreen) && (!mRotation.IsDoingCurve()) && (mOfflineUIAlpha.GetOutVal() == 1.0))
	{
		if ((gApp->mFacebookWidget->mState == FacebookWidget::STATE_IDLE) && (!gApp->mFacebookWidget->mLoggedIn))
			mUnderLoginUIAlpha.SetCurve("b;0.5,1,0.04,1,####         ~~###", nullptr);
	}

	if (gApp->mQuitCountdown > 0)
		gApp->mFacebookWidget->mWebBrowserWidgets[0]->SetDisabled(true);

	if (mFacebookButton != nullptr)
	{
		mFacebookButton->mAlpha = (float)(mOfflineUIAlpha.GetOutVal() * mUnderLoginUIAlpha.GetOutVal());
		mFacebookButton->mMouseVisible = (mFacebookButton->mAlpha == 1.0f) && (gApp->mQuitCountdown == 0);
	}

	if (mBoostButton != nullptr)
	{
		mBoostButton->mAlpha = (float)(mOfflineUIAlpha.GetOutVal() * mUnderLoginUIAlpha.GetOutVal());
		mBoostButton->mMouseVisible = (mBoostButton->mAlpha == 1.0f) && (gApp->mQuitCountdown == 0);
	}

	if (mUserButton != nullptr)
	{
		mUserButton->mDisabled = (mOfflineUIAlpha.GetOutVal() * mUnderLoginUIAlpha.GetOutVal() != 1.0);
		mUserButton->mMouseVisible = (gApp->mQuitCountdown == 0);
	}

	if (mLogoutButton != nullptr)
	{
		if (gApp->mFacebookWidget->mLoggedIn)
		{
			float aWantAlpha = (float)max(0.0, 1.0 - fabs(mRotation.GetOutVal()) * 5.0);
			aWantAlpha *= (float)(1.0 - mOfflineUIAlpha.GetOutVal() * mUnderLoginUIAlpha.GetOutVal());
			if (aWantAlpha <= mLogoutButton->mAlpha)
				mLogoutButton->mAlpha = aWantAlpha;
			else
				mLogoutButton->mAlpha = min(mLogoutButton->mAlpha + 0.01f, aWantAlpha);
		}
		else
		{
			mLogoutButton->mAlpha = 0;
		}
		mLogoutButton->mMouseVisible = (mLogoutButton->mAlpha == 1.0f) && (gApp->mQuitCountdown == 0);
	}

	if (mQuitButton != nullptr)
	{
		mQuitButton->mAlpha = (float)max(0.0, 1.0 - fabs(mRotation.GetOutVal()) * 5.0);
		mQuitButton->mMouseVisible = (gApp->mQuitCountdown == 0) && (mRotation.GetOutVal() == 0);
	}

	if (mHelpButton != nullptr)
	{
		mHelpButton->mAlpha = (float)max(0.0, 1.0 - fabs(mRotation.GetOutVal()) * 5.0);
		mHelpButton->mMouseVisible = (gApp->mQuitCountdown == 0) && (mRotation.GetOutVal() == 0);
	}

	if (gApp->mFacebookWidget->mState == FacebookWidget::STATE_LOGIN)
	{
		if ((mOfflineUIAlpha.GetOutVal() == 1.0) && (!mOfflineUIAlpha.IsDoingCurve()))
			mOfflineUIAlpha.SetCurve("b;0.5,1,0.04,1,~###         ~####", nullptr);
	}
	else if (!gApp->mFacebookWidget->mLoggedIn)
	{
		if ((mOfflineUIAlpha.GetOutVal() != 1.0) && (mOfflineUIAlpha.GetOutVal() > 0) && (!mOfflineUIAlpha.IsDoingCurve()))
			mOfflineUIAlpha.SetCurve("b;0.5,1,0.04,1,####         ~~###", nullptr);
	}

	if ((mTitleAlpha.GetOutVal() == 0) && (mRotation.GetOutVal() == 0) && (!mTitleAlpha.IsDoingCurve()))
	{
		if ((gApp->mBoostWidget == nullptr) || (gApp->mBoostWidget->mAlpha.GetOutVal() == 0))
			mTitleAlpha.SetCurve("b;0,1,0.033333,1,####  d####       =~###", nullptr);
	}

	if ((mBoostButton != nullptr) && (mBoostButton->mIsOver))
	{
		gApp->mTooltipManager->RequestTooltip(this, L"BOOSTS",
			L"^FFAACC^Use Coins to buy Boosts to enhance your game play!",
			Point(mBoostButton->mX + mBoostButton->mWidth / 2 - S(160), S(50) + mBoostButton->mY),
			S(370), 0, 100);
	}

	MarkDirty();
	mBackground->MarkDirty();
}

void MainMenu::Draw(Graphics* g)
{
	// TODO: Only checked for 1.0.6.7260, there are probably differences in 1.0.9.7400
	if (mUpdateCnt == 0)
		Update();

	DeferOverlay();

	float aNightAlpha = min(2.3f - mBkgBlackAlpha.GetOutVal() * mDispLoadPct * 2, 1.0);
	float aBlackPct = max(min(mBkgBlackAlpha.GetOutVal() * mDispLoadPct * 3.0, 1.0), 0.0);
	aNightAlpha -= aBlackPct * 0.4f;
	float aGeomAlpha = min(1.9 - mDispLoadPct * 2.1f, 1.0);

	if (aGeomAlpha > 0 && aNightAlpha > 0 && gApp->Is3DAccelerated())
	{
		float aBright = min(mDispLoadPct * 3.0, 1.0);
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color((int)(aBright * 255), (int)(aBright * 255), (int)(aBright * 255), (int)(255 * aGeomAlpha)));
		g->DrawImage(IMAGE_MAIN_MENU_NIGHT, 0, 0, IMAGE_MAIN_MENU_NIGHT->mWidth * 2, IMAGE_MAIN_MENU_NIGHT->mHeight * 2);
		g->PopState();
	}

	Graphics3D* g3D = g->Get3D();
	if (g3D != nullptr)
	{
		g->PushState();
		g3D->ClearMask();
		g3D->SetBackfaceCulling(false, true);
		g3D->SetDepthState(Graphics3D::COMPARE_ALWAYS, false);
		g3D->Set3DTransformState(SexyCoords3(), mCamera);
		g3D->SetTextureLinearFilter(0, true);
		g3D->SetBlend(Graphics3D::BLEND_DEFAULT, Graphics3D::BLEND_DEFAULT);	// 0xFFFF, 0xFFFF
		if (aGeomAlpha < 1.0)
			g3D->Render3DObject(gApp->mTempleObject, SexyTransform3D(), Color::White, false);
		g->PopState();

		if (mLeftButton->mVisible)
		{
			g->PushState();
			g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);

			Transform aTrans;
			SexyVector3 aPos;
			float aX, aY;

			aPos = mButtonCamera.EyeToScreen(SexyVector3(-1.0f, 2.15f, 0.0f).Enter(mButtonCamera.mCoords));
			aX = gApp->mScreenBounds.mX + S(160) + aPos.x * gApp->mScreenBounds.mWidth;
			aY = aPos.y * gApp->mScreenBounds.mHeight;
			aTrans.RotateDeg(mUpdateCnt * 0.3f);
			aTrans.Scale(1.4f, 0.2f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.1f);
			aTrans.Scale(-1.4f, 0.2f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);

			aPos = mButtonCamera.EyeToScreen(SexyVector3(0.6f, 2.15f, 0.0f).Enter(mButtonCamera.mCoords));
			aX = gApp->mScreenBounds.mX + S(160) + aPos.x * gApp->mScreenBounds.mWidth;
			aY = aPos.y * gApp->mScreenBounds.mHeight;
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.3f + 90.0f);
			aTrans.Scale(1.4f, 0.2f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.1f + 90.0f);
			aTrans.Scale(-1.4f, 0.2f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);

			aPos = mButtonCamera.EyeToScreen(SexyVector3(-0.2f, 2.15f, 0.0f).Enter(mButtonCamera.mCoords));
			aX = gApp->mScreenBounds.mX + S(160) + aPos.x * gApp->mScreenBounds.mWidth;
			aY = aPos.y * gApp->mScreenBounds.mHeight;
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.3f + 180.0f);
			aTrans.Scale(2.0f, 0.3f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.1f + 180.0f);
			aTrans.Scale(-2.0f, 0.3f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);

			g->PopState();
		}
	}
	else
	{
		g->SetColorizeImages(true);
		int aVal = (int)(255 - max(aGeomAlpha * 160.0, 0.0));
		g->SetColor(Color(aVal, aVal, aVal, 255));
		g->DrawImage(IMAGE_2DONLY_MAINMENU_FOREGROUND, (int)(-600.0 - mRotation.GetOutVal() * 600.0),
			ImgYOfs(IMAGE_2DONLY_MAINMENU_FOREGROUND_ID));
	}

	if (mTitleAlpha.GetOutVal() > 0 && mLoaded)
	{
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, (int)(mTitleAlpha.GetOutVal() * 255)));
		int aOfsX = ImgXOfs(IMAGE_MAIN_MENU_BEJEWELED_ID);
		int aOfsY = ImgYOfs(IMAGE_MAIN_MENU_BEJEWELED_ID);
		g->DrawImage(IMAGE_MAIN_MENU_BEJEWELED, S(aOfsX), S(aOfsY));
		g->PopState();
	}

	if (mOfflineUIAlpha.GetOutVal() > 0 && mLoaded)
	{
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, (int)(mUnderLoginUIAlpha.GetOutVal() * (mOfflineUIAlpha.GetOutVal() * 255))));
		g->PushColorMult();
		int aOfsX = ImgXOfs(IMAGE_MAIN_MENU_MINI_BOOST_BAR_ID);
		int aOfsY = ImgYOfs(IMAGE_MAIN_MENU_MINI_BOOST_BAR_ID);
		g->DrawImage(IMAGE_MAIN_MENU_MINI_BOOST_BAR, S(aOfsX), S(aOfsY));
		// TODO: Figure out profile stats enum
		gApp->DrawMoney(g, gApp->mProfile->mStats[19], S(880), S(994), true, true);
		g->PopColorMult();

		g->SetFont(FONT_DIALOG_HEADER);
		g->SetColor(Color(255, 255, 255, (int)(mUnderLoginUIAlpha.GetOutVal() * (mOfflineUIAlpha.GetOutVal() * 255))));
		Utils::SetFontLayerColor((ImageFont*)FONT_DIALOG_HEADER, "OUTLINE", Color(64, 0, 32));
		Utils::SetFontLayerColor((ImageFont*)FONT_DIALOG_HEADER, "GLOW", Color(224, 64, 160));
		g->WriteString(gApp->mProfile->mProfileName, S(960), S(840), -1, 0);

		g->SetFont(FONT_LINK);
		g->SetColor(mUserButton->mIsOver ? Color(255, 200, 255) : Color::White);
		g->mColor.mAlpha = (int)(mUnderLoginUIAlpha.GetOutVal() * (mOfflineUIAlpha.GetOutVal() * 255));
		g->WriteString(L"Click here to change user", S(960), S(880), -1, 0);

		g->SetColor(Color(255, 255, 255, g->mColor.mAlpha));
		aOfsX = ImgXOfs(IMAGE_MAIN_MENU_LOGIN_TEXT_ID);
		aOfsY = ImgYOfs(IMAGE_MAIN_MENU_LOGIN_TEXT_ID);
		g->DrawImage(IMAGE_MAIN_MENU_LOGIN_TEXT, S(aOfsX), S(aOfsY));
		g->PopState();
	}

	if (aGeomAlpha > 0 && gApp->Is3DAccelerated())
	{
		float aBright = min(mDispLoadPct * 3.0, 1.0);
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color((int)(aBright * 255), (int)(aBright * 255), (int)(aBright * 255), (int)(255 * aGeomAlpha)));
		g->DrawImage(IMAGE_LOADER_GEOM_GLOW, (int)((-1.0 - mRotation.GetOutVal()) * S(1200)), 0);
		g->PopState();
	}

	if (mLogoAlpha.GetOutVal() != 0)
	{
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, (int)(mLogoAlpha.GetOutVal() * 255)));
		g->DrawImage(IMAGE_LOADER_POPCAP, mWidth / 2 - IMAGE_LOADER_POPCAP->mWidth / 2, S(300));
	}

	if (!SexyCache::Connected() || mLoaded)
	{
		if (!gApp->Is3DAccelerated())
		{
			float aPulse = sin(mUpdateCnt * 0.03f);
			aPulse = mLoaderAlpha.GetOutVal() * (aPulse * 0.5 * 0.5 * 0.5 + 0.75);
			g->SetColor(Color(255, 255, 255, (int)(aPulse * 255)));
			g->SetFont(FONT_MULTIPLIER);
			WriteCenteredLine(g, S(850), L"Loading...");
		}
	}
	else
	{
		g->SetColor(Color::White);
		g->SetFont(FONT_MULTIPLIER);
		WriteCenteredLine(g, S(600), L"Loading...");
	}

	if (g3D != nullptr && mLoaderAlpha.GetOutVal() > 0)
	{
		SexyVertex2D aVertices[100];

		float aPct = 0;
		float aBaseStep = mDispLoadPct * (1.0f / 49.0f);
		int aStartRad = S(180);
		int aTop = S(300);
		int aCenterX = mWidth / 2;
		double aScreenCenterX = aCenterX + g->mTransX;
		int aRadStep = S(60);

		for (int i = 0; i < 50; i++)
		{
			float aStep = aBaseStep;
			if ((i == 0) || (i == 48))
				aStep = 1.0f / 49.0f;
			aStep *= 1.022f;

			float anAngle = SEXY_PI * aPct * 2 - SEXY_PI / 2;
			aPct += aStep;

			float aU;
			if ((i == 0) || (i == 48))
				aU = 0.0f;
			else if (i == 49)
				aU = 1.0f;
			else
				aU = 0.5f;

			float aSin = sin(anAngle);
			float aCos = cos(anAngle);
			int aRad = aStartRad;
			for (int j = 0; j < 2; j++)
			{
				float aDist = (float)aRad;
				aRad += aRadStep;
				float aCenterY = (float)(aTop + IMAGE_LOADER_POPCAP->mHeight / 2);
				aVertices[i * 2 + j] = SexyVertex2D(aDist * aCos + aScreenCenterX, aSin * aDist + aCenterY, aU, (float)j);
			}
		}

		g3D->SetTexture(0, IMAGE_LOADER_WHITEDOT);
		float aPulse = sin(mUpdateCnt * 0.03f);
		aPulse = mLoaderAlpha.GetOutVal() * (aPulse * 0.5 * 0.5 * 0.5 + 0.75);
		g3D->DrawPrimitiveEx(SexyVF_XYZRHW | SexyVF_Diffuse | SexyVF_Specular | SexyVF_Tex1, Graphics3D::PT_TriangleStrip, (SexyVertex*)aVertices, 98,
			Color(255, 255, 128, (int)(aPulse * 255)), 1, 0.0f, 0.0f);
	}

	if (!gApp->mTips.empty() && gApp->mTipIdx > 0)
	{
		double aAlpha = max(min(mDispLoadPct + mDispLoadPct - 0.15, 1.0), 0.0);
		g->SetColor(Color(255, 255, 255, (int)(mTipTextAlpha.GetOutVal() * 255 * aAlpha)));
		g->SetFont(FONT_LOADER_TIP);
		((ImageFont*)g->mFont)->PushLayerColor("GLOW", Color(64, 0, 32, 128));
		g->WriteString(gApp->mTips[(gApp->mTipIdx - 1) % gApp->mTips.size()], mWidth / 2, S(1165), -1, 0);
		((ImageFont*)g->mFont)->PopLayerColor("GLOW");
	}

	if (mLoaded)
		mHighestVirtFPS = max(mHighestVirtFPS, (float)gApp->mCurVFPS);
}

Bej3ButtonWidget *MainMenu::NewButton(Image *theImage, int theId, ButtonListener *theListener)
{
	Bej3ButtonWidget* aButton = new Bej3ButtonWidget(theId, theListener);
	aButton->mButtonImage = theImage;
	aButton->mNormalRect = theImage->GetCelRect(0);
	aButton->mOverRect = theImage->GetCelRect(1);
	aButton->mDownRect = theImage->GetCelRect(2);
	aButton->mOverAlphaSpeed = 0.1;
	aButton->mOverAlphaFadeInSpeed = 0.2;
	aButton->mHasAlpha = true;
	aButton->mDoFinger = true;
	aButton->mLabelOffsetY = S(-3);
	return aButton;
}

void MainMenu::StartGame()
{
	OutputDebugStrF("MainMenu::StartGame\r\n");

	if (gApp->mBoostWidget != nullptr)
	{
		if (gApp->mBoostWidget->mParent != nullptr)
			gApp->mBoostWidget->mParent->RemoveWidget(gApp->mBoostWidget);
		gApp->SafeDeleteWidget(gApp->mBoostWidget);
		gApp->mBoostWidget = nullptr;
	}
	gApp->mBoostWidget = nullptr;

	if (gApp->mFacebookWidget->mState == FacebookWidget::STATE_LOGIN && !gApp->mFacebookWidget->mLoggedIn)
	{
		gSexyApp->AddDialog(new FacebookConnectingDialog());
		return;
	}

	gApp->PlaySample(SOUND_CLICKFLYIN, 0, 1.0, 0.0);

	if (gApp->mFacebookWidget->mLoggedIn)
	{
		if (gApp->mFacebookWidget->mLogoutTimer != 0)
			gApp->mFacebookWidget->Logout();
		else
			mWantsCloseBrowser = true;
	}

	gApp->DoNewBlitzGame(0);

	if (gApp->mBoard != nullptr)
	{
		mPlayCrystalBall->mImage = gApp->mBoard->mBackground->GetBackgroundImage(true);
		gApp->mBoard->mBackground->mVisible = false;

		gApp->mBoard->mAlpha.SetCurve("b;0,1,0.01,1,####  Z####       F~###");
		gApp->mBoard->mScale.SetCurve("b;1,5,0.01,1,~pF[         ~####");
		mPlayCrystalBall->mFullPct.SetCurve("b;0,1,0.01,1,####         ~~###");
		if (gApp->Is3DAccelerated())
			mPlayCrystalBall->mScale.SetCurve("b;0.17,1,0.01,1,####         ~~Q(j");
		gApp->mFacebookWidget->mWebBrowserWidgets[0]->mDisplayAlpha.SetCurveMult("b;0,1,0.04,1,~###         ~####");

		gApp->mFacebookWidget->mStayInvisible = true;
		mWantsLoginScreen = false;
		mFirstRotate = false;
		mFirstLoginRotate = false;
	}
}

void MainMenu::ButtonDepress(int theId)
{
	gApp->PlaySample(SOUND_BUTTON_RELEASE, 0, 1.0, 0.0);

	if (!mFinishedLoadSequence || gApp->mBoard != nullptr)
		return;

	// TODO: Figure out dependencies and uncomment this

	gApp->KillDialog(39); // DIALOG_FB_NAG

	bool wasLoggedIn = gApp->mFacebookWidget->mLoggedIn;

	if (theId != 5)
	{
		if (mRotation.GetOutVal() == 0)
		{
			if (gApp->mBoostWidget != nullptr)
			{
				float aPrevAlpha = (float)gApp->mBoostWidget->mAlpha.GetOutVal();
				gApp->mBoostWidget->mAlpha.SetCurve("b;0,1,0.02,1,~###         ~####");
				gApp->mBoostWidget->mAlpha.mOutMax = aPrevAlpha;

				float aPrevOffset = (float)gApp->mBoostWidget->mYOffset.GetOutVal();
				gApp->mBoostWidget->mYOffset.SetCurve("b;0,-500,0.04,1,####         ~~_&{");
				gApp->mBoostWidget->mYOffset.mOutMin = aPrevOffset;
			}
		}
		else if (gApp->mBoostWidget != nullptr)
		{
			if (gApp->mBoostWidget->mParent != nullptr)
				gApp->mBoostWidget->mParent->RemoveWidget(gApp->mBoostWidget);
			gApp->SafeDeleteWidget(gApp->mBoostWidget);
			gApp->mBoostWidget = nullptr;
		}
	}

	switch (theId)
	{
	case 0:
		if (gApp->mBoostWidget != nullptr && gApp->mBoostWidget->mAlpha.GetOutVal() != 0)
		{
			gApp->mBoostWidget->CommitChanges();
			ButtonDepress(5);
		}
		gApp->mFacebookWidget->ButtonDepress(0);
		break;

	case 2:
		StartGame();
		break;

	case 3:
	{
		// DIALOG_QUIT
		Dialog* aDialog = gApp->NewDialog(34, true, L"QUIT", L"Do you want to quit Bejeweled Blitz?", L"", Dialog::BUTTONS_YES_NO);
		gApp->AddDialog(aDialog);
		aDialog->mY = mHeight / 2 - S(250);
		break;
	}

	case 4:
		if (gApp->mBoostWidget != nullptr)
			gApp->mBoostWidget->CommitChanges();
		gApp->DoUserSelectionDialog();
		break;

	case 5:
		if (gApp->mBoostWidget != nullptr &&
			(gApp->mBoostWidget->mAppearPct.IsDoingCurve() || gApp->mBoostWidget->mYOffset.IsDoingCurve()))
			return;

		if (gApp->mBoostWidget != nullptr && gApp->mBoostWidget->mAlpha.GetOutVal() != 0)
		{
			gApp->PlaySample(SOUND_MENUSPIN, 0, 1.0, 0.0);
			mTitleAlpha.SetCurve("b;0,1,0.033333,1,####  d####       =~###");
			gApp->mBoostWidget->mAlpha.SetCurve("b;0,1,0.04,1,~###       ;~###  f####");
			gApp->mBoostWidget->CommitChanges();

			float aPrevOffset = (float)gApp->mBoostWidget->mYOffset.GetOutVal();
			gApp->mBoostWidget->mYOffset.SetCurve("b;0,-500,0.04,1,####         ~~_&{");
			gApp->mBoostWidget->mYOffset.mOutMin = aPrevOffset;
		}
		else
		{
			gApp->PlaySample(SOUND_BOOSTBARAPPEARS, 0, 1.0, 0.0);
			mTitleAlpha.SetCurve("b;0,1,0.04,1,~###         ~####");
			gApp->ShowBoostWidget(S(960) - IMAGE_BOOSTBAR_BKG->mWidth / 2, S(130), this, false);
			gApp->mBoostWidget->mYOffset.SetCurve("b;0,-500,0.04,1,~paR         ~####");
			gApp->mBoostWidget->mAlpha.SetConstant(1.0);
			gApp->mBoostWidget->Update();
		}
		break;

	case 6:
		if (gApp->mBoostWidget != nullptr && gApp->mBoostWidget->mAlpha.GetOutVal() != 0)
		{
			gApp->mBoostWidget->CommitChanges();
			ButtonDepress(5);
		}
		gApp->mFacebookWidget->ServerLogout();
		mWantsLoginScreen = false;
		mFirstRotate = false;
		mFirstLoginRotate = false;
		break;

	case 7:
		gApp->AddDialog(new HelpDialog(false));
		break;

	case 100:
		gApp->PlaySample(SOUND_MENUSPIN, 0, 1.0, 0.0);
		if (mRotation.GetOutVal() == -1.0)
		{
			mRotation.SetCurve("b=-1,0,0.006667,1,####         ~~###");
			mTitleAlpha.SetCurve("b;0,1,0.006667,1,####   @####      a~###");
			if (!wasLoggedIn)
				mOfflineUIAlpha.SetCurve("b;0,1,0.006667,1,####      e####   <~###");
			gApp->mFacebookWidget->mWebBrowserWidgets[0]->mDisplayAlpha.SetCurve("b;0,1,0.008333,1,####        +#### v~###");
			gApp->mFacebookWidget->mWebBrowserWidgets[0]->SetDisabled(false);
			mWidgetManager->SetFocus(gApp->mFacebookWidget->mWebBrowserWidgets[0]);
		}
		else
		{
			mRotation.SetCurve("b=-1,0,0.006667,1,~###         ~####");
			mTitleAlpha.SetCurveMult("b;0,1,0.01,1,~###         ~####");
			mOfflineUIAlpha.SetCurveMult("b;0,1,0.02,1,~###         ~####");
			gApp->mFacebookWidget->mWebBrowserWidgets[0]->mDisplayAlpha.SetCurve("b;0,1,0.04,1,~###         ~####");
			gApp->mFacebookWidget->mWebBrowserWidgets[0]->SetDisabled(true);
			mWantsLoginScreen = false;
			mFirstRotate = false;
			mFirstLoginRotate = false;
			mLeftButton->mRightArrowPct.SetConstant(0.0);
			mOptionsDialog->UpdateValues();
		}

		mLeftButton->SetDisabled(true);
		mRightButton->SetDisabled(true);
		mPlayCrystalBall->SetDisabled(true);
		if (gApp->mBoostWidget != nullptr)
			gApp->mBoostWidget->SetVisible(false);
		mHelpButton->SetDisabled(true);
		mQuitButton->SetDisabled(true);
		break;

	case 101:
		gApp->PlaySample(SOUND_MENUSPIN, 0, 1.0, 0.0);
		if (mRotation.GetOutVal() == 1.0)
		{
			mRotation.SetCurve("b=0,1,0.006667,1,~###         ~####");
			mTitleAlpha.SetCurve("b;0,1,0.006667,1,####   @####      a~###");
			if (!wasLoggedIn)
				mOfflineUIAlpha.SetCurve("b;0,1,0.006667,1,####      e####   <~###");
			mWantsLoginScreen = true;
			mRecordsScreen->mRotatingIn = false;
		}
		else
		{
			mRotation.SetCurve("b=0,1,0.006667,1,####         ~~###");
			mTitleAlpha.SetCurveMult("b;0,1,0.01,1,~###         ~####");
			mOfflineUIAlpha.SetCurveMult("b;0,1,0.02,1,~###         ~####");
			mWantsLoginScreen = false;
			mFirstRotate = false;
			mFirstLoginRotate = false;
			mRightButton->mLeftArrowPct.SetConstant(0.0);
			mRecordsScreen->mRotatingIn = true;
		}

		mLeftButton->SetDisabled(true);
		mRightButton->SetDisabled(true);
		mPlayCrystalBall->SetDisabled(true);
		if (gApp->mBoostWidget != nullptr)
			gApp->mBoostWidget->SetVisible(false);
		mHelpButton->SetDisabled(true);
		mQuitButton->SetDisabled(true);

		if (gApp->mFacebookWidget->mState == FacebookWidget::STATE_LOGIN && mRotation.GetOutVal() == 1.0)
			gApp->mFacebookWidget->mWebBrowserWidgets[0]->mDisplayAlpha.SetCurve("b;0,1,0.02,1,####     8####    i~###");
		else
			gApp->mFacebookWidget->mWebBrowserWidgets[0]->mDisplayAlpha.SetCurveMult("b;0,1,0.04,1,~###         ~####");
		break;
	}
}

void MainMenu::DrawAll(ModalFlags* theFlags, Graphics* g)
{
	WidgetContainer::DrawAll(theFlags, g);

	if ((gApp->mFacebookWidget->mState == FacebookWidget::STATE_LOGIN || gApp->mFacebookWidget->mLoggedIn) && !gApp->mFacebookWidget->mIsModal)
	{
		float anAlpha;
		if (!gApp->mProfile->mProfileName.empty())
		{
			double aPct = mOfflineUIAlpha.GetOutVal();
			if (aPct >= 0.5)
				aPct = 1.0 - mOfflineUIAlpha.GetOutVal();
			anAlpha = (float)(aPct * 180.0 * 2);
		}
		else
		{
			anAlpha = 180.0f;
		}

		CustomBrowserWidget* aBrowser = gApp->mFacebookWidget->mWebBrowserWidgets[0];
		anAlpha *= (float)(1.0 - aBrowser->mDisplayAlpha.GetOutVal() * aBrowser->mWaitAlpha.GetOutVal());

		if (anAlpha != 0)
			gApp->DrawWaiter(g, 960 * gApp->mArtRes / 1200, 900 * gApp->mArtRes / 1200, mUpdateCnt, (int)anAlpha);
	}
}
