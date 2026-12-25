#include "Bej3App.h"

#include <CfgMachine.h>
#include <D3DTester.h>
#include <__msvc_filebuf.hpp>

#include "Background.h"
#include "BlitzBoard.h"
#include "Board.h"
#include "BoostWidget.h"
#include "CustomBassMusicInterface.h"
#include "Debug.h"
#include "EditWidget.h"
#include "FacebookWidget.h"
#include "FBWelcomeDialog.h"
#include "GraphicsRecorder.h"
#include "HelpDialog.h"
#include "HighScores.h"
#include "MainMenu.h"
#include "Menu.h"
#include "PopDRMComm.h"
#include "Profile.h"
#include "ResourceManager.h"
#include "Resources.h"
#include "SoundManager.h"
#include "SWTri.h"
#include "Tooltip.h"
#include "UnderDialogWidget.h"
#include "UserSelectionDialog.h"
#include "Utils.h"
#include "WelcomeDialog.h"
#include "WidgetManager.h"

using namespace Sexy;

Bej3App* Sexy::gApp;

constexpr int OFFLINE_BOOST_COSTS[NUM_BOOSTS]
{
    3000, 4000, 3000, 2000, 2000
};

constexpr int ONLINE_BOOST_COSTS[NUM_BOOSTS]
{
    5000, 7500, 5500, 2500, 3500
};

float Sexy::S(float theNum)
{
	return (float)((double)theNum * gApp->mArtRes / 1200.0);
}

int Sexy::S(int theNum)
{
	return theNum * gApp->mArtRes / 1200;
}

Point Sexy::S(Point theNum)
{
	return {S(theNum.mX), S(theNum.mY)};
}

Rect Sexy::S(Rect theRect)
{
	return {S(theRect.mX), S(theRect.mY), S(theRect.mWidth), S(theRect.mHeight)};
}

Bej3App::Bej3App()
{
    mLogDebugViewToFile = false;
    if (GetAsyncKeyState(VK_SHIFT) < 0)
        mLogDebugViewToFile = true;

    if (mLogDebugViewToFile)
        UpdateDebugViewHooks();

    mMaxNonDrawCount = 50;
    mReInit = false;
    mPreInitArtRes = 0;
    mResForced = false;
    mWas3D = false;
    mArtRes = 600;
    mWidescreenAware = true;
    mAllowWindowResize = true;
    mEnableMaximizeButton = true;
    mResChanged = false;
    mCurVoice = nullptr;
    mIgnoreSound = false;
    mPauseFrames = 0;
    mFocusedAfterLoad = false;
    mNoVSync = false;
    mFullscreenBits = 32;
    mJumpToZen = false;
    mJumpToClassic = false;
    mJumpToBlitz = false;
    mLastLocalTime = 0;
    mMaxGamesPerDay = 0;
    mRegCodeNotNeeded = false;
    mWantDataUpdateOnFocus = false;
    mWaitingForRegUpdateTicks = 0;
    mBuyCoinsURL = "http://www.popcap.com";
#ifdef BEJ_BLITZ_109_7400
    mSkipCoinCode = false;
    mUpdater = nullptr;
    mCheckedForUpdates = false;
    mUpdaterVisible = false;
    mUpdaterShutdown = false;
    mCurrentVersion = "";
    mPatchNoteVersion = "";
#endif
    mStatsGetHandle = -1;
    mStatsStalled = false;
    mAutoEnable3D = true;

    mProdName = "BejeweledBlitz";
    mRegKey = "PopCap\\BejeweledBlitz";
    mTitle = StringToSexyString("Bejeweled Blitz v" + mProductVersion);

    mProfile = nullptr;
    mMenu = nullptr;
    mMainMenu = nullptr;
    mBoard = nullptr;
    mLoaderScreen = nullptr;
    mFacebookWidget = nullptr;
#ifndef BEJ_BLITZ_109_7400
    mBoostWidget = nullptr;
#endif
    mCustomBassMusicInterface = nullptr;
    mCurVoice = nullptr;
    mCurVoiceId = -1;
    mNextVoice = nullptr;
    mNextVoiceId = -1;
    mShrunkenGems = nullptr;
    mTempleObject = nullptr;
    mBlitzBackground = nullptr;
    mBlitzBackgroundLo = nullptr;

    gGR = new GraphicsRecorder();

    MEMORYSTATUS memStatus;
    memset(&memStatus, 0, sizeof(memStatus));
    memStatus.dwLength = 32;
    GlobalMemoryStatus(&memStatus);

    uint physMemTotal = memStatus.dwTotalPhys >> 20;
    uint physMemAvailable = memStatus.dwAvailPhys >> 20;
    uint vidMemory = D3DTester::StaticGetVideoMemoryMB();
    if (vidMemory == 0)
        vidMemory = 32; // the check failed, there can't be NO video memory!

    SetInteger("compat_AppVidMemory", vidMemory);
    SetInteger("compat_AppSysMemFreeMB", physMemAvailable);
    SetInteger("compat_AppSysMemTotalMB", physMemTotal);

    SetInteger("compat_AppOrigScreenWidth", mOrigScreenWidth);
    SetInteger("compat_AppOrigScreenHeight", mOrigScreenHeight);

    bool artResSet = false;
    if (mCompatCfgMachine != nullptr)
    {
        int artRes = 0;
        CfgMachineValue artResValue;
        if (mCompatCfgMachine->MachineExecuteFunction("GetAppDefaultArtRes", &artResValue))
        {
            artRes = artResValue.GetInteger();
        }

        if (artRes > 0)
        {
            if (artRes != 1200 && artRes != 768 && artRes != 600)
            {
                Popup("Default art resolution must be either 1200, 768, or 600");
            }

            mArtRes = artRes;
            artResSet = true;
        }
    }

    if (!artResSet)
    {
        if (physMemTotal < 768 || mOrigScreenHeight < 1200 || vidMemory < 92)
        {
            if (physMemTotal < 256 || mOrigScreenHeight < 600 || vidMemory < 60)
                mArtRes = 600;
            else
                mArtRes = 768;
        }
        else
        {
            mArtRes = 1200;
        }
    }

    mMusicVolume = 0.5;
    mVoiceVolume = 0.85;
#ifdef BEJ_BLITZ_109_7400
    mBoostAutoRenew = true;
#endif
    mHeight = mArtRes;
    mQuitCountdown = 0;
    mTooltipManager = nullptr;
    mWindowedButton = nullptr;
    mResizeWidget = nullptr;
    mTipIdx = 0;
    mHighScores = nullptr;
    mCreatingFBUser = false;
    mWidth = mHeight * Ratio(4, 3);

    for (int i = 0; i < NUM_BOOSTS; i++)
        mBoostCosts[i] = ONLINE_BOOST_COSTS[i];

    mUnderDialogWidget = new UnderDialogWidget();
    mDialogObscurePct = 0.0;

    mWebRoot = "http://labs.popcap.com/facebook/bj3";
    mForcedWebRoot = false;

    mDRMComm = new PopDRMComm();

    // TODO: This is an inlined PopDRMComm function (Confirmed by Bejeweled Twist)
    if (!mDRMComm->mConnected)
    {
        mDRMComm->mEvent = CreateEvent(nullptr, false, false, nullptr);
        PostMessage(HWND_BROADCAST, mDRMComm->mConnectMsg, GetCurrentProcessId(), (LPARAM) mDRMComm->mHwnd);
        WaitForSingleObject(mDRMComm->mEvent, 1u);
        CloseHandle(mDRMComm->mEvent);
        mDRMComm->mEvent = nullptr;
    }
}

Bej3App::~Bej3App()
{
    // Give pending Facebook commands up to ~4 seconds to drain
    for (int i = 0; i < 200; i++)
    {
        if ((gSecondaryListener.mState == 0) && (mFacebookWidget->mQueuedFacebookCommandVector.empty()))
            break;

        mWidgetManager->mUpdateCnt++;
        ModalFlags aModalFlags;
        mWidgetManager->InitModalFlags(&aModalFlags);
        mFacebookWidget->UpdateAll(&aModalFlags);
        Sleep(20);
    }

    // Cancel an outstanding stats web request
    if (mStatsGetHandle != (uint) -1)
    {
        // TODO: This is likely an inlined PopDRMComm function
        PopDRMComm::Web* aWeb = mDRMComm->mWeb;
        if (IsWindow(aWeb->mComm->mDRMHwnd))
            SendMessageA(aWeb->mComm->mDRMHwnd, aWeb->mFinishGetMsg, mStatsGetHandle, 0);
        mStatsGetHandle = (uint) -1;
    }

    if (mFacebookWidget != nullptr)
    {
        if (mFacebookWidget->mParent != nullptr)
            mFacebookWidget->mParent->RemoveWidget(mFacebookWidget);
        delete mFacebookWidget;
        mFacebookWidget = nullptr;
    }

    if (mShrunkenGems != nullptr)
    {
        for (int i = 0; i < 7; i++)
            for (int j = 0; j < 15; j++)
                delete mShrunkenGems[i][j];
    }

    delete mProfile;
    delete mTempleObject;
    delete mBlitzBackground;
    delete mBlitzBackgroundLo;
    delete mBlitzBackgroundReplay;
    delete mHighScores;
    delete mDRMComm;
}

void Bej3App::Init()
{
    SexyApp::Init();

    if (mLogDebugViewToFile)
        UpdateDebugViewHooks();

    if (!mForcedWebRoot)
    {
        mWebRoot = ToString(GetString("WebRoot", ToSexyString(mWebRoot)));
    }

    mMaxGamesPerDay = GetInteger("MaxGamesPerDay");

    if (!mBuildUnlocked)
    	mIsRegistered = mDRMComm->IsGameRegistered();

    mResourceManager->mBaseArtRes = 1200;
    mResourceManager->mCurArtRes = mArtRes;

    // ---- properties\ranks.txt : one rank name per line ----
    EncodingParser aRanksParser;
    SexyString aCurString;
    wchar_t aChar;

    if (!aRanksParser.OpenFile("properties\\ranks.txt"))
        Popup("Failed to open properties\\ranks.txt");

    while (aRanksParser.GetChar(&aChar) == EncodingParser::SUCCESSFUL || aCurString.length() > 0)
    {
        if (aChar == L'\n' || aChar == L'\r' || aRanksParser.EndOfFile())
        {
            aCurString = Trim(aCurString);
            if (aCurString.length() > 0)
                mRankNames.push_back(aCurString);
            aCurString.erase(aCurString.begin(), aCurString.end());
        }
        else
            aCurString += aChar;
    }

    // ---- properties\tips.txt : one tip per line ----
    EncodingParser aTipsParser;
    aCurString.clear();

    if (!aTipsParser.OpenFile("properties\\tips.txt"))
        Popup("Failed to open properties\\tips.txt");

    while (aTipsParser.GetChar(&aChar) == EncodingParser::SUCCESSFUL || aCurString.length() > 0)
    {
        if (aChar == L'\n' || aChar == L'\r' || aTipsParser.EndOfFile())
        {
            aCurString = Trim(aCurString);
            if (aCurString.length() > 0)
                mTips.push_back(aCurString);
            aCurString.erase(aCurString.begin(), aCurString.end());
        }
        else
            aCurString += aChar;
    }

    // ---- properties\badges.txt : "Name: p[,s] / p[,s] / ..." ----
    EncodingParser aBadgeParser;
    aCurString.clear();

    if (!aBadgeParser.OpenFile("properties\\badges.txt"))
        Popup("Failed to open properties\\badges.txt");

    while (aBadgeParser.GetChar(&aChar) == EncodingParser::SUCCESSFUL || aCurString.length() > 0)
    {
        if (aChar != L'\n' && aChar != L'\r' && !aBadgeParser.EndOfFile())
        {
            aCurString += aChar;
            continue;
        }

        aCurString = Trim(aCurString);

        int aColonPos = aCurString.find(L':');
        if (aColonPos != SexyString::npos)
        {
            mBadgeNames.push_back(aCurString.substr(0, aColonPos));

            std::vector<int> anIntVector;
            std::vector<int> aSecondaryIntVector;

            int aCurPos = aColonPos + 1;
            while (aCurPos < (int)aCurString.length())
            {
                SexyString aStr;
                int aSlashPos = aCurString.find(L"/", aCurPos);
                if (aSlashPos == SexyString::npos)
                    aStr = Trim(aCurString.substr(aCurPos));
                else
                    aStr = Trim(aCurString.substr(aCurPos, aSlashPos - aCurPos));

                int aCommaPos = aStr.find(L",");
                if (aCommaPos == SexyString::npos)
                {
                    anIntVector.push_back(_wtoi(aStr.c_str()));
                    aSecondaryIntVector.push_back(0);
                }
                else
                {
                    anIntVector.push_back(_wtoi(Trim(aStr.substr(0, aCommaPos)).c_str()));
                    aSecondaryIntVector.push_back(_wtoi(Trim(aStr.substr(aCommaPos + 1)).c_str()));
                }

                aCurPos += aStr.length() + 1; // advances by the *trimmed* token length
            }

            mBadgeCutoffs.push_back(anIntVector);
            mBadgeSecondaryCutoffs.push_back(aSecondaryIntVector);
        }

        aCurString.clear();
    }

    // ---- profile ----
    mProfile = new Profile();
    std::wstring profileName = L"Test";
    mProfile->ReadProfileList(profileName);
    RegistryReadString("LastUser", &profileName);
    if (!mProfile->LoadProfile(profileName))
        mProfile->GetAnyProfile();

    if (WebBrowserWidget::GetWebAPI() == nullptr)
        WebBrowserWidget::SetCookieStoreFileName(StringToWString(mProfile->GetProfileDir(mProfile->mProfileName)) + L"\\cookies.dat");
    if (WebBrowserWidget::GetWebAPI() == nullptr)
        WebBrowserWidget::SetCacheDir(StringToWString(GetFullPath(mProfile->GetProfileDir(mProfile->mProfileName))) + L"\\webcache");

    mHighScores = new HighScores();

#ifdef BEJ_BLITZ_109_7400

    // TODO: Implement

#endif

    SWTri_AddAllDrawTriFuncs();
    LoadResourceManifest();

    mCustomBassMusicInterface->ReadMusicXML();
    mCustomBassMusicInterface->QueueEvent(_S("Play"), _S("LoadingScreen"), false);

    // ---- resource groups ----
    mResourceManager->LoadResources("Init");
    if (!ExtractInitResources(mResourceManager))
        ShowResourceError(true);

    mResourceManager->LoadResources("Loader");
    if (!ExtractLoaderResources(mResourceManager))
        ShowResourceError(true);

    if (!Is3DAccelerated())
    {
        mResourceManager->LoadResources("2DOnly");
        if (!Extract2DOnlyResources(mResourceManager))
            ShowResourceError(true);
    }

    SetCursorImage(CURSOR_POINTER,  IMAGE_CURSOR_POINTER);
    SetCursorImage(CURSOR_HAND,     IMAGE_CURSOR_HAND);
    SetCursorImage(CURSOR_DRAGGING, IMAGE_CURSOR_DRAGGING);

    static Bej3P3DListener sListener;

    mTempleObject = mDDInterface->Load3DObject("temple.p3d", &sListener);
    if (mTempleObject == nullptr)
    {
        MsgBox("temple.p3d!", "Fail!", MB_OK);
        Shutdown();
    }

    // ---- widgets ----
    mFacebookWidget = new FacebookWidget();
    mFacebookWidget->Resize(0, 0, mWidth, mHeight);
    mFacebookWidget->mZOrder = 2;
    mWidgetManager->AddWidget(mFacebookWidget);

    mBlitzBackground = new Background(_S("images\\1200\\backgrounds\\blitz\\blitz.pam"));
    mBlitzBackground->mZOrder = -1;
    mBlitzBackground->Resize(
        S(-160),
        0,
        S(1920),
        S(1200));
    mBlitzBackground->mKeepFlatImage = true;

    mBlitzBackgroundLo = new Background(_S("images\\1200\\backgrounds\\blitz_lo\\blitz_lo.pam"));
    mBlitzBackgroundLo->mZOrder = -1;
    mBlitzBackgroundLo->Resize(
        S(-160),
        0,
        S(1920),
        S(1200));
    mBlitzBackgroundLo->mKeepFlatImage = true;

    mBlitzBackgroundReplay = new Background(_S("images\\1200\\backgrounds\\blitz_lo\\blitz_lo.pam"));
    mBlitzBackgroundReplay->mZOrder = -1;
    mBlitzBackgroundReplay->Resize(
        S(-160),
        0,
        S(1920),
        S(1200));
    mBlitzBackgroundReplay->mKeepFlatImage = true;

    mMainMenu = new MainMenu();
    mMainMenu->Resize(Rect(
        S(-160),
        0,
        S(1920),
        S(1200)));
    mMainMenu->ResizeButtons();

    mWidgetManager->AddWidget(mMainMenu);
    mWidgetManager->SetFocus(mMainMenu);

    mTooltipManager = new TooltipManager();
    mTooltipManager->Resize(0, 0, S(1600), S(1200));
    mTooltipManager->mZOrder = 10;
    mWidgetManager->AddWidget(mTooltipManager);

    mUnderDialogWidget->CreateImages();
    mUnderDialogWidget->Resize(0, 0, mWidth, mHeight);
    mWidgetManager->AddWidget(mUnderDialogWidget);
    mUnderDialogWidget->SetVisible(false);
    mUnderDialogWidget->CreateImages();

    mWindowedButton = new WindowedButtonWidget(1001, this);
    mWindowedButton->mButtonImage = IMAGE_WINDOWED_BUTTON;
    mWindowedButton->mNormalRect  = IMAGE_WINDOWED_BUTTON->GetCelRect(0);
    mWindowedButton->mOverRect    = IMAGE_WINDOWED_BUTTON->GetCelRect(1);
    mWindowedButton->mDownRect    = IMAGE_WINDOWED_BUTTON->GetCelRect(2);
    ResizeWindowedButton();
    mWindowedButton->mZOrder = 20;
    mWindowedButton->SetVisible(!mIsWindowed && !mForceFullscreen);
    mWidgetManager->AddWidget(mWindowedButton);

    mResizeWidget = new ResizeWidget();
    mResizeWidget->mZOrder = 20;
    mResizeWidget->Resize(S(ImgXOfs(IMAGE_MAIN_MENU_RESIZER_ID)),
                          S(ImgYOfs(IMAGE_MAIN_MENU_RESIZER_ID)),
                          IMAGE_MAIN_MENU_RESIZER->GetCelWidth(),
                          IMAGE_MAIN_MENU_RESIZER->GetCelHeight());
    mWidgetManager->AddWidget(mResizeWidget);

    mSoundManager->SetVolume(1, mVoiceVolume);

    // pre-warm the shared render-target pool
    SharedRenderTarget aRT;
    aRT.Lock(mScreenBounds.mWidth, mScreenBounds.mHeight, 0, nullptr);
    aRT.Unlock();

    SharedRenderTarget aHSRT1;
    aHSRT1.Lock(mWidth / 2, mHeight / 2, 8, nullptr);
    aHSRT1.Unlock();
}

void Bej3App::LoadingThreadProc()
{
    int numResources = mResourceManager->GetNumResources("LoadingThread");

    mNumLoadingThreadTasks = numResources + 7; // TODO: Why +7?

    mResourceManager->StartLoadResources("LoadingThread");

    if (mResourceManager->LoadNextResource())
    {
        while (!mShutdown)
        {
            mCompletedLoadingThreadTasks++;
            if (!mResourceManager->LoadNextResource())
                goto LABEL_8;
        }
    }
    else
    {
LABEL_8:
        if (!ExtractLoadingThreadResources(mResourceManager))
            ShowResourceError(false);
        MakeShrunkenGems();
    }
}

void Bej3App::DialogButtonDepress(int theDialogId, int theButtonId)
{
    switch (theDialogId)
    {
        case DIALOG_QUIT:
        {
            if (theButtonId == Dialog::ID_YES)
                QueueQuit();

            Bej3Dialog* dlg = (Bej3Dialog*)GetDialog(theDialogId);
            dlg->Kill();
            break;
        }
        case DIALOG_HELP:
        {
            if (mBoard == nullptr)
            {
                HelpDialog* dlg = (HelpDialog*)GetDialog(theDialogId);
                if (dlg->mShowCheckbox)
                {
                    dlg->Kill();
                    mMainMenu->StartGame();
                }
            }

            Bej3Dialog* dlg = (Bej3Dialog*)GetDialog(theDialogId);
            dlg->Kill();
            break;
        }
        case DIALOG_NEW_USER:
        {
            NewUserDialog* dlg = (NewUserDialog*)GetDialog(theDialogId);
            UserSelectionDialog* userSelect = (UserSelectionDialog*)GetDialog(DIALOG_USER_SELECTION);
            SexyString name = Trim(dlg->GetName());

            if (theButtonId == Dialog::ID_YES)
            {
                if (name.empty())
                {
                    gApp->DoDialog(DIALOG_INFO, true, _S("ENTER NAME"), _S("You must enter your name!"), _S("OK"), Dialog::BUTTONS_FOOTER);
                    break;
                }

                mFacebookWidget->Logout();

                if (!mProfile->CreateProfile(name, true))
                    break;

                if (userSelect != nullptr)
                {
                    userSelect->ClearUserList();
                    for (int i = 0; i < mProfile->mProfileList.size(); i++)
                    {
                        SexyString& profile = mProfile->mProfileList[i];
                        userSelect->AddUser(profile);
                    }
                }

                UserChanged();

                if (userSelect != nullptr)
                    userSelect->SetCurrentUser(mProfile->mProfileName);
            }
            else if (theButtonId == 0)
            {
                mLastUser = mProfile->mProfileName;
                mProfile->CreateProfile(_S(""), true);
                UserChanged();
                mCreatingFBUser = true;
                mFacebookWidget->Login();
            }

            dlg->Kill();
            break;
        }
        case DIALOG_FB_WELCOME:
        {
            FBWelcomeDialog* dlg = (FBWelcomeDialog*)GetDialog(theDialogId);
            if (theButtonId == Dialog::ID_YES)
            {
                NewUserDialog* newUserDialog = new NewUserDialog(true, false);
                AddDialog(newUserDialog);
                mWidgetManager->SetFocus(newUserDialog->mNameWidget);
            }
            else
            {
                mLastUser = mProfile->mProfileName;
                mProfile->CreateProfile(_S(""), true);

                UserChanged();
                mCreatingFBUser = true;
                mFacebookWidget->Login();
            }

            dlg->Kill();
            break;
        }
        // TODO: Implement

        default:
        {
            // TODO: Is it possible to have a non Bej3Dialog here? If so this might be wrong.
            Bej3Dialog* dlg = (Bej3Dialog*)GetDialog(theDialogId);
            dlg->Kill();
            break;
        }
    }
}

void Bej3App::UpdateDebugViewHooks()
{
    // TODO: Implement
}

void Bej3App::MakeShrunkenGems()
{
	mShrunkenGems = new Image**[7];

	for (int aGemNum = 0; aGemNum < 7; aGemNum++)
	{
		mShrunkenGems[aGemNum] = new Image*[15];
		for (int i = 0; i < 15; i++)
			mShrunkenGems[aGemNum][i] = nullptr;

		int aFirstShrink = 0;
		int aLastShrink = 14;
		if (Is3DAccelerated())
			aFirstShrink = aLastShrink = 7;    // only the normal size is needed

		for (int aShrinkNum = aFirstShrink; aShrinkNum <= aLastShrink; aShrinkNum++)
		{
			double aScaleFactor = 2.0 - (aShrinkNum + 1.0) * 0.0625 * 2.0;
			if (aScaleFactor > 1.0)
				aScaleFactor = (aScaleFactor - 1.0) * 0.5 + 1.0;

			MemoryImage* anImage = new MemoryImage(this);
			int anImageSize = aScaleFactor <= 1.001f ? S(128) : (int)(S(128) * 1.5);
			anImage->Create(anImageSize, anImageSize);
			anImage->mPurgeBits = true;
			anImage->SetImageMode(true, true);
			anImage->mFilePath = "!prog";

			// Force an odd size
			int aDrawSize = (int)(S(128) * aScaleFactor) | 1;

			Graphics g(anImage);
			TRect<int> aDestRect((anImage->mWidth - aDrawSize) / 2,
								 (anImage->mHeight - aDrawSize) / 2,
								 aDrawSize, aDrawSize);
			g.DrawImageCel(IMAGE_GEMS_SHADOWED, aDestRect, aGemNum);

			mShrunkenGems[aGemNum][aShrinkNum] = anImage;
		}

		mCompletedLoadingThreadTasks++;
	}
}

void Bej3App::ResizeWindowedButton()
{
    mWindowedButton->Resize(mScreenBounds.mX + mScreenBounds.mWidth - S(55),
                            0,
                            IMAGE_WINDOWED_BUTTON->GetWidth(),
                            IMAGE_WINDOWED_BUTTON->GetHeight());
}

void Bej3App::DoNewBlitzGame(int theMinutes)
{
    if (mMenu != nullptr)
	{
		if (mMenu->mParent != nullptr)
			mMenu->mParent->RemoveWidget(mMenu);
		gApp->SafeDeleteWidget(mMenu);
		mMenu = nullptr;
	}

	if (mBoostWidget != nullptr)
		mBoostWidget->CommitChanges();

	// Daily game limit: reset the counter when the (server-adjusted) day changes
	__time64_t aNow;
	_time64(&aNow);
	aNow -= mProfile->mLastServerTimeDelta;

	tm aLastTM = *_localtime64(&mProfile->mLastServerGMTTime);
	tm* aCurTM = _localtime64(&aNow);

	if ((aLastTM.tm_year * 366 + aLastTM.tm_yday < aCurTM->tm_year * 366 + aCurTM->tm_yday) ||
		(mProfile->mLastServerGMTTime == 0))
	{
		mProfile->mLastServerGMTTime = aNow;
		mProfile->mGamesPlayedToday = 0;
	}

	if ((mMaxGamesPerDay != 0) && (!mIsRegistered) && (mProfile->mGamesPlayedToday >= (uint)mMaxGamesPerDay))
	{
		Dialog* aDialog = gApp->DoDialog(DIALOG_MAX_GAMES_PLAYED, true, _S("TRIAL VERSION"),
			_S("You've reached your daily game limit!\r\n\r\nPlay again tomorrow or buy Bejeweled Blitz now for unlimited play!"),
			_S(""), Dialog::BUTTONS_YES_NO);
		aDialog->mYesButton->mLabel = _S("Buy Now");
		aDialog->mNoButton->mLabel = _S("Quit Game");
		return;
	}

	mProfile->mGamesPlayedToday++;

	// Snapshot the current screen so the new board can do its "restart" transition
	DDImage* aRestartImage = nullptr;
	if (mBoard != nullptr)
	{
		aRestartImage = mRestartRT.Lock(mScreenBounds.mWidth, mScreenBounds.mHeight, 0, NULL);

		Graphics g((Image*)aRestartImage);
		g.Translate(-mScreenBounds.mX, 0);

		Dialog* aDialog = GetDialog(DIALOG_STATS_LOGIN);
		bool aUnderDialogVisible = mUnderDialogWidget->mVisible;
		bool aTooltipVisible = mTooltipManager->mVisible;
		if (aDialog != nullptr)
			aDialog->mVisible = false;
		mUnderDialogWidget->mVisible = false;
		mTooltipManager->mVisible = false;

		mWidgetManager->DrawWidgetsTo(&g);

		mUnderDialogWidget->mVisible = aUnderDialogVisible;
		mTooltipManager->mVisible = aTooltipVisible;
		if (aDialog != nullptr)
			aDialog->mVisible = true;

		mRestartRT.Unlock();
	}

	if (mBoard != nullptr)
	{
		if (mBoard->mParent != nullptr)
			mBoard->mParent->RemoveWidget(mBoard);
		gApp->SafeDeleteWidget(mBoard);
		mBoard = nullptr;
	}

	mCustomBassMusicInterface->QueueEvent(_S("FadeOut"), _S(""), false);
	mCustomBassMusicInterface->QueueEvent(_S("Play"), _S("Blitz"), true);

	mBoard = new BlitzBoard(theMinutes);

	if (aRestartImage != nullptr)
	{
		mBoard->mRestartPrevImage = aRestartImage;
		mBoard->mRestartPct.SetCurve("b+-0.1,1.1,0.01,1,#'+M         ~~bt^");
		mBoard->mSlideUIPct.SetCurve("b;0,1,0.007143,1,~###      S~jZU   M####");
		mBoard->mBkgGlowPct.SetCurve("b;0,1,0.005556,1,Kz_.    N{^dU     R####");
		mBoard->mStartDelay = 50;
		PlaySample(SOUND_RESETLINE, 0, 1.0, 0.0);
	}
	else if (gApp->mProfile->HasClearedTutorial(Profile::TUTORIAL_BASICS))
	{
		mBoard->mStartDelay = 120;
	}
	else
	{
		// First game ever: slow UI slide-in and show the help dialog
		mBoard->mSlideUIPct.SetCurve("b+0,1,0.005,1,~###      l~jZU   5####");
		mBoard->mWantHelpDialog = true;
		mBoard->mStartDelay = 250;
	}

	Background* aBackground = mBlitzBackground;
	if (mMainMenu->mHighestVirtFPS < 250.0f)
		aBackground = mBlitzBackgroundLo;

	aBackground->Resize(S(-160), 0, S(1920), S(1200));
	gApp->mWidgetManager->AddWidget(aBackground);
	mBoard->mBackground = aBackground;
	aBackground->mUpdateSpeed.SetConstant(1.0);
	aBackground->mScoreWaitLevel = 0;
	aBackground->mScoreWaitsPassed = 0;

    mBlitzBackground->GetPopAnim(true);   // result unused; just makes sure the main Blitz background is loaded

    PopAnim* aPopAnim = aBackground->GetPopAnim(true);
    if (aPopAnim != nullptr)
        aPopAnim->Play(0);

	mBoard->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mBoard);
	mBoard->Init();
	mBoard->NewGame();
	mWidgetManager->SetFocus(mBoard);

	mProfile->WriteProfile();
	mProfile->WriteProfileList();
	WriteToRegistry();
	ClearUpdateBacklog();
}

void Bej3App::PlaySample(int theSoundId, int thePan, double theVolume, double theNumSteps)
{
    // TODO: Implement
}

void Bej3App::PlayVoice(int theSoundId, int theInterruptId, double theVolume, int thePan)
{
    // TODO: Implement
}

void Bej3App::DoUserSelectionDialog()
{
    // TODO: Implement
}

void Bej3App::DoWelcomeDialog()
{
    OutputDebugStrF("Bej3App::DoWelcomeDialog()\n");

    SexyString welcomeType = GetString("WelcomeScreen", _S(""));

    Dialog* welcomeDialog;
    int height;
    if (welcomeType == _S("Facebook"))
    {
        welcomeDialog = new FBWelcomeDialog();
        height = 620;
    }
    else
    {
        welcomeDialog = new WelcomeDialog();
        height = 700;
    }

    welcomeDialog->Resize(gApp->mWidth / 2 - S(450),
                          S(420),
                          S(900),
                          S(height));

    gApp->AddDialog(welcomeDialog);
}

void Bej3App::UserChanged()
{
    mFacebookWidget->DestroyBrowsers();

    WebBrowserWidget::SetCookieStoreFileName(StringToWString(mProfile->GetProfileDir(mProfile->mProfileName)) + L"\\cookies.dat");
    WebBrowserWidget::SetCacheDir(StringToWString(GetFullPath(mProfile->GetProfileDir(mProfile->mProfileName))) + L"\\webcache");

    mFacebookWidget->CreateBrowsers();

    if (mBoard != nullptr)
        mFacebookWidget->mDeferredCloseBrowserCmd = "MainMenu";

    if (mProfile->mFacebookAutoLogin)
    {
        mFacebookWidget->Login();
        gApp->mMainMenu->mWantsLoginScreen = false;
        gApp->mMainMenu->mFirstLoginRotate = false;
    }
}

void Bej3App::DoRegisteredDialog()
{
	// TODO: Implement
}

void Bej3App::ShowBoostWidget(int theX, int theY, WidgetContainer *theParent, bool slideIn)
{
    if (gApp->mBoostWidget != nullptr)
    {
        if (gApp->mBoostWidget->mParent != nullptr)
            gApp->mBoostWidget->mParent->RemoveWidget(gApp->mBoostWidget);
        gApp->SafeDeleteWidget(gApp->mBoostWidget);
        gApp->mBoostWidget = nullptr;
    }

    if (theParent == nullptr)
        theParent = gApp->mWidgetManager;

    // Does the player own any boosts? Use the online counts if logged in to Facebook, else the offline ones.
    bool hasBoosts = false;
    for (int i = 0; i < NUM_BOOSTS; i++)
    {
        int aCount = gApp->mFacebookWidget->mLoggedIn
            ? gApp->mFacebookWidget->mBoostCounts[i]
            : gApp->mProfile->mOfflineBoostCounts[i];
        hasBoosts = hasBoosts || aCount != 0;
    }
    if (hasBoosts)
        gApp->mProfile->SetTutorialCleared(Profile::TUTORIAL_COIN, true);

    gApp->mBoostWidget = new BoostWidget(slideIn);
    gApp->mBoostWidget->Resize(theX, theY, IMAGE_BOOSTBAR_BKG->mWidth, IMAGE_BOOSTBAR_BKG->mHeight);
    gApp->mBoostWidget->mZOrder = 1;
    theParent->AddWidget(gApp->mBoostWidget);
    gApp->mWidgetManager->BringToFront(gApp->mBoostWidget);
}

// TODO: useDefaultFont was constant-folded, try to figure out what the original source may have done
void Bej3App::DrawMoney(Graphics *g, long theMoney, int theX, int theY, bool useDefaultFont, bool forceOfflineDraw)
{
    Image* aCoinImage;
    if ((gApp->mFacebookWidget->mLoggedIn) && (!forceOfflineDraw))
    {
        aCoinImage = IMAGE_DIALOG_GOLD_COIN;
        g->SetColor(Color(255, 255, 0));
    }
    else
    {
        aCoinImage = IMAGE_DIALOG_SILVER_COIN;
        g->SetColor(Color::White);
    }

    g->SetFont(FONT_SCORE);
    Utils::SetFontLayerColor((ImageFont*)FONT_SCORE, "GLOW", Color::Black);

    std::wstring aString = CommaSeperate(theMoney);
    int aWidth = g->GetFont()->StringWidth(aString);
    g->DrawString(aString, theX + S(28) / 2 - aWidth / 2, theY);
    g->DrawImage(aCoinImage, theX - aWidth / 2 - S(28), theY - S(32));

    FONT_SCORE->GetAscent();
    FONT_SCORE->GetLineSpacing();
}

void Bej3App::DrawWaiter(Graphics* g, int theX, int theY, int theUpdateCnt, int theAlpha)
{
    int aHalfWidth = IMAGE_WAIT_BRIGHT->GetWidth() / 2;
    int aHalfHeight = IMAGE_WAIT_BRIGHT->GetHeight() / 2;

    g->PushState();
    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255, theAlpha));

    g->DrawImage(IMAGE_WAIT_GEM_GLOW, theX + ImgXOfs(IMAGE_WAIT_GEM_GLOW_ID) - aHalfWidth, theY + ImgYOfs(IMAGE_WAIT_GEM_GLOW_ID) - aHalfHeight);
    g->DrawImage(IMAGE_WAIT_DULL, theX + ImgXOfs(IMAGE_WAIT_DULL_ID) - aHalfWidth, theY + ImgYOfs(IMAGE_WAIT_DULL_ID) - aHalfHeight);

    float aTime = (float)theUpdateCnt;
    g->DrawImageCel(IMAGE_GEMS_BLUE, theX - IMAGE_GEMS_BLUE->GetCelWidth() / 2, theY - IMAGE_GEMS_BLUE->GetCelWidth() / 2, (int)(aTime * 0.2f) % 20);

    float anAng = aTime * 0.1f;
    float aRadius = (float)S(78);
    g->DrawImage(IMAGE_WAIT_BALL,
        (int)(cosf(anAng) * aRadius + theX - IMAGE_WAIT_BALL->GetWidth() / 2),
        (int)(sinf(anAng) * aRadius + theY - IMAGE_WAIT_BALL->GetHeight() / 2));

    g->SetColor(Color(255, 255, 255, (int)((sinf(aTime * 0.05f) * 0.5 + 0.5) * theAlpha)));
    g->DrawImage(IMAGE_WAIT_BRIGHT, theX + ImgXOfs(IMAGE_WAIT_BRIGHT_ID) - aHalfWidth, theY + ImgYOfs(IMAGE_WAIT_BRIGHT_ID) - aHalfHeight);

    g->PopState();
}

void Bej3App::QueueQuit()
{
    if (mQuitCountdown == 0)
    {
        mQuitCountdown = 125;
        PlayVoice(SOUND_VOICE_GOODBYE, -2, 1.0, 0);
    }
}

void Bej3App::UpdateFrames()
{
    // ---- Clock-change detection (keeps the daily game limit honest) ----
	__time64_t aLocalTime;
	_time64(&aLocalTime);
	__time64_t aTickOrigin = aLocalTime - GetTickCount() / 1000;

	if ((mLastLocalTime != 0) && (aLocalTime - mLastLocalTime > 3600))
		mProfile->mLastServerTimeDelta += (int)(aLocalTime - mLastLocalTime);
	else if ((mProfile->mLastTickOriginCalcTime > 0) &&
			 (aTickOrigin - mProfile->mLastTickOriginTime > 3660) &&
			 (aTickOrigin < mProfile->mLastTickOriginCalcTime))
		mProfile->mLastServerTimeDelta += (int)(aTickOrigin - mProfile->mLastTickOriginTime);

	mLastLocalTime = aLocalTime;
	mProfile->mLastTickOriginCalcTime = aLocalTime;
	mProfile->mLastTickOriginTime = aTickOrigin;

	if (mHasFocus && (mLoaderScreen == nullptr))
		mFocusedAfterLoad = true;

	if (mDRMComm->IsGameRegistered())
		KillDialog(DIALOG_MAX_GAMES_PLAYED);

	// ---- Pause when unfocused ----
	if (mHasFocus || !mFocusedAfterLoad || (GetDialog(DIALOG_FACEBOOK_SAVE_REPLAY) != nullptr) || (mFacebookWidget->mState != 0))
		mPauseFrames = 0;
	else
		mPauseFrames++;

	int aPauseDelay = 0;
	if ((mBoard != nullptr) && mBoard->WantsHideOnPause())
		aPauseDelay = 35;

	if (mPauseFrames > aPauseDelay)
		mFacebookWidget->Update();
	else
		SexyApp::UpdateFrames();

	// ---- Darken the screen behind dialogs ----
	if ((mDialogMap.empty()) ||
		(GetDialog(DIALOG_TUTORIAL) != nullptr) ||
		((GetDialog(DIALOG_NEW_USER) != nullptr) && (GetDialog(DIALOG_NEW_USER)->mButtonMode == Dialog::BUTTONS_NONE)) ||
		(GetDialog(DIALOG_FB_WELCOME) != nullptr) ||
		(GetDialog(DIALOG_FB_NAG) != nullptr))
	{
		mDialogObscurePct = max(mDialogObscurePct - 0.04f, 0.0f);
		if ((mDialogObscurePct == 0.0f) && mUnderDialogWidget->mVisible)
			mUnderDialogWidget->SetVisible(false);
	}
	else
	{
		if (!mDialogMap.empty())
			mWidgetManager->PutBehind(mUnderDialogWidget, mDialogList.back());

		if (mDialogObscurePct < 1.0f)
		{
			mDialogObscurePct = min(mDialogObscurePct + 0.05f, 1.0f);
			if (mUnderDialogWidget->mVisible)
				mUnderDialogWidget->MarkDirty();
			else
			{
				mUnderDialogWidget->SetVisible(true);
				mUnderDialogWidget->mUpdateCnt = 100;
			}
		}
	}

	UpdateVoices();

	// ---- Update-backlog policy: allow catch-up only while a game is actively running ----
	if ((mBoard == nullptr) ||
		(mBoard->GetTicksLeft() <= 0) ||
		mBoard->mInReplay ||
		(!mBoard->mDeferredTutorialVector.empty()) ||
		(mBoard->mBoardHidePct != 0.0f) ||
		(mBoard->mUpdateCnt <= 1))
	{
		mMaxUpdateBacklog = 200;
		mPauseWhenMoving = true;
	}
	else
	{
		mMaxUpdateBacklog = 3000;
		mPauseWhenMoving = false;
	}

	// ---- Registration picked up from the DRM wrapper while running ----
	if (!mIsRegistered && mDRMComm->IsGameRegistered() && mMainMenu->mLoaded && !mMainMenu->mFirstRotate)
	{
		mIsRegistered = true;
		KillDialog(DIALOG_MAX_GAMES_PLAYED);
		mRegCodeNotNeeded = false;
		mWaitingForRegUpdateTicks = 1;
		mFacebookWidget->UpdateData();
	}

	if (mWaitingForRegUpdateTicks > 0)
	{
		if (mFacebookWidget->mLoggedIn && (mFacebookWidget->GetCommandBacklog() == 0))
			mWaitingForRegUpdateTicks = 0;
		else if ((mDialogList.empty()) &&
				 ((++mWaitingForRegUpdateTicks >= 1000) || !mFacebookWidget->mLoggedIn))
		{
			DoRegisteredDialog();
			mWaitingForRegUpdateTicks = 0;
		}
	}

	UpdateStatsCalls();

	// ---- Bring ourselves to the front when a new "return to game" window appears ----
	static int aCheckCount = 0;
	if ((mUpdateCount == 1) || ((aCheckCount++ % 5 == 0) && !mHasFocus))
	{
		mCurReturnTitledWindows.clear();
		EnumWindows(EnumReturnTitledWindowsProc, (LPARAM)this);

		if (mUpdateCount > 1)
		{
			std::set<HWND>::iterator anItr = mCurReturnTitledWindows.begin();
			while (anItr != mCurReturnTitledWindows.end())
			{
				if (mLastReturnTitledWindows.find(*anItr) == mLastReturnTitledWindows.end())
				{
					DWORD aThreadId = GetWindowThreadProcessId(*anItr, nullptr);
					if (aThreadId != 0)
					{
						BOOL aResult = AttachThreadInput(aThreadId, GetCurrentThreadId(), TRUE);
						OutputDebugStrF("Attaching thread: %d to %d.  Result: %d\r\n", aThreadId, GetCurrentThreadId(), aResult);

						SetForegroundWindow(mHWnd);
						ShowWindow(mHWnd, SW_SHOWNORMAL);
						BringWindowToTop(mHWnd);

						aResult = AttachThreadInput(aThreadId, GetCurrentThreadId(), FALSE);
						OutputDebugStrF("Detaching thread: %d to %d.  Result: %d\r\n", aThreadId, GetCurrentThreadId(), aResult);
						break;
					}
				}
				++anItr;
			}
		}

		mLastReturnTitledWindows = mCurReturnTitledWindows;
	}

	if (mQuitCountdown > 0)
	{
		if (--mQuitCountdown == 0)
			Shutdown();
	}
}

void Bej3App::UpdateVoices()
{
	// TODO: Implement
}

void Bej3App::UpdateStatsCalls()
{
	// TODO: Implement
}

int Bej3App::GetCoinCount()
{
	int coins;
	if (mFacebookWidget->mLoggedIn)
		coins = mFacebookWidget->mMyCoins;
	else
		coins = mProfile->mStats[Profile::STAT_COINS];

	if (mFacebookWidget->mLoggedIn)
	{
		if (mBoard != nullptr && mBoard->mGameOverCount == 0)
			coins += mBoard->mCoinsEarned;
	}

	return coins < 0 ? 0 : coins;
}

void Bej3App::SetCoinImages()
{
	if (mFacebookWidget->mLoggedIn)
		mCoinImage = IMAGE_COIN_GOLD;
	else
		mCoinImage = IMAGE_COIN_SILVER;
}

Dialog *Bej3App::NewDialog(int theDialogId, bool isModal, const SexyString &theDialogHeader, const SexyString &theDialogLines, const SexyString &theDialogFooter, int theButtonMode)
{
    return new Bej3Dialog(IMAGE_DIALOG_BACKGROUND, IMAGE_DIALOG_BUTTON, theDialogId, isModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode);
}

BOOL CALLBACK Bej3App::EnumReturnTitledWindowsProc(HWND hWnd, LPARAM lParam)
{
	Bej3App* aThis = (Bej3App*)lParam;

	wchar_t aStr[256];
	if (GetWindowTextW(hWnd, aStr, 256) > 0)
	{
		SexyString aString = aStr;
		if (aString.find(_S("Return to Bejeweled Blitz")) != SexyString::npos)
			aThis->mCurReturnTitledWindows.insert(hWnd);
	}

	return TRUE;
}

void WindowedButtonWidget::Draw(Graphics *g)
{
    double alpha = (1.0 - gApp->mMainMenu->mForeBlackAlpha.GetOutVal()) * 255.0;
    g->SetColor(Color(255, 255, 255, alpha));
    g->PushColorMult();
    ButtonWidget::Draw(g);
    g->PopColorMult();
}

void ResizeWidget::Draw(Graphics *g)
{
    if (gApp->Is3DAccelerated() && gApp->mIsWindowed)
    {
        g->SetColorizeImages(true);
        double alpha = (1.0 - gApp->mMainMenu->mForeBlackAlpha.GetOutVal()) * 255.0;
        g->SetColor(Color(255, 255, 255, alpha));
        g->DrawImage(IMAGE_MAIN_MENU_RESIZER, 0, 0);
    }
}
