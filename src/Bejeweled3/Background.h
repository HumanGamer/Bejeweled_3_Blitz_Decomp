#pragma once

#include <Common.h>
#include <Widget.h>
#include <PopAnimListener.h>

namespace Sexy
{
    class Background : public Widget, PopAnimListener
    {
    public:
        // TODO: Implement

        bool mKeepFlatImage;

        // TODO: Implement

    public:
        Background(const SexyString& thePath, bool wantFlatImage, bool wantAnim);
        virtual ~Background();

    };
}
