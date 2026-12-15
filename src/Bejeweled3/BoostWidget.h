#pragma once

#include <Common.h>
#include <Widget.h>

#include "Bej3App.h"
#include "Bej3ButtonListener.h"
#include "CurvedVal.h"

namespace Sexy
{
    class ButtonWidget;

    class BoostWidget : public Widget, Bej3ButtonListener
    {
    public:
        std::vector<ButtonWidget*> mButtons;
        CurvedVal mAlpha;
        CurvedVal mAppearPct;
        CurvedVal mCoinSlotPct;
        CurvedVal mYOffset;
        int mDestY;
        bool mSlideIn;
        ButtonWidget* mBuyCoinsButton;
        int mBoostExchanges[NUM_BOOSTS];
        int mCoinDelta;

    public:
        BoostWidget(bool slideIn);
        // TODO: Implement

        void CommitChanges();
    };
}
