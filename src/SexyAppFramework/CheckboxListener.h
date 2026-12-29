#pragma once

#include <Common.h>
#include <Widget.h>

namespace Sexy
{
    class CheckboxListener
    {
    public:
        virtual void CheckboxChecked(int theId, bool checked) {}
    };
}
