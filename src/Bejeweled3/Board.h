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

    // One run of matching gems, built by Board::FindSets
    class MatchSet
    {
    public:
        std::vector<Piece*> mPieces;
        int mMatchId;
        int mMoveCreditId;
        int mExplosionCount;
    };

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

        // Widget overrides, in Widget's vtable order
        void RemovedFromManager(WidgetManager* theWidgetManager) override;
        void Update() override;
        void Draw(Graphics *g) override;
        void DrawAll(ModalFlags *theFlags, Graphics *g) override;
        void DrawOverlay(Graphics* g, int thePriority) override;
        void KeyChar(SexyChar theChar) override;
        void KeyDown(KeyCode theKeyCode) override;
        void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;
        void MouseUp(int x, int y) override;
        void MouseDrag(int x, int y) override;

        // Listener overrides
        void ButtonDepress(int theId) override;
        void DialogButtonDepress(int theDialogId, int theButtonId) override;
        void SliderVal(int theId, double theVal) override;

        // Board's own virtuals, in the order of the exe's vtable. Keep this order.
        // Those with inline bodies share folded stubs in the exe, so they have no symbol of their own there
        virtual bool WriteUReplayCmd(int theCmd);
        virtual void Init();
        virtual std::string GetSavedGameName();
        virtual bool AllowNoMoreMoves();
        virtual bool AllowSpeedBonus();
        virtual bool AllowPowerups() { return true; }
        virtual bool AllowLaserGems() { return true; }
        virtual bool AllowHints() { return true; }
        virtual bool HasLargeExplosions() { return false; }
        virtual bool ForceSwaps();
        virtual bool CanPlay();
        virtual bool IsGameSuspended();
        virtual bool CanPiecesFall();
        virtual int GetTimeLimit();
        virtual int GetHintTime();
        virtual bool WantsHideOnPause();
        virtual bool SupportsReplays() { return false; }
        virtual bool WantsWholeGameReplay();
        virtual float GetGravityFactor();
        virtual float GetSwapSpeed() { return (float)mSpeedModeFactor.GetOutVal(); }
        virtual float GetMatchSpeed();
        virtual float GetGameSpeed();
        virtual float GetSpeedModeFactorScale() { return 1.0f; }
        virtual float GetModePointMultiplier();
        virtual SexyString GetTopWidgetButtonText();
        virtual bool WantColorCombos();
        virtual int WantExpandedTopWidget();
        virtual bool WantHyperMixers();
        virtual bool WantBulgeCascades() { return true; }
        virtual bool WantsTutorial(int theTutorialFlag);
        virtual void NewGame();
        virtual void SaveGameExtra(Buffer& theBuffer) {}
        virtual void LoadGameExtra(const Buffer& theBuffer) {}
        virtual void TallyPiece(Piece* thePiece);
        virtual void DoComplement(int theComplementNum);
        virtual void NewCombo();
        virtual bool ComboProcess(int theColor);
        virtual void ComboFailed();
        virtual void ComboCompleted();
        virtual void DepositCoin();
        virtual void CoinBalanceChanged();
        virtual Points* AddPoints(int theX, int theY, int thePoints, Color theColor, uint theId, bool addtotube, bool usePointMultiplier, int theMoveCreditId);
        virtual int GetLevelPoints();
        virtual void LevelUp();
        virtual void HyperspaceHalfway();
        virtual void GameOver(bool visible);
        virtual void SetupBackground(bool loadNext);
        virtual void IncPointMult(Piece* thePiece);
        virtual float GetAlpha();
        virtual float GetPieceAlpha();
        virtual void DeletePiece(Piece* thePiece);
        virtual bool IsGameIdle();
        // MSVC lays out overloads in reverse, so keep these two in this order
        virtual void DoHypercube(Piece* thePiece, int theColor);
        virtual void DoHypercube(Piece* thePiece, Piece* theSwappedPiece);
        virtual void ExamineBoard();
        virtual bool WantSpecialPiece(std::vector<Piece*>& thePieceVector);
        virtual void DropSpecialPiece(std::vector<Piece*>& thePieceVector);
        virtual bool PiecesDropped(std::vector<Piece*>& thePieceVector);
        virtual int GetTicksLeft();
        virtual float GetLevelPct();
        virtual void SwapSucceeded(SwapData* theSwapData) {}
        virtual void SwapFailed(SwapData* theSwapData) {}
        virtual bool IsSwapLegal(Piece* theSelected, int theSwappedRow, int theSwappedCol);
        virtual bool TrySwap(Piece* theSelected, int theSwappedRow, int theSwappedCol, bool forceSwap, bool playerSwapped);
        virtual bool HasIllegalSet();
        virtual void ShowHint(bool fromButton);
        virtual void FillInBlanks(bool allowCascades);
        virtual void BlanksFilled();
        virtual bool MatchThree(Piece* thePiece) { return false; }
        virtual void EndSpeedBonus();
        virtual void ProcessMatches(std::vector<MatchSet> theMatches);
        virtual void UpdateFalling();
        virtual void CheckLevelBar();
        virtual void UpdateTooltip();
        virtual void UpdateGame();
        virtual void BackToMenu();
        virtual void GameOverExit();
        virtual void DrawPieceShadow(Graphics* g, Piece* thePiece);
        virtual void DrawPiece(Graphics* g, Piece* thePiece, float theScale);
        virtual void DrawFrame(Graphics* g);
        virtual void DrawBar(Graphics* g);
        virtual void DrawGameElements(Graphics* g);
        virtual void DrawSpeedBonus(Graphics* g);
        virtual void DrawTopWidget(Graphics* g);
        virtual void DrawSideUI(Graphics* g);
        virtual void DrawBottomWidget(Graphics* g);
        virtual void DrawTimer(Graphics* g);
        virtual void DisableUI(bool disabled);

        // Non-virtuals, in the order their code appears in the exe.
        // Functions that are only inlined sit next to their relatives.
        void ConfigureBarEmitter();
        float ReadDouble(const Buffer& theBuffer);
        void WriteCurvedVal(Buffer& theBuffer, const CurvedVal& theCurvedVal);
        void ReadCurvedVal(const Buffer& theBuffer, CurvedVal& theCurvedVal);
        bool SaveGame(Buffer& buffer);
        bool LoadGame(const Buffer& theBuffer, bool resetReplay);
        bool LoadGame();
        bool DeleteSavedGame();
        bool SaveGame();
        bool SaveQueuedMoves(Buffer& theBuffer, const QueuedMoveVector& theQueuedMoves);
        bool LoadQueuedMoves(const Buffer& theBuffer, QueuedMoveVector& theQueuedMoves);
        bool SaveReplayData(Buffer& theBuffer, const ReplayData& theReplayData);
        bool LoadReplayData(const Buffer& theBuffer, ReplayData& theReplayData);
        bool SaveReplay(ReplayData& theReplayData);
        void LoadReplay(const ReplayData& theReplayData);
        void SafeSaveGame(Buffer& theBuffer);
        void RewindToReplay(const ReplayData& theReplayData);
        void DoReplaySetup();
        void HideReplayWidget();
        bool LoadUReplay(const Buffer& theBuffer);
        bool SaveUReplay(Buffer& theBuffer);
        void TallyCoin(Piece* thePiece);
        void AddToStat(int theStatNum, int theNumber, int theMoveCreditId, bool addToProfile);
        void MaxStat(int theStatNum, int theNumber, int theMoveCreditId);
        int GetMoveStat(int theMoveCreditId, int theStatNum, int theDefault);
        int GetTotalMovesStat(int theStatNum);
        int GetMaxMovesStat(int theStatNum);
        void DoSpeedText(int theIndex);
        Points* DoAddPoints(int theX, int theY, int thePoints, Color theColor, uint theId, bool addtotube, bool usePointMultiplier, int theMoveCreditId);
        void RandomizeBoard(bool clearFlags);
        void HyperspaceDone();
        void Flamify(Piece* thePiece);
        void Hypercubeify(Piece* thePiece);
        void Laserify(Piece* thePiece);
        void Coinify(Piece* thePiece);
        void StartPieceEffect(Piece* thePiece);
        void StartLaserGemEffect(Piece* thePiece);
        void StartMultiplierGemEffect(Piece* thePiece);
        void StartHypercubeEffect(Piece* thePiece);
        void StartBoostGemEffect(Piece* thePiece);
        Piece* GetSelectedPiece();
        float DecodeX(short theX);
        float DecodeY(short theY);
        short EncodeX(float theX);
        short EncodeY(float theY);
        void EncodeSpeedBonus();
        uchar EncodePieceFlags(int thePieceFlags);
        int DecodePieceFlags(uchar theType);
        void EncodeLightningStorm(LightningStorm* theLightningStorm);
        void EncodePieceRef(Piece* thePiece);
        Piece* DecodePieceRef();
        int GetColX(int theCol);
        int GetRowY(int theRow);
        int GetBoardCenterX();
        int GetBoardCenterY();
        int GetColAt(int theX);
        int GetRowAt(int theY);
        Piece* GetPieceAtRowCol(int theRow, int theCol);
        Piece* GetPieceAt(int theX, int theY);
        Piece* GetPieceById(int theId);
        void RemoveFromPieceMap(int theId);
        bool IsPieceSwapping(Piece* piece, bool includeIgnored, bool onlyCheckForwardSwaps);
        bool IsPieceStill(Piece* thePiece);
        bool WillPieceBeStill(Piece* thePiece);
        bool CanBakeShadow(Piece* thePiece);
        bool IsBoardStill();
        int NumPiecesWithFlag(int theFlag);
        void ResolveMysteryGem();
        bool QueueSwap(Piece* theSelected, int theSwappedRow, int theSwappedCol, bool forceSwap = false, bool playerSwapped = true); // TODO: constant-folded bools
        void PushMoveData(Piece* theSelected, int theSwappedRow, int theSwappedCol);
        void BumpColumns(int theX, int theY, float thePower);
        void ExplodeAtHelper(int theX, int theY);
        void ExplodeAt(int theX, int theY);
        void SmallExplodeAt(Piece* thePiece, float theCenterX, float theCenterY, bool process = true, bool fromFlame = false); // TODO: constant-folded bools
        void UpdateLightning();
        int FindStormIdxFor(Piece* thePiece);
        void DrawLightning(Graphics* g);
        bool HasSet(Piece* theCheckPiece);
        bool TriggerSpecial(Piece* theSrc, Piece* thePiece);
        int FindSets(bool fromUpdateSwapping, Piece* thePiece1, Piece* thePiece2);
        bool FindMove(int* theCoords = nullptr, int theMoveNum = 0, bool horz = true, bool vert = true, bool reverse = false, Piece* theIncludePiece = nullptr); // TODO: most arguments were constant-folded
        void MatchMade(SwapData* theSwapData);
        void UpdateSpeedBonus();
        void DoGemCountPopup(int theCount);
        void DoCascadePopup(int theCount);
        void UpdateCountPopups();
        int CalcAwesomeness(int theMoveCreditId);
        void UpdateComplements();
        bool DecrementAllCounterGems(bool theUnknown = false); // TODO: constant-folded bool, name and value unknown
        void DecrementAllDoomGems(bool theUnknown = false); // TODO: constant-folded bool, name and value unknown
        void DeferTutorialDialog(int theTutorialFlag, Piece* thePiece);
        void CheckForTutorialDialogs();
        bool UpdateBulging();
        void FlipHeldSwaps();
        void UpdateSwapping();
        void UpdateBar();
        void UpdateMoveData();
        void UpdateReplay();
        void UpdatePoints();
        void DoUReplayUpdate();
        void DoUpdate();
        void DrawGemLighting(Graphics* g, Piece* thePiece, float theX, float theY, float theZ, float theBrightness,
                             float theFalloffFactor, float theFalloffBias);
        void DrawGemEffectsLighting(Graphics* g, Piece* thePiece);
        void DrawGemLightningLighting(Graphics* g, Piece* thePiece);
        void DrawGemSun(Graphics* g, Piece* thePiece);
        void DrawHypercube(Graphics* g, Piece* thePiece);
        void DrawDoomGem(Graphics* g, Piece* thePiece);
        void DrawCountPopups(Graphics* g);
        void DrawComplements(Graphics* g);
        void DrawPointMultiplier(Graphics* g, bool front);
        void DrawReplayOverlay(Graphics* g);
        void DrawAnnouncement(Graphics* g, const SexyString& theString, float theScale, float theAlpha);
        void DrawPieces(Graphics* g, bool thePostFX);
        void DrawIris(Graphics* g, int theCX, int theCY, float theAlpha, float theScale);
    };
}
