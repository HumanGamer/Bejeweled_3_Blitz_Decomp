#pragma once

#include "Common.h"

namespace Sexy
{
    class PIEffect;
    class Color;
    class PATransform;
    class Graphics;
    struct PAObjectInst;
    class PASpriteInst;

    class PopAnimListener
    {
    public:
        virtual void PopAnimPlaySample(const std::string& theName, int thePan, double theVolume, double theSteps) {}
        virtual PIEffect* PopAnimLoadParticleEffect(const std::string& theName) { return nullptr; }
        virtual bool PopAnimObjectPredraw(int theId, Graphics* g, PASpriteInst* theSpriteInst, PAObjectInst* theObjectInst, PATransform* theTransform, const Color& theColor) { return false; }
        virtual bool PopAnimObjectPostdraw(int theId, Graphics* g, PASpriteInst* theSpriteInst, PAObjectInst* theObjectInst, PATransform* theTransform, const Color& theColor) { return false; }
        virtual void PopAnimStopped(int theId) {}
        virtual bool PopAnimCommand(int theId, PASpriteInst* theSpriteInst, const std::string& theCommand, const std::string& theParam) { PopAnimCommand(theId, theCommand, theParam); return false; }
        virtual void PopAnimCommand(int theId, const std::string& theCommand, const std::string& theParam) {}
    };
}
