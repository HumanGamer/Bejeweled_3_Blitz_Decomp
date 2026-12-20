#pragma once

#include <Common.h>

#include "Bej3ButtonListener.h"
#include "Widget.h"

namespace Sexy
{
    class ButtonWidget;

    typedef std::vector<ButtonWidget*> WidgetVector;

    // TODO: Stripped entirely from Bejeweled Blitz, only the PDB shows it
    class Menu : public Widget, Bej3ButtonListener
    {
    public:
        ButtonWidget *mClassicButton;
        ButtonWidget *mBlitz1Button;
        ButtonWidget *mFacebookButton;
        ButtonWidget *mBlitz2Button;
        ButtonWidget *mZenButton;
        ButtonWidget *mQuitButton;
        ButtonWidget *mQuestModeButton;
        ButtonWidget *mSecretModeButton;
        WidgetVector mQuestButton;

    public:
        Menu();
        Menu(const Menu& theMenu);
        ~Menu() override;

        void Resize(const Rect &theRect) override;
        void Draw(Graphics *g) override;
        void ButtonDepress(int theId) override;

        Menu& operator=(const Menu& theMenu);
    };
}
