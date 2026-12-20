#pragma once

#include <Common.h>
#include <Widget.h>

#include "Bej3ButtonListener.h"
#include <DialogListener.h>

#include "Bej3App.h"
#include "Bej3Dialog.h"
#include "CritSect.h"
#include "CurvedVal.h"
#include "WebBrowserWidget.h"

namespace Sexy
{
    class CustomBrowserWidget;
    class ReplayRenderer;
    class LocalStatsWidget; // TODO: Not in PDB, optimized out?

    typedef std::vector<std::wstring> WStringVector;

    class FacebookFriend
    {
    public:
        int mUserId;
        std::wstring mName;
        std::string mPicURL;
        DDImage* mPic;
        int mScore;
    };

    typedef std::vector<FacebookFriend> FacebookFriendVector;

    class QueuedFacebookCommand
    {
    public:
        int mCmd;
        std::string mString;
        bool mSubmitted;
        int mAppUpdateCount;
    };

    typedef std::vector<QueuedFacebookCommand> QueuedFacebookCommandVector;

    class SecondaryListener : public WebBrowserListener
    {
    public:
        CustomBrowserWidget* mWebBrowserWidget;
        bool mWantWaitWheel;
        bool mGetDone;
        int mState;
        int mLastStatus;

    public:
        // TODO: Implement
    };

    extern SecondaryListener gSecondaryListener;

    class FacebookWidget : public Widget, Bej3ButtonListener, DialogListener, WebBrowserListener
    {
    public:
        enum
        {
            STATE_IDLE = 0x0,
            STATE_CLOSED = 0x1,
            STATE_LOGIN = 0x2,
            STATE_LOGOUT = 0x3,
            STATE_SUBMITSCORE = 0x4,
            STATE_GETSCORES = 0x5,
            STATE_GETSCORES_2 = 0x6,
            STATE_POST_SCORE = 0x7,
            STATE_CHECKING_PICS = 0x8,
            STATE_GETTING_PIC = 0x9,
            STATE_GETTING_REPLAY = 0xA,
            STATE_POST_GAMEDATA = 0xB,
            STATE_POST_VIDEO = 0xC,
            STATE_PRECACHE = 0xD,
            STATE_RECORDS = 0xE,
            STATE_SELL_BOOST = 0xF,
            STATE_BUY_BOOST = 0x10,
            STATE_BOOSTS_USED = 0x11,
            STATE_GAME_ABORTED = 0x12,
            STATE_UPDATE_DATA = 0x13,
        };

        CritSect mCritSect;
        int64 mMyId;
        std::wstring mMyIdString;
        int mMyHighScore;
        int mMyCoins;
        int mBoostCounts[NUM_BOOSTS];
        std::wstring mMyUserName;
        int mState;
        std::wstring mError;
        bool mLoggedIn;
        bool mLoginSilent;
        FacebookFriendVector mFacebookFriendVector;
        CustomBrowserWidget* mWebBrowserWidgets[2];
        int mCursor;
        CurvedVal mButtonsAlpha;
        ReplayRenderer* mReplayRenderer;
        bool mCancelReplayRender;
        bool mWantStartReplayRender;
        bool mStayInvisible;
        bool mNeedsPageLoadedCallback;
        bool mFinishedLoadingIgnored;
        bool mWantLogout;
        int mLogoutTimer;
        bool mRecordsFailed;
        std::string mLastGameDataPost;
        int mScorePostTicks;
        Buffer mCurReplayData;
        std::string mLastURL;
        std::string mLastTitle;
        std::wstring mLastPageData;
        std::wstring mDeferredSubmitVideoData;
        std::string mDeferredShowReplayURL;
        std::string mDeferredCloseBrowserCmd;
        int mDeferredCloseDelay;
        std::string mDeferredPostFailed;
        std::string mGetURL;
        bool mGetStarted;
        bool mGetDone;
        bool mButtonPressed;
        bool mPageStartedLoading;
        int mLastStatusCode;
        bool mShowEndStats;
        bool mWantWaitWheel;
        bool mIsModal;
        double mPrevSoundVolume;
        bool mDidRelogin;
        WStringVector mDeferredAlerts;
        bool mDidPrecache;
        int mPrecacheCountdown;
        Rect mDeferredResize;
        std::string mDeferredTransparentChange;
        std::string mDeferredZoomChange;
        bool mDeferredGameDataRepost;
        LocalStatsWidget* mLocalStatsWidget;
        QueuedFacebookCommandVector mQueuedFacebookCommandVector;
        int mCommandVectorDelay;
        std::string mClearCacheURLList;
        std::string mExternalURLList;
        std::string mWantOpenURL;

    public:
        FacebookWidget(bool unknown = false); // TODO: Constant folded bool
        ~FacebookWidget() override;

        // TODO: Implement

        void ClearFriends();

        void ButtonDepress(int theId) override;

        void CreateBrowsers();
        void DestroyBrowsers();

        void CloseBrowser();

        void Login();
        void Logout();

        void ServerLogout();

        int GetCommandBacklog();

        void UpdateData();

        // TODO: Implement
    };

    class FacebookConnectingDialog : public Bej3Dialog
    {
    public:
        int mLoginDelay;

    public:
        FacebookConnectingDialog();
        // TODO: Implement
    };
}
