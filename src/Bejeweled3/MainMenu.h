#pragma once

#include <Common.h>
#include <Widget.h>

#include "Bej3ButtonListener.h"

namespace Sexy
{
    class Background;
    class Font;

    class MainMenu : public Widget, Bej3ButtonListener
    {
    public:
        // TODO: Implement

        Background* mBackground;
        Background* mPlayBackground;

        // TODO: Implement

        Font* mUserNameFont;

        // TODO: Implement

        float mDispLoadPct;
        bool mLoaded;
        bool mSwitchedMusic;
        bool mFinishedLoadSequence;
        float mHighestVirtFPS;
        bool mWantsLoginScreen;
        bool mWantsCloseBrowser;
        bool mFirstRotate;
        bool mFirstLoginRotate;

    public:
        MainMenu();
        virtual ~MainMenu();

        void ResizeButtons();

        void SetupBackground();

        void Draw(Graphics *g) override;

        // TODO: Implement
    };
}
