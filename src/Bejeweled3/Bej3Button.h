#pragma once

#include <Common.h>

#include "ButtonWidget.h"
#include "DialogListener.h"

namespace Sexy
{
    class Bej3ButtonWidget : public ButtonWidget, DialogListener
    {
    public:
        float mAlpha;

    public:
        Bej3ButtonWidget(int theId, ButtonListener* listener);

        void DrawAll(ModalFlags *theFlags, Graphics *g) override;
    };

    class Bej3Button : public ButtonWidget
    {
    public:
        Bej3Button(int theId, ButtonListener* listener) : ButtonWidget(theId, listener) {}
    };
}
