#include "FacebookWidget.h"

using namespace Sexy;

FacebookWidget::FacebookWidget()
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
    // TODO: Implement
}

void FacebookWidget::CreateBrowsers()
{
    // TODO: Implement
}

void FacebookWidget::CloseBrowser()
{
    // TODO: Implement
}

void FacebookWidget::Login()
{
    // TODO: Implement
}
