#pragma once

#include "Common.h"

namespace Sexy
{
    class Color;
    class PATransform;
    class Graphics;
    struct PAObjectInst;
    class PASpriteInst;

    class PopAnimListener
    {
    public:
        // TODO: Implement

        virtual bool PopAnimObjectPredraw(int theId, Graphics* g, PASpriteInst* theSpriteInst, PAObjectInst* theObjectInst, PATransform* theTransform, const Color& theColor) { return false; }
        virtual bool PopAnimObjectPostdraw(int theId, Graphics* g, PASpriteInst* theSpriteInst, PAObjectInst* theObjectInst, PATransform* theTransform, const Color& theColor) { return false; }

        // TODO: Implement
    };
}
