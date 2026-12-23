#pragma once

#include "Color.h"
#include "Common.h"
#include "ImageFont.h"
#include "SexyMatrix.h"

namespace Sexy
{
    class PIEffect
    {
    public:
        // TODO: Implement

        bool mHasEmitterTransform;
        bool mHasDrawTransform;
        bool mDrawTransformSimple;
        int mCurNumParticles;
        int mCurNumEmitters;
        int mLastDrawnPixelCount;
        float mAnimSpeed;
        Color mColor;
        bool mDebug;
        bool mDrawBlockers;
        bool mEmitAfterTimeline;
        IntVector mRandSeeds;
        bool mWantsSRand;
        SexyTransform2D mDrawTransform;
        SexyTransform2D mEmitterTransform;

    public:
        PIEffect();
        PIEffect(const PIEffect& thePIEffect);
        ~PIEffect();

        // TODO: Implement

        PIEffect* Duplicate();

        // TODO: Implement

        bool IsActive();

        void Update();
        void Draw(Graphics* g);
    };
}
