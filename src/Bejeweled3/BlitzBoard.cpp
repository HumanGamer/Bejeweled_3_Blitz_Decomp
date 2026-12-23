#include "BlitzBoard.h"

#include "Bej3App.h"
#include "WidgetManager.h"

using namespace Sexy;

BlitzBoard::BlitzBoard(int theMinutes)
{
    // TODO: Implement
    mMinutes = theMinutes;
    // TODO: Implement
}

BlitzBoard::~BlitzBoard()
{
    gApp->KillDialog(DIALOG_RANKBAR);

    // TODO: Implement
    //delete mBadgeManager->mBadge;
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
