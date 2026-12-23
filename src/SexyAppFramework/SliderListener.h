#pragma once

#include <Common.h>
#include <Widget.h>

namespace Sexy
{
    class SliderListener
    {
    public:
        virtual void SliderVal(int theId, double theVal) {}
        virtual void SliderReleased(int theId, double theVal) {}
    };
}
