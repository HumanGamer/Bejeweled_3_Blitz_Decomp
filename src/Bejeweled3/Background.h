#pragma once

#include <Common.h>
#include <Widget.h>
#include <PopAnimListener.h>

#include "SharedImage.h"

namespace Sexy
{
    class Background : public Widget, PopAnimListener
    {
    public:
        // TODO: Implement

        bool mAnimActive;
        bool mWantAnim;
        bool mKeepFlatImage;
        double mExtraImgScale;
        int mStage;

        // TODO: Implement

    public:
        Background(const SexyString& thePath, bool keepFlatImage = false, bool wantAnim = true);
        virtual ~Background();

        SharedImageRef GetBackgroundImage(bool wait = true);

    };
}
