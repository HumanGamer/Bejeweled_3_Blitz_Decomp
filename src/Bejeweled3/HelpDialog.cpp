#include "HelpDialog.h"

#include "Bej3App.h"
#include "Checkbox.h"
#include "Graphics.h"
#include "HyperlinkWidget.h"
#include "PopAnim.h"
#include "Profile.h"
#include "Resources.h"

using namespace Sexy;

HelpWindow::HelpWindow() = default;

HelpWindow::~HelpWindow()
{
    RemoveAllWidgets(true);
}

void HelpWindow::Update()
{
    Widget::Update();

    bool aHasUpdatedOther = false;
    for (size_t i = 0; i < mPopAnims.size(); i++)
    {
        // Skip the Flame Gem if a different animation was already updated
        if (!aHasUpdatedOther || mPopAnims[i] != POPANIM_HELP_FLAMEGEM)
        {
            mPopAnims[i]->Update();

            if (mPopAnims[i] != POPANIM_HELP_FLAMEGEM)
                aHasUpdatedOther = true;
        }
    }

    MarkDirty();
}

void HelpWindow::Draw(Graphics *g)
{
    // One column per animation
    int anXStep = mWidth / (mPopAnims.size() + 0.1f);

    for (int i = 0; i < mPopAnims.size(); i++)
    {
        int aWidth  = mPopAnims[i]->mAnimRect.mWidth;
        int aHeight = mPopAnims[i]->mAnimRect.mHeight;

        // Animation, clipped to its own rect
        g->PushState();
        g->Translate((i + 0.56f) * anXStep - S(aWidth / 2) + S(mXOfs[i]),
                     mHeight / 2 - S(30) - S(aHeight / 2));
        g->ClipRect(S(mPopAnims[i]->mAnimRect));
        mPopAnims[i]->Draw(g);
        g->ClearClipRect();
        g->PopState();

        // Glow frame, scaled to the animation's size
        Transform aTrans;
        aTrans.Scale((aWidth + 8) / 200.0f, (aHeight + 8) / 200.0f);
        g->DrawImageTransformF(IMAGE_DIALOG_HELP_GLOW, aTrans,
                               (i + 0.56f) * anXStep + S(mXOfs[i]),
                               mHeight / 2 - S(30));

        g->SetFont(FONT_DIALOG_SMALL_TEXT);
        g->SetColor(Color::White);

        if (!mHeaderText.empty())
            g->WriteString(mHeaderText, mWidth / 2, S(150));

        // Caption under the animation
        Rect aTextRect(
            (i + 0.63f) * anXStep - anXStep * mTextWidthScale[i] * 0.5f
                + S(-10) + S(mXOfs[i]),
            S(650),
            (anXStep - S(40)) * mTextWidthScale[i],
            S(200));

        g->WriteWordWrapped(aTextRect, mCaptions[i], -1, 0);
    }
}

void HelpWindow::SetVisible(bool isVisible)
{
    Widget::SetVisible(isVisible);

    for (size_t i = 0; i < mPopAnims.size(); i++)
    {
        mPopAnims[i]->ResetAnim();
        mPopAnims[i]->Play();
    }
}

HelpDialog::HelpDialog(bool showCheckbox)
    : Bej3Dialog(IMAGE_DIALOG_BACKGROUND, nullptr, DIALOG_HELP, true, _S("HOW TO PLAY"), _S(""), _S(""), BUTTONS_NONE)
{
    mAllowDrag = false;
    Resize(S(25), S(25), S(1550), S(1150));              // Dialog::Resize

    POPANIM_HELP_BOOSTBAR->Play();
    POPANIM_HELP_COIN->Play();
    POPANIM_HELP_FLAMEGEM->Play();
    POPANIM_HELP_SPEEDBONUS2->Play();
    POPANIM_HELP_MULTIPLIER->Play();
    POPANIM_HELP_SCRAMBLER->Play();
    POPANIM_HELP_SPEEDBONUS->Play();
    POPANIM_HELP_STARGEM->Play();
    POPANIM_HELP_SWAP3->Play();
    POPANIM_HELP_HYPERGEM->Play();

    mWindowRect.mX      = S(90);
    mWindowRect.mY      = S(130);
    mWindowRect.mWidth  = mWidth  - S(180);
    mWindowRect.mHeight = mHeight - S(270);

    for (int i = 0; i < 4; i++)
    {
        mHelpWindow[i] = new HelpWindow();
        mHelpWindow[i]->SetVisible(false);
        mHelpWindow[i]->Resize(mWindowRect);
        AddWidget(mHelpWindow[i]);
    }
    mHelpWindow[0]->SetVisible(true);

    // Page 0: basics
    HelpWindow* w = mHelpWindow[0];
    w->mHeaderText = L"You have ONE MINUTE to score as many points as possible.";

    w->mPopAnims.push_back(POPANIM_HELP_SWAP3);
    w->mXOfs.push_back(0);
    w->mTextWidthScale.push_back(1.0f);
    w->mCaptions.push_back(L"Swap adjacent gems to make rows of three.");

    w->mPopAnims.push_back(POPANIM_HELP_FLAMEGEM);
    w->mXOfs.push_back(0);
    w->mTextWidthScale.push_back(1.0f);
    w->mCaptions.push_back(L"Match 4 or more gems to create Special Gems.");

    w->mPopAnims.push_back(POPANIM_HELP_MULTIPLIER);
    w->mXOfs.push_back(0);
    w->mTextWidthScale.push_back(1.0f);
    w->mCaptions.push_back(L"Clear Multipliers to increase your score.");

    // Page 1: speed bonus
    w = mHelpWindow[1];
    w->mHeaderText = L"The Speed Bonus grants you additional points for every match.";

    w->mPopAnims.push_back(POPANIM_HELP_SPEEDBONUS2);
    w->mXOfs.push_back(0);
    w->mTextWidthScale.push_back(0.8f);
    w->mCaptions.push_back(L"Make matches quickly to activate and increase your Speed Bonus.");

    w->mPopAnims.push_back(POPANIM_HELP_SPEEDBONUS);
    w->mXOfs.push_back(0);
    w->mTextWidthScale.push_back(0.8f);
    w->mCaptions.push_back(L"At +1000, you unlock the Ignition Meter. Fill it to activate Blazing Speed!");

    // Page 2: special gems
    w = mHelpWindow[2];
    w->mHeaderText = L"Match 4 or more gems in one move to create Special Gems.";

    w->mPopAnims.push_back(POPANIM_HELP_FLAMEGEM);
    w->mXOfs.push_back(0);
    w->mTextWidthScale.push_back(1.0f);
    w->mCaptions.push_back(L"Match 4 gems in a row to create a Flame Gem.");

    w->mPopAnims.push_back(POPANIM_HELP_STARGEM);
    w->mXOfs.push_back(55);
    w->mTextWidthScale.push_back(1.25f);
    w->mCaptions.push_back(L"Match 5 gems in a T or L shape to create a Star Gem.");

    w->mPopAnims.push_back(POPANIM_HELP_HYPERGEM);
    w->mXOfs.push_back(40);
    w->mTextWidthScale.push_back(0.75f);
    w->mCaptions.push_back(L"Match 5 gems in a row to create a Hypercube.");

    // Page 3: coins and boosts
    w = mHelpWindow[3];
    w->mHeaderText = L"Boosts can be purchased with Coins you earn during the game.";

    w->mPopAnims.push_back(POPANIM_HELP_COIN);
    w->mXOfs.push_back(0);
    w->mTextWidthScale.push_back(1.0f);
    w->mCaptions.push_back(L"Collect Coins as you play! Bonus Coins are awarded at the end of the game.");

    w->mPopAnims.push_back(POPANIM_HELP_BOOSTBAR);
    w->mXOfs.push_back(-10);
    w->mTextWidthScale.push_back(1.0f);
    w->mCaptions.push_back(L"Each Boost lasts 3 games. Up to 3 Boosts can be active at the same time.");

    w->mPopAnims.push_back(POPANIM_HELP_SCRAMBLER);
    w->mXOfs.push_back(0);
    w->mTextWidthScale.push_back(1.0f);
    w->mCaptions.push_back(L"Boosts give you Special Gems and in-game powerups.");

    // Tabs, created right to left
    std::wstring aLabel[4] = { L"HOME", L"SPEED BONUS", L"SPECIAL GEMS", L"COINS & BOOSTS" };

    for (int i = 3; i >= 0; i--)
    {
        mTabButton[i] = NewButton(i, IMAGE_DIALOG_TAB->GetCelWidth(), this, IMAGE_DIALOG_TAB);
        mTabButton[i]->mDisabledRect = IMAGE_DIALOG_TAB->GetCelRect(2);
        mTabButton[i]->mDownRect     = IMAGE_DIALOG_TAB->GetCelRect(1);
        mTabButton[i]->mLabel        = aLabel[i];
        mTabButton[i]->mTextOffsetY  = S(-10);
        mTabButton[i]->Move(mWindowRect.mX + S(30) + i * S(310),
                            mWindowRect.mY + S(12));
    }
    mTabButton[0]->SetDisabled(true);
    mTabButton[0]->mTextOffsetY = 0;

    // Start / close button
    Bej3DialogButton* aButton = NewButton(1000, S(320), this, NULL);
    aButton->Move(mWidth / 2 - S(160), mHeight - S(130));

    mShowCheckbox = showCheckbox;
    aButton->mLabel = showCheckbox ? L"START GAME" : L"CLOSE";

    if (mShowCheckbox)
    {
        Checkbox* aCheckbox = new Checkbox(IMAGE_DIALOG_CHECKBOX_BLANK,
                                           IMAGE_DIALOG_CHECKBOX_CHECKED, 0, this);
        aCheckbox->Resize(S(1050), S(1040),
                          IMAGE_DIALOG_CHECKBOX_CHECKED->GetWidth(),
                          IMAGE_DIALOG_CHECKBOX_CHECKED->GetHeight());
        aCheckbox->mChecked = gApp->mProfile->HasClearedTutorial(Profile::TUTORIAL_BASICS);
        AddWidget(aCheckbox);
    }

    mPrevLink = new HyperlinkWidget(100, this);
    mPrevLink->SetFont(FONT_DIALOG_BUTTONS);
    mPrevLink->mLabel = L"< Prev";
    mPrevLink->mUnderlineSize = 0;
    mPrevLink->SetVisible(false);
    mPrevLink->Resize(S(100), S(940), S(160), S(50));
    AddWidget(mPrevLink);

    mNextLink = new HyperlinkWidget(101, this);
    mNextLink->SetFont(FONT_DIALOG_BUTTONS);
    mNextLink->mLabel = L"Next >";
    mNextLink->mUnderlineSize = 0;
    mNextLink->Resize(mWidth - S(260), S(940), S(160), S(50));
    AddWidget(mNextLink);

    mFirstDraw = true;
    mHasDrawn = false;
}

HelpDialog::~HelpDialog()
{
    RemoveAllWidgets(true);
}

void HelpDialog::Update()
{
    Bej3Dialog::Update();
    if (!mHasDrawn || mFirstDraw)
        gApp->ClearUpdateBacklog();

    mFirstDraw = !mHasDrawn;
}

void HelpDialog::Draw(Graphics *g)
{
    Dialog::Draw(g);

    if (mShowCheckbox)
    {
        g->SetFont(FONT_DIALOG_SMALL_TEXT);
        g->SetColor(Color::Black);
        g->DrawString(_S("Don't show this again"), S(1100), S(1070));
    }

    g->DrawImageBox(mWindowRect, IMAGE_DIALOG_BLACK_BOX);
    mHasDrawn = true;
}

void HelpDialog::ButtonDepress(int theId)
{
    Bej3Dialog::ButtonDepress(theId);

    // The current page is the tab that is disabled
    int aPage;
    for (aPage = 0; aPage < 4; aPage++)
    {
        if (mTabButton[aPage]->mDisabled)
            break;
    }

    if (theId == 100)           // mPrevLink
        aPage--;
    else if (theId == 101)      // mNextLink
        aPage++;
    else if (theId < 5)         // tab buttons use IDs 0-3
        aPage = theId;

    for (int i = 3; i >= 0; i--)
    {
        BringToFront(mTabButton[i]);

        if (i == aPage)
        {
            mTabButton[i]->SetDisabled(true);
            mTabButton[i]->mTextOffsetY = 0;
            mHelpWindow[i]->SetVisible(true);
        }
        else
        {
            mTabButton[i]->SetDisabled(false);
            mTabButton[i]->mTextOffsetY = S(-10);
            mHelpWindow[i]->SetVisible(false);
        }
    }

    BringToFront(mTabButton[aPage]);    // selected tab on top
    mPrevLink->SetVisible(aPage > 0);
    mNextLink->SetVisible(aPage < 3);
}

void HelpDialog::CheckboxChecked(int theId, bool checked)
{
    gApp->mProfile->SetTutorialCleared(Profile::TUTORIAL_BASICS, !gApp->mProfile->HasClearedTutorial(Profile::TUTORIAL_BASICS));
}
