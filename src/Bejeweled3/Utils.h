#pragma once
#include "Graphics.h"
#include "ImageFont.h"

namespace Sexy
{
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

        static void SetFontLayerColor(ImageFont* font, std::string layerName, Color color);
        static void SetFontLayerColor(ImageFont* font, Color color);

        static void PushScale(Graphics* g, float theScaleX, float theScaleY, float theOrigX, float theOrigY);
        static void PopScale(Graphics* g); // NOTE: inlined in Bejeweled Blitz

        // TODO: Implement
    };
}
