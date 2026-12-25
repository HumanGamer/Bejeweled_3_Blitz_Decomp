#pragma once

#include <Common.h>
#include <Color.h>

namespace Sexy
{
    class ColorCycle
    {
    public:
        Color mColor;
        float mCyclePos;
        float mSpeed;
        float mBrightness;
        float mAlpha;
        bool mLooping;
        std::vector<Color> mCycleColors;

        static int gNumCycleColors;

    public:
        ColorCycle(const ColorCycle& theColorCycle);
        ColorCycle();
        ~ColorCycle();

        void SetSpeed(float theSpeed) { mSpeed = theSpeed; }
        void Update();
        Color GetColor() const { return mColor; }
        void SetPosition(float thePos);
        void SetBrightness(float theBrightness) { mBrightness = theBrightness; }
        void Restart();
        void ClearColors() { mCycleColors.clear(); }
        void PushColor(Color theColor) { mCycleColors.push_back(theColor); }

        operator Color*();
        ColorCycle& operator=(const ColorCycle& theColorCycle);
    };
}
