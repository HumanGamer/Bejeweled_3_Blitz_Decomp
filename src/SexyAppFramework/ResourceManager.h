#pragma once

#include "Common.h"
#include <CritSect.h>

#include "Image.h"
#include "Point.h"
#include "SharedImage.h"

namespace Sexy
{
    class XMLElement;
    class XMLParser;
    class PopAnim;
    class PIEffect;
    class Font;
    class SexyAppBase;

    typedef std::map<std::string, std::string>	StringToStringMap;
    typedef std::map<SexyString, SexyString>	XMLParamMap;

    class ResourceManager
    {
    public:
        enum ResType
        {
            ResType_Image,
            ResType_Sound,
            ResType_Font,
            ResType_PopAnim,
            ResType_PIEffect,
            Num_ResTypes
        };

    protected:
        struct BaseRes;

    public:
        struct ResourceRef
        {
            BaseRes* mBaseResP;

            ResourceRef();
            ResourceRef(const ResourceRef& theRef);
            virtual ~ResourceRef();
            ResourceRef& operator=(const ResourceRef& theRef);
            bool HasResource() const;
            void Release();
            operator SharedImageRef() const;
            operator int() const;
            operator Font*() const;
            operator PIEffect*() const;
        };

    protected:
        struct BaseRes
        {
            ResourceManager* mParent;
            void* mGlobalPtr;
            ResourceRef mResourceRef;
            int mRefCount;
            bool mDirectLoaded;
            int mReloadIdx;
            ResType mType;
            std::string mId;
            std::string mResGroup;
            std::string mPath;
            XMLParamMap mXMLAttributes;
            bool mFromProgram;

            BaseRes() : mGlobalPtr(nullptr), mRefCount(0), mDirectLoaded(false), mReloadIdx(0) {}
            virtual ~BaseRes() = default;
            virtual void DeleteResource() { }
            virtual void ApplyConfig() { }
        };

        struct ImageRes : public BaseRes
        {
            SharedImageRef mImage;
            std::string mAlphaImage;
            std::string mAlphaGridImage;
            std::string mVariant;
            Point mOffset;
            bool mAutoFindAlpha;
            bool mPalletize;
            bool mA4R4G4B4;
            bool mA8R8G8B8;
            bool mDither16;
            bool mDDSurface;
            bool mPurgeBits;
            bool mMinimizeSubdivisions;
            bool mCubeMap;
            bool mVolumeMap;
            bool mNoTriRep;
            bool m2DBig;
            int mRows;
            int mCols;
            DWORD mAlphaColor;
            AnimInfo mAnimInfo;

            ImageRes() { mType = ResType_Image; }
            void DeleteResource() override;
            void ApplyConfig() override;
        };

        struct SoundRes : public BaseRes
        {
            int mSoundId;
            double mVolume;
            int mPanning;

            SoundRes() { mType = ResType_Sound; }
            void DeleteResource() override;
            void ApplyConfig() override;
        };

        struct FontRes : public BaseRes
        {
            Font *mFont;
            Image *mImage;
            std::string mImagePath;
            std::string mTags;

            // For SysFonts
            bool mSysFont;
            bool mBold;
            bool mItalic;
            bool mUnderline;
            bool mShadow;
            int mSize;

            FontRes() { mType = ResType_Font; }
            void DeleteResource() override;
            void ApplyConfig() override;
        };

        struct PopAnimRes : public BaseRes
        {
            PopAnim* mPopAnim;

            PopAnimRes() { mType = ResType_PopAnim; }
            void DeleteResource() override;
        };

        struct PIEffectRes : public BaseRes
        {
            PIEffect* mPIEffect;

            PIEffectRes() { mType = ResType_PIEffect; }
            void DeleteResource() override;
        };

        typedef std::map<std::string,BaseRes*> ResMap;
        typedef std::list<BaseRes*> ResList;
        typedef std::map<std::string,ResList,StringLessNoCase> ResGroupMap;
        typedef std::map<void*,BaseRes*> GlobalPtrToResMap;

	    std::set<std::string,StringLessNoCase> mLoadedGroups;
        ResMap mResMaps[Num_ResTypes];
        GlobalPtrToResMap mGlobalPtrToResMap;

        std::string mLastXMLFileName;
        std::string mResGen2ExePath;
        int mResGen2Version;
        std::string mResPropsUsed;

        XMLParser* mXMLParser;
        std::string mError;
        bool mHasFailed;
        SexyAppBase* mApp;
        std::string mCurResGroup;
        std::string mDefaultPath;
        std::string mDefaultIdPrefix;
        bool mAllowMissingProgramResources;
        bool mAllowAlreadyDefinedResources; // for reparsing file while running
        bool mHadAlreadyDefinedError;

        int mReloadIdx;

        ResGroupMap mResGroupMap;
        ResList* mCurResGroupList;
        ResList::iterator mCurResGroupListItr;

        bool Fail(const std::string& theErrorText);

        virtual bool ParseCommonResource(XMLElement &theElement, BaseRes *theRes, ResMap &theMap);
        virtual bool ParseSoundResource(XMLElement &theElement);
        virtual bool ParseImageResource(XMLElement &theElement);
        virtual bool ParseFontResource(XMLElement &theElement);
        virtual bool ParsePopAnimResource(XMLElement &theElement);
        virtual bool ParsePIEffectResource(XMLElement &theElement);
        virtual bool ParseSetDefaults(XMLElement &theElement);
        virtual bool ParseResources();

	    bool DoParseResources();
	    void DeleteMap(ResMap &theMap);

        // TODO: Implement

        int GetNumResources(const std::string &theGroup, ResMap &theMap);

    public:
        int mBaseArtRes;
        int mCurArtRes;
        CritSect mLoadCrit;

    public:
        ResourceManager(SexyAppBase* theApp);
        virtual ~ResourceManager();

        void Deref(BaseRes* baseRes);

	    bool ParseResourcesFile(const std::string& theFilename);
	    bool ReparseResourcesFile(const std::string& theFilename);

        // TODO: Implement

	    std::string GetErrorText();
	    bool HadError();

        // TODO: Implement

        bool LoadAlphaGridImage(ImageRes *theRes, DDImage *theImage);
        bool LoadAlphaImage(ImageRes *theRes, DDImage *theImage);
        virtual bool DoLoadImage(ImageRes *theRes);
        virtual bool DoLoadFont(FontRes* theRes);
        virtual bool DoLoadSound(SoundRes* theRes);
        virtual bool DoLoadPopAnim(PopAnimRes* theRes);
        virtual bool DoLoadPIEffect(PIEffectRes* theRes);
        virtual bool DoLoadResource(BaseRes* theRes, bool* success);

        int GetNumResources(const std::string &theGroup);

        virtual bool LoadNextResource();
	    virtual void ResourceLoadedHook(BaseRes *theRes);

        virtual void StartLoadResources(const std::string &theGroup);
	    virtual bool LoadResources(const std::string &theGroup);

        // TODO: Implement

        void DeleteImage(const std::string &theName);
        SharedImageRef LoadImage(const std::string &theName);

        // TODO: Implement

        void DeleteSound(const std::string &theName);
        int LoadSound(const std::string &theName);

        // TODO: Implement

        SharedImageRef GetImage(const std::string &theId);
        int GetSound(const std::string &theId);

        // TODO: Implement

        BaseRes* ResourceManager::GetBaseRes(int theType, const std::string &theId);

        // These throw a ResourceManagerException if the resource is not found
        virtual SharedImageRef GetImageThrow(const std::string &theId, bool optional);
        virtual int GetSoundThrow(const std::string &theId);
        virtual Font* GetFontThrow(const std::string &theId);
        virtual PIEffect* GetPIEffectThrow(const std::string &theId);
        virtual PopAnim* GetPopAnimThrow(const std::string &theId);

        ResourceRef GetResourceRefFromPath(const std::string& thePath);

        void RegisterGlobalPtr(const std::string& theId, void* theGlobalPtr);
        Point& GetImageOffset(const std::string& theId);

        std::string GetIdByPath(const std::string &thePath);

        // TODO: Implement

        virtual void DeleteResources(const std::string &theGroup);

        // TODO: Implement

        ResourceRef GetImageRef(const std::string& theId);
        ResourceRef GetFontRef(const std::string& theId);
        ResourceRef GetSoundRef(const std::string& theId);
        ResourceRef GetResourceRef(ResType type, const std::string& theId);
        ResourceRef GetResourceRef(BaseRes* theBaseRes);

        void InitResourceGen2(const std::string& resGen2ExePath, const std::string& resPropsUsed, int resGen2Version);
    };

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    struct ResourceManagerException : public std::exception
    {
        std::string what;
        ResourceManagerException(const std::string &theWhat) : what(theWhat) { }
    };

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class ResGen2Info
    {
    public:
        std::string mResGen2ExePath;
        std::string mResPropsUsed;
        int mResGen2Version;
    };

    typedef std::map<std::string,ResGen2Info> ResGen2InfoMap;

    class ResourceManagerInfo
    {
    public:
        ResGen2InfoMap mResGen2InfoMap;
    };

    extern ResourceManagerInfo* gResourceManagerInfo;

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class AutoInitResourceGen2
    {
    public:
        AutoInitResourceGen2(const std::string& theResourceXML, const std::string& theExePath, const std::string& theResPropsUsed, int theVersion);
    };

    extern AutoInitResourceGen2 gAutoInitResourceGen2;

}
