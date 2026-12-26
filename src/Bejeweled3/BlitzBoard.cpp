#include "BlitzBoard.h"

#include "Bej3App.h"
#include "Bej3Button.h"
#include "Effects.h"
#include "FacebookWidget.h"
#include "Profile.h"
#include "Resources.h"
#include "WidgetManager.h"

using namespace Sexy;

BlitzBoard::BlitzBoard(int theMinutes)
{
    mMinutes = theMinutes;
    mBoostsEnabled = 0;

    for (int i = 0; i < NUM_BOOSTS; i++)
    {
        mCurBoostCounts[i] = gApp->mFacebookWidget->mLoggedIn
            ? gApp->mFacebookWidget->mBoostCounts[i]
            : gApp->mProfile->mOfflineBoostCounts[i];
        if (mCurBoostCounts[i] > 0)
            mBoostsEnabled |= 1 << i;
    }

    mIsFirstDrop = true;
    mBoostsUsed = 0;
    mBestScore = 0;
    mFrozen = false;
    mScrambleDelayTicks = 0;
    mCountUnder = 0;
    mNumLastMoves = 0;
    mCoinDelay = 0;
    mLastCoinDrop = 0;
    mPrevSpeedBonusPoints = 0;

    for (int i = 0; i < 14; i++)
    {
        mPointsBreakdown[i] = 0;
        mSpeedBonusBreakdown[i] = 0;
    }

    if (gApp->mFacebookWidget->mLoggedIn)
        mBestScore = gApp->mFacebookWidget->mMyHighScore != -1 ? gApp->mFacebookWidget->mMyHighScore : 0;
    else
        mBestScore = gApp->mProfile->mStats[Profile::STAT_BLITZ_BEST_SCORE];

    mBackground = nullptr;

    // Hint button
    mHintButton = new Bej3Button(0, this);
    mHintButton->Resize(TRect<int>(S(ImgXOfs(IMAGE_INGAMEUI_HINT_BUTTON_BLITZ_ID) - 160),
                                   S(ImgYOfs(IMAGE_INGAMEUI_HINT_BUTTON_BLITZ_ID)),
                                   IMAGE_INGAMEUI_HINT_BUTTON_BLITZ->GetCelWidth(),
                                   IMAGE_INGAMEUI_HINT_BUTTON_BLITZ->GetCelHeight()));
    mHintButton->mButtonImage = IMAGE_INGAMEUI_HINT_BUTTON_BLITZ;
    mHintButton->mNormalRect = IMAGE_INGAMEUI_HINT_BUTTON_BLITZ->GetCelRect(0);
    mHintButton->mOverImage = IMAGE_INGAMEUI_HINT_BUTTON_BLITZ;
    mHintButton->mOverRect = IMAGE_INGAMEUI_HINT_BUTTON_BLITZ->GetCelRect(1);
    mHintButton->mDownImage = IMAGE_INGAMEUI_HINT_BUTTON_BLITZ;
    mHintButton->mDownRect = IMAGE_INGAMEUI_HINT_BUTTON_BLITZ->GetCelRect(2);
    mHintButton->mHasAlpha = true;
    mHintButton->mDoFinger = true;
    mHintButton->mOverAlphaSpeed = 0.1;
    mHintButton->mOverAlphaFadeInSpeed = 0.2;
    mHintButton->mWidgetFlagsMod.mRemoveFlags |= WIDGETFLAGS_DRAW;
    mHintButton->SetDisabled(true);
    AddWidget(mHintButton);

    // Menu button
    mMenuButton = new Bej3Button(1, this);
    mMenuButton->Resize(TRect<int>(S(ImgXOfs(IMAGE_INGAMEUI_MENU_BUTTON_BLITZ_ID) - 160),
                                   S(ImgYOfs(IMAGE_INGAMEUI_MENU_BUTTON_BLITZ_ID)),
                                   IMAGE_INGAMEUI_MENU_BUTTON_BLITZ->GetCelWidth(),
                                   IMAGE_INGAMEUI_MENU_BUTTON_BLITZ->GetCelHeight()));
    mMenuButton->mButtonImage = IMAGE_INGAMEUI_MENU_BUTTON_BLITZ;
    mMenuButton->mNormalRect = IMAGE_INGAMEUI_MENU_BUTTON_BLITZ->GetCelRect(0);
    mMenuButton->mOverImage = IMAGE_INGAMEUI_MENU_BUTTON_BLITZ;
    mMenuButton->mOverRect = IMAGE_INGAMEUI_MENU_BUTTON_BLITZ->GetCelRect(1);
    mMenuButton->mDownImage = IMAGE_INGAMEUI_MENU_BUTTON_BLITZ;
    mMenuButton->mDownRect = IMAGE_INGAMEUI_MENU_BUTTON_BLITZ->GetCelRect(2);
    mMenuButton->mHasAlpha = true;
    mMenuButton->mDoFinger = true;
    mMenuButton->mOverAlphaSpeed = 0.1;
    mMenuButton->mOverAlphaFadeInSpeed = 0.2;
    mMenuButton->mWidgetFlagsMod.mRemoveFlags |= WIDGETFLAGS_DRAW;
    mMenuButton->SetDisabled(true);
    AddWidget(mMenuButton);

    // Reset button
    mResetButton = new Bej3Button(2, this);
    mResetButton->Resize(TRect<int>(S(ImgXOfs(IMAGE_INGAMEUI_RESET_BUTTON_BLITZ_ID) - 160),
                                    S(ImgYOfs(IMAGE_INGAMEUI_RESET_BUTTON_BLITZ_ID)),
                                    IMAGE_INGAMEUI_RESET_BUTTON_BLITZ->GetCelWidth(),
                                    IMAGE_INGAMEUI_RESET_BUTTON_BLITZ->GetCelHeight()));
    mResetButton->mButtonImage = IMAGE_INGAMEUI_RESET_BUTTON_BLITZ;
    mResetButton->mNormalRect = IMAGE_INGAMEUI_RESET_BUTTON_BLITZ->GetCelRect(0);
    mResetButton->mOverImage = IMAGE_INGAMEUI_RESET_BUTTON_BLITZ;
    mResetButton->mOverRect = IMAGE_INGAMEUI_RESET_BUTTON_BLITZ->GetCelRect(1);
    mResetButton->mDownImage = IMAGE_INGAMEUI_RESET_BUTTON_BLITZ;
    mResetButton->mDownRect = IMAGE_INGAMEUI_RESET_BUTTON_BLITZ->GetCelRect(2);
    mResetButton->mHasAlpha = true;
    mResetButton->mDoFinger = true;
    mResetButton->mOverAlphaSpeed = 0.1;
    mResetButton->mOverAlphaFadeInSpeed = 0.2;
    mResetButton->mWidgetFlagsMod.mRemoveFlags |= WIDGETFLAGS_DRAW;
    mResetButton->SetDisabled(true);
    AddWidget(mResetButton);

    mReplayButton = nullptr;

    mCoinFXMgr = new EffectsManager(this);
    mCoinFXMgr->Resize(0, 0, gApp->mWidth, gApp->mHeight);

    mSlotsCoinNum = 0.0f;
    mReadyForStatsDisplay = false;
    mDidStatsDisplay = false;
    mDidHint = false;
    mMadeMistake = false;
    mPostCoinCounter = 0;
    mSlotsCoinsAwarded = 0;
    mDoRankUp = false;
    mDoBadgeAward = false;
    mBadgeManager = nullptr;
}

BlitzBoard::~BlitzBoard()
{
    gApp->KillDialog(DIALOG_RANKBAR);

    delete mBadgeManager->mBadge;
}

void BlitzBoard::SetupBackground(bool loadNext)
{
    if (mBackground == nullptr)
    {
        SexyString aPath = _S("images\\1200\\backgrounds\\blitz\\blitz.pam");

        mBackground = new Background(aPath, false, true);
        mBackground->mZOrder = -1;
        mBackground->Resize(S(-160), 0, S(1920), S(1200));
        gApp->mWidgetManager->AddWidget(mBackground);
    }
}

void BlitzBoard::DisableUI(bool disabled)
{
    Board::DisableUI(disabled);

    mResetButton->SetDisabled(disabled);
}

void BlitzBoard::DrawTopWidget(Graphics *g)
{
    g->PushState();
    g->Translate(mSlideUIPct.GetOutVal() * S(-700), 0);
    Board::DrawTopWidget(g);

    if (mBoostsEnabled)
    {
        // TODO: Implement
    }

    g->PopState();
}

void BlitzBoard::DrawBottomWidget(Graphics *g)
{
    g->PushState();

    g->Translate(mSlideUIPct.GetOutVal() * S(-700), 0);
    int x = ImgXOfs(IMAGE_INGAMEUI_BOTTOM_WIDGET_BLITZ_ID);
    int y = ImgYOfs(IMAGE_INGAMEUI_BOTTOM_WIDGET_BLITZ_ID);
    g->DrawImage(IMAGE_INGAMEUI_BOTTOM_WIDGET_BLITZ, S(x - 160), S(y));

    g->PushState();
    g->Translate(mHintButton->mX, mHintButton->mY);
    mHintButton->Draw(g);
    g->PopState();

    g->PushState();
    g->Translate(mMenuButton->mX, mMenuButton->mY);
    mMenuButton->Draw(g);
    g->PopState();

    if (mResetButton != nullptr)
    {
        g->PushState();
        g->Translate(mResetButton->mX, mResetButton->mY);
        mResetButton->Draw(g);
        g->PopState();
    }

    g->PopState();
}

void BlitzBoard::Draw(Graphics *g)
{
    if (mSlideUIPct.GetOutVal() < 1.0 || mGameOverCount <= 0)
    {
        Board::Draw(g);
        DrawGameElements(g);
    }
    else
    {
        DeferOverlay();
    }
}

void BlitzBoard::DrawAll(ModalFlags *theFlags, Graphics *g)
{
    Board::DrawAll(theFlags, g);
    if (mPostCoinCounter >= 210 && !mIsWholeGameReplay)
        mReadyForStatsDisplay = true;
}
