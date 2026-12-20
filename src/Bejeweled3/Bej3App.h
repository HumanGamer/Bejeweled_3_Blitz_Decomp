#pragma once

#include <Common.h>
#include <SexyApp.h>

#include "ButtonWidget.h"
#include "D3DObjectListener.h"

#define NUM_BOOSTS 5

class PopDRMComm;

namespace Sexy
{
    class Graphics;
    class SoundInstance;
    class Board;
    class ButtonWidget;
    class CustomBassMusicInterface;
    class CustomSoundManager;
    class Profile;
    class MainMenu;
    class Menu;
    class HighScores;
    class Background;
    class LoaderScreen;
    class FacebookWidget;
    class TooltipManager;
    class BoostWidget;
    class D3DObject;
    class UnderDialogWidget;
    class ResizeWidget;
    class UpdaterWidget;

    enum
    {
        DIALOG_INFO                   = 0x0,
        DIALOG_NEW_USER               = 0x1,
        DIALOG_FB_WELCOME             = 0x2,
        DIALOG_RENAME_USER            = 0x3,
        DIALOG_DELETE_USER            = 0x4,
        DIALOG_USER_SELECTION         = 0x5,
        DIALOG_NEW_FB_PROFILE         = 0x6,
        DIALOG_SWITCH_FB_PROFILE      = 0x7,
        DIALOG_FACEBOOK_SCORES        = 0x8,
        DIALOG_FACEBOOK_REPLAY        = 0x9,
        DIALOG_FACEBOOK_SAVE_REPLAY   = 0xA,
        DIALOG_FACEBOOK_REPLAY_PLAY   = 0xB,
        DIALOG_FACEBOOK_REPLAY_PAUSE  = 0xC,
        DIALOG_FACEBOOK_REPLAY_TURTLE = 0xD,
        DIALOG_FACEBOOK_REPLAY_RABBIT = 0xE,
        DIALOG_FACEBOOK_REPLAY_SPEED  = 0xF,
        DIALOG_FACEBOOK_REPLAY_NORMAL = 0x10,
        DIALOG_FACEBOOK_REPOST        = 0x11,
        DIALOG_FACEBOOK_ERROR         = 0x12,
        DIALOG_TUTORIAL               = 0x13,
        DIALOG_HELP                   = 0x14,
        DIALOG_LOGIN                  = 0x15,
        DIALOG_OPTIONS                = 0x16,
        DIALOG_RESET                  = 0x17,
        DIALOG_AWARD                  = 0x18,
        DIALOG_OPTION_CONFIRM         = 0x19,
        DIALOG_DISCONNECT             = 0x1A,
        DIALOG_CONNECTING             = 0x1B,
        DIALOG_NOT_CONNECTED          = 0x1C,
        DIALOG_SAVE_REPLAY            = 0x1D,
        DIALOG_SAVE_REPLAY_FACEBOOK   = 0x1E,
        DIALOG_SAVE_REPLAY_YOUTUBE    = 0x1F,
        DIALOG_SAVE_REPLAY_DISK       = 0x20,
        DIALOG_SAVE_REPLAY_CANCEL     = 0x21,
        DIALOG_QUIT                   = 0x22,
        DIALOG_RANKBAR                = 0x23,
        DIALOG_MAX_GAMES_PLAYED       = 0x24,
        DIALOG_NEED_UPDATE            = 0x25,
        DIALOG_STATS_LOGIN            = 0x26,
        DIALOG_FB_NAG                 = 0x27,
    };

    class Bej3App : public SexyApp
    {
    public:
        double mVoiceVolume;
#ifdef BEJ_BLITZ_109_7400
        bool mBoostAutoRenew;
#endif
        bool mIgnoreSound;
        std::string mWebRoot;
        bool mForcedWebRoot;
        bool mReInit;
        bool mWas3D;
        bool mResChanged;
        bool mResForced;
        bool mJumpToZen;
        bool mJumpToClassic;
        bool mJumpToBlitz;
        bool mLogDebugViewToFile;
        int mArtRes;
        int mPreInitArtRes;
        int mPauseFrames;
        bool mFocusedAfterLoad;
#ifdef BEJ_BLITZ_109_7400
        bool mSkipCoinCode;
#endif
        std::string mTestBkg;
        std::string mForceBkg;
        CustomBassMusicInterface* mCustomBassMusicInterface;
        CustomSoundManager* mCustomSoundManager;
        Buffer mBadgeDumpBuffer;
        Buffer mStatsDumpBuffer;
        int mBoostCosts[NUM_BOOSTS];
        PopDRMComm* mDRMComm;
        bool mRegCodeNotNeeded;
        bool mWantDataUpdateOnFocus;
        int mWaitingForRegUpdateTicks;
        std::string mBuyCoinsURL;
        std::string mClientId;
        Image*** mShrunkenGems;
        Profile* mProfile;
        SexyString mSwitchProfileName;
        MainMenu* mMainMenu;
        Menu* mMenu;
        int mQuitCountdown;
        HighScores* mHighScores;
        Image* mCoinImage;
        int mMaxGamesPerDay;
        int64 mLastLocalTime;
        Background* mBlitzBackground;
        Background* mBlitzBackgroundLo;
        Background* mBlitzBackgroundReplay;
        Board* mBoard;
        LoaderScreen* mLoaderScreen;
        FacebookWidget* mFacebookWidget;
        TooltipManager* mTooltipManager;
        SharedRenderTarget mRestartRT;
#ifndef BEJ_BLITZ_109_7400
        BoostWidget* mBoostWidget;
#endif
        SoundInstance* mCurVoice;
        int mCurVoiceId;
        SoundInstance* mNextVoice;
        int mNextVoiceId;
        bool mInterruptCurVoice;
        SexyString mLastUser;
        bool mCreatingFBUser;
#ifdef BEJ_BLITZ_109_7400
        bool mCheckedForUpdates;
        bool mUpdaterVisible;
        bool mUpdaterShutdown;
        UpdaterWidget* mUpdater;
        SexyString mCurrentVersion;
        SexyString mPatchNoteVersion;
        std::vector<std::wstring> mPatchNotes;
#endif
        D3DObject* mTempleObject;
        std::vector<SexyString> mAffirmationFiles;
        std::vector<SexyString> mSBAFiles;
        std::vector<SexyString> mAmbientFiles;
        std::vector<SexyString> mTips;
        std::vector<SexyString> mRankNames;
#ifdef BEJ_BLITZ_109_7400
        SexyString mRankNameFormatted;
#endif
        std::vector<SexyString> mBadgeNames;
        std::vector<std::vector<int>> mBadgeCutoffs;
        std::vector<std::vector<int>> mBadgeSecondaryCutoffs;
        UnderDialogWidget* mUnderDialogWidget;
        float mDialogObscurePct;
        ButtonWidget* mWindowedButton;
        ResizeWidget* mResizeWidget;
        int mTipIdx;
        std::string mQueuedStatsCalls;
        uint mStatsGetHandle;
        bool mStatsStalled;
        std::set<HWND> mLastReturnTitledWindows;
        std::set<HWND> mCurReturnTitledWindows;

    public:
        Bej3App();
        ~Bej3App() override;

        void Init() override;

        void LoadingThreadProc() override;

        void DialogButtonDepress(int theDialogId, int theButtonId) override;

        void UpdateDebugViewHooks();

        void MakeShrunkenGems();

        void ResizeWindowedButton();

        void DoNewBlitzGame(int theMinutes = 1);

        void PlaySample(int theSoundId, int thePan, double theVolume, double theNumSteps);

        void PlayVoice(int theSoundId, int theInterruptId, double theVolume, int thePan);

        void DoUserSelectionDialog();

        void DoWelcomeDialog();

        void UserChanged();

        void ShowBoostWidget(int theX, int theY, WidgetContainer* theParent, bool slideIn);

        void DrawMoney(Graphics* g, long theMoney, int theX, int theY, bool useDefaultFont, bool forceOfflineDraw);

        void DrawWaiter(Graphics* g, int theX, int theY, int theUpdateCnt, int theAlpha);

        void QueueQuit();

        void UpdateFrames() override;

        Dialog *NewDialog(int theDialogId, bool isModal, const SexyString &theDialogHeader, const SexyString &theDialogLines, const SexyString &theDialogFooter, int theButtonMode) override;
    };

    extern Bej3App* gApp;

    class Bej3P3DListener : public D3DObjectListener
    {
    public:
        DDImage* mFrontPillarsImage;
        Graphics* g;
    };

    class WindowedButtonWidget : public ButtonWidget
    {
    public:
        WindowedButtonWidget(int theId, ButtonListener* theButtonListener)
            : ButtonWidget(theId, theButtonListener) {}
        void Draw(Graphics *g) override;
    };

    class ResizeWidget : public Widget
    {
    public:
        void Draw(Graphics *g) override;
    };

    // Originally this was just int and wasn't inlined (in most cases).
    // But this is a better way of doing it.
    template<typename T>
    T S(T theNum)
    {
        return theNum * static_cast<T>(gApp->mArtRes) / static_cast<T>(1200);
    }
}
