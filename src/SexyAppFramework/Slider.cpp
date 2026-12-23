#include "Slider.h"

using namespace Sexy;

Slider::Slider(Image* theTrackImage, Image* theThumbImage, int theId, SliderListener* theListener) :
    mTrackImage(theTrackImage),
    mThumbImage(theThumbImage),
    mId(theId),
    mListener(theListener),
    mVal(0.0)
{
    mDragging = false;
    mHorizontal = true;
    mRelX = mRelY = 0;
}
