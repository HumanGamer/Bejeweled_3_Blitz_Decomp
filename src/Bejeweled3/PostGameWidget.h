#pragma once

#include <Common.h>
#include <Widget.h>

#include <ButtonListener.h>

#include "CurvedVal.h"

namespace Sexy
{
    class OfflineEndGameStatsWidget;
    class Bej3DialogButton;

    class OfflineEndGameStatsWidget : public Widget
    {
    public:
        CurvedVal mAlpha;
        // TODO: Implement
    };

    class PostGameWidget : public Widget, ButtonListener
    {
    public:
        Bej3DialogButton* mPostGameButton[3];
        Bej3DialogButton* mLoginButton;
        CurvedVal mPostGameButtonPct;
        OfflineEndGameStatsWidget* mOfflineStatsWidget;
        bool mIsOnline;

    public:
        // TODO: Implement
    };
}
