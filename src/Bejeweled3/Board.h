#pragma once

#include <Common.h>
#include <Widget.h>
#include <DialogListener.h>
#include <SliderListener.h>

#include "Background.h"
#include "Bej3ButtonListener.h"

#define BOARD_WIDTH 8
#define BOARD_HEIGHT 8

#define NUM_GAME_STATS 21

namespace Sexy
{
    class Points;
    class SoundInstance;
    class ButtonWidget;
    class Hyperspace;
    class PostGameWidget;
    class OfflineEndGameStatsWidget;
    class Piece;
    class Slider;
    class LightningStorm;
    class PointsManager;
    class EffectsManager;

    static Color gAllGemColors[8] =
    {
        Color(255, 255, 255),   // no colour (mColor == -1)
        Color(255,   0,   0),   // red
        Color(255, 255, 255),   // white
        Color(  0, 255,   0),   // green
        Color(255, 255,   0),   // yellow
        Color(255,   0, 255),   // purple
        Color(255, 128,   0),   // orange
        Color(  0, 128, 255)    // blue
    };

    struct SwapData
    {
        Piece* mPiece1;
        Piece* mPiece2;
        Point mSwapDir;
        CurvedVal mSwapPct;
        CurvedVal mGemScale;
        bool mForwardSwap;
        bool mHoldingSwap;
        bool mIgnore;
        bool mForceSwap;

        // TODO: Implement
    };

    struct MoveData
    {
        int mUpdateCnt;
        int mSelectedId;
        int mSwappedRow;
        int mSwappedCol;
        Buffer mPreSaveBuffer;
        bool mPartOfReplay;
        int mMoveCreditId;
        int mStats[NUM_GAME_STATS];

        // TODO: Implement
    };

    struct QueuedMove
    {
        int mUpdateCnt;
        int mSelectedId;
        int mSwappedRow;
        int mSwappedCol;
        bool mForceSwap;
        bool mPlayerSwapped;
    };

    struct StateInfo
    {
        int mUpdateCnt;
        int mPoints;
        int mMoneyDisp;
        int mNextPieceId;
        int mIdleTicks;
    };

    typedef std::map<int, Piece*> PieceMap;
    typedef std::vector<SwapData> SwapDataVector;
    typedef std::vector<MoveData> MoveDataVector;
    typedef std::vector<QueuedMove> QueuedMoveVector;
    typedef std::vector<StateInfo> StateInfoVector;
    typedef std::vector<LightningStorm*> LightningStormVector;

    // TODO: Is this the right place for this class?
    class ReplayData
    {
    public:
        Buffer mSaveBuffer;
        QueuedMoveVector mReplayMoves;
        uint mTutorialFlags;
        int mReplayTicks;
        StateInfoVector mStateInfoVector;

    public:
        // TODO: Implement
    };

    class DeferredTutorial
    {
    public:
        int mTutorialFlag;
        int mPieceId;
        ReplayData mReplayData;

    public:
        // TODO: Implement
    };

    typedef std::vector<DeferredTutorial> DeferredTutorialVector;

    class Board : public Widget, public Bej3ButtonListener, public DialogListener, public SliderListener
    {
    public:
        int mFullLaser;
        float mUpdateAcc;
        int mNextPieceId;
        Piece* mBoard[BOARD_WIDTH][BOARD_HEIGHT];
        float mBumpVelocities[BOARD_WIDTH]; // TODO: Should this be width or height?
        int mNextColumnCredit[BOARD_WIDTH];
        PieceMap mPieceMap;
        MTRand mRand;
        int mLastHitSoundTick;
        SwapDataVector mSwapDataVector;
        MoveDataVector mMoveDataVector;
        QueuedMoveVector mQueuedMoveVector;
        StateInfoVector mStateInfoVector;
        int mGameStats[NUM_GAME_STATS];
        int mGameOverCount;
        CurvedVal mGameOverAlpha;
        CurvedVal mGameOverScale;
        int mLevelCompleteCount;
        int mPoints;
        int mDispPoints;
        float mLevelBarPct;
        CurvedVal mLevelBarWarning;
        int mLevelPointsTotal;
        int mLevel;
        int mPointMultiplier;
        int mCurMoveCreditId;
        int mCurMatchId;
        int mGemFallDelay;
        bool mTimeExpired;
        int mLastWarningTick;
        int mScrambleUsesLeft;
        int mGameTicks;
        int mIdleTicks;
        int mSettlingDelay;
        int mLastMatchTick;
        int mLastMatchTime;
        int mMatchTallyCount;
        int mLastMatchTally;
        CurvedVal mSpeedModeFactor;
        float mSpeedBonusAlpha;
        SexyString mSpeedBonusText;
        CurvedVal mSpeedometerPopup;
        CurvedVal mSpeedometerGlow;
        CurvedVal mSpeedBonusDisp;
        float mSpeedNeedle;
        int mSpeedBonusPoints;
        bool mFavorComboGems;
        IntVector mFavorGemColors;
        double mSpeedBonusNum;
        int mSpeedBonusCount;
        int mSpeedBonusCountHighest;
        int mSpeedBonusLastCount;
        int mSpeedMedCount;
        int mSpeedHighCount;
        MemoryImage* mSpeedBonusImage;
        MemoryImage* mSpeedFireImage;
        PIEffect* mSpeedFirePIEffect;
        PIEffect* mSpeedFireBarPIEffect[2];
        CurvedVal mSpeedBonusPointsGlow;
        CurvedVal mSpeedBonusPointsScale;
        float mSpeedBonusFlameModePct;
        int mComboColors[5];
        int mComboCount;
        int mLastComboCount;
        int mComboLen;
        float mComboCountDisp;
        CurvedVal mComboFlashPct;
        float mComboSelectorAngle;
        int mLastPlayerSwapColor;
        int mMoneyDisp;
        int mMoneyDispGoal;
        float mComboBonusSlowdownPct;
        bool mWantNewCoin;
        int mCoinsEarned;
        int mPendingCoinAnimations;
        LightningStormVector mLightningStorms;
        PointsManager* mPointsManager;
        Buffer mLastMoveSave;
        Buffer mTestSave;
        EffectsManager* mPreFXManager;
        EffectsManager* mPostFXManager;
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
        ReplayData mWholeGameReplay;
        bool mHasReplayData;
        bool mWatchedCurReplay;
        int mReplayIgnoredMoves;
        ReplayData mCurReplayData;
        Buffer mPreReplaySave;
        SoundInstance* mRewindSound;
        SoundInstance* mFlameSound;
        int mRecordTimestamp;
        int mPlaybackTimestamp;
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

    public:
        Board();
        ~Board() override;

        bool LoadGame();

        void ConfigureBarEmitter();

        bool IsPieceSwapping(Piece* piece, bool includeIgnored, bool onlyCheckForwardSwaps);

        int NumPiecesWithFlag(int theFlag);

        bool FindMove(int* theCoords = nullptr, int theMoveNum = 0, bool horz = true, bool vert = true, bool reverse = false, Piece* theIncludePiece = nullptr); // TODO: most arguments were constant-folded

        bool WillPieceBeStill(Piece* thePiece);

        void StartHypercubeEffect(Piece* thePiece);
        void StartMultiplierGemEffect(Piece* thePiece);
        void StartLaserGemEffect(Piece* thePiece);
        void StartBoostGemEffect(Piece* thePiece);

        bool HasSet(Piece* theCheckPiece);

        void EncodePieceRef(Piece* thePiece);
        uchar EncodePieceFlags(int thePieceFlags);

        Piece* GetSelectedPiece();

        bool CanBakeShadow(Piece* thePiece);

        void DrawHypercube(Graphics* g, Piece* thePiece);
        void DrawDoomGem(Graphics* g, Piece* thePiece);
        void DrawGemEffectsLighting(Graphics* g, Piece* thePiece);
        void DrawGemLightningLighting(Graphics* g, Piece* thePiece);
        void DrawGemSun(Graphics* g, Piece* thePiece);

        bool SaveGame();
        bool SaveGame(Buffer& buffer);

        void DoUpdate();

        bool UpdateBulging();
        void DoUReplayUpdate();

        void UpdateReplay();

        Piece* GetPieceById(int theId);

        void UpdatePoints();

        void SmallExplodeAt(Piece* thePiece, float theCenterX, float theCenterY, bool process = true, bool fromFlame = false); // TODO: constant-folded bools

        int GetColX(int theCol);
        int GetRowY(int theRow);

        int GetBoardCenterX();
        int GetBoardCenterY();

        void ResolveMysteryGem();
        void FlipHeldSwaps();

        int FindSets(bool fromUpdateSwapping, Piece* thePiece1, Piece* thePiece2);

        void UpdateMoveData();
        void UpdateSwapping();

        bool IsBoardStill();

        void ExplodeAt(int theX, int theY);

        void EncodeLightningStorm(LightningStorm* theLightningStorm);

        void AddToStat(int theStatNum, int theNumber, int theMoveCreditId, bool addToProfile);

        bool TriggerSpecial(Piece* theSrc, Piece* thePiece);

        void CheckForTutorialDialogs();

        void UpdateLightning();
        void UpdateSpeedBonus();
        void UpdateCountPopups();
        void UpdateComplements();
        void UpdateBar();
        void EncodeSpeedBonus();

        void RemoveFromPieceMap(int theId);

        virtual bool WriteUReplayCmd(int theCmd);

        virtual void Init();
        virtual std::string GetSavedGameName();
        virtual bool AllowNoMoreMoves();
        virtual bool AllowSpeedBonus();

        // TODO: Implement

        virtual bool ForceSwaps();
        virtual bool CanPlay();

        // TODO: Implement

        virtual bool IsGameSuspended();
        virtual bool CanPiecesFall();
        virtual int GetTimeLimit();
        virtual int GetHintTime();

        // TODO: Implement

        virtual bool WantsHideOnPause();

        // TODO: Implement

        virtual bool WantsWholeGameReplay();
        virtual float GetGravityFactor();

        // TODO: Implement

        virtual float GetGameSpeed();

        // TODO: Implement

        virtual float GetModePointMultiplier();
        virtual SexyString GetTopWidgetButtonText();
        virtual bool WantColorCombos();
        virtual int WantExpandedTopWidget();
        virtual bool WantHyperMixers();

        // TODO: Implement

        virtual void NewGame();

        // TODO: Implement

        virtual void TallyPiece(Piece* thePiece);

        // TODO: Implement

        virtual void NewCombo();

        // TODO: Implement

        Points* AddPoints(int theX, int theY, int thePoints, Color theColor, uint theId, bool addtotube, bool usePointMultiplier, int theMoveCreditId);
        virtual int GetLevelPoints();

        // TODO: Implement

        virtual void GameOver(bool visible);
        virtual void SetupBackground(bool loadNext);

        // TODO: Implement

        virtual float GetAlpha();
        virtual float GetPieceAlpha();
        virtual void DeletePiece(Piece* thePiece);
        virtual bool IsGameIdle();

        // TODO: Implement

        virtual void ExamineBoard();
        virtual bool WantSpecialPiece(std::vector<Piece*>& thePieceVector);
        virtual void DropSpecialPiece(std::vector<Piece*>& thePieceVector);
        virtual bool PiecesDropped(std::vector<Piece*>& thePieceVector);
        virtual int GetTicksLeft();

        // TODO: Implement

        virtual bool TrySwap(Piece* theSelected, int theSwappedRow, int theSwappedCol, bool forceSwap, bool playerSwapped);
        virtual bool HasIllegalSet();
        virtual void ShowHint(bool fromButton);
        virtual void FillInBlanks(bool allowCascades);
        virtual void BlanksFilled();

        // TODO: Implement

        virtual void UpdateFalling();

        // TODO: Implement

        virtual void UpdateTooltip();
        virtual void UpdateGame();

        // TODO: Implement

        virtual void GameOverExit();
        virtual void DrawPieceShadow(Graphics* g, Piece* thePiece);
        virtual void DrawPiece(Graphics* g, Piece* thePiece, float theScale);
        void DrawPieces(Graphics* g, bool thePostFX);
        virtual void DrawFrame(Graphics* g);
        virtual void DrawBar(Graphics* g);
        virtual void DrawGameElements(Graphics* g);
        virtual void DrawSpeedBonus(Graphics* g);
        virtual void DrawTopWidget(Graphics* g);
        virtual void DrawSideUI(Graphics* g);
        virtual void DrawBottomWidget(Graphics* g);
        virtual void DrawTimer(Graphics* g);
        virtual void DisableUI(bool disabled);

        // TODO: Implement

        void Draw(Graphics *g) override;
        void DrawAll(ModalFlags *theFlags, Graphics *g) override;
        void Update() override;
    };
}
