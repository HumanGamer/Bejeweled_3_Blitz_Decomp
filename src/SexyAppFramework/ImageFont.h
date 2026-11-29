#pragma once

#include "Common.h"
#include "Font.h"
#include "SexyAppBase.h"

namespace Sexy
{
    class FontData;

    class ActiveFontLayer
    {
    public:
        // TODO: Implement
    };

    typedef std::list<ActiveFontLayer> ActiveFontLayerList;

    class ImageFont : public Font
    {
    public:
        FontData* mFontData;
        int mPointSize;
        StringVector mTagVector;

        bool mActivateAllLayers;
        bool mActiveListValid;
        ActiveFontLayerList mActiveLayerList;
        double mScale;
        bool mForceScaledImagesWhite;
        bool mWantAlphaCorrection;

    public:
        // TODO: Implement
    };
}
