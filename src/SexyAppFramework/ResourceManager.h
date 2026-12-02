#pragma once

#include "Common.h"
#include <CritSect.h>

#include "Image.h"
#include "Point.h"
#include "SharedImage.h"

namespace Sexy
{
    class XMLParser;
    class PopAnim;
    class PIEffect;
    class Font;
    class SexyAppBase;

    typedef std::map<std::string, std::string>	StringToStringMap;
    typedef std::map<SexyString, SexyString>	XMLParamMap;

    class ResourceManager
    {
    protected:
        enum ResType
        {
            ResType_Image,
            ResType_Sound,
            ResType_Font,
            ResType_PopAnim,
            ResType_PIEffect,
            Num_ResTypes
        };

        struct BaseRes;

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
        };

        struct SoundRes : public BaseRes
        {
            int mSoundId;
            double mVolume;
            int mPanning;

            SoundRes() { mType = ResType_Sound; }
            void DeleteResource() override;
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

    public:
        int mBaseArtRes;
        int mCurArtRes;
        CritSect mLoadCrit;

    public:
        ResourceManager(SexyAppBase* theApp);
        virtual ~ResourceManager();

        void Deref(BaseRes* baseRes);

	    bool ParseResourcesFile(const std::string& theFilename);

        // TODO: Implement

	    std::string GetErrorText();

        // TODO: Implement

        int GetNumResources(const std::string &theGroup);

        virtual bool LoadNextResource();

        // TODO: Implement

        virtual void StartLoadResources(const std::string &theGroup);
	    virtual bool LoadResources(const std::string &theGroup);

        // TODO: Implement

        BaseRes* ResourceManager::GetBaseRes(int theType, const std::string &theId);

        // These throw a ResourceManagerException if the resource is not found
        virtual SharedImageRef GetImageThrow(const std::string &theId, bool optional);
        virtual int GetSoundThrow(const std::string &theId);
        virtual Font* GetFontThrow(const std::string &theId);
        virtual PIEffect* GetPIEffectThrow(const std::string &theId);
        virtual PopAnim* GetPopAnimThrow(const std::string &theId);

        // TODO: Implement
    };

    void InitResourceManager(ResourceManager* theManager);

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    struct ResourceManagerException : public std::exception
    {
        std::string what;
        ResourceManagerException(const std::string &theWhat) : what(theWhat) { }
    };

}
