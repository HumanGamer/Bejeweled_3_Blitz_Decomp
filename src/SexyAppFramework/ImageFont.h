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

        CharDataHashEntry() : mChar(0), mDataIndex(0), mNext((uint) -1) {}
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
        bool HandleCommand(const ListDataElement& theParams) override;

    public:
        FontData();
        ~FontData() override;

        void Ref();
        void DeRef();

        bool Load(SexyAppBase* theSexyApp, const std::string& theFontDescFileName);
        bool LoadLegacy(Image* theFontImage, const std::string& theFontDescFileName);
    };

    typedef std::map<SexyChar, Rect> SexyCharToRectMap;

    class ActiveFontLayer
    {
    public:
        FontLayer* mBaseFontLayer;

        SharedImageRef mScaledImages[8];
        bool mUseAlphaCorrection;
        bool mOwnsImage;
        SexyCharToRectMap mScaledCharImageRects;
        std::vector<Color> mColorStack;

    public:
        ActiveFontLayer();
        ActiveFontLayer(const ActiveFontLayer& theActiveFontLayer);
        virtual ~ActiveFontLayer();

        SharedImageRef GenerateAlphaCorrectedImage(int theId);
        void PushColor(const Color& theColor);
        void PopColor();
    };

    typedef std::list<ActiveFontLayer> ActiveFontLayerList;

    struct RenderCommand
    {
        ActiveFontLayer*	mFontLayer;
        int mDest[2];
        int mSrc[4];
        int mMode;
        Color mColor;
        RenderCommand* mNext;
    };

    typedef std::multimap<int, RenderCommand> RenderCommandMap;

    typedef std::list<Rect> RectList;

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

        static bool mAlphaCorrectionEnabled;

    public:
	    virtual void GenerateActiveFontLayers();

    public:
        ImageFont();
        ImageFont(SexyAppBase* theSexyApp, const std::string& theFontDescFileName);
        ImageFont(const ImageFont& theImageFont);
        ~ImageFont() override;

        // Deprecated
        ImageFont(Image* theFontImage, const std::string& theFontDescFileName);
        //ImageFont(const ImageFont& theImageFont, Image* theImage);

        // TODO: Implement

        int CharWidth(SexyChar theChar) override;
        int CharWidthKern(SexyChar theChar, SexyChar thePrevChar) override;
        int StringWidth(const SexyString& theString) override;
        void DrawString(Graphics *g, int theX, int theY, const SexyString &theString, const Color &theColor, const Rect &theClipRect) override;
        virtual void DrawStringEx(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect* theClipRect, RectList* theDrawnAreas, int* theWidth);

        virtual Font* Duplicate();

        // TODO: Implement

        virtual bool AddTag(const std::string& theTagName);
        virtual bool RemoveTag(const std::string& theTagName);
        virtual bool HasTag(const std::string& theTagName);
        virtual std::wstring GetDefine(const std::wstring& theName);

        virtual void Prepare();

        void PushLayerColor(const std::string& theLayerName, const Color& theColor);
        void PopLayerColor(const std::string& theLayerName);

        wchar_t GetMappedChar(wchar_t theChar);

        static ImageFont* ReadFromCache(const std::string& aPath, const std::string &aVariant);
        virtual void WriteToCache(const std::string& aPath, const std::string &aVariant);
    };
}
