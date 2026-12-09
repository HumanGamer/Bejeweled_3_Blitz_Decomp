#pragma once

#include <Common.h>
#include <Widget.h>

namespace Sexy
{
    class ButtonListener;

    class ButtonWidget : public Widget
    {
    public:
        // TODO: Implement

        bool mBtnNoDraw;

        // TODO: Implement

    public:
        ButtonWidget(int theId, ButtonListener* listener);
        ~ButtonWidget() override;
    };
}
