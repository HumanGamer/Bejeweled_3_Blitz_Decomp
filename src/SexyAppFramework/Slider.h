#pragma once

#include "Common.h"
#include "Widget.h"

namespace Sexy
{
    class Image;
    class SliderListener;

    class Slider : public Widget
    {
    public:
        SliderListener* mListener;
        double mVal;
        int mId;
        Image* mTrackImage;
        Image* mThumbImage;

        bool mDragging;
        int mRelX;
        int mRelY;

        bool mHorizontal;

    public:
        Slider(Image* theTrackImage, Image* theThumbImage, int theId, SliderListener* theListener);
        // TODO: Implement
    };
}
