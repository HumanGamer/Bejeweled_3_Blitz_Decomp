#include "FacebookWidget.h"

#include "BlitzBoard.h"
#include "ReplayRenderer.h"
#include "Resources.h"

using namespace Sexy;

SecondaryListener Sexy::gSecondaryListener;

FacebookWidget::FacebookWidget(bool unknown) // TODO: Constant folded bool
{
    mMyId = 0;
    mMyCoins = 0;
    mMyHighScore = -1;
    mMouseVisible = false;
    mHasAlpha = true;
    mGetDone = true;
    mButtonPressed = false;
    mPageStartedLoading = false;
    mShowEndStats = false;
    mReplayRenderer = nullptr;
    mCancelReplayRender = false;
    mWantStartReplayRender = false;
    mDeferredGameDataRepost = false;
    mNeedsPageLoadedCallback = false;
    mDeferredCloseDelay = 0;

    for (int i = 0; i < NUM_BOOSTS; i++)
        mBoostCounts[i] = 0;

    mClip = false;
    mLoggedIn = false;
    mState = 0;
    mLoginSilent = false;
    mWantLogout = false;
    mLogoutTimer = 0;
    mRecordsFailed = false;
    mIsModal = false;
    mDidPrecache = false;
    mPrecacheCountdown = 0;
    mPrevSoundVolume = 1.0;
    mCommandVectorDelay = 0;
    mScorePostTicks = 0;
    mDidRelogin = false;

    CreateBrowsers();

    mExternalURLList = "http://www.facebook.com/policy.php\nhttp://www.facebook.com/terms.php\nhttps://login.facebook.com/help";
    mClearCacheURLList = "https://login.facebook.com/help/?page=742";
}

FacebookWidget::~FacebookWidget()
{
	if (mReplayRenderer != nullptr)
		delete mReplayRenderer->mBoard;
	delete mReplayRenderer;

	ClearFriends();
	RemoveAllWidgets(true, false);
}

void FacebookWidget::ClearFriends()
{
	// TODO: Implement
}

void FacebookWidget::ButtonDepress(int theId)
{
    // TODO: Implement
}

void FacebookWidget::CreateBrowsers()
{
	mWebBrowserWidgets[0] = new CustomBrowserWidget(0, this);
	AddWidget(mWebBrowserWidgets[0]);
	mWebBrowserWidgets[0]->mVisible = false;
	mWebBrowserWidgets[0]->Resize(0, 0, 1600 * gApp->mArtRes / 1200, 1200 * gApp->mArtRes / 1200);

	mWebBrowserWidgets[1] = new CustomBrowserWidget(1, &gSecondaryListener);
	gSecondaryListener.mWebBrowserWidget = mWebBrowserWidgets[1];
	AddWidget(mWebBrowserWidgets[1]);
	mWebBrowserWidgets[1]->mVisible = false;
	mWebBrowserWidgets[1]->Resize(0, 0, 1600 * gApp->mArtRes / 1200, 1200 * gApp->mArtRes / 1200);

	for (int i = 0; i < 2; i++)
	{
		CustomBrowserWidget* aBrowser = mWebBrowserWidgets[i];
		aBrowser->RegisterCallback("SetPageData");
		aBrowser->RegisterCallback("StartVideoEncoding");
		aBrowser->RegisterCallback("StopVideoEncoding");
		aBrowser->RegisterCallback("SubmitVideoData");
		aBrowser->RegisterCallback("ShowReplay");
		aBrowser->RegisterCallback("CloseBrowser");
		aBrowser->RegisterCallback("RepostGameData");
		aBrowser->RegisterCallback("PageLoaded");
		aBrowser->RegisterCallback("SetCoins");
		aBrowser->RegisterCallback("SetXP");
		aBrowser->RegisterCallback("SetBoosts");
		aBrowser->RegisterCallback("SetBoostPrices");
		aBrowser->RegisterCallback("SetName");
		aBrowser->RegisterCallback("SetHighScore");
		aBrowser->RegisterCallback("SetTime");
		aBrowser->RegisterCallback("PostFailed");
		aBrowser->RegisterCallback("Logout");
		aBrowser->RegisterCallback("FrameExecute");
		aBrowser->RegisterCallback("GetLocalData");
		aBrowser->RegisterCallback("SetLocalData");
		aBrowser->RegisterCallback("LoggingIn");
		aBrowser->RegisterCallback("ShowBoosts");
		aBrowser->RegisterCallback("SetOpaqueRect");
		aBrowser->RegisterCallback("Alert");
		aBrowser->RegisterCallback("Log");
		aBrowser->RegisterCallback("QueueStatsCall");
		aBrowser->RegisterCallback("SetWantWaitWheel");
		aBrowser->RegisterCallback("SetOptimizedBackground");
		aBrowser->RegisterCallback("NeedUpdate");
		aBrowser->RegisterCallback("SetExternalURLList");
		aBrowser->RegisterCallback("SetClearCacheURLList");
		aBrowser->RegisterCallback("SetLoadAlpha");
		aBrowser->RegisterCallback("RegCodeNotNeeded");
		aBrowser->RegisterCallback("SetBuyCoinsURL");
		aBrowser->RegisterCallback("RecordsFailed");
		aBrowser->RegisterCallback("LoginComplete");
	}
}

void FacebookWidget::DestroyBrowsers()
{
	for (int i = 0; i < 2; i++)
	{
		if (mWebBrowserWidgets[i] != nullptr)
		{
			if (mWebBrowserWidgets[i]->mParent != nullptr)
				mWebBrowserWidgets[i]->mParent->RemoveWidget(mWebBrowserWidgets[i]);

			delete mWebBrowserWidgets[i];
			mWebBrowserWidgets[i] = nullptr;
		}
	}
}

void FacebookWidget::CloseBrowser()
{
    // TODO: Implement
}

void FacebookWidget::Login()
{
    // TODO: Implement
}

void FacebookWidget::Logout()
{
    // TODO: Implement
}

void FacebookWidget::ServerLogout()
{
    // TODO: Implement
}

int FacebookWidget::GetCommandBacklog()
{
	// TODO: Implement
	return 0;
}

void FacebookWidget::UpdateData()
{
	// TODO: Implement
}

FacebookConnectingDialog::FacebookConnectingDialog() : Bej3Dialog(IMAGE_DIALOG_BACKGROUND, IMAGE_DIALOG_BUTTON, 27, true, _S("Connecting"), _S(""), _S("CANCEL"), BUTTONS_FOOTER)
{
    // TODO: Implement
}
