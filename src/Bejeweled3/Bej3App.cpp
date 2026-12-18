#include "Bej3App.h"

#include <CfgMachine.h>
#include <D3DTester.h>

#include "Background.h"
#include "Debug.h"
#include "EditWidget.h"
#include "FacebookWidget.h"
#include "FBWelcomeDialog.h"
#include "GraphicsRecorder.h"
#include "HighScores.h"
#include "MainMenu.h"
#include "PopDRMComm.h"
#include "Profile.h"
#include "ResourceManager.h"
#include "Resources.h"
#include "SWTri.h"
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

    // TODO: Could this be an inlined function?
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
    {
        // TODO: Is this an inlined function?
        if (IsWindow(mDRMComm->mDRMHwnd))
        {
            mIsRegistered = SendMessage(mDRMComm->mDRMHwnd, mDRMComm->mQueryMsg, 4, 0) != 0;
        }
        else
        {
            mDRMComm->mConnected = false;
            mIsRegistered = false;
        }
    }

    mResourceManager->mBaseArtRes = 1200;
    mResourceManager->mCurArtRes = mArtRes;

    // TODO: Implement

    mProfile = new Profile();
    std::wstring profileName = L"Test";
    mProfile->ReadProfileList(profileName);
    RegistryReadString("LastUser", &profileName);
    if (!mProfile->LoadProfile(profileName))
        mProfile->GetAnyProfile();

    std::wstring profileDir = StringToWString(mProfile->GetProfileDir(mProfile->mProfileName));
    std::wstring cookieFile = profileDir + L"\\cookies.dat";

    // TODO: Implement

    mHighScores = new HighScores();

#ifdef BEJ_BLITZ_109_7400

    // TODO: Implement

#endif

    SWTri_AddAllDrawTriFuncs();
    LoadResourceManifest();

    // TODO: Implement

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

    // TODO: Implement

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

    // TODO: Implement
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
        // TODO: Implement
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
    // TODO: Implement
}

void Bej3App::DoNewBlitzGame(int theMinutes)
{
    // TODO: Implement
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

void Bej3App::ShowBoostWidget(int theX, int theY, WidgetContainer *theParent, bool slideIn)
{
    // TODO: Implement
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
    float aRadius = (float)(78 * mArtRes / 1200);
    g->DrawImage(IMAGE_WAIT_BALL,
        (int)(cosf(anAng) * aRadius + theX - IMAGE_WAIT_BALL->GetWidth() / 2),
        (int)(sinf(anAng) * aRadius + theY - IMAGE_WAIT_BALL->GetHeight() / 2));

    g->SetColor(Color(255, 255, 255, (int)((sinf(aTime * 0.05f) * 0.5 + 0.5) * theAlpha)));
    g->DrawImage(IMAGE_WAIT_BRIGHT, theX + ImgXOfs(IMAGE_WAIT_BRIGHT_ID) - aHalfWidth, theY + ImgYOfs(IMAGE_WAIT_BRIGHT_ID) - aHalfHeight);

    g->PopState();
}

Dialog *Bej3App::NewDialog(int theDialogId, bool isModal, const SexyString &theDialogHeader, const SexyString &theDialogLines, const SexyString &theDialogFooter, int theButtonMode)
{
    return new Bej3Dialog(IMAGE_DIALOG_BACKGROUND, IMAGE_DIALOG_BUTTON, theDialogId, isModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode);
}
