#include "ColorCycle.h"

#include "Board.h"

using namespace Sexy;

static Color gCycleColors[6] =
{
    Color(255, 0, 0),    // red      (0x78F968)
    Color(255, 255, 0),  // yellow   (0x78F978)
    Color(0, 255, 0),    // green    (0x78F988)
    Color(0, 255, 255),  // cyan     (0x78F998)
    Color(0, 0, 255),    // blue     (0x78F9A8)
    Color(255, 0, 255)   // magenta  (0x78F9B8)
};

int ColorCycle::gNumCycleColors = 6;

ColorCycle::ColorCycle(const ColorCycle &theColorCycle)
{
    // TODO: Implement
}

ColorCycle::ColorCycle()
{
    for (int i = 0; i < 6; i++)
        mCycleColors.push_back(gCycleColors[i]);

    mLooping = true;
    mBrightness = 0.0f;
    mAlpha = 1.0f;
    mSpeed = 1.0f;
    mCyclePos = 0.0f;
}

ColorCycle::~ColorCycle() = default;

void ColorCycle::Update()
{
    // TODO: Implement
}

void ColorCycle::SetPosition(float thePos)
{
    // TODO: Implement
}

void ColorCycle::Restart()
{
    // TODO: Implement
}

ColorCycle::operator Color *()
{
    // TODO: Implement
    return nullptr;
}

ColorCycle &ColorCycle::operator=(const ColorCycle &theColorCycle)
{
    // TODO: Implement
    return *this;
}
