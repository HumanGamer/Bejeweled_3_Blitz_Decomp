#pragma once

#include "Common.h"

// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

namespace Sexy
{

#pragma pack(push,1)
    struct SexyRGBA {unsigned char b,g,r,a;};
#pragma pack(pop)

    class Color
    {
    public:
        int mRed;
        int mGreen;
        int mBlue;
        int mAlpha;

        static Color Black;
        static Color White;

    public:
        Color();
        Color(int theColor);
        Color(int theColor, int theAlpha);
        Color(int theRed, int theGreen, int theBlue);
        Color(int theRed, int theGreen, int theBlue, int theAlpha);
        Color(const SexyRGBA &theColor);
        Color(const uchar* theElements);
        Color(const int* theElements);

        int						GetRed() const;
        int						GetGreen() const;
        int						GetBlue() const;
        int						GetAlpha() const;
        ulong					ToInt() const;
        SexyRGBA				ToRGBA() const;

        int&					operator[](int theIdx);
        int						operator[](int theIdx) const;

        Color operator*(float theAlphaMult) const;

        static Color FAlpha(float theAlpha);
        static Color FromInt(ulong theColor);
    };

    bool operator==(const Color& theColor1, const Color& theColor2);
    bool operator!=(const Color& theColor1, const Color& theColor2);
}
