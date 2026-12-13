#pragma once

#include "Common.h"
#include "DescParser.h"
#include "Font.h"
#include "SexyAppBase.h"

namespace Sexy
{
    class FontData;

    typedef std::vector<int> IntVector;

    class CharData
    {
    public:
        Rect mImageRect;
        Point mOffset;
        ushort mKerningFirst;
        ushort mKerningCount;
        int mWidth;
        int mOrder;
        int mHashEntryIndex;

    public:
        CharData();
    };

    class CharDataHashEntry
    {
    public:
        ushort mChar;
        ushort mDataIndex;
        uint mNext;
    };

    typedef std::vector<CharData> CharDataVector;
    typedef std::vector<CharDataHashEntry> CharDataHashEntryVector;

    class CharDataHashTable
    {
    public:
        enum
        {
            HASH_BITS = 10,
            HASH_BUCKET_COUNT = 1024,
            HASH_BUCKET_MASK = 1023,
        };

        bool mOrderedHash;
        CharDataVector mCharData;
        CharDataHashEntryVector mHashEntries;

    protected:
        int GetBucketIndex(wchar_t theChar);

    public:
        CharDataHashTable();
        CharDataHashTable(const CharDataHashTable& theHashTable);
        ~CharDataHashTable();

        CharData* GetCharData(wchar_t theChar, bool theAllowAdd = true);
    };

    class FontLayer
    {
    public:
        FontData* mFontData;
        WStringWStringMap mExtendedInfo;
        std::string mLayerName;
        StringVector mRequiredTags;
        StringVector mExcludedTags;
        IntVector mKerningData;
        CharDataHashTable mCharDataHashTable;
        Color mColorMult;
        Color mColorAdd;
        SharedImageRef mImage;
        bool mImageIsWhite;
        std::string mImageFileName;
        int mDrawMode;
        Point mOffset;
        int mSpacing;
        int mMinPointSize;
        int mMaxPointSize;
        int mPointSize;
        int mAscent;
        int mAscentPadding;
        int mHeight;
        int mDefaultHeight;
        int mLineSpacingOffset;
        int mBaseOrder;
        bool mUseAlphaCorrection;

    public:
        FontLayer(FontData* theFontData);
        FontLayer(const FontLayer& theFontLayer);

        CharData* GetCharData(wchar_t theChar);
    };

    typedef std::list<FontLayer> FontLayerList;
    typedef std::map<std::string, FontLayer*> FontLayerMap;
    typedef std::map<wchar_t, wchar_t> CharMap;

    class FontData : public DescParser
    {
    public:
        bool mInitialized;
        int mRefCount;
        SexyAppBase* mApp;

        int mDefaultPointSize;
        CharMap mCharMap;
        FontLayerList mFontLayerList;
        FontLayerMap mFontLayerMap;

        std::string mSourceFile;
        std::wstring mFontErrorHeader;

    public:
        virtual bool Error(const std::wstring& theError);

        bool GetColorFromDataElement(DataElement *theElement, Color &theColor);
        bool DataToLayer(DataElement* theSource, FontLayer** theFontLayer);
        virtual bool HandleCommand(const ListDataElement& theParams);

    public:
        FontData();
        ~FontData() override;

        void Ref();
        void DeRef();

        bool Load(SexyAppBase* theSexyApp, const std::string& theFontDescFileName);
        bool LoadLegacy(Image* theFontImage, const std::string& theFontDescFileName);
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

        static bool mOrderedHash;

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

        void PushLayerColor(const std::string& theLayerName, const Color& theColor);
        void PopLayerColor(const std::string& theLayerName);

        static ImageFont* ReadFromCache(const std::string& aPath, const std::string &aVariant);
        virtual void WriteToCache(const std::string& aPath, const std::string &aVariant);
    };
}
