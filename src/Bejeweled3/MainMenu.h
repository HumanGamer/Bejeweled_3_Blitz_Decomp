#pragma once

#include <Common.h>
#include <Widget.h>
#include <Graphics.h>

#include "Bej3ButtonListener.h"
#include "CurvedVal.h"

namespace Sexy
{
    class CrystalBall;
    class RecordsScreen;
    class OptionsDialog;
    class Bej3ButtonWidget;
    class ButtonWidget;
    class Background;
    class Font;

    class PlayMenu; // TODO: Left over in Blitz? PlayMenu class doesn't exist...

    class MainMenu : public Widget, Bej3ButtonListener
    {
    public:
        Graphics3D::PerspectiveCamera mCamera;
        Graphics3D::PerspectiveCamera mButtonCamera;
        CurvedVal mRotation;
        CurvedVal mButtonRotationAdd;
        PlayMenu* mPlayMenu; // TODO: Left over in Blitz? PlayMenu class doesn't exist...
        CurvedVal mForeBlackAlpha;
        CurvedVal mBkgBlackAlpha;
        CurvedVal mBWPct;
        CurvedVal mLogoAlpha;
        CurvedVal mLoaderAlpha;
        CurvedVal mGeomGlowAlpha;
        CurvedVal mCrystalAppearAlpha;
        CurvedVal mTitleAlpha;
        CurvedVal mOfflineUIAlpha;
        CurvedVal mUnderLoginUIAlpha;
        CurvedVal mTipTextAlpha;
        Background* mBackground;
        Background* mPlayBackground;
        CrystalBall* mPlayCrystalBall;
        CrystalBall* mLeftButton;
        CrystalBall* mRightButton;
        Bej3ButtonWidget* mHelpButton;
        Bej3ButtonWidget* mQuitButton;
        ButtonWidget* mUserButton;
        Bej3ButtonWidget* mFacebookButton;
#ifndef BEJ_BLITZ_109_7400
        Bej3ButtonWidget* mBoostButton;
#endif
        Bej3ButtonWidget* mLogoutButton;
        Font* mUserNameFont;
        OptionsDialog* mOptionsDialog;
        RecordsScreen* mRecordsScreen;
        float mDispLoadPct;
        bool mLoaded;
        bool mSwitchedMusic;
        bool mFinishedLoadSequence;
        float mHighestVirtFPS;
        bool mWantsLoginScreen;
        bool mWantsCloseBrowser;
#ifdef BEJ_BLITZ_109_7400
        bool mBoostUIDialogLogin;
#endif
        bool mFirstRotate;
        bool mFirstLoginRotate;

    public:
        MainMenu();
        virtual ~MainMenu();

        void ResizeButtons();

        void SetupBackground();

        void Update() override;
        void Draw(Graphics *g) override;

        Bej3ButtonWidget* NewButton(Image* theImage, int theId, ButtonListener* theListener);

        void StartGame();

        void ButtonDepress(int theId) override;

        void DrawAll(ModalFlags *theFlags, Graphics *g) override;
    };
}
