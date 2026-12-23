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
        DIALOG_INFO                   = 0,
        DIALOG_NEW_USER               = 1,
        DIALOG_FB_WELCOME             = 2,
        DIALOG_RENAME_USER            = 3,
        DIALOG_DELETE_USER            = 4,
        DIALOG_USER_SELECTION         = 5,
        DIALOG_NEW_FB_PROFILE         = 6,
        DIALOG_SWITCH_FB_PROFILE      = 7,
        DIALOG_FACEBOOK_SCORES        = 8,
        DIALOG_FACEBOOK_REPLAY        = 9,
        DIALOG_FACEBOOK_SAVE_REPLAY   = 10,
        DIALOG_FACEBOOK_REPLAY_PLAY   = 11,
        DIALOG_FACEBOOK_REPLAY_PAUSE  = 12,
        DIALOG_FACEBOOK_REPLAY_TURTLE = 13,
        DIALOG_FACEBOOK_REPLAY_RABBIT = 14,
        DIALOG_FACEBOOK_REPLAY_SPEED  = 15,
        DIALOG_FACEBOOK_REPLAY_NORMAL = 16,
        DIALOG_FACEBOOK_REPOST        = 17,
        DIALOG_FACEBOOK_ERROR         = 18,
        DIALOG_TUTORIAL               = 19,
        DIALOG_HELP                   = 20,
        DIALOG_LOGIN                  = 21,
        DIALOG_OPTIONS                = 22,
        DIALOG_RESET                  = 23,
        DIALOG_AWARD                  = 24,
        DIALOG_OPTION_CONFIRM         = 25,
        DIALOG_DISCONNECT             = 26,
        DIALOG_CONNECTING             = 27,
        DIALOG_NOT_CONNECTED          = 28,
        DIALOG_SAVE_REPLAY            = 29,
        DIALOG_SAVE_REPLAY_FACEBOOK   = 30,
        DIALOG_SAVE_REPLAY_YOUTUBE    = 31,
        DIALOG_SAVE_REPLAY_DISK       = 32,
        DIALOG_SAVE_REPLAY_CANCEL     = 33,
        DIALOG_QUIT                   = 34,
        DIALOG_RANKBAR                = 35,
        DIALOG_MAX_GAMES_PLAYED       = 36,
        DIALOG_NEED_UPDATE            = 37,
        DIALOG_STATS_LOGIN            = 38,
        DIALOG_FB_NAG                 = 39,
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

        void DoRegisteredDialog();

        void ShowBoostWidget(int theX, int theY, WidgetContainer* theParent, bool slideIn);

        void DrawMoney(Graphics* g, long theMoney, int theX, int theY, bool useDefaultFont, bool forceOfflineDraw);

        void DrawWaiter(Graphics* g, int theX, int theY, int theUpdateCnt, int theAlpha);

        void QueueQuit();

        void UpdateFrames() override;

        void UpdateVoices();

        void UpdateStatsCalls();

        int GetCoinCount();

        void SetCoinImages();

        Dialog *NewDialog(int theDialogId, bool isModal, const SexyString &theDialogHeader, const SexyString &theDialogLines, const SexyString &theDialogFooter, int theButtonMode) override;

        static BOOL CALLBACK EnumReturnTitledWindowsProc(HWND hWnd, LPARAM lParam);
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
