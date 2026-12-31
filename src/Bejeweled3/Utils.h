#pragma once
#include "Graphics.h"
#include "ImageFont.h"

namespace Sexy
{
    float GetRandFloat();

    class Utils
    {
    public:
        enum
        {
            JUST_CENTERX = 0x1,
            JUST_CENTERY = 0x2,
            JUST_BOTTOM = 0x4,
            JUST_TOP = 0x8,
            JUST_RIGHT = 0x10,
            JUST_LEFT = 0x20,
        };

        static void SetFontLayerColor(ImageFont *theFont, std::string theName, Color theColor);
        static void SetFontLayerColor(Sexy::ImageFont* theFont, int theLayer, Sexy::Color theColor);

        static void PushScale(Graphics* g, float theScaleX, float theScaleY, float theOrigX, float theOrigY);
        static void PopScale(Graphics* g); // NOTE: inlined in Bejeweled Blitz

        static Color ColorLerp(Color theColor1, Color theColor2, float theT);

        static void DrawImageCentered(Graphics* g, Image* theImage, float theX, float theY, int theJust, float theScaleX, float theScaleY);
        static void MyDrawImageRotated(Graphics* g, Image* theImage, const Rect& theSrcRect, float theX, float theY, double theRot, float theScaleX, float theScaleY);
        static void MyDrawImageRotated(Graphics* g, Image* theImage, float theX, float theY, double theRot, float theScaleX, float theScaleY);
        // TODO: Implement
    };
}
