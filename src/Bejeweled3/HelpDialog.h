#pragma once

#include <Common.h>

#include "Bej3Dialog.h"
#include "CheckboxListener.h"

namespace Sexy
{
    class HelpWindow;
    class HyperlinkWidget;

    class HelpDialog : public Bej3Dialog, CheckboxListener
    {
    public:
        Rect mWindowRect;
        Bej3DialogButton *mTabButton[4];
        HelpWindow* mHelpWindow[4];
        bool mShowCheckbox;
        HyperlinkWidget* mPrevLink;
        HyperlinkWidget* mNextLink;
        bool mHasDrawn;
        bool mFirstDraw;

    public:
        HelpDialog(bool showCheckbox);
    };
}
