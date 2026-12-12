#pragma once

#include "ButtonListener.h"
#include "Common.h"
#include "Widget.h"

namespace Sexy
{
    class Dialog : public Widget, public ButtonListener
    {
    public:
        enum
        {
            BUTTONS_NONE,
            BUTTONS_YES_NO,
            BUTTONS_OK_CANCEL,
            BUTTONS_FOOTER,
        };
        // TODO: Implement
    };
}
