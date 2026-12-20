#pragma once

#include <Common.h>
#include <Widget.h>
#include <DialogListener.h>
#include <SliderListener.h>

#include "Background.h"
#include "Bej3ButtonListener.h"

namespace Sexy
{
    class ButtonWidget;
    class Hyperspace;
    class PostGameWidget;
    class OfflineEndGameStatsWidget;
    class Piece;
    class Slider;

    class DeferredTutorial
    {
    public:
        int mTutorialFlag;
        int mPieceId;
        // TODO: Implement

    public:
        // TODO: Implement
    };

    typedef std::vector<DeferredTutorial> DeferredTutorialVector;

    class Board : public Widget, Bej3ButtonListener, DialogListener, SliderListener
    {
    public:
        // TODO: Implement

        bool mUserPaused;
        float mBoardHidePct;
        float mVisPausePct;
        Buffer mUReplayBuffer;
        bool mInUReplay;
        int mUReplayVersion;
        int mUReplayTotalTicks;
        int mUReplayLastTick;
        int mUReplayTicksLeft;
        int mUReplayGameFlags;

        // TODO: Implement

        bool mInReplay;
        bool mIsOneMoveReplay;
        bool mIsWholeGameReplay;
        bool mHadReplayError;
        bool mRewinding;
        MTRand mRewindRand;
        CurvedVal mReplayWidgetShowPct;
        CurvedVal mReplayFadeout;
        CurvedVal mPrevPointMultAlpha;
        Point mSrcPointMultPos;
        CurvedVal mPointMultPosPct;
        CurvedVal mPointMultTextMorph;
        CurvedVal mPointMultScale;
        CurvedVal mPointMultAlpha;
        CurvedVal mPointMultYAdd;
        CurvedVal mPointMultDarkenPct;
        Color mPointMultColor;
        CurvedVal mTimerInflate;
        IntVector mPointMultSoundQueue;
        int mPointMultSoundDelay;
        int mGemCountValueDisp;
        int mGemCountValueCheck;
        CurvedVal mGemCountAlpha;
        CurvedVal mGemScalarAlpha;
        CurvedVal mGemCountCurve;
        int mCascadeCountValueDisp;
        int mCascadeCountValueCheck;
        CurvedVal mCascadeCountAlpha;
        CurvedVal mCascadeScalarAlpha;
        CurvedVal mCascadeCountCurve;
        CurvedVal mComplementAlpha;
        CurvedVal mComplementScale;
        int mComplementNum;
        int mLastComplement;
        std::wstring mSidebarText;
        bool mShowLevelPoints;
        int mHintCooldownTicks;
        int mWantHintTicks;
        int mTutorialFlags;
        DeferredTutorialVector mDeferredTutorialVector;
        CurvedVal mTutorialPieceIrisPct;
        bool mShowMoveCredit;
        bool mDoThirtySecondVoice;
        CurvedVal mSunPosition;
        bool mSunFired;
        int mLastSunTick;
        float mBoardDarken;
        bool mMouseDown;
        int mMouseDownX;
        int mMouseDownY;
        Piece* mMouseUpPiece;
        CurvedVal mCoinCatcherPct;
        double mCoinCatcherPctPct;
        bool mCoinCatcherAppearing;
        int mBackgroundIdx;
        Background* mBackground;
        ButtonWidget* mHintButton;
        ButtonWidget* mMenuButton;
        ButtonWidget* mResetButton;
        ButtonWidget* mReplayButton;
        Slider* mTimeSlider;
        int mSliderSetTicks;
        bool mWantLevelup;
        Hyperspace* mHyperspace;
        CurvedVal mAlpha;
        CurvedVal mScale;
        bool mKilling;
        CurvedVal mSlideUIPct;
        CurvedVal mBoostShowPct;
        int mStartDelay;
        bool mWantHelpDialog;
        CurvedVal mRestartPct;
        CurvedVal mBkgGlowPct;
        DDImage* mRestartPrevImage;
        PostGameWidget* mPostGameWidget;
        OfflineEndGameStatsWidget* mOfflineEndGameStatsWidget;
        bool mIsFacebookGame;
        int mBoostsEnabled;
        Point mCursorSelectPos;

        // TODO: Implement

    public:
        Board();
        ~Board() override;

        // TODO: Implement

        virtual bool WantsHideOnPause();

        // TODO: Implement

        virtual void NewGame();

        // TODO: Implement

        virtual void Init();

        // TODO: Implement

        virtual int GetTicksLeft();

        // TODO: Implement
    };
}
