#include "MainMenu.h"

#include "Background.h"
#include "Bej3App.h"
#include "WidgetManager.h"

namespace Sexy
{
    class Font;
    class Background;
}

using namespace Sexy;

MainMenu::MainMenu()
{
    mHighestVirtFPS = 0.0f;
    mBackground = nullptr;
    mClip = false;
    mHasAlpha = true;

    // TODO: Implement

    mLoaded = false;
    mSwitchedMusic = false;
    mDispLoadPct = 0.0f;

    // TODO: Implement

    mPlayBackground = nullptr;
    mFinishedLoadSequence = false;
    mWantsLoginScreen = false;
    mWantsCloseBrowser = false;
    mFirstRotate = true;
    mFirstLoginRotate = true;

    SetupBackground();

    // TODO: Implement
}

MainMenu::~MainMenu()
{
    // TODO: Implement
}

void MainMenu::ResizeButtons()
{
    // TODO: Implement
}

void MainMenu::SetupBackground()
{
    if (gApp->Is3DAccelerated())
    {
        mBackground = new Background(_S("images\\1200\\backgrounds\\main_menu\\main_menu.pam"), false, true);
        mBackground->mExtraImgScale = 0.5;
    }
    else
    {
        mBackground = new Background(_S("images\\NonResize\\2donly\\mainmenu\\background"), false, true);
        mBackground->mClip = false;
        gApp->mWidgetManager->AddWidget(mBackground);
    }

    mBackground->mZOrder = -1;

    // TODO: Implement
}

void MainMenu::Draw(Graphics *g)
{
    // TODO: Implement
}
