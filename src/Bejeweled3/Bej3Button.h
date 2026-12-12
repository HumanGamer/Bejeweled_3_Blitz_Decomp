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
        // TODO: Implement
    };
}
