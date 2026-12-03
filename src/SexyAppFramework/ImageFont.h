#pragma once

#include "Common.h"
#include "DescParser.h"
#include "Font.h"
#include "SexyAppBase.h"

namespace Sexy
{
    class FontLayer
    {
        // TODO: Implement
    };

    typedef std::list<FontLayer> FontLayerList;
    typedef std::map<std::string, FontLayer*> FontLayerMap;

    class FontData : public DescParser
    {
    public:
        bool mInitialized;
        int mRefCount;
        SexyAppBase* mApp;

        int mDefaultPointSize;
        std::map<wchar_t, wchar_t> mCharMap;
        FontLayerList mFontLayerList;
        FontLayerMap mFontLayerMap;

        std::string mSourceFile;
        std::wstring mFontErrorHeader;

    public:
        // TODO: Implement
    };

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
	    virtual void GenerateActiveFontLayers();

    public:
        ImageFont(SexyAppBase* theSexyApp, const std::string& theFontDescFileName);
        ImageFont(Image *theFontImage); // for constructing your own image font without a file descriptor
        ImageFont(const ImageFont& theImageFont);
        virtual ~ImageFont();

        // Deprecated
        ImageFont(Image* theFontImage, const std::string& theFontDescFileName);
        //ImageFont(const ImageFont& theImageFont, Image* theImage);

        // TODO: Implement

        virtual Font* Duplicate();

        // TODO: Implement

        virtual bool AddTag(const std::string& theTagName);
        virtual bool RemoveTag(const std::string& theTagName);
        virtual bool HasTag(const std::string& theTagName);
        virtual std::string GetDefine(const std::string& theName);

        virtual void Prepare();

        static ImageFont* ReadFromCache(const std::string& aPath, const std::string &aVariant);
        virtual void WriteToCache(const std::string& aPath, const std::string &aVariant);
    };
}
