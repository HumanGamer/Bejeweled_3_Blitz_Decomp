#pragma once

#include <Common.h>

#include "Bej3ButtonListener.h"
#include "Widget.h"

namespace Sexy
{
    class ButtonWidget;

    typedef std::vector<ButtonWidget*> WidgetVector;

    // TODO: What is this doing in Blitz?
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
    };
}
